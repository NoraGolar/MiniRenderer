#pragma once // 防止头文件被重复包含
#include <iostream>
#include <cmath>

#define PI 3.1415926535f

struct Vector3 {
    float x, y, z;
    Vector3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
    Vector3 operator+(const Vector3& other) const { 
        return Vector3(x + other.x, y + other.y, z + other.z);
    }
    Vector3 operator-(const Vector3& other) const {
        return Vector3(x - other.x, y - other.y, z - other.z);
    }
    // 计算颜色 * 光照强度
    Vector3 operator*(float scalar) const {
        return Vector3(x * scalar, y * scalar, z * scalar);
    }
    float dot(const Vector3& other) const { return x * other.x + y * other.y + z * other.z; }
    Vector3 cross(const Vector3& other) const {
        return Vector3(y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x);
    }
    float length() const {
        return std::sqrt(x * x + y * y + z * z);
    }
    // 向量归一化（算光照必须用）
    Vector3 normalize() const {
        float len = length();
        return Vector3(x / len, y / len, z / len);
    }
    void print() const { std::cout << "(" << x << ", " << y << ", " << z << ")\n"; }
};

struct Vector4 {
    float x, y, z, w;
    Vector4(float x = 0, float y = 0, float z = 0, float w = 1.0f) : x(x), y(y), z(z), w(w) {}
    void print() const { std::cout << "(" << x << ", " << y << ", " << z << ", " << w << ")\n"; }
};

struct Matrix4x4 {
    float m[4][4];
    Matrix4x4() {
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                m[i][j] = (i == j) ? 1.0f : 0.0f;
    }
    
    Matrix4x4 operator*(const Matrix4x4& other) const {
        Matrix4x4 result;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) {
                result.m[i][j] = 0;
                for (int k = 0; k < 4; ++k)
                    result.m[i][j] += m[i][k] * other.m[k][j];
            }
        return result;
    }

    Vector4 operator*(const Vector4& v) const {
        return Vector4(
            m[0][0]*v.x + m[0][1]*v.y + m[0][2]*v.z + m[0][3]*v.w,
            m[1][0]*v.x + m[1][1]*v.y + m[1][2]*v.z + m[1][3]*v.w,
            m[2][0]*v.x + m[2][1]*v.y + m[2][2]*v.z + m[2][3]*v.w,
            m[3][0]*v.x + m[3][1]*v.y + m[3][2]*v.z + m[3][3]*v.w
        );
    }
    
    void print() const {
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) std::cout << m[i][j] << "\t";
            std::cout << "\n";
        }
    }

    // 生成缩放矩阵
    static Matrix4x4 Scale(float sx, float sy, float sz) {
        Matrix4x4 mat;
        mat.m[0][0] = sx;
        mat.m[1][1] = sy;
        mat.m[2][2] = sz;
        return mat;
    }

    // 生成平移矩阵
    static Matrix4x4 Translate(float tx, float ty, float tz) {
        Matrix4x4 mat;
        mat.m[0][3] = tx;
        mat.m[1][3] = ty;
        mat.m[2][3] = tz;
        return mat;
    }

    // 生成绕 Z 轴旋转的矩阵（输入角度，内部转为弧度）
    static Matrix4x4 RotateZ(float angleDegrees) {
        Matrix4x4 mat;
        float rad = angleDegrees * (PI / 180.0f); // 角度转弧度
        float c = std::cos(rad);
        float s = std::sin(rad);

        mat.m[0][0] = c;  mat.m[0][1] = -s;
        mat.m[1][0] = s;  mat.m[1][1] = c;
        return mat;
    }

    // 绕 X 轴旋转（俯仰）
    static Matrix4x4 RotateX(float angleDegrees) {
        Matrix4x4 mat;
        float rad = angleDegrees * (PI / 180.0f);
        float c = std::cos(rad);
        float s = std::sin(rad);
        mat.m[1][1] = c;  mat.m[1][2] = -s;
        mat.m[2][1] = s;  mat.m[2][2] = c;
        return mat;
    }

    // 绕 Y 轴旋转（偏航）
    static Matrix4x4 RotateY(float angleDegrees) {
        Matrix4x4 mat;
        float rad = angleDegrees * (PI / 180.0f);
        float c = std::cos(rad);
        float s = std::sin(rad);
        mat.m[0][0] = c;  mat.m[0][2] = s;
        mat.m[2][0] = -s; mat.m[2][2] = c;
        return mat;
    }

    // 生成相机的观察矩阵 (LookAt)
    // 假设相机朝向 -Z 轴（图形学惯例）
    static Matrix4x4 LookAt(float camX, float camY, float camZ) {
        Matrix4x4 mat;
        // 将世界向相机反方向平移，就相当于相机在移动
        mat.m[0][3] = -camX;
        mat.m[1][3] = -camY;
        mat.m[2][3] = -camZ;
        return mat;
    }

    // 生成透视投影矩阵
    static Matrix4x4 Perspective(float fovDegrees, float aspect, float nearZ, float farZ) {
        Matrix4x4 mat;
        float fovRad = fovDegrees * (PI / 180.0f);
        float tanHalfFov = std::tan(fovRad / 2.0f);

        // 初始化矩阵所有元素为 0
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                mat.m[i][j] = 0.0f;

        mat.m[0][0] = 1.0f / (aspect * tanHalfFov);
        mat.m[1][1] = 1.0f / tanHalfFov;
        mat.m[2][2] = -(farZ + nearZ) / (farZ - nearZ);
        mat.m[2][3] = -(2.0f * farZ * nearZ) / (farZ - nearZ);
        mat.m[3][2] = -1.0f; // 把 z 的值存入 w，准备做透视除法

        return mat;
    }
};