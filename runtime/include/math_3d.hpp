#ifndef AERO_MATH_3D_HPP
#define AERO_MATH_3D_HPP

struct Vector3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Vector3() = default;
    Vector3(float _x, float _y, float _z);

    Vector3 operator+(const Vector3& o) const;
    Vector3 operator*(float scalar) const;
    Vector3& operator+=(const Vector3& o);
};

struct Matrix4 {
    float data[16] = {0.0f};
    Matrix4() = default;
    static Matrix4 identity();
    Matrix4 multiply(const Matrix4& other) const;
};

struct Quaternion {
    float w = 1.0f, x = 0.0f, y = 0.0f, z = 0.0f;
    Quaternion() = default;
    Quaternion(float _w, float _x, float _y, float _z);
    static Quaternion slerp(const Quaternion& a, const Quaternion& b, float t);
};

#endif // AERO_MATH_3D_HPP