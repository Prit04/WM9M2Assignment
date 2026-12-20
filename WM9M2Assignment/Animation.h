// ============================================================================
// Animation.h - skeletal animation
// A skeleton is a hierarchy of bones. Each animation clip stores, per frame, every
// bone's position, rotation and scale relative to its parent. Each frame we:
//   1. find the two keyframes either side of the current time,
//   2. interpolate between them (lerp for position/scale, slerp for rotation),
//   3. build each bone's local matrix and multiply up the hierarchy to get global matrices,
//   4. combine with the inverse bind pose so the matrices can be applied to vertices.
// ============================================================================
#pragma once
#include "Math.h"
#include <map>
#include <string>
#include <vector>
#include <algorithm>

struct Bone
{
    std::string name;
    Matrix offset;        // inverse bind pose: moves a vertex from model space into this bone's space
    int parentIndex;      // -1 for the root bone
};

struct Skeleton
{
    std::vector<Bone> bones;   // ordered so every parent comes before its children
    Matrix globalInverse;      // undoes the model's root transform
};

// One keyframe: a transform for every bone
struct AnimationFrame
{
    std::vector<Vec3> positions;
    std::vector<Quaternion> rotations;
    std::vector<Vec3> scales;
};

// One animation clip
class AnimationSequence
{
public:
    std::vector<AnimationFrame> frames;
    float ticksPerSecond = 60.0f;   // keyframes per second

    // Linear interpolation for positions and scales
    Vec3 interpolate(Vec3 p1, Vec3 p2, float t)
    {
        return ((p1 * (1.0f - t)) + (p2 * t));
    }

    // Spherical linear interpolation for rotations (keeps the quaternion unit length,
    // so the bone rotates smoothly at a constant speed)
    Quaternion interpolate(Quaternion q1, Quaternion q2, float t)
    {
        return Quaternion::Slerp(q1, q2, t);
    }

    // Length of the clip in seconds
    float duration()
    {
        return ((float)frames.size() / ticksPerSecond);
    }

    // Time t (seconds) -> the keyframe before it, and how far (0..1) towards the next one
    void calcFrame(float t, int& frame, float& interpolationFact)
    {
        interpolationFact = t * ticksPerSecond;
        frame = (int)floorf(interpolationFact);
        interpolationFact = interpolationFact - (float)frame;
        frame = (std::min)(frame, (int)frames.size() - 1);
    }

    int nextFrame(int frame)
    {
        return (std::min)(frame + 1, (int)frames.size() - 1);
    }

    // One bone's global matrix: interpolate its local transform, then multiply by its parent's global matrix
    Matrix interpolateBoneToGlobal(Matrix* matrices, int baseFrame, float interpolationFact,
        Skeleton* skeleton, int boneIndex)
    {
        int next = nextFrame(baseFrame);
        Matrix scale = Matrix::Scale(interpolate(frames[baseFrame].scales[boneIndex],
            frames[next].scales[boneIndex], interpolationFact));
        Matrix rotation = interpolate(frames[baseFrame].rotations[boneIndex],
            frames[next].rotations[boneIndex], interpolationFact).toMatrix();
        Matrix translation = Matrix::Translation(interpolate(frames[baseFrame].positions[boneIndex],
            frames[next].positions[boneIndex], interpolationFact));
        Matrix local = translation * rotation * scale;   // T * R * S: scale, then rotate, then move
        if (skeleton->bones[boneIndex].parentIndex > -1)
        {
            // The parent was already processed this frame (parents come first in the array)
            Matrix global = matrices[skeleton->bones[boneIndex].parentIndex] * local;
            return global;
        }
        return local;   // root bone
    }
};

// A model's skeleton plus all of its animation clips (shared by every instance)
class Animation
{
public:
    std::map<std::string, AnimationSequence> animations;   // clip name -> clip
    Skeleton skeleton;

    int bonesSize()
    {
        return (int)skeleton.bones.size();
    }

    bool hasAnimation(const std::string& name)
    {
        return animations.find(name) != animations.end();
    }

    void calcFrame(const std::string& name, float t, int& frame, float& interpolationFact)
    {
        animations[name].calcFrame(t, frame, interpolationFact);
    }

    Matrix interpolateBoneToGlobal(const std::string& name, Matrix* matrices, int baseFrame,
        float interpolationFact, int boneIndex)
    {
        return animations[name].interpolateBoneToGlobal(matrices, baseFrame, interpolationFact,
            &skeleton, boneIndex);
    }

    // Final skinning matrix = global * offset (inverse bind) * globalInverse.
    // A vertex is moved into bone space by the offset, then out to its animated position.
    void calcFinalTransforms(Matrix* matrices)
    {
        for (int i = 0; i < bonesSize(); i++)
        {
            matrices[i] = matrices[i] * skeleton.bones[i].offset * skeleton.globalInverse;
        }
    }
};

// Playback state for ONE character: which clip, how far through it, and the resulting bone matrices.
// Several characters can share one Animation but each has its own AnimationInstance.
class AnimationInstance
{
public:
    Animation* animation = NULL;
    std::string currentAnimation;
    float t = 0.0f;              // seconds into the current clip
    Matrix matrices[256];        // bone matrices sent to AnimatedVS.hlsl

    void init(Animation* _animation)
    {
        animation = _animation;
        currentAnimation = "";
        t = 0.0f;
    }

    void resetAnimationTime()
    {
        t = 0;
    }

    bool animationFinished()
    {
        if (t > animation->animations[currentAnimation].duration())
        {
            return true;
        }
        return false;
    }

    // Advance the clip by dt (switching clips restarts from 0), loop at the end,
    // and recompute every bone matrix
    void update(const std::string& name, float dt)
    {
        if (name == currentAnimation)
        {
            t += dt;
        }
        else
        {
            currentAnimation = name;
            t = 0;
        }
        if (animationFinished() == true)
        {
            resetAnimationTime();   // loop
        }
        int frame = 0;
        float interpolationFact = 0;
        animation->calcFrame(name, t, frame, interpolationFact);
        for (int i = 0; i < animation->bonesSize(); i++)
        {
            matrices[i] = animation->interpolateBoneToGlobal(name, matrices, frame, interpolationFact, i);
        }
        animation->calcFinalTransforms(matrices);
    }
};