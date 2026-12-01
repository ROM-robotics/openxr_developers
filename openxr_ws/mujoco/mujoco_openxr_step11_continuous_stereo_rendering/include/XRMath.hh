#pragma once

#include <cmath>

// QuestCalibration / XRPoseConverter / XRCamera head-tracking အတွက် သုံးသော
// lightweight Vector3/Quaternion helper — gz::math::Vector3d/Quaterniond ၏
// subset ကိုသာ MuJoCo port အတွက် gz-math dependency မထည့်ဘဲ ပြန်ရေးထားသည်။
struct XRVec3
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    XRVec3() = default;
    XRVec3(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}

    XRVec3 operator+(const XRVec3 &o) const { return {x + o.x, y + o.y, z + o.z}; }
    XRVec3 operator-(const XRVec3 &o) const { return {x - o.x, y - o.y, z - o.z}; }
    XRVec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    XRVec3 operator/(double s) const { return {x / s, y / s, z / s}; }
    XRVec3 &operator+=(const XRVec3 &o)
    {
        x += o.x;
        y += o.y;
        z += o.z;
        return *this;
    }

    double Length() const { return std::sqrt(x * x + y * y + z * z); }
};

struct XRQuat
{
    double w = 1.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    XRQuat() = default;
    XRQuat(double w_, double x_, double y_, double z_)
        : w(w_), x(x_), y(y_), z(z_)
    {
    }

    // Hamilton product — rotation composition (this ပြီးမှ other ကို apply).
    XRQuat operator*(const XRQuat &o) const
    {
        return {
            w * o.w - x * o.x - y * o.y - z * o.z,
            w * o.x + x * o.w + y * o.z - z * o.y,
            w * o.y - x * o.z + y * o.w + z * o.x,
            w * o.z + x * o.y - y * o.x + z * o.w};
    }

    // Unit quaternion conjugate = inverse.
    XRQuat Inverse() const { return {w, -x, -y, -z}; }

    void Normalize()
    {
        const double n = std::sqrt(w * w + x * x + y * y + z * z);
        if (n > 1e-12)
        {
            w /= n;
            x /= n;
            y /= n;
            z /= n;
        }
    }

    XRVec3 RotateVector(const XRVec3 &v) const
    {
        const XRQuat qv{0.0, v.x, v.y, v.z};
        const XRQuat r = (*this) * qv * Inverse();
        return {r.x, r.y, r.z};
    }

    double Dot(const XRQuat &o) const
    {
        return w * o.w + x * o.x + y * o.y + z * o.z;
    }

    // Roll(X)/Pitch(Y)/Yaw(Z) — report/display အတွက်သာ (validation logic က
    // quaternion dot product ကိုသာ အဓိက သုံးသည်)။
    XRVec3 Euler() const
    {
        const double sinrCosp = 2.0 * (w * x + y * z);
        const double cosrCosp = 1.0 - 2.0 * (x * x + y * y);
        const double roll = std::atan2(sinrCosp, cosrCosp);

        const double sinp = 2.0 * (w * y - z * x);
        const double pitch = std::abs(sinp) >= 1.0
            ? std::copysign(M_PI / 2.0, sinp)
            : std::asin(sinp);

        const double sinyCosp = 2.0 * (w * z + x * y);
        const double cosyCosp = 1.0 - 2.0 * (y * y + z * z);
        const double yaw = std::atan2(sinyCosp, cosyCosp);

        return {roll, pitch, yaw};
    }
};

struct XRPose3
{
    XRVec3 pos;
    XRQuat rot;

    // Pose composition: (this ပြီးမှ other ကို apply).
    XRPose3 operator*(const XRPose3 &o) const
    {
        return {pos + rot.RotateVector(o.pos), rot * o.rot};
    }

    XRPose3 Inverse() const
    {
        const XRQuat ri = rot.Inverse();
        return {ri.RotateVector(pos) * -1.0, ri};
    }
};
