// Immediate-mode Director controls. Commands are handled only on the active tab.
struct Row {
    const char *label;
    std::string value;
    const char *help;
};
std::array<Row, 16> rows;
int count;
void controls(float dt) {
    auto &c = d.cfg;
    auto &s = d.subject;
    auto &a = d.camera;
    int vertical = int(input.pulse(VK_DOWN, dt)) - int(input.pulse(VK_UP, dt));
    int delta = int(input.pulse(VK_RIGHT, dt)) - int(input.pulse(VK_LEFT, dt));
    bool ok = input.tap[VK_RETURN];
    count = 0;
    auto item = [&](const char *title, const std::string &value, const char *help) {
        rows[count] = {title, value, help};
        return count++ == row;
    };
    auto button = [&](const char *title, const char *key, const char *help) {
        return item(title, key, help) && ok;
    };
    auto number = [&](const char *label, float &val, float lo, float hi, float step, const char *format,
                      const char *help) {
        if (item(label, fmt(format, val), help) && delta) {
            val = clamp(val + step * delta * (input.held[VK_SHIFT] ? 5 : 1), lo, hi);
            rows[count - 1].value = fmt(format, val);
        }
    };
    auto choice = [&](const char *title, int &val, const char *const *names, int size, const char *help) {
        if (item(title, names[val], help) && (delta || ok)) {
            val = (val + (delta ? delta : 1) + size) % size;
            rows[count - 1].value = names[val];
            return true;
        }
        return false;
    };
    static const char *yes[] = {"Off", "On"};
    static const char *curves[] = {"Linear", "Ease in / out"};
    static const char *repeats[] = {"Once", "Loop", "Ping-pong"};
    if (tab == 0) {
        number("Field of view", d.state == Mounted ? c.rear.fov : a.fov, 10, 120, 1, "%.0f deg",
               "Z / X to zoom. Lower values narrow the view.");
        number("Roll", d.state == Mounted ? c.rear.roll : a.roll, -180, 180, 1, "%+.1f deg",
               "R / F to bank. Press 0 for level.");
        number("Flight speed", c.speed, .05f, 50, .05f, "%.2f m/s",
               "Hold Shift for fast or Ctrl for precision.");
        number("Response", c.response, 1, 30, 1, "%.0f", "Lower values give longer starts and stops.");
        number("Mouse look", c.sensitivity, .05f, 3, .05f, "%.2fx",
               "Use arrows with the panel closed for fine aim.");
        choice("Handheld", c.handheld.enabled, yes, 2, "Adds drift and grip motion. Rear mount stays rigid.");
        number("Handheld strength", c.handheld.amount, 0, 100, 1, "%.0f%%",
               "Try 15 to 25 percent for a subtle dolly.");
        number("Handheld rate", c.handheld.rate, .25f, 2, .05f, "%.2fx",
               "Adjust the speed of the handheld motion.");
        choice("Thirds grid", c.guides, yes, 2, "H hides all editor overlays.");
        choice("Hide on play", c.hideOnPlay, yes, 2, "Hide the editor when a shot starts. H restores it.");
        if (button("Hide UI", "H", "H to restore the panel, guides and reticle.")) clean = true;
        if (button("Reset lens", "Enter", "Return to 48 degrees and a level horizon.")) {
            if (d.state == Mounted) {
                c.rear.roll = 0;
                c.rear.fov = 95;
            } else {
                a.roll = 0;
                a.fov = 48;
            }
        }
        if (button("Free flight", "C", "Stop playback here. U also clears the target.")) d.stop();
    } else if (tab == 1) {
        if (button("Current vehicle", "V", "Select the vehicle you are sitting in.")) currentCar();
        if (button("Pick object", "T", "Aim at a vehicle or prop and select its center.")) pick(false);
        if (button("Pick surface", "G", "Lock to the collision point under the reticle.")) pick(true);
        if (item("Look at", s.label(), "N cycles targets. Wheel and light points are estimates.") &&
            (delta || ok))
            cyclePart(delta ? delta : 1);
        number("Right offset", s.trim.x, -10, 10, .01f, "%+.2f m",
               "Trim in local space. Shift adjusts in 5 cm steps.");
        number("Forward offset", s.trim.y, -10, 10, .01f, "%+.2f m",
               "Positive is toward the front of the vehicle.");
        number("Up offset", s.trim.z, -10, 10, .01f, "%+.2f m", "Adjust the height of the look-at point.");
        if (button("Reset offsets", "Enter", "Keep the target and remove the fine adjustments.")) s.trim = {};
        if (button("Release subject", "U", "Stop the shot and return to mouse look.")) d.release();
    } else if (tab == 2) {
        if (choice("Preset", c.mode, shots, MoveCount, "Each preset remembers its own settings.")) d.stop();
        auto &m = c.shot();
        if (c.mode != Keyframes) {
            number("Angle", m.angle, -180, 180, 1, "%+.0f deg", "0 rear, +90 right, 180 front, -90 left.");
            number(c.mode == Push || c.mode == Pull ? "Near distance" : "Distance", m.radius, .2f, 80, .1f,
                   "%.1f m", "Horizontal distance from the look-at point.");
            number("Height", m.height, -10, 40, .05f, "%+.2f m", "Height relative to your target.");
        }
        if (c.mode == Orbit) {
            float old = m.arc;
            number("Sweep", m.arc, -720, 720, 1, "%+.0f deg", "Reverse the sign to orbit the other way.");
            if (std::abs(m.arc) < 1) m.arc = old < 0 ? 1.f : -1.f;
            number("Orbit speed", m.speed, .01f, 180, .05f, "%.2f deg/s",
                   "Average speed over the full sweep.");
        } else if (c.mode == Still || c.mode == Keyframes) {
            number(c.mode == Still ? "Hold" : "Per segment", m.seconds, .25f, 120, .25f, "%.2f s",
                   "Duration in seconds.");
        } else {
            number("Travel", m.travel, .1f, 100, .1f, "%.1f m", "Length of the move from start to finish.");
            number("Speed", m.speed, .01f, 30, .01f, "%.2f m/s", "Average speed along the camera track.");
        }
        if (c.mode != Still)
            choice("Motion", m.ease, curves, 2, "Linear keeps a constant rate on preset moves.");
        choice("Playback", m.repeat, repeats, 3, "Ping-pong smoothly reverses an eased shot.");
        if (item("Preview", fmt("%.0f%%", d.cursor * 100),
                 "Enter to cue the start. Left / right to scrub.")) {
            if (ok || (delta && !d.ready()))
                play(true);
            else if (delta)
                d.scrub(d.cursor + delta * .01f);
        }
        if (button("Play from start", "B", "Space pauses or resumes. C releases the camera.")) play();
        if (button("Stop here", "C", "Return to flying while keeping the target.")) d.stop();
    } else if (tab == 3) {
        if (button("Add keyframe", fmt("%02d / 32", d.path.count).c_str(),
                   "K records position, rotation, roll and FOV."))
            addKey();
        if (button("Undo last", "Enter", "Remove the last key from the current path.") && d.path.count) {
            d.stop();
            --d.path.count;
        }
        if (button("Go to last", "Enter", "Return to the last saved framing.") && d.path.count) {
            d.stop();
            a = d.path.frame[d.path.count - 1];
        }
        auto &m = c.presets[Keyframes];
        number("Per segment", m.seconds, .25f, 120, .25f, "%.2f s", "Time between keys before easing.");
        choice("Motion", m.ease, curves, 2, "Easing is applied across the whole path.");
        choice("Playback", m.repeat, repeats, 3, "Loop jumps to the first key. Ping-pong reverses.");
        if (button("Play path", "P", "U clears tracking to use recorded angles.")) {
            d.stop();
            c.mode = Keyframes;
            play();
        }
        if (button("Save path", "Enter", "Replace CAMStar-Editor.path with these keys."))
            notice(d.path.count && writeFile(L"CAMStar-Editor.path", d.path) ? "Path saved"
                                                                             : "No keys or file unavailable");
        if (button("Load path", "Enter", "Replace current keys with the saved path.")) {
            d.stop();
            notice((readFile(L"CAMStar-Editor.path", d.path) || readFile(L"CineCam-Director.path", d.path))
                       ? "Path loaded"
                       : "No valid path found");
        }
        if (button("Clear keys", "Enter", "Clear this session. The saved file stays intact.")) {
            d.stop();
            d.path.count = 0;
        }
    } else if (tab == 4) {
        auto &m = c.rear;
        if (button(d.state == Mounted ? "Detach rear camera" : "Mount rear camera", "M",
                   "Use the selected car, or your current vehicle."))
            toggleMount();
        number("Side offset", m.side, -3, 3, .01f, "%+.2f m", "Negative moves left. Positive moves right.");
        number("Setback", m.setback, -2, 5, .01f, "%+.2f m", "Distance behind the rear bumper.");
        number("Height", m.height, .1f, 5, .01f, "%.2f m", "Height from the bottom of the model.");
        number("Pan", m.yaw, -180, 180, 1, "%+.0f deg", "0 looks behind. 180 looks forward over the car.");
        number("Tilt", m.pitch, -85, 85, 1, "%+.0f deg", "Negative tilts down toward the road.");
        number("Roll", m.roll, -180, 180, 1, "%+.0f deg", "Added to the vehicle's bank angle.");
        number("Field of view", m.fov, 10, 120, 1, "%.0f deg", "95 degrees gives a wide action camera view.");
        if (button("Reset mount", "Enter", "Restore the rear-facing wide lens.")) m = {};
        if (button("Hide UI and drive", "H", "H returns to setup. End exits the camera.")) {
            if (d.state != Mounted) toggleMount();
            if (d.state == Mounted) clean = true;
        }
    } else if (tab == 5) {
        if (button("Save as default", "Enter", "Use the current setup each time you open CAMStar."))
            notice(writeFile(defaultFile, snapshot()) ? "Default saved" : "Cannot save default");
        if (button("Load default", "Enter", "Restore your saved startup setup.")) loadSettings(defaultFile);
        if (button("Last session", "Enter", "Restore the setup from the previous exit."))
            loadSettings(lastFile);
        if (button("Factory settings", "Enter", "Try slower linear moves. Save to make permanent.")) {
            recall(Settings{});
            notice("Factory settings loaded");
        }
        if (item("User preset", fmt("<  %02d / %02d  >", slot + 1, slotCount),
                 "Left or right to choose one of eight slots.") &&
            (delta || ok))
            slot = (slot + (delta ? delta : 1) + slotCount) % slotCount;
        const auto &saved = slots[slot];
        item("Saved shot", occupied[slot] ? shots[saved.mode] : "Empty",
             "Presets include all shot settings and the lens.");
        if (occupied[slot]) {
            item("Lens", fmt("%.0f deg   /   %+.1f roll", saved.fov, saved.roll),
                 "Keyframes are saved separately on tab 4.");
            item("Vehicle focus", parts[saved.focus], "Picked surfaces are specific to one vehicle.");
        }
        if (button("Load preset", "Enter", "Apply the slot to your current camera and target.")) {
            if (occupied[slot]) {
                recall(saved);
                notice(fmt("Preset %02d loaded", slot + 1));
            } else
                notice("This slot is empty");
        }
        if (button(occupied[slot] ? "Replace preset" : "Save preset", "Enter",
                   "Store current settings in this slot.")) {
            storeSlot();
            row = 4;
        }
    } else {
        if (button("Record new drive", "Enter", "Replaces this take. Drive normally. End to finish."))
            beginRecording();
        if (button(replaying ? "Stop and return" : "Replay drive", "PgDn",
                   "Park first. Replays your car on its route.")) {
            if (replaying)
                stopReplay();
            else
                startReplay();
        }
        if (button("Drive + camera", "J", "Restart the drive and selected shot together.")) startReplay(true);
        if (button(take.paused ? "Resume drive" : "Pause drive", "L", "Camera controls remain live.") &&
            replaying)
            take.paused = !take.paused;
        number("Replay rate", take.speed, .1f, 2, .05f, "%.2fx", "Only affects the vehicle playback clock.");
        choice("Loop drive", take.loop, yes, 2, "Cuts back to the start at the end of each take.");
        if (item("Take", fmt("%.1f / %.1f s", take.cursor, take.duration()),
                 "While replaying, use left or right to scrub.") &&
            delta && replaying) {
            take.paused = true;
            take.cursor = clamp(take.cursor + delta * (input.held[VK_SHIFT] ? 1. : .1), 0., take.duration());
        }
        if (button("Track car", "V", "Lock camera aim to your vehicle.")) currentCar();
        if (button("Free aim", "U", "Fly independently of the replay.")) d.release();
    }
    row = (row + vertical + count) % count;
}

void render() {
    constexpr uint32_t ink = 0x10161DF4, white = 0xF5F7F9FF, dim = 0xAFBBC9FF, amber = 0xFFC368FF;
    auto text = [](std::string value, float x, float y, float h, uint32_t color, int align = 0) {
        drawText(value.c_str(), x, y, h, color, align);
    };
    if (d.cfg.guides)
        for (float t : {1.f / 3, 2.f / 3}) {
            drawRect(t, 0, .0007f, 1, 0xFFFFFF55);
            drawRect(0, t, 1, .0012f, 0xFFFFFF55);
        }
    auto color = d.subject.active ? amber : white;
    for (float side : {-1.f, 1.f}) {
        drawRect(.5f + side * .0065f - .002f, .4993f, .004f, .0014f, color);
        drawRect(.4996f, .5f + side * .0115f - .0035f, .0008f, .007f, color);
    }
    if (panel) {
        constexpr float x = .031f, y = .064f, w = .266f, line = .034f, start = y + .145f;
        const float base = start + count * line;
        drawRect(x, y, w, base - y + .086f, ink);
        drawRect(x, y, w, .003f, amber);
        drawRect(x, y + .003f, w, .081f, 0x000000FF);
        if (logo >= 0) {
            RECT client{};
            float aspect = GetClientRect(window, &client) && client.bottom > 0
                               ? float(client.right) / client.bottom
                               : 16.f / 9;
            float width = std::min(.2f, .225f / std::max(1.f, aspect));
            drawImage(logo, x + .008f, y + .005f, width, 0, 1);
        } else
            text("CAMStar EDITOR", x + .012f, y + .021f, .026f, white);
        text("v0.1.2 EXP", x + w - .012f, y + .03f, .015f, amber, 2);
        const char *labels[] = {"1 Lens", "2 Target", "3 Shots", "4 Keys", "5 Mount", "6 Saves", "7 Drive"};
        for (int i = 0; i < 7; i++) {
            float tx = x + i * w / 7;
            if (tab == i) drawRect(tx, y + .088f, w / 7, .037f, 0x34404FFF);
            text(labels[i], tx + w / 14, y + .097f, .013f, tab == i ? amber : dim, 1);
        }
        for (int i = 0; i < count; i++) {
            float top = start + line * i;
            if (i == row) {
                drawRect(x, top, w, line, 0x293441FF);
                drawRect(x, top, .0024f, line, amber);
            }
            text(rows[i].label, x + .012f, top + .0065f, .016f, i == row ? white : dim);
            text(rows[i].value, x + w - .012f, top + .0065f, .016f, i == row ? amber : white, 2);
        }
        drawRect(x + .012f, base + .009f, w - .024f, .001f, 0xFFFFFF30);
        text(rows[row].help, x + .012f, base + .019f, .013f, white);
        text("Arrows   Adjust       Enter   Select       Tab   Fold", x + .012f, base + .05f, .013f, dim);
    }
    const char *states[] = {"FREE", "PLAY", "PAUSE", "HOLD", "MOUNT"};
    drawRect(.20f, .893f, .60f, .076f, ink);
    drawRect(.20f, .893f, .60f * (d.state == Fly || d.state == Mounted ? 1 : d.cursor), .0025f, amber);
    if (d.state == Mounted) {
        text(fmt("REAR MOUNT      /      FOV  %.1f       TILT  %+.1f       ROLL  %+.1f", d.cfg.rear.fov,
                 d.cfg.rear.pitch, d.cfg.rear.roll),
             .5f, .904f, .017f, white, 1);
        text("5   Mount settings       H   Hide UI and drive       M   Detach       End   Exit", .5f, .938f,
             .014f, dim, 1);
    } else {
        text(fmt("%s    /    %s    /    %s      %.1f s       |       FOV  %.1f       ROLL  %+.1f",
                 states[d.state], d.subject.label(), shots[d.cfg.mode], d.duration(), d.camera.fov,
                 d.camera.roll),
             .5f, .904f, .017f, white, 1);
        text("WASD   Move     Q/E   Lift     T/G   Pick     V   Car     B   Play     Space   Pause     C   "
             "Stop  "
             "   H   Hide UI     End   Exit",
             .5f, .938f, .014f, dim, 1);
    }
    if (replaying) {
        drawRect(.35f, .85f, .3f, .035f, ink);
        text(fmt("DRIVE   %s    %.1f / %.1f s    L   Pause    PgDn   Stop", take.paused ? "HOLD" : "PLAY",
                 take.cursor, take.duration()),
             .5f, .858f, .014f, amber, 1);
    }
    if (noticeTime > 0) {
        drawRect(.35f, .805f, .3f, .044f, ink);
        text(note, .5f, .816f, .016f, amber, 1);
    }
}
