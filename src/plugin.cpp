#define NOMINMAX
#include "natives.h"
#include "storage.hpp"
#include "take.hpp"
#include <cstring>
#include <string>
#include <cstdarg>

namespace {
using namespace cine;
HMODULE module;
int handle = -1;
int logo = -1;
Director d;
Entity target;
bool panel = true, clean = false, verified = false, haveMouse = false;
float checking = 0, noticeTime = 0;
V previous;
int tab = 0, row = 0;
std::string note;
std::wstring folder;
HWND window;
constexpr wchar_t recovery[] = L"CineCamDirector.ActiveCamera.1";

struct Input {
    bool held[256]{}, tap[256]{};
    float repeat[256]{};
    int axis(int a, int b) const { return int(held[a]) - int(held[b]); }
    bool pulse(int k, float dt) {
        if (tap[k]) {
            repeat[k] = .35f;
            return true;
        }
        if (!held[k]) return false;
        if ((repeat[k] -= dt) > 0) return false;
        repeat[k] = .055f;
        return true;
    }
} input;
void keyboard(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDown, BOOL up) {
    if (key >= 256) return;
    if (!up && !wasDown) input.tap[key] = true;
    input.held[key] = !up;
}
std::string fmt(const char *format, ...) {
    char text[192];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof text, format, args);
    va_end(args);
    return text;
}
void notice(const std::string &msg) {
    note = msg;
    noticeTime = 2.3f;
}
template <class T> bool writeFile(const wchar_t *name, const T &data) {
    auto dst = folder + name, temp = dst + L".tmp";
    FILE *f = _wfopen(temp.c_str(), L"wb");
    if (!f) return false;
    bool ok = save(f, data);
    if (std::fclose(f) != 0 || !ok) return false;
    return MoveFileExW(temp.c_str(), dst.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}
template <class T> bool readFile(const wchar_t *name, T &data) {
    FILE *f = _wfopen((folder + name).c_str(), L"rb");
    if (!f) return false;
    bool ok = load(f, data);
    std::fclose(f);
    return ok;
}
constexpr wchar_t defaultFile[] = L"CAMStar-Editor-default.cfg";
constexpr wchar_t lastFile[] = L"CAMStar-Editor.cfg";
constexpr int slotCount = 8;
int slot = 0;
Settings slots[slotCount];
bool occupied[slotCount]{};
std::wstring slotFile(int i) {
    return L"CAMStar-Editor-slot-" + std::to_wstring(i + 1) + L".cfg";
}
Settings snapshot() {
    Settings s = d.cfg;
    if (d.subject.vehicle) {
        s.focus = d.subject.part == Surface ? Center : d.subject.part;
        s.trim = d.subject.part == Surface ? V{} : d.subject.trim;
    }
    return s;
}
void recall(const Settings &settings) {
    if (d.state != Mounted) d.stop();
    d.cfg = settings;
    d.cursor = 0;
    d.camera.fov = settings.fov;
    d.camera.roll = settings.roll;
    if (d.subject.vehicle) {
        d.subject.part = settings.focus;
        d.subject.trim = settings.trim;
    }
}
void loadSettings(const wchar_t *name) {
    Settings settings;
    if (!readFile(name, settings)) return notice("No saved setup found");
    recall(settings);
    notice("Setup loaded");
}
void storeSlot() {
    Settings settings = snapshot();
    if (!writeFile(slotFile(slot).c_str(), settings)) return notice("Could not save preset");
    slots[slot] = settings;
    occupied[slot] = true;
    notice(fmt("Preset %02d saved", slot + 1));
}
void readStartup() {
    Settings settings;
    if (!readFile(defaultFile, settings) && !readFile(lastFile, settings))
        readFile(L"CineCam-Director.cfg", settings);
    recall(settings);
}
V v(Vector3 a) {
    return {a.x, a.y, a.z};
}
Vector3 vec(V a) {
    return {a.x, a.y, a.z, 0};
}
bool exists(Entity e) {
    return e.valid() && ENTITY::DOES_ENTITY_EXIST(e);
}
void apply() {
    const auto c = d.output();
    CAM::SET_CAM_COORD(handle, vec(c.pos), FALSE);
    CAM::SET_CAM_ROT(handle, {c.pitch * rad, c.roll * rad, c.yaw * rad, 0}, 2, FALSE);
    CAM::SET_CAM_FOV(handle, c.fov);
    STREAMING::SET_FOCUS_POS_AND_VEL(vec(c.pos), {});
}
void destroy(int cam) {
    CAM::SET_CAM_ACTIVE(cam, FALSE);
    CAM::DESTROY_CAM(cam, FALSE);
    CAM::RENDER_SCRIPT_CAMS(FALSE, FALSE, 0, TRUE, FALSE, 0);
    STREAMING::CLEAR_FOCUS();
}
void stopReplay();
void leave() {
    stopReplay();
    if (handle < 0) return;
    destroy(handle);
    RemovePropW(window, recovery);
    handle = -1;
    if (!writeFile(lastFile, snapshot())) logLine("[CAMStar] Could not save settings.");
    d.release();
    target = {};
    input = {};
}
void enter() {
    if (!exists(PLAYER::PLAYER_PED_ID())) return showNotification("CAMStar | Wait for story mode.");
    V pos = v(CAM::GET_GAMEPLAY_CAM_COORD()), rot = v(CAM::GET_GAMEPLAY_CAM_ROT(2));
    if (!pos.valid() || !rot.valid()) return;
    readStartup();
    d.camera = {pos, wrap(rot.z / rad), clamp(rot.x / rad, -89.f, 89.f), d.cfg.roll, d.cfg.fov};
    handle = CAM::CREATE_CAMERA(0x019286A9u, FALSE);
    if (handle < 0) return showNotification("CAMStar | Camera unavailable.");
    if (window) SetPropW(window, recovery, reinterpret_cast<HANDLE>(intptr_t(handle) + 1));
    CAM::SET_CAM_ACTIVE(handle, TRUE);
    apply();
    CAM::RENDER_SCRIPT_CAMS(TRUE, FALSE, 0, TRUE, FALSE, 0);
    panel = true;
    clean = haveMouse = verified = false;
    checking = noticeTime = 0;
    row = tab = 0;
}
bool basis(Entity e, Basis &b) {
    auto at = [&](V p) { return v(ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(e, vec(p))); };
    b.origin = at({});
    b.right = at({1, 0, 0}) - b.origin;
    b.forward = at({0, 1, 0}) - b.origin;
    b.up = at({0, 0, 1}) - b.origin;
    for (V axis : {b.right, b.forward, b.up})
        if (!between(axis.length(), .98f, 1.02f)) return false;
    return b.origin.valid();
}
void select(Entity e, const V *surface) {
    Subject s;
    if (!exists(e) || !basis(e, s.axes)) return notice("Aim at a vehicle or object");
    s.active = true;
    s.vehicle = ENTITY::IS_ENTITY_A_VEHICLE(e) != FALSE;
    if (s.vehicle && !surface) {
        s.part = d.cfg.focus;
        s.trim = d.cfg.trim;
    }
    if (s.vehicle && nativeExists(0x2FAB58182347222Aull)) {
        // This build uses a 64-bit model key, including for dimensions.
        auto model = vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, e);
        alignas(16) float lo[8]{}, hi[8]{};
        if (model) vh::invoke<void>(0x2FAB58182347222Aull, model, lo, hi);
        Bounds box{{lo[0], lo[1], lo[2]}, {hi[0], hi[1], hi[2]}};
        if (box.plausible()) {
            s.measured = true;
            s.bounds = box;
        }
    }
    if (surface) {
        s.hit = s.axes.local(*surface);
        if (!s.hit.valid() || s.hit.length() > 100) return notice("Point out of range");
        s.hasHit = true;
        s.part = Surface;
    }
    target = e;
    d.stop();
    d.subject = s;
    notice(fmt("Locked   /   %s", s.label()));
}
void pick(bool surface) {
    auto view = d.output();
    V a = view.pos, b = a + view.forward() * 300;
    int h = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(vec(a), vec(b), -1,
                                                                        PLAYER::PLAYER_PED_ID(), 7);
    alignas(16) uint64_t hit[2]{}, end[2]{}, normal[2]{}, ent[2]{};
    auto result = SHAPETEST::GET_SHAPE_TEST_RESULT(h, Any(hit), Any(end), Any(normal), Any(ent), FALSE);
    if (result != 2 || !(hit[0] & 255)) return notice("No hit   /   Aim at the subject");
    Vector3 p;
    std::memcpy(&p, end, sizeof p);
    V point = v(p);
    select({ent[0], ent[1]}, surface ? &point : nullptr);
}
void currentCar() {
    auto e = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
    if (!exists(e)) return notice("On foot   /   Aim and press T");
    select(e, nullptr);
}
void play(bool preview = false) {
    if (!d.start(preview))
        notice(d.cfg.mode == Keyframes ? "Add at least two keyframes" : "Pick a subject with T, G or V");
    else if (!preview && d.cfg.hideOnPlay)
        clean = true;
}
void toggleMount() {
    if (d.state == Mounted) {
        d.stop();
        return;
    }
    if (!d.subject.vehicle) currentCar();
    if (!d.mount()) {
        notice("Select a vehicle with T or V");
        return;
    }
    panel = true;
    tab = 4;
    row = 0;
    notice("Rear mount   /   H to drive");
}
void pause() {
    if (d.state == Playing)
        d.state = Paused;
    else if (d.state == Paused) {
        d.state = Playing;
        if (d.cfg.hideOnPlay) clean = true;
    } else if (d.state != Mounted)
        play();
}
void addKey() {
    if (d.path.add(d.state == Mounted ? d.output() : d.camera))
        notice(fmt("Keyframe %02d recorded", d.path.count));
    else
        notice("Path full   /   32 keys");
}
void cyclePart(int step) {
    auto &s = d.subject;
    if (!s.active) return notice("T picks a subject   /   V selects your car");
    do {
        s.part = (s.part + step + PartCount) % PartCount;
    } while ((s.part == Surface && !s.hasHit) || (!s.vehicle && s.part != Center && s.part != Surface));
    s.trim = {};
}
#include "replay.inl"
void hotkeys() {
    auto &k = input.tap;
    if (k[VK_TAB]) {
        panel = clean || !panel;
        clean = false;
        row = 0;
    }
    if (k['H']) clean = !clean;
    for (int i = 0; i < 7; i++)
        if (k['1' + i]) {
            tab = i;
            row = 0;
            panel = true;
            clean = false;
        }
    if (k['T']) pick(false);
    if (k['G']) pick(true);
    if (k['V']) currentCar();
    if (k['U']) d.release();
    if (k['N']) cyclePart(1);
    if (k['M']) toggleMount();
    if (k[VK_NEXT]) {
        if (replaying)
            stopReplay();
        else
            startReplay();
    }
    if (k['L'] && replaying) take.paused = !take.paused;
    if (k['J']) startReplay(true);
    if (k['B']) play();
    if (k['O']) play(true);
    if (k['C']) d.stop();
    if (k[VK_SPACE]) pause();
    if (k['K']) addKey();
    if (k['P']) {
        d.stop();
        d.cfg.mode = Keyframes;
        play();
    }
}
void manual(float dt) {
    V gr = v(CAM::GET_GAMEPLAY_CAM_ROT(2));
    auto &c = d.camera;
    bool shift = input.held[VK_SHIFT] || input.held[VK_LSHIFT] || input.held[VK_RSHIFT];
    bool slow = input.held[VK_CONTROL] || input.held[VK_LCONTROL] || input.held[VK_RCONTROL];
    float scale = slow ? .2f : (shift ? 4.f : 1.f);
    if (d.state == Fly) {
        if (!d.subject.active) {
            float turn = dt * 18 * scale;
            if (haveMouse && gr.valid()) {
                c.yaw += wrap((gr.z - previous.z) / rad) * d.cfg.sensitivity;
                c.pitch += (gr.x - previous.x) / rad * d.cfg.sensitivity;
            }
            if (!panel || clean) {
                c.yaw += turn * input.axis(VK_LEFT, VK_RIGHT);
                c.pitch += turn * input.axis(VK_UP, VK_DOWN);
            }
            c.yaw = wrap(c.yaw);
            c.pitch = clamp(c.pitch, -89.95f, 89.95f);
        }
        d.fly(dt, float(input.axis('W', 'S')), float(input.axis('D', 'A')), float(input.axis('E', 'Q')),
              scale);
    }
    previous = gr;
    haveMouse = gr.valid();
    if (d.state == Mounted) {
        auto &m = d.cfg.rear;
        m.roll = wrap(m.roll + input.axis('R', 'F') * dt * 8 * scale);
        m.fov = clamp(m.fov + input.axis('X', 'Z') * dt * 6 * scale, 10.f, 120.f);
        if (input.tap['0']) m.roll = 0;
    } else if (d.state == Fly || d.cfg.mode != Keyframes) {
        c.roll = wrap(c.roll + input.axis('R', 'F') * dt * 8 * scale);
        c.fov = clamp(c.fov + input.axis('X', 'Z') * dt * 6 * scale, 10.f, 120.f);
        if (input.tap['0']) c.roll = 0;
        d.cfg.roll = c.roll;
        d.cfg.fov = c.fov;
    }
}
#include "panel.inl"

void focusedTick(float dt) {
    if (recording) return recordTick(dt);
    if (input.tap[VK_END]) {
        if (handle >= 0) return leave();
        enter();
    }
    if (handle < 0) return;
    if (!exists(PLAYER::PLAYER_PED_ID())) return leave();
    if (d.subject.active && (!exists(target) || !basis(target, d.subject.axes))) {
        if (d.state == Mounted && clean) return leave();
        d.release();
        notice("Subject lost   /   Free camera");
    }
    noticeTime -= dt;
    // In a clean rear view, let the driver steer, brake and shift without triggering editor commands.
    bool driving = d.state == Mounted && clean && !replaying;
    if (driving) {
        if (input.tap['H'] || input.tap[VK_TAB]) {
            clean = false;
            panel = true;
            tab = 4;
            row = 0;
            input = {};
        }
    } else
        hotkeys();
    if (panel && !clean) controls(dt);
    if (handle < 0) return;
    replayTick(dt);
    if (replaying && d.subject.active && target == recordedCar && !basis(target, d.subject.axes))
        return leave();
    // Swallow the transition key too (H can also be mapped to headlights).
    if (!driving || !clean) blockGameInput(VH_BLOCK_KEYBOARD);
    if (d.state != Mounted || !clean) manual(dt);
    d.advance(dt);
    if (!d.output().pos.valid()) return leave();
    apply();
    if (!verified && (checking += dt) > .65f) {
        verified = CAM::IS_CAM_RENDERING(handle) ||
                   (v(CAM::GET_FINAL_RENDERED_CAM_COORD()) - d.output().pos).length() < 2;
        if (!verified) {
            leave();
            return showNotification("CAMStar | Camera did not render. Turn off other cameras.");
        }
    }
    if (!clean) render();
}
void tick(float dt) {
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    GetWindowThreadProcessId(fg, &pid);
    if (pid != GetCurrentProcessId()) {
        if (replaying) stopReplay();
        if (recording) recording = false;
        input = {};
        haveMouse = false;
        d.velocity = {};
        return;
    }
    if (!window || !IsWindow(window)) {
        window = fg;
        // A ViceHook reload discards the script fiber. Recover only our own handle on this window.
        auto old = intptr_t(RemovePropW(window, recovery));
        if (old > 0 && CAM::DOES_CAM_EXIST(int(old - 1)) && CAM::IS_CAM_RENDERING(int(old - 1)))
            destroy(int(old - 1));
    }
    focusedTick(dt);
}
[[maybe_unused]] void run() {
    if (getGameVersion() != 1794606036 || !nativeExists(0x15B993B9A8320786ull)) {
        logLine("[CAMStar] Unsupported game build or missing script camera.");
        return;
    }
    folder.resize(32768);
    folder.resize(GetModuleFileNameW(module, folder.data(), DWORD(folder.size())));
    folder.resize(folder.find_last_of(L"\\/") + 1);
    for (int i = 0; i < slotCount; ++i)
        occupied[i] = readFile(slotFile(i).c_str(), slots[i]);
    logo = createTexture("CAMStar-Editor\\camstar-wordmark.png");
    logLine("[CAMStar] Editor 0.1.2 experimental ready. End toggles the camera.");
    showNotification("CAMStar Editor 0.1.2 experimental    /    END to open");
    LARGE_INTEGER freq, last, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last);
    for (;;) {
        QueryPerformanceCounter(&now);
        tick(clamp(float(now.QuadPart - last.QuadPart) / float(freq.QuadPart), 0.f, .1f));
        last = now;
        std::memset(input.tap, 0, sizeof input.tap);
        WAIT(0);
    }
}
} // namespace

#ifndef CINECAM_TEST
BOOL APIENTRY DllMain(HMODULE m, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        module = m;
        scriptRegister(m, run);
        keyboardHandlerRegister(keyboard);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(keyboard);
        scriptUnregister(m);
    }
    return TRUE;
}
#endif
