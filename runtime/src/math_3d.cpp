#include "math_3d.hpp"
#include <cmath>

Vector3::Vector3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
Vector3 Vector3::operator+(const Vector3& o) const { return Vector3(x + o.x, y + o.y, z + o.z); }
Vector3 Vector3::operator*(float scalar) const { return Vector3(x * scalar, y * scalar, z * scalar); }
Vector3& Vector3::operator+=(const Vector3& o) { x += o.x; y += o.y; z += o.z; return *this; }

Matrix4 Matrix4::identity() {
    Matrix4 mat;
    mat.data[0] = 1.0f; mat.data[5] = 1.0f; mat.data[10] = 1.0f; mat.data[15] = 1.0f;
    return mat;
}

Matrix4 Matrix4::multiply(const Matrix4& o) const {
    Matrix4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            float sum = 0.0f;
            for (int i = 0; i < 4; ++i) {
                sum += data[r * 4 + i] * o.data[i * 4 + c];
            }
            out.data[r * 4 + c] = sum;
        }
    }
    return out;
}

Quaternion::Quaternion(float _w, float _x, float _y, float _z) : w(_w), x(_x), y(_y), z(_z) {}

Quaternion Quaternion::slerp(const Quaternion& a, const Quaternion& b, float t) {
    float cosHalfTheta = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z;
    if (std::abs(cosHalfTheta) >= 1.0f) return a;
    
    float halfTheta = std::acos(cosHalfTheta);
    float sinHalfTheta = std::sqrt(1.0f - cosHalfTheta * cosHalfTheta);
    if (std::abs(sinHalfTheta) < 0.001f) {
        return Quaternion(a.w*0.5f + b.w*0.5f, a.x*0.5f + b.x*0.5f, a.y*0.5f + b.y*0.5f, a.z*0.5f + b.z*0.5f);
    }
    
    float ratioA = std::sin((1.0f - t) * halfTheta) / sinHalfTheta;
    float ratioB = std::sin(t * halfTheta) / sinHalfTheta;
    return Quaternion(a.w * ratioA + b.w * ratioB, a.x * ratioA + b.x * ratioB, a.y * ratioA + b.y * ratioB, a.z * ratioA + b.z * ratioB);
}