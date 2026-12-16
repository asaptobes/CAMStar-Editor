#pragma once
#include "motion.hpp"

namespace cine {
struct Settings {
    float speed = .8f, response = 5, sensitivity = .4f, fov = 48, roll = 0;
    int focus = Center;
    V trim;
    int mode = Orbit, guides = 0;
    int hideOnPlay = 0;
    Handheld handheld;
    RearMount rear;
    Shot presets[MoveCount]{};
    Settings() {
        presets[Orbit].speed = 2;
        presets[Orbit].radius = 6;
        presets[Push].radius = presets[Pull].radius = 3.5f;
        presets[SlideLeft].angle = presets[SlideRight].angle = 0;
    }
    Shot &shot() { return presets[mode]; }
};
struct Subject {
    bool active = false, vehicle = false, measured = false, hasHit = false;
    Basis axes;
    Bounds bounds;
    int part = Center;
    V hit, trim;
    V local() const { return trim + (vehicle ? bounds.anchor(part, hit) : (part == Surface ? hit : V{})); }
    V point() const { return axes.world(local()); }
    const char *label() const {
        return !active ? "Free aim" : (!vehicle && part == Center ? "Object center" : parts[part]);
    }
};
enum State { Fly, Playing, Paused, Held, Mounted };
struct Director {
    Settings cfg;
    Path path;
    Subject subject;
    Pose camera;
    State state = Fly;
    V velocity;
    double elapsed = 0;
    double flightTime = 0;
    float cursor = 0;
    Pose output() const {
        if (state == Mounted) return cfg.rear.pose(subject.axes, subject.bounds);
        return cfg.handheld.sample(camera, state == Fly ? flightTime : elapsed);
    }
    bool mount() {
        if (!subject.active || !subject.vehicle) return false;
        velocity = {};
        state = Mounted;
        return true;
    }
    void stop() {
        state = Fly;
        velocity = {};
    }
    void release() {
        stop();
        subject = {};
    }
    float duration() { return cfg.shot().duration(cfg.mode, path.count); }
    bool ready() const { return cfg.mode == Keyframes ? path.count >= 2 : subject.active; }
    void evaluate() {
        const auto &shot = cfg.shot();
        float t = eased(cursor, shot.ease);
        if (cfg.mode == Keyframes)
            camera = path.sample(t);
        else
            camera.pos = subject.point() + subject.axes.vector(shot.offset(cfg.mode, t));
        if (subject.active) camera.aim(subject.point());
    }
    bool start(bool preview = false) {
        if (!ready()) return false;
        velocity = {};
        elapsed = cursor = 0;
        state = preview ? Paused : Playing;
        evaluate();
        return true;
    }
    void scrub(float t) {
        if (!ready()) return;
        velocity = {};
        state = Paused;
        cursor = clamp(t, 0.f, 1.f);
        elapsed = cursor * duration();
        evaluate();
    }
    void advance(float dt) {
        if (state == Mounted) return;
        if (state == Fly) {
            flightTime += dt;
            if (subject.active) camera.aim(subject.point());
            return;
        }
        if (!ready()) {
            stop();
            return;
        }
        if (state == Playing) {
            elapsed += dt;
            float seconds = duration();
            cursor = phase(elapsed, seconds, cfg.shot().repeat);
            if (cfg.shot().repeat == Once && elapsed >= seconds) {
                state = Held;
                elapsed = seconds;
            }
        }
        evaluate();
    }
    void fly(float dt, float forward, float right, float up, float boost) {
        V v = camera.forward() * forward + camera.right() * right + V{0, 0, up};
        v = v * (boost * cfg.speed / std::max(1.f, v.length()));
        float k = cfg.response;
        // Exact integral of the exponential response at a constant input.
        float gain = 1 - std::exp(-k * dt);
        camera.pos = camera.pos + v * dt + (velocity - v) * (gain / k);
        velocity = velocity + (v - velocity) * gain;
    }
};
} // namespace cine
