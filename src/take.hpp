#pragma once
#include "motion.hpp"
#include <vector>

namespace cine {
struct DriveFrame {
    double time;
    V pos, radians;
    bool valid() const { return pos.valid() && radians.valid() && radians.length() < 12; }
};
struct DriveTake {
    std::vector<DriveFrame> frames;
    double cursor = 0;
    float speed = 1;
    int loop = 0;
    bool paused = false;
    double duration() const { return frames.empty() ? 0 : frames.back().time; }
    bool ready() const { return frames.size() >= 2 && duration() >= .5; }
    bool append(DriveFrame frame) {
        if (!frame.valid() || frames.size() >= 24000 || frame.time > 120 || !std::isfinite(frame.time))
            return false;
        if (!frames.empty()) {
            double dt = frame.time - duration();
            if (dt <= 0 || (frame.pos - frames.back().pos).length() > 3 + dt * 150) return false;
        }
        frames.push_back(frame);
        return true;
    }
    void advance(double dt) {
        if (paused || !ready()) return;
        cursor += dt * speed;
        if (cursor >= duration()) {
            if (loop)
                cursor = std::fmod(cursor, duration());
            else {
                cursor = duration();
                paused = true;
            }
        }
    }
    DriveFrame sample(double time) const {
        if (frames.empty()) return {};
        if (time <= 0) return frames.front();
        if (time >= duration()) return frames.back();
        auto it = std::lower_bound(frames.begin(), frames.end(), time,
                                   [](const DriveFrame &f, double t) { return f.time < t; });
        const auto &a = *(it - 1);
        const auto &b = *it;
        float k = float((time - a.time) / (b.time - a.time));
        auto angle = [k](float x, float y) { return x + k * std::remainder(y - x, 360 * rad); };
        return {time,
                a.pos + (b.pos - a.pos) * k,
                {angle(a.radians.x, b.radians.x), angle(a.radians.y, b.radians.y),
                 angle(a.radians.z, b.radians.z)}};
    }
};
} // namespace cine
