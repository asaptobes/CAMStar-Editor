#define CINECAM_TEST
#include "plugin.cpp"
#include <cassert>
#include <cstdlib>

namespace {
bool closeEnough(float a, float b, float tol = .0001f) {
    return std::abs(a - b) < tol;
}
void motionTests() {
    Pose p;
    for (V point : {V{1, 2, -1}, V{-5, -1, 8}, V{0, -4, 0}}) {
        p.aim(point);
        assert(closeEnough(p.forward().dot(point), point.length()));
    }
    Basis car{{10, 20, 5}, {0, 1, 0}, {-1, 0, 0}, {0, 0, 1}};
    V hit{.8f, -2, .15f};
    assert((car.local(car.world(hit)) - hit).length() < .00001f);
    Bounds box;
    assert(box.plausible() && box.anchor(TailL, {}).x < 0 && box.anchor(TailR, {}).x > 0);
    assert(box.anchor(FrontR, {}).y > 0 && box.anchor(BackL, {}).y < 0);
    assert(closeEnough(box.anchor(Surface, hit).x, hit.x));
    assert(box.anchor(HeadPair, {}).y > box.anchor(Hood, {}).y && box.anchor(Hood, {}).y > 0);
    assert(box.anchor(Trunk, {}).y < 0 && box.anchor(Trunk, {}).y > box.anchor(TailPair, {}).y);
    assert(box.anchor(HeadL, {}).x < 0 && box.anchor(HeadR, {}).x > 0);
    RearMount rear;
    auto rearPose = rear.pose(car, box);
    auto localPos = car.local(rearPose.pos);
    assert(closeEnough(localPos.y, box.lo.y - rear.setback) &&
           closeEnough(localPos.z, box.lo.z + rear.height));
    assert(rearPose.forward().dot(car.forward) < -.99f);
    rear.yaw = 180;
    assert(rear.pose(car, box).forward().dot(car.forward) > .99f);
    Basis banked{{}, {.8660254f, 0, -.5f}, {0, 1, 0}, {.5f, 0, .8660254f}};
    rear.pitch = 0;
    assert(closeEnough(rear.pose(banked, box).roll, 30));
    rear.yaw = 0;
    assert(closeEnough(rear.pose(banked, box).roll, -30));
    Director rig;
    rig.cfg.mode = Push;
    rig.subject.active = true;
    assert(!rig.mount());
    rig.subject.vehicle = true;
    assert(rig.start());
    assert(closeEnough(rig.output().yaw, rig.camera.yaw));
    rig.cfg.handheld.enabled = 1;
    rig.advance(.5f);
    auto shaken = rig.output();
    assert((shaken.pos - rig.camera.pos).length() > .0001f && closeEnough(shaken.fov, rig.camera.fov));
    rig.state = Paused;
    rig.advance(.1f);
    assert(closeEnough(shaken.yaw, rig.output().yaw));
    assert(rig.start());
    for (int i = 0; i < 60; i++)
        rig.advance(1.f / 120);
    assert(closeEnough(shaken.roll, rig.output().roll) && closeEnough(shaken.pitch, rig.output().pitch));
    assert(rig.mount());
    assert(closeEnough(rig.output().fov, 95));
    auto first = rig.output();
    rig.subject.axes.origin.x += 7;
    rig.advance(.1f);
    assert(closeEnough(rig.output().pos.x, first.pos.x + 7) && closeEnough(rig.output().yaw, first.yaw));
    Shot m;
    m.angle = 0;
    m.radius = 3;
    m.travel = 6;
    m.speed = 2;
    m.height = 0;
    assert(closeEnough(m.duration(Push, 0), 3));
    assert(closeEnough(m.offset(Push, 0).y, -9) && closeEnough(m.offset(Push, 1).y, -3));
    assert(closeEnough(m.offset(Pull, 0).y, -3) && closeEnough(m.offset(Pull, 1).y, -9));
    assert(closeEnough(m.offset(SlideLeft, 0).x, 3) && closeEnough(m.offset(SlideLeft, 1).x, -3));
    assert(closeEnough(m.offset(SlideRight, 0).x, -3) && closeEnough(m.offset(SlideRight, 1).x, 3));
    m.arc = -90;
    assert(closeEnough(m.offset(Orbit, 1).x, -3) && closeEnough(m.duration(Orbit, 0), 45));
    assert(closeEnough(phase(3, 2, PingPong), .5f) && closeEnough(phase(2, 2, Loop), 0) &&
           closeEnough(phase(3, 2, Once), 1));
    Director a, b;
    assert(closeEnough(a.cfg.speed, .8f) && closeEnough(a.cfg.shot().speed, 2));
    for (auto &shot : a.cfg.presets)
        assert(shot.ease == 0);
    assert(closeEnough(a.cfg.presets[Push].duration(Push, 0), 20));
    for (int i = 0; i < 30; i++)
        a.fly(1.f / 30, 1, 0, 0, 1);
    for (int i = 0; i < 144; i++)
        b.fly(1.f / 144, 1, 0, 0, 1);
    assert(closeEnough(a.camera.pos.y, b.camera.pos.y));
    assert(!a.start());
    a.subject.axes = car;
    a.subject.active = true;
    for (int i = Still; i < Keyframes; i++) {
        a.cfg.mode = i;
        assert(a.start());
        a.advance(a.duration());
        assert(a.state == Held);
        V delta = a.subject.point() - a.camera.pos;
        assert(closeEnough(delta.dot(a.camera.forward()), delta.length()));
        a.scrub(.25f);
        V old = a.camera.pos;
        a.subject.axes.origin.x += 3;
        a.advance(1);
        assert(closeEnough(a.camera.pos.x - old.x, 3) && a.state == Paused && closeEnough(a.cursor, .25f));
    }
    a.release();
    a.cfg.mode = Keyframes;
    assert(!a.start());
    a.path.add({{0, 0, 0}, 179, 0, -10, 40});
    a.path.add({{10, 0, 0}, -179, 10, 10, 80});
    assert(a.start());
    a.scrub(.5f);
    assert(closeEnough(a.camera.pos.x, 5) && closeEnough(std::abs(a.camera.yaw), 180));
    assert(closeEnough(a.camera.fov, 60) && closeEnough(a.camera.roll, 0));
    for (int i = 2; i < 32; i++)
        assert(a.path.add(p));
    assert(!a.path.add(p));
    FILE *f = std::fopen("build/test-data.tmp", "w+b");
    a.cfg.handheld = {1, 34, 1.3f};
    a.cfg.hideOnPlay = 1;
    a.cfg.rear.side = -.7f;
    assert(f && save(f, a.cfg) && save(f, a.path));
    std::rewind(f);
    Settings cfg;
    Path path;
    assert(load(f, cfg) && cfg.mode == Keyframes && load(f, path) && path.count == 32);
    assert(cfg.hideOnPlay && cfg.handheld.enabled && closeEnough(cfg.handheld.amount, 34));
    assert(closeEnough(cfg.rear.side, -.7f) && closeEnough(cfg.handheld.rate, 1.3f));
    std::rewind(f);
    std::fputs("CineCam-1", f);
    std::rewind(f);
    assert(load(f, cfg) && cfg.mode == Keyframes && !cfg.handheld.enabled && !cfg.hideOnPlay);
    std::rewind(f);
    assert(!load(f, path) && path.count == 32);
    std::fclose(f);
    std::remove("build/test-data.tmp");
}
uint64_t id, args[24], result[16];
int argcells = 0, draws = 0;
bool active = false, destroyed = false, lost = false, blocked = false;
Vector3 rotation;
Vector3 vehiclePos{}, vehicleRot{};
bool driver = true;
float vehicleSpeed = 0;
int writes = 0;
float lens;
template <class T> T get(int offset) {
    T value;
    std::memcpy(&value, args + offset, sizeof value);
    return value;
}
template <class T> void ret(T value) {
    std::memcpy(result, &value, sizeof value);
}
} // namespace
extern "C" {
void nativeInit(uint64_t hash) {
    id = hash;
    argcells = 0;
    std::memset(result, 0, sizeof result);
}
void nativePush64(uint64_t cell) {
    args[argcells++] = cell;
}
BOOL nativeExists(uint64_t) {
    return TRUE;
}
uint64_t *nativeCall() {
    switch (id) {
    case 0x6471F11FF69D8A77ull:
        ret(Entity{1, 0});
        break;
    case 0xD1F0E9882BD42914ull:
        ret(int(args[0] == 1 || (args[0] == 2 && !lost)));
        break;
    case 0xF467A691A6ACDFDFull:
        ret(Vector3{0, -6, 1});
        break;
    case 0x15B993B9A8320786ull:
        assert(args[0] == 0x019286A9);
        ret(17);
        break;
    case 0x1B6BD1B0CCD7EE98ull:
        active = args[0] != 0;
        break;
    case 0x2802AEBAB1981F49ull:
        assert(args[0] == 17);
        destroyed = true;
        break;
    case 0xF52878E69C20597Eull:
        rotation = get<Vector3>(1);
        assert(args[3] == 2);
        break;
    case 0x77262BD6D89991A6ull:
        lens = get<float>(1);
        break;
    case 0xE5D157829F6B52FEull:
        ret(Entity{2, 0});
        break;
    case 0x4F1ED7B7E7660CD7ull:
        ret(vec(v(vehiclePos) + v(get<Vector3>(2))));
        break;
    case 0x8F49AC9944BF22DDull:
        ret(driver ? Entity{1, 0} : Entity{});
        break;
    case 0x6C660BB25792A0F9ull:
        ret(vehiclePos);
        break;
    case 0x3CD34B701F635079ull:
        ret(vehicleRot);
        break;
    case 0x5ACC207E04945AEFull:
        ret(vehicleSpeed);
        break;
    case 0x53E25C7ADC65CCAEull:
        assert(args[0] == 2 && argcells == 8);
        vehiclePos = get<Vector3>(2);
        ++writes;
        break;
    case 0x0121BBE16337CEB2ull:
        assert(args[0] == 2 && args[4] == 2);
        vehicleRot = get<Vector3>(2);
        break;
    case 0x91692E90E3664484ull:
        assert(args[0] == 2);
        vehicleSpeed = 0;
        break;
    case 0xA03313B33C26950Bull:
        ret(1);
        break;
    case 0x6DEF2C9A2589560Cull:
        ret(0x1234567887654321ull);
        break;
    case 0x2FAB58182347222Aull:
        assert(args[0] == 0x1234567887654321ull);
        *get<Vector3 *>(1) = {-1, -2, -.5f};
        *get<Vector3 *>(2) = {1, 2, 1};
        break;
    case 0x5CE1AA79C886F927ull:
        ret(6);
        break;
    case 0xAEF704E212175383ull: {
        assert(args[0] == 6);
        *get<uint64_t *>(1) = 1;
        Vector3 pt{.8f, -1.8f, .3f};
        std::memcpy(get<void *>(2), &pt, sizeof pt);
        *get<uint64_t *>(4) = 2;
        ret(2);
        break;
    }
    case 0x3AC92C60BBEA0759ull:
        ret(1);
        break;
    }
    return result;
}
void drawRect(float, float, float, float, uint32_t) {
    draws++;
}
int createTexture(const char *) {
    return 7;
}
void drawImage(int, float, float, float, float, float) {
    draws++;
}
void drawText(const char *, float, float, float, uint32_t, int) {
    draws++;
}
void logLine(const char *) {}
void showNotification(const char *) {}
void blockGameInput(uint32_t what) {
    blocked = what == VH_BLOCK_KEYBOARD;
}
void scriptWait(DWORD) {
    std::abort();
}
uint32_t getGameVersion() {
    return 1794606036;
}
}
void step(int key) {
    keyboard(key, 1, 0, 0, 0, 0, 0);
    focusedTick(.02f);
    keyboard(key, 1, 0, 0, 0, 1, 1);
    std::memset(input.tap, 0, sizeof input.tap);
}
void driveTests() {
    DriveTake test;
    assert(!test.ready() && test.append({0, {}, {0, 0, 179 * rad}}));
    assert(test.append({1, {0, 10, 0}, {0, 0, -179 * rad}}));
    assert(!test.append({1.02, {0, 60, 0}, {}}));
    assert(closeEnough(test.sample(.5).radians.z, 180 * rad));
    assert(closeEnough(test.sample(.2).pos.y, 2));
    test.advance(1.2);
    assert(test.paused && test.cursor == 1);
    test.loop = 1;
    test.paused = false;
    test.speed = .5f;
    test.advance(.4);
    assert(closeEnough(float(test.cursor), .2f));
    lost = false;
    step(VK_END);
    step('7');
    step(VK_RETURN);
    assert(recording && !active && handle < 0);
    for (int i = 1; i <= 100; ++i) {
        vehiclePos = {float(i) * .2f, 0, 0};
        focusedTick(.02f);
    }
    step(VK_END);
    assert(!recording && active && tab == 6 && take.ready() && writes == 0);
    vehicleSpeed = 5;
    step(VK_NEXT);
    assert(!replaying && writes == 0);
    vehicleSpeed = 0;
    step(VK_NEXT);
    assert(replaying && writes == 1 && closeEnough(vehiclePos.x, .2f));
    step('L');
    auto hold = vehiclePos.x;
    step('U');
    step('W');
    assert(!d.subject.active && take.paused && closeEnough(hold, vehiclePos.x));
    step('L');
    step('V');
    assert(vehiclePos.x > hold && d.subject.active);
    d.cfg.mode = Push;
    step('J');
    assert(d.state == Playing && closeEnough(vehiclePos.x, .2f));
    step(VK_NEXT);
    assert(!replaying && closeEnough(vehiclePos.x, 20));
    step(VK_NEXT);
    int lastWrites = writes;
    driver = false;
    focusedTick(.02f);
    assert(!replaying && writes == lastWrites);
    driver = true;
    vehiclePos.x = 50;
    step(VK_NEXT);
    step(VK_END);
    assert(!active && !replaying && closeEnough(vehiclePos.x, 50));
}
int main() {
    motionTests();
    folder = L"build\\";
    step(VK_END);
    assert(active && blocked && draws > 0 && closeEnough(lens, 48));
    step('V');
    assert(d.subject.active && d.subject.measured);
    step('N');
    assert(d.subject.part == TailPair);
    step('G');
    assert(d.subject.part == Surface && closeEnough(d.subject.point().x, .8f));
    step('M');
    assert(d.state == Mounted && closeEnough(lens, 95) && tab == 4);
    step('H');
    blocked = false;
    int mountedDraws = draws;
    step(VK_SPACE);
    step('W');
    step('C');
    assert(draws == mountedDraws && d.state == Mounted && !blocked);
    step('H');
    assert(!clean && blocked);
    step('M');
    assert(d.state == Fly && closeEnough(lens, 48));
    step('1');
    for (int i = 0; i < 5; ++i)
        step(VK_DOWN);
    step(VK_RETURN);
    assert(d.cfg.handheld.enabled);
    step(VK_RETURN);
    assert(!d.cfg.handheld.enabled);
    step('R');
    assert(closeEnough(rotation.y, .16f * rad));
    step('6');
    d.subject.part = Hood;
    step(VK_RETURN);
    assert(tab == 5 && row == 0);
    d.cfg.rear.height = 1.6f;
    step(VK_UP);
    step(VK_RETURN);
    assert(occupied[0] && slots[0].focus == Hood && closeEnough(slots[0].rear.height, 1.6f));
    Settings copy;
    assert(readFile(slotFile(0).c_str(), copy) && copy.focus == Hood);
    readStartup();
    assert(closeEnough(d.cfg.rear.height, .85f) && d.subject.part == Hood);
    step('6');
    step(VK_UP);
    step(VK_UP);
    step(VK_RETURN);
    assert(closeEnough(d.cfg.rear.height, 1.6f));
    std::remove("build/CAMStar-Editor-slot-1.cfg");
    std::remove("build/CAMStar-Editor-default.cfg");
    d.cfg.hideOnPlay = 1;
    int prePlay = draws;
    step('B');
    assert(d.state == Playing && clean && draws == prePlay);
    d.cfg.hideOnPlay = 0;
    step(VK_SPACE);
    assert(d.state == Paused);
    step('3');
    step(VK_RIGHT);
    assert(d.cfg.mode == Keyframes);
    step('K');
    step('W');
    step('K');
    step('P');
    assert(d.state == Playing && d.path.count == 2);
    step('H');
    int before = draws;
    step('C');
    assert(draws == before);
    lost = true;
    step('H');
    assert(!d.subject.active && d.state == Fly);
    for (int i = 0; i < 50; i++)
        focusedTick(.02f);
    assert(verified);
    step(VK_END);
    assert(!active && destroyed && handle < 0);
    driveTests();
    std::remove("build/CAMStar-Editor.cfg");
    std::puts("PASS: camera, storage, controls, drive recording, interpolation, looping, driver guards and "
              "restore");
}
