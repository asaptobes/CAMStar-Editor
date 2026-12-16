#pragma once
#include "director.hpp"
#include <cstdio>
#include <cstring>

namespace cine {
inline bool save(FILE *out, const Settings &c) {
    std::fprintf(out, "CAMStar-2\n%.8g %.8g %.8g %.8g %.8g %d %d\n", c.speed, c.response, c.sensitivity,
                 c.fov, c.roll, c.mode, c.guides);
    for (const Shot &s : c.presets)
        std::fprintf(out, "%.8g %.8g %.8g %.8g %.8g %.8g %.8g %d %d\n", s.angle, s.radius, s.height, s.travel,
                     s.arc, s.speed, s.seconds, s.ease, s.repeat);
    auto &h = c.handheld;
    auto &r = c.rear;
    std::fprintf(out, "%d %d %.8g %.8g\n%.8g %.8g %.8g %.8g %.8g %.8g %.8g\n", c.hideOnPlay, h.enabled,
                 h.amount, h.rate, r.side, r.setback, r.height, r.yaw, r.pitch, r.roll, r.fov);
    std::fprintf(out, "%d %.8g %.8g %.8g\n", c.focus, c.trim.x, c.trim.y, c.trim.z);
    return !std::ferror(out);
}
inline bool between(float v, float low, float high) {
    return v >= low && v <= high;
}
inline bool load(FILE *in, Settings &out) {
    Settings c;
    char magic[32]{};
    if (std::fscanf(in, "%31s", magic) != 1) return false;
    bool legacy = std::strcmp(magic, "CineCam-1") == 0;
    if (!legacy && std::strcmp(magic, "CAMStar-2") != 0) return false;
    if (std::fscanf(in, "%f%f%f%f%f%d%d", &c.speed, &c.response, &c.sensitivity, &c.fov, &c.roll, &c.mode,
                    &c.guides) != 7 ||
        !between(c.speed, .05f, 50) || !between(c.response, 1, 30) || !between(c.sensitivity, .05f, 3) ||
        !between(c.fov, 10, 120) || !between(c.roll, -180, 180) || c.mode < 0 || c.mode >= MoveCount ||
        c.guides < 0 || c.guides > 1)
        return false;
    for (int i = 0; i < MoveCount; ++i) {
        auto &s = c.presets[i];
        if (std::fscanf(in, "%f%f%f%f%f%f%f%d%d", &s.angle, &s.radius, &s.height, &s.travel, &s.arc, &s.speed,
                        &s.seconds, &s.ease, &s.repeat) != 9 ||
            !between(s.angle, -180, 180) || !between(s.radius, .2f, 80) || !between(s.height, -10, 40) ||
            !between(s.travel, .1f, 100) || !between(std::abs(s.arc), 1, 720) ||
            !between(s.speed, .01f, i == Orbit ? 180 : 30) || !between(s.seconds, .25f, 120) || s.ease < 0 ||
            s.ease > 1 || s.repeat < 0 || s.repeat > 2)
            return false;
    }
    if (!legacy) {
        auto &h = c.handheld;
        auto &r = c.rear;
        if (std::fscanf(in, "%d%d%f%f%f%f%f%f%f%f%f", &c.hideOnPlay, &h.enabled, &h.amount, &h.rate, &r.side,
                        &r.setback, &r.height, &r.yaw, &r.pitch, &r.roll, &r.fov) != 11 ||
            c.hideOnPlay < 0 || c.hideOnPlay > 1 || h.enabled < 0 || h.enabled > 1 ||
            !between(h.amount, 0, 100) || !between(h.rate, .25f, 2) || !between(r.side, -3, 3) ||
            !between(r.setback, -2, 5) || !between(r.height, .1f, 5) || !between(r.yaw, -180, 180) ||
            !between(r.pitch, -85, 85) || !between(r.roll, -180, 180) || !between(r.fov, 10, 120))
            return false;
        if (std::fscanf(in, "%d%f%f%f", &c.focus, &c.trim.x, &c.trim.y, &c.trim.z) != 4 || c.focus < Center ||
            c.focus >= Surface || !between(c.trim.x, -10, 10) || !between(c.trim.y, -10, 10) ||
            !between(c.trim.z, -10, 10))
            return false;
    } else {
        // Keep the user's framing, never speed up a deliberately slower legacy take.
        Settings defaults;
        c.speed = std::min(c.speed, defaults.speed);
        c.response = std::min(c.response, defaults.response);
        c.sensitivity = std::min(c.sensitivity, defaults.sensitivity);
        for (int i = 0; i < MoveCount; ++i) {
            c.presets[i].ease = 0;
            c.presets[i].speed = std::min(c.presets[i].speed, defaults.presets[i].speed);
            c.presets[i].seconds = std::max(c.presets[i].seconds, defaults.presets[i].seconds);
        }
    }
    out = c;
    return true;
}
inline bool save(FILE *out, const Path &p) {
    std::fprintf(out, "CineCam-Path-1 %d\n", p.count);
    for (int i = 0; i < p.count; ++i) {
        const Pose &a = p.frame[i];
        std::fprintf(out, "%.9g %.9g %.9g %.9g %.9g %.9g %.9g\n", a.pos.x, a.pos.y, a.pos.z, a.yaw, a.pitch,
                     a.roll, a.fov);
    }
    return !std::ferror(out);
}
inline bool load(FILE *in, Path &out) {
    Path p;
    if (std::fscanf(in, " CineCam-Path-1 %d", &p.count) != 1 || p.count < 1 || p.count > int(p.frame.size()))
        return false;
    for (int i = 0; i < p.count; ++i) {
        Pose &a = p.frame[i];
        if (std::fscanf(in, "%f%f%f%f%f%f%f", &a.pos.x, &a.pos.y, &a.pos.z, &a.yaw, &a.pitch, &a.roll,
                        &a.fov) != 7 ||
            !a.pos.valid() || !between(a.yaw, -360, 360) || !between(a.pitch, -90, 90) ||
            !between(a.roll, -180, 180) || !between(a.fov, 10, 120))
            return false;
    }
    out = p;
    return true;
}
} // namespace cine
