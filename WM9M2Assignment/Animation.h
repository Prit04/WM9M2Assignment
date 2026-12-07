#pragma once
#include "Math.h"
#include <map>
#include <string>
#include <vector>
#include <algorithm>

struct Bone
{
    std::string name;
    Matrix offset;        // inverse bind pose
    int parentIndex;      
};

struct Skeleton
{
    std::vector<Bone> bones; 
    Matrix globalInverse;
};

struct AnimationFrame
{
    std::vector<Vec3> positions;
    std::vector<Quaternion> rotations;
    std::vector<Vec3> scales;
};

class AnimationSequence
{
public:
    std::vector<AnimationFrame> frames;
    float ticksPerSecond = 60.0f;

    Vec3 interpolate(Vec3 p1, Vec3 p2, float t)
    {
        return ((p1 * (1.0f - t)) + (p2 * t));
    }

    Quaternion interpolate(Quaternion q1, Quaternion q2, float t)
    {
        return Quaternion::Slerp(q1, q2, t);
    }

    float duration()
    {
        return ((float)frames.size() / ticksPerSecond);
    }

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
        Matrix local = translation * rotation * scale;
        if (skeleton->bones[boneIndex].parentIndex > -1)
        {
            Matrix global = matrices[skeleton->bones[boneIndex].parentIndex] * local;
            return global;
        }
        return local;
    }
};

class Animation
{
public:
    std::map<std::string, AnimationSequence> animations;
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

    void calcFinalTransforms(Matrix* matrices)
    {
        for (int i = 0; i < bonesSize(); i++)
        {
            matrices[i] = matrices[i] * skeleton.bones[i].offset * skeleton.globalInverse;
        }
    }
};

class AnimationInstance
{
public:
    Animation* animation = NULL;
    std::string currentAnimation;
    float t = 0.0f;
    Matrix matrices[256];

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
            resetAnimationTime();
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