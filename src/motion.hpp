#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace cine {
constexpr float rad = 0.017453292519943295f;
using std::clamp;
struct V {
    float x = 0, y = 0, z = 0;
    V operator+(V v) const { return {x + v.x, y + v.y, z + v.z}; }
    V operator-(V v) const { return {x - v.x, y - v.y, z - v.z}; }
    V operator*(float s) const { return {x * s, y * s, z * s}; }
    float dot(V v) const { return x * v.x + y * v.y + z * v.z; }
    float length() const { return std::sqrt(dot(*this)); }
    bool valid() const { return std::isfinite(dot(*this)) && length() < 100000; }
};
struct Basis {
    V origin, right{1, 0, 0}, forward{0, 1, 0}, up{0, 0, 1};
    V vector(V p) const { return right * p.x + forward * p.y + up * p.z; }
    V world(V p) const { return origin + vector(p); }
    V local(V p) const {
        V d = p - origin;
        return {d.dot(right), d.dot(forward), d.dot(up)};
    }
};
inline float wrap(float a) {
    return std::remainder(a, 360.f);
}
struct Pose {
    V pos;
    float yaw = 0, pitch = 0, roll = 0, fov = 48;
    V forward() const {
        float c = std::cos(pitch * rad);
        return {-std::sin(yaw * rad) * c, std::cos(yaw * rad) * c, std::sin(pitch * rad)};
    }
    V right() const { return {std::cos(yaw * rad), std::sin(yaw * rad), 0}; }
    void aim(V point) {
        V d = point - pos;
        if (d.length() < 0.001f) return;
        float flat = std::hypot(d.x, d.y);
        if (flat > 0.001f) yaw = std::atan2(-d.x, d.y) / rad;
        pitch = clamp(std::atan2(d.z, flat) / rad, -89.95f, 89.95f);
    }
};
enum Part {
    Center,
    TailPair,
    TailL,
    TailR,
    HeadPair,
    HeadL,
    HeadR,
    Hood,
    Trunk,
    FrontL,
    FrontR,
    BackL,
    BackR,
    Surface,
    PartCount
};
inline constexpr const char *parts[] = {
    "Whole vehicle",     "Rear lights",       "Left rear light",  "Right rear light",  "Front lights",
    "Left front light",  "Right front light", "Hood / engine",    "Trunk / rear deck", "Front left wheel",
    "Front right wheel", "Rear left wheel",   "Rear right wheel", "Picked point"};
struct Bounds {
    V lo{-.97f, -2.35f, -.55f}, hi{.97f, 2.35f, .95f};
    bool plausible() const {
        V s = hi - lo;
        return lo.valid() && hi.valid() && s.x > .3f && s.x < 15 && s.y > .5f && s.y < 40 && s.z > .3f &&
               s.z < 25 && lo.z < 0 && lo.z > -6 && lo.length() < 50 && hi.length() < 50;
    }
    V anchor(int part, V hit) const {
        if (part == Surface) return hit;
        V s = hi - lo, p = (lo + hi) * .5f;
        if (part == Center) return p;
        int side = (part == TailL || part == HeadL || part == FrontL || part == BackL) ? -1 : 1;
        if (part <= TailR)
            return {p.x + (part == TailPair ? 0 : side * .38f * s.x), lo.y + .03f * s.y, lo.z + .54f * s.z};
        if (part <= HeadR)
            return {p.x + (part == HeadPair ? 0 : side * .36f * s.x), hi.y - .04f * s.y, lo.z + .45f * s.z};
        if (part == Hood) return {p.x, hi.y - .19f * s.y, lo.z + .59f * s.z};
        if (part == Trunk) return {p.x, lo.y + .15f * s.y, lo.z + .65f * s.z};
        return {p.x + side * .46f * s.x, p.y + (part <= FrontR ? .31f : -.31f) * s.y,
                lo.z + clamp(.22f * s.z, .22f, .64f)};
    }
};
static_assert(sizeof(parts) / sizeof(parts[0]) == PartCount);

struct RearMount {
    float side = 0, setback = .18f, height = .85f, yaw = 0, pitch = -5, roll = 0, fov = 95;
    Pose pose(const Basis &car, const Bounds &box) const {
        Pose p;
        p.pos = car.world({(box.lo.x + box.hi.x) * .5f + side, box.lo.y - setback, box.lo.z + height});
        // Compose the mount's local rotation with all three vehicle axes, including body bank.
        Pose local{{}, 180 + yaw, pitch};
        V dir = car.vector(local.forward()), right = car.vector(local.right());
        V up = {right.y * dir.z - right.z * dir.y, right.z * dir.x - right.x * dir.z,
                right.x * dir.y - right.y * dir.x};
        p.yaw = std::atan2(-dir.x, dir.y) / rad;
        p.pitch = std::atan2(dir.z, std::hypot(dir.x, dir.y)) / rad;
        p.roll = wrap(std::atan2(-right.z, up.z) / rad + roll);
        p.fov = fov;
        return p;
    }
};

struct Handheld {
    int enabled = 0;
    float amount = 25, rate = 1;
    Pose sample(Pose p, double seconds) const {
        if (!enabled || amount <= 0) return p;
        // Continuous, deterministic bands for body sway, breathing and small grip corrections.
        // Sample from the unmodified shot every frame so the shake cannot accumulate.
        double t = seconds * rate;
        auto wave = [t](double f, double phase) {
            double a = 6.28318530718 * t * f;
            return float(.57 * std::sin(a + phase) + .27 * std::sin(2.73 * a + phase * 3) +
                         .12 * std::sin(6.31 * a - phase) + .04 * std::sin(12.1 * a + phase * 4));
        };
        float k = amount * .01f;
        p.pos = p.pos + p.right() * (.035f * k * wave(.49, 1.3)) + V{0, 0, .026f * k * wave(.37, 3.8)};
        p.yaw = wrap(p.yaw + k * 1.1f * wave(.56, 2.4));
        p.pitch = clamp(p.pitch + k * .9f * wave(.64, 1.1), -89.95f, 89.95f);
        p.roll = wrap(p.roll + k * 1.3f * wave(.43, 4.7));
        return p;
    }
};
enum Move { Still, Push, Pull, SlideLeft, SlideRight, Orbit, Keyframes, MoveCount };
inline constexpr const char *shots[] = {"Static",        "Dolly in", "Dolly out", "Right to left",
                                        "Left to right", "Orbit",    "Keyframes"};
enum Repeat { Once, Loop, PingPong };
struct Shot {
    float angle = 35, radius = 5, height = .65f, travel = 4, arc = 110, speed = .2f, seconds = 10;
    int ease = 0, repeat = Once;
    float duration(int mode, int keys) const {
        if (mode == Keyframes) return seconds * std::max(1, keys - 1);
        if (mode == Still) return seconds;
        return (mode == Orbit ? std::abs(arc) : travel) / speed;
    }
    // Zero is behind the vehicle. Positive angles sweep toward its right side.
    V offset(int mode, float t) const {
        float a = (angle + (mode == Orbit ? arc * t : 0)) * rad;
        float r = radius, slide = 0;
        if (mode == Push) r += travel * (1 - t);
        if (mode == Pull) r += travel * t;
        if (mode == SlideLeft || mode == SlideRight)
            slide = (mode == SlideLeft ? 1 : -1) * travel * (.5f - t);
        return {std::sin(a) * r + std::cos(a) * slide, -std::cos(a) * r + std::sin(a) * slide, height};
    }
};
inline float phase(double elapsed, float duration, int repeat) {
    double t = elapsed / std::max(.001f, duration);
    if (repeat == Loop) return float(std::fmod(t, 1.));
    if (repeat == PingPong) return float(1 - std::abs(std::fmod(t, 2.) - 1));
    return float(std::min(1., t));
}
inline float eased(float t, int ease) {
    return ease ? t * t * (3 - 2 * t) : t;
}
template <class T> T spline(T a, T b, T c, T d, float t) {
    // Hermite interpolation with Catmull-Rom tangents.
    float q = t * t, u = q * t;
    return b * (2 * u - 3 * q + 1) + c * (3 * q - 2 * u) + (c - a) * (.5f * (u - 2 * q + t)) +
           (d - b) * (.5f * (u - q));
}
struct Path {
    std::array<Pose, 32> frame{};
    int count = 0;
    bool add(Pose p) {
        if (count == int(frame.size())) return false;
        frame[count++] = p;
        return true;
    }
    Pose sample(float t) const {
        if (count < 2) return frame[0];
        float f = clamp(t, 0.f, 1.f) * (count - 1);
        int i = std::min(int(f), count - 2);
        const auto &a = frame[std::max(0, i - 1)], &b = frame[i], &c = frame[i + 1],
                   &d = frame[std::min(i + 2, count - 1)];
        float u = f - i;
        auto angle = [&](float w, float x, float y, float z) {
            float end = x + wrap(y - x);
            return wrap(spline(x + wrap(w - x), x, end, end + wrap(z - y), u));
        };
        return {spline(a.pos, b.pos, c.pos, d.pos, u), angle(a.yaw, b.yaw, c.yaw, d.yaw),
                clamp(spline(a.pitch, b.pitch, c.pitch, d.pitch, u), -89.95f, 89.95f),
                angle(a.roll, b.roll, c.roll, d.roll),
                clamp(spline(a.fov, b.fov, c.fov, d.fov, u), 10.f, 120.f)};
    }
};
} // namespace cine
