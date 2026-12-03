#define _USE_MATH_DEFINES
#pragma once
#include <cmath>
#include <algorithm> 
#include <iostream>  
#include <string>

// Square a number
#define SQ(x) ((x) * (x))

template<typename T>
static T lerp(const T a, const T b, float t)
{
	return a * (1.0f - t) + (b * t);
}


class Vec3
{
public:
    union
    {
        float v[3];
        struct { float x, y, z; };
    };

    Vec3()
    {
        x = y = z = 0.0f;
    }

    Vec3(float x_, float y_, float z_)
    {
        x = x_;
        y = y_;
        z = z_;
    }

    // Length & Normalization

    // Calculates the squared length
    float LengthSquare() const
    {
        return (x * x) + (y * y) + (z * z);
    }

    // Calculates the actual length
    float Length() const
    {
        return std::sqrt(LengthSquare());
    }

    // Returns a new normalized vector
    Vec3 normalize() const
    {
        float sqrLen = LengthSquare();
        if (sqrLen == 0.0f) return Vec3(0.0f, 0.0f, 0.0f);

        float len = 1.0f / std::sqrt(sqrLen);
        return Vec3(x * len, y * len, z * len);
    }

    // Normalizes this vector in-place and returns the original length
    float normalize_GetLength()
    {
        float sqrLen = LengthSquare();
        if (sqrLen == 0.0f) return 0.0f;

        float length = std::sqrt(sqrLen);
        float len = 1.0f / length;

        x *= len;
        y *= len;
        z *= len;

        return length;
    }

    // Dot & Cross Products

    float Dot(const Vec3& pVec) const
    {
        return x * pVec.x +
            y * pVec.y +
            z * pVec.z;
    }

    Vec3 Cross(const Vec3& v1) const
    {
        return Vec3(
            y * v1.z - z * v1.y,
            z * v1.x - x * v1.z,
            x * v1.y - y * v1.x
        );
    }

    // Min / Max Operations

    static Vec3 Max(const Vec3& v1, const Vec3& v2)
    {
        return Vec3(
            std::max(v1.x, v2.x),
            std::max(v1.y, v2.y),
            std::max(v1.z, v2.z)
        );
    }

    static Vec3 Min(const Vec3& v1, const Vec3& v2)
    {
        return Vec3(
            std::min(v1.x, v2.x),
            std::min(v1.y, v2.y),
            std::min(v1.z, v2.z)
        );
    }

    float Max() const
    {
        return std::max(x, std::max(y, z));
    }

    float Min() const
    {
        return std::min(x, std::min(y, z));
    }

    // Print / String Operations

    std::string ToString() const
    {
        return "(" + std::to_string(x) + ", " + std::to_string(y) + ", " + std::to_string(z) + ")";
    }

    friend std::ostream& operator<<(std::ostream& os, const Vec3& vec)
    {
        os << "[" << vec.x << ", " << vec.y << ", " << vec.z << "]";
        return os;
    }

    // Vector & Vector Operations

    Vec3 operator+(const Vec3& pVec) const
    {
        return Vec3(x + pVec.x, y + pVec.y, z + pVec.z);
    }

    Vec3 operator-(const Vec3& pVec) const
    {
        return Vec3(x - pVec.x, y - pVec.y, z - pVec.z);
    }

    Vec3 operator*(const Vec3& pVec) const
    {
        return Vec3(x * pVec.x, y * pVec.y, z * pVec.z);
    }

    Vec3 operator/(const Vec3& pVec) const
    {
        return Vec3(x / pVec.x, y / pVec.y, z / pVec.z);
    }

    Vec3& operator+=(const Vec3& pVec)
    {
        x += pVec.x;
        y += pVec.y;
        z += pVec.z;
        return *this;
    }

    Vec3& operator-=(const Vec3& pVec)
    {
        x -= pVec.x;
        y -= pVec.y;
        z -= pVec.z;
        return *this;
    }

    Vec3& operator*=(const Vec3& pVec)
    {
        x *= pVec.x;
        y *= pVec.y;
        z *= pVec.z;
        return *this;
    }

    Vec3& operator/=(const Vec3& pVec)
    {
        x /= pVec.x;
        y /= pVec.y;
        z /= pVec.z;
        return *this;
    }

    // Vector & Scalar Operations

    Vec3 operator+(const float val) const
    {
        return Vec3(x + val, y + val, z + val);
    }

    Vec3 operator-(const float val) const
    {
        return Vec3(x - val, y - val, z - val);
    }

    Vec3 operator*(const float val) const
    {
        return Vec3(x * val, y * val, z * val);
    }

    Vec3 operator/(const float val) const
    {
        return Vec3(x / val, y / val, z / val);
    }

    Vec3& operator+=(const float val)
    {
        x += val;
        y += val;
        z += val;
        return *this;
    }

    Vec3& operator-=(const float val)
    {
        x -= val;
        y -= val;
        z -= val;
        return *this;
    }

    Vec3& operator*=(const float val)
    {
        x *= val;
        y *= val;
        z *= val;
        return *this;
    }

    Vec3& operator/=(const float val)
    {
        x /= val;
        y /= val;
        z /= val;
        return *this;
    }

    // Unary Operations

    Vec3 operator-() const
    {
        return Vec3(-x, -y, -z);
    }
};

// Global Functions

// Global operator for Scalar * Vector 
inline Vec3 operator*(float val, const Vec3& vec)
{
    return vec * val;
}

// Global Dot Product
inline float Dot(const Vec3& v1, const Vec3& v2)
{
    return v1.x * v2.x +
        v1.y * v2.y +
        v1.z * v2.z;
}

class Vec4
{
public:
    union
    {
        float v[4];
        struct { float x, y, z, w; };
        struct { float r, g, b, a; };
    };

    // Default constructor
    Vec4()
    {
        x = y = z = w = 0.0f;
    }

    // Parameterized constructor
    Vec4(float x_, float y_, float z_, float w_)
    {
        x = x_;
        y = y_;
        z = z_;
        w = w_;
    }

    // Copy constructor
    Vec4(const Vec4& other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
        w = other.w;
    }

    // Constructor extending a Vec3
    Vec4(const Vec3& vec3, float w_ = 1.0f)
    {
        x = vec3.x;
        y = vec3.y;
        z = vec3.z;
        w = w_;
    }

    Vec4& operator=(const Vec4& other)
    {
        x = other.x; y = other.y; z = other.z; w = other.w;
        return *this;
    }

    // Projection / Homogeneous Divide

    // Divide through by w to get back to 3D 
    Vec3 project() const
    {
        if (w == 0.0f) return Vec3(x, y, z);  
        float invW = 1.0f / w;
        return Vec3(x * invW, y * invW, z * invW);
    }

    Vec4 divideW() const
    {
        float invW = 1.0f / w;
        return Vec4(x * invW, y * invW, z * invW, invW);
    }

    // Drop w without dividing
    Vec3 xyz() const
    {
        return Vec3(x, y, z);
    }

    // Length & Dot

    float LengthSquare() const { return x * x + y * y + z * z + w * w; }
    float Length() const { return std::sqrt(LengthSquare()); }

    float Dot(const Vec4& o) const
    {
        return x * o.x + y * o.y + z * o.z + w * o.w;
    }

    // Print

    std::string ToString() const
    {
        return "(" + std::to_string(x) + ", " + std::to_string(y) + ", " +
            std::to_string(z) + ", " + std::to_string(w) + ")";
    }

    friend std::ostream& operator<<(std::ostream& os, const Vec4& vec)
    {
        os << "[" << vec.x << ", " << vec.y << ", " << vec.z << ", " << vec.w << "]";
        return os;
    }

    // Vector & Vector Operations

    Vec4 operator+(const Vec4& o) const { return Vec4(x + o.x, y + o.y, z + o.z, w + o.w); }
    Vec4 operator-(const Vec4& o) const { return Vec4(x - o.x, y - o.y, z - o.z, w - o.w); }
    Vec4 operator*(const Vec4& o) const { return Vec4(x * o.x, y * o.y, z * o.z, w * o.w); }
    Vec4 operator/(const Vec4& o) const { return Vec4(x / o.x, y / o.y, z / o.z, w / o.w); }

    Vec4& operator+=(const Vec4& o) { x += o.x; y += o.y; z += o.z; w += o.w; return *this; }
    Vec4& operator-=(const Vec4& o) { x -= o.x; y -= o.y; z -= o.z; w -= o.w; return *this; }
    Vec4& operator*=(const Vec4& o) { x *= o.x; y *= o.y; z *= o.z; w *= o.w; return *this; }
    Vec4& operator/=(const Vec4& o) { x /= o.x; y /= o.y; z /= o.z; w /= o.w; return *this; }

    // Vector & Scalar Operations

    Vec4 operator+(const float val) const { return Vec4(x + val, y + val, z + val, w + val); }
    Vec4 operator-(const float val) const { return Vec4(x - val, y - val, z - val, w - val); }
    Vec4 operator*(const float val) const { return Vec4(x * val, y * val, z * val, w * val); }
    Vec4 operator/(const float val) const { return Vec4(x / val, y / val, z / val, w / val); }

    Vec4& operator+=(const float val) { x += val; y += val; z += val; w += val; return *this; }
    Vec4& operator-=(const float val) { x -= val; y -= val; z -= val; w -= val; return *this; }
    Vec4& operator*=(const float val) { x *= val; y *= val; z *= val; w *= val; return *this; }
    Vec4& operator/=(const float val) { x /= val; y /= val; z /= val; w /= val; return *this; }

    // Unary

    Vec4 operator-() const { return Vec4(-x, -y, -z, -w); }
};

inline Vec4 operator*(float val, const Vec4& vec)
{
    return vec * val;
}


class Matrix
{
public:
    union
    {
        float a[4][4];
        float m[16];
    };

    // Default constructor which initializes to identity matrix
    Matrix()
    {
        SetIdentity();
    }

    // Constructor to explicitly initialize elements (row-major order)
    Matrix(
        float m00, float m01, float m02, float m03,
        float m10, float m11, float m12, float m13,
        float m20, float m21, float m22, float m23,
        float m30, float m31, float m32, float m33)
    {
        m[0] = m00; m[1] = m01; m[2] = m02; m[3] = m03;
        m[4] = m10; m[5] = m11; m[6] = m12; m[7] = m13;
        m[8] = m20; m[9] = m21; m[10] = m22; m[11] = m23;
        m[12] = m30; m[13] = m31; m[14] = m32; m[15] = m33;
    }

    // Helper to reset the current matrix to identity
    void SetIdentity()
    {
        m[0] = 1.0f; m[1] = 0.0f; m[2] = 0.0f; m[3] = 0.0f;
        m[4] = 0.0f; m[5] = 1.0f; m[6] = 0.0f; m[7] = 0.0f;
        m[8] = 0.0f; m[9] = 0.0f; m[10] = 1.0f; m[11] = 0.0f;
        m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f; m[15] = 1.0f;
    }

    static Matrix Identity()
    {
        return Matrix();
    }

    float& operator[](int index)
    {
        return m[index];
    }

    // Read-only access so a const Matrix& can be indexed
    float operator[](int index) const
    {
        return m[index];
    }

    // Matrix-Vector Multiplication

    Vec4 mul(const Vec4& v) const
    {
        return Vec4(
            v.x * m[0] + v.y * m[1] + v.z * m[2] + v.w * m[3],
            v.x * m[4] + v.y * m[5] + v.z * m[6] + v.w * m[7],
            v.x * m[8] + v.y * m[9] + v.z * m[10] + v.w * m[11],
            v.x * m[12] + v.y * m[13] + v.z * m[14] + v.w * m[15]
        );
    }

    // Matrix-Vector Multiplication, includes transaltion

    Vec3 mulPoint(const Vec3& v) const
    {
        return Vec3(
            v.x * m[0] + v.y * m[1] + v.z * m[2] + m[3],
            v.x * m[4] + v.y * m[5] + v.z * m[6] + m[7],
            v.x * m[8] + v.y * m[9] + v.z * m[10] + m[11]
        );
    }

	// Matrix-Vector Multiplication, ignores translation

    Vec3 mulVec(const Vec3& v) const
    {
        return Vec3(
            v.x * m[0] + v.y * m[1] + v.z * m[2],
            v.x * m[4] + v.y * m[5] + v.z * m[6],
            v.x * m[8] + v.y * m[9] + v.z * m[10]
        );
    }

	// Transformation Matrices

    static Matrix Translation(const Vec3& t)
    {
        return Matrix(
            1.0f, 0.0f, 0.0f, t.x,
            0.0f, 1.0f, 0.0f, t.y,
            0.0f, 0.0f, 1.0f, t.z,
            0.0f, 0.0f, 0.0f, 1.0f
        );
    }

    static Matrix Scale(const Vec3& s)
    {
        return Matrix(
            s.x, 0.0f, 0.0f, 0.0f,
            0.0f, s.y, 0.0f, 0.0f,
            0.0f, 0.0f, s.z, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        );
    }

    // Rotations 
    static Matrix RotationX(float radians)
    {
        float c = std::cos(radians);
        float s = std::sin(radians);

        return Matrix(
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, c, -s, 0.0f,
            0.0f, s, c, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        );
    }

    static Matrix RotationY(float radians)
    {
        float c = std::cos(radians);
        float s = std::sin(radians);

        return Matrix(
            c, 0.0f, s, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            -s, 0.0f, c, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        );
    }

    static Matrix RotationZ(float radians)
    {
        float c = std::cos(radians);
        float s = std::sin(radians);

        return Matrix(
            c, -s, 0.0f, 0.0f,
            s, c, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        );
    }

    // Perspective projection matrix
    static Matrix Perspective(float fovDegrees, float aspect, float n, float f)
    {
        float t = 1.0f / std::tan(fovDegrees * 0.5f * (float)M_PI / 180.0f);
        return Matrix(
            t / aspect, 0.0f, 0.0f, 0.0f,
            0.0f, t, 0.0f, 0.0f,
            0.0f, 0.0f, f / (f - n), -(f * n) / (f - n),
            0.0f, 0.0f, 1.0f, 0.0f
        );
    }

    // LookAt (view) matrix: world space -> camera space
    static Matrix LookAt(const Vec3& from, const Vec3& to, const Vec3& up)
    {
        Vec3 dir = (to - from).normalize();        
        Vec3 right = up.Cross(dir).normalize();    
        Vec3 upP = dir.Cross(right);              

        return Matrix(
            right.x, right.y, right.z, -from.Dot(right),
            upP.x, upP.y, upP.z, -from.Dot(upP),
            dir.x, dir.y, dir.z, -from.Dot(dir),
            0.0f, 0.0f, 0.0f, 1.0f
        );
    }

    Matrix mul(const Matrix& matrix) const
    {
        Matrix ret;
        ret.m[0] = m[0] * matrix.m[0] + m[1] * matrix.m[4] + m[2] * matrix.m[8] + m[3] * matrix.m[12];
        ret.m[1] = m[0] * matrix.m[1] + m[1] * matrix.m[5] + m[2] * matrix.m[9] + m[3] * matrix.m[13];
        ret.m[2] = m[0] * matrix.m[2] + m[1] * matrix.m[6] + m[2] * matrix.m[10] + m[3] * matrix.m[14];
        ret.m[3] = m[0] * matrix.m[3] + m[1] * matrix.m[7] + m[2] * matrix.m[11] + m[3] * matrix.m[15];
        ret.m[4] = m[4] * matrix.m[0] + m[5] * matrix.m[4] + m[6] * matrix.m[8] + m[7] * matrix.m[12];
        ret.m[5] = m[4] * matrix.m[1] + m[5] * matrix.m[5] + m[6] * matrix.m[9] + m[7] * matrix.m[13];
        ret.m[6] = m[4] * matrix.m[2] + m[5] * matrix.m[6] + m[6] * matrix.m[10] + m[7] * matrix.m[14];
        ret.m[7] = m[4] * matrix.m[3] + m[5] * matrix.m[7] + m[6] * matrix.m[11] + m[7] * matrix.m[15];
        ret.m[8] = m[8] * matrix.m[0] + m[9] * matrix.m[4] + m[10] * matrix.m[8] + m[11] * matrix.m[12];
        ret.m[9] = m[8] * matrix.m[1] + m[9] * matrix.m[5] + m[10] * matrix.m[9] + m[11] * matrix.m[13];
        ret.m[10] = m[8] * matrix.m[2] + m[9] * matrix.m[6] + m[10] * matrix.m[10] + m[11] * matrix.m[14];
        ret.m[11] = m[8] * matrix.m[3] + m[9] * matrix.m[7] + m[10] * matrix.m[11] + m[11] * matrix.m[15];
        ret.m[12] = m[12] * matrix.m[0] + m[13] * matrix.m[4] + m[14] * matrix.m[8] + m[15] * matrix.m[12];
        ret.m[13] = m[12] * matrix.m[1] + m[13] * matrix.m[5] + m[14] * matrix.m[9] + m[15] * matrix.m[13];
        ret.m[14] = m[12] * matrix.m[2] + m[13] * matrix.m[6] + m[14] * matrix.m[10] + m[15] * matrix.m[14];
        ret.m[15] = m[12] * matrix.m[3] + m[13] * matrix.m[7] + m[14] * matrix.m[11] + m[15] * matrix.m[15];
        return ret;
    }

    Matrix operator*(const Matrix& matrix) const
    {
        return mul(matrix);
    }

	static Matrix transpose(const Matrix& matrix)
	{
		return Matrix(
			matrix.m[0], matrix.m[4], matrix.m[8], matrix.m[12],
			matrix.m[1], matrix.m[5], matrix.m[9], matrix.m[13],
			matrix.m[2], matrix.m[6], matrix.m[10], matrix.m[14],
			matrix.m[3], matrix.m[7], matrix.m[11], matrix.m[15]
		);
	}

    Matrix invert() const
    {
        Matrix inv;
        inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
        inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
        inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
        inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
        inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
        inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
        inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
        inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
        inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
        inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
        inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
        inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
        inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
        inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
        inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
        inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
        float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
        if (std::fabs(det) < 1e-8f) {
            std::cerr << "Matrix::invert - determinant is ~0, returning identity\n";
            return Matrix();
        }
        det = 1.0f / det;
        for (int i = 0; i < 16; i++) {
            inv[i] = inv[i] * det;
        }
        return inv;
    }

};


inline Vec4 toScreen(const Matrix& m, const Vec3& pos, int width, int height)
{
    Vec4 p = m.mul(Vec4(pos, 1.0f)).divideW();
    p.x = (p.x + 1.0f) * 0.5f * (float)width;
    p.y = (1.0f - (p.y + 1.0f) * 0.5f) * (float)height;
    return p;
}

inline Vec4 clipToScreen(const Vec4& clip, int width, int height)
{
    Vec4 p = clip.divideW();
    p.x = (p.x + 1.0f) * 0.5f * (float)width;
    p.y = (1.0f - (p.y + 1.0f) * 0.5f) * (float)height;
    return p;
}


class ShadingFrame
{
public:
    Vec3 u; // x axis (tangent)
    Vec3 v; // y axis (bitangent)
    Vec3 n; // z axis (normal)

    ShadingFrame()
        : u(1.0f, 0.0f, 0.0f), v(0.0f, 1.0f, 0.0f), n(0.0f, 0.0f, 1.0f) {}

    explicit ShadingFrame(const Vec3& normal)
    {
        Build(normal);
    }

    // Gram-Schmidt orthonormalisation
    void Build(const Vec3& normal)
    {
        n = normal.normalize();

        Vec3 helper = (std::fabs(n.x) > 0.9f) ? Vec3(0.0f, 1.0f, 0.0f)
                                              : Vec3(1.0f, 0.0f, 0.0f);

        u = n.Cross(helper).normalize();
        v = n.Cross(u); 
    }

    Vec3 toWorld(const Vec3& local) const
    {
        return u * local.x + v * local.y + n * local.z;
    }

    Vec3 toLocal(const Vec3& world) const
    {
        return Vec3(world.Dot(u), world.Dot(v), world.Dot(n));
    }

    Matrix toMatrix() const
    {
        return Matrix(
            u.x, v.x, n.x, 0.0f,
            u.y, v.y, n.y, 0.0f,
            u.z, v.z, n.z, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        );
    }
};


class SphericalCoordinates
{
public:
    float theta;
    float phi;
    float r;

    SphericalCoordinates() : theta(0.0f), phi(0.0f), r(1.0f) {}
    SphericalCoordinates(float theta_, float phi_, float r_ = 1.0f)
        : theta(theta_), phi(phi_), r(r_) {}

    // Build from a cartesian vector
    explicit SphericalCoordinates(const Vec3& vec)
    {
        r = vec.Length();
        if (r == 0.0f) { theta = 0.0f; phi = 0.0f; return; }
        Vec3 unit = vec / r;
        theta = Theta(unit);
        phi = Phi(unit);
    }

    static float Theta(const Vec3& unit)
    {
        float z = std::max(-1.0f, std::min(1.0f, unit.z));
        return std::acos(z);
    }

    static float Phi(const Vec3& vec)
    {
        float p = std::atan2(vec.y, vec.x);
        if (p < 0.0f) p += 2.0f * (float)M_PI;
        return p;
    }

    Vec3 toCartesian() const
    {
        float sinTheta = std::sin(theta);
        return Vec3(
            r * sinTheta * std::cos(phi),
            r * sinTheta * std::sin(phi),
            r * std::cos(theta)
        );
    }

    Vec3 toCartesianYUp() const
    {
        float sinTheta = std::sin(theta);
        return Vec3(
            r * sinTheta * std::cos(phi),
            r * std::cos(theta),
            r * sinTheta * std::sin(phi)
        );
    }
};


class Quaternion
{
public:
    union
    {
        struct { float a; float b; float c; float d; };
        float q[4];
    };

    // Identity rotation (no rotation)
    Quaternion() { a = b = c = 0.0f; d = 1.0f; }
    Quaternion(float a_, float b_, float c_, float d_) { a = a_; b = b_; c = c_; d = d_; }

    Quaternion(const Quaternion& o) { a = o.a; b = o.b; c = o.c; d = o.d; }
    Quaternion& operator=(const Quaternion& o) { a = o.a; b = o.b; c = o.c; d = o.d; return *this; }

    static Quaternion FromAxisAngle(const Vec3& axis, float radians)
    {
        Vec3 n = axis.normalize();
        float half = radians * 0.5f;
        float s = std::sin(half);
        return Quaternion(n.x * s, n.y * s, n.z * s, std::cos(half));
    }

    // Basic Operations

    float Magnitude() const { return std::sqrt(a * a + b * b + c * c + d * d); }

    Quaternion normalize() const
    {
        float mag = Magnitude();
        if (mag == 0.0f) return Quaternion();
        float inv = 1.0f / mag;
        return Quaternion(a * inv, b * inv, c * inv, d * inv);
    }

    Quaternion conjugate() const { return Quaternion(-a, -b, -c, d); }

    Quaternion inverse() const
    {
        float magSq = a * a + b * b + c * c + d * d;
        if (magSq == 0.0f) return Quaternion();
        float inv = 1.0f / magSq;
        return Quaternion(-a * inv, -b * inv, -c * inv, d * inv);
    }

    float Dot(const Quaternion& o) const { return a * o.a + b * o.b + c * o.c + d * o.d; }

    // Arithmetic (needed for Slerp blending)

    Quaternion operator+(const Quaternion& o) const { return Quaternion(a + o.a, b + o.b, c + o.c, d + o.d); }
    Quaternion operator*(const float s) const { return Quaternion(a * s, b * s, c * s, d * s); }
    Quaternion operator-() const { return Quaternion(-a, -b, -c, -d); }

    // Quaternion multiplication (combines rotations; order matters).
    Quaternion operator*(const Quaternion& o) const
    {
        return Quaternion(
            d * o.a + a * o.d + b * o.c - c * o.b,   // i
            d * o.b - a * o.c + b * o.d + c * o.a,   // j
            d * o.c + a * o.b - b * o.a + c * o.d,   // k
            d * o.d - a * o.a - b * o.b - c * o.c    // real
        );
    }

    Vec3 rotate(const Vec3& p) const
    {
        Quaternion pq(p.x, p.y, p.z, 0.0f);      
        Quaternion r = (*this) * pq * conjugate();
        return Vec3(r.a, r.b, r.c);
    }

    static Quaternion Slerp(const Quaternion& q1, const Quaternion& q2In, float t)
    {
        Quaternion q2 = q2In;
        float cosTheta = q1.Dot(q2);


        if (cosTheta < 0.0f)
        {
            q2 = -q2;
            cosTheta = -cosTheta;
        }

        if (cosTheta > 0.9995f)
        {
            return (q1 * (1.0f - t) + q2 * t).normalize();
        }

        float theta = std::acos(cosTheta);
        float invSin = 1.0f / std::sin(theta);
        float w1 = std::sin(theta * (1.0f - t)) * invSin;
        float w2 = std::sin(theta * t) * invSin;
        return q1 * w1 + q2 * w2;
    }

    // To rotation matrix 
    Matrix toMatrix() const
    {
        float aa = a * a, ab = a * b, ac = a * c;
        float bb = b * b, bc = b * c, cc = c * c;
        float da = d * a, db = d * b, dc = d * c;
        Matrix m;
        m[0] = 1 - 2 * (bb + cc); m[1] = 2 * (ab - dc);     m[2] = 2 * (ac + db);      m[3] = 0;
        m[4] = 2 * (ab + dc);     m[5] = 1 - 2 * (aa + cc); m[6] = 2 * (bc - da);      m[7] = 0;
        m[8] = 2 * (ac - db);     m[9] = 2 * (bc + da);     m[10] = 1 - 2 * (aa + bb); m[11] = 0;
        m[12] = m[13] = m[14] = 0;                                                     m[15] = 1;
        return m;
    }

    friend std::ostream& operator<<(std::ostream& os, const Quaternion& q)
    {
        os << "[" << q.d << " + " << q.a << "i + " << q.b << "j + " << q.c << "k]";
        return os;
    }
};


class Colour
{
public:
    float r;
    float g;
    float b;
    float a;

    Colour() : r(0.0f), g(0.0f), b(0.0f), a(1.0f) {}

  
    Colour(float r_, float g_, float b_, float a_ = 1.0f)
        : r(r_), g(g_), b(b_), a(a_) {}

    Colour(unsigned char r_, unsigned char g_, unsigned char b_, unsigned char a_ = 255)
        : r(r_ / 255.0f), g(g_ / 255.0f), b(b_ / 255.0f), a(a_ / 255.0f) {}

    Colour operator+(const Colour& colour) const
    {
        return Colour(r + colour.r, g + colour.g, b + colour.b, a + colour.a);
    }

   
    Colour operator*(const Colour& colour) const
    {
        return Colour(r * colour.r, g * colour.g, b * colour.b, a * colour.a);
    }

    Colour operator*(const float s) const
    {
        return Colour(r * s, g * s, b * s, a * s);
    }

    Colour operator/(const float s) const
    {
        float inv = 1.0f / s;
        return Colour(r * inv, g * inv, b * inv, a * inv);
    }

    Colour& operator+=(const Colour& colour)
    {
        r += colour.r; g += colour.g; b += colour.b; a += colour.a;
        return *this;
    }

    friend std::ostream& operator<<(std::ostream& os, const Colour& col)
    {
        os << "(" << col.r << ", " << col.g << ", " << col.b << ", " << col.a << ")";
        return os;
    }
};
