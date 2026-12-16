// Experimental story-mode take. Only the original player's car may be moved.
// Never freeze the body or change its collision flags. No vehicle handle is read from disk.
DriveTake take;
Entity recordedCar, recordedDriver;
DriveFrame parked{};
bool recording = false, replaying = false;
bool drivingRecordedCar() {
    auto player = PLAYER::PLAYER_PED_ID();
    return player == recordedDriver && exists(player) && exists(recordedCar) &&
           PED::GET_VEHICLE_PED_IS_USING(player, FALSE) == recordedCar &&
           VEHICLE::GET_PED_IN_VEHICLE_SEAT(recordedCar, -1) == player;
}
DriveFrame capture(double t) {
    return {t, v(ENTITY::GET_ENTITY_COORDS(recordedCar, FALSE)),
            v(ENTITY::GET_ENTITY_ROTATION(recordedCar, 2))};
}
void place(const DriveFrame &frame) {
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(recordedCar, vec(frame.pos), TRUE, TRUE, FALSE, -1.f);
    ENTITY::SET_ENTITY_ROTATION(recordedCar, vec(frame.radians), 2, TRUE);
    ENTITY::SET_ENTITY_VELOCITY(recordedCar, {});
}
void stopReplay() {
    if (!replaying) return;
    replaying = false;
    if (drivingRecordedCar()) place(parked);
    take.cursor = 0;
    take.paused = false;
}
void beginRecording() {
    if (replaying) return notice("Stop replay before recording");
    auto player = PLAYER::PLAYER_PED_ID();
    auto car = PED::GET_VEHICLE_PED_IS_USING(player, FALSE);
    if (!exists(car) || VEHICLE::GET_PED_IN_VEHICLE_SEAT(car, -1) != player)
        return notice("Sit in the driver seat");
    for (auto id : {0x3CD34B701F635079ull, 0x53E25C7ADC65CCAEull, 0x0121BBE16337CEB2ull,
                    0x91692E90E3664484ull, 0x5ACC207E04945AEFull})
        if (!nativeExists(id)) return notice("Drive natives unavailable");
    recordedCar = car;
    recordedDriver = player;
    take.frames.clear();
    take.cursor = 0;
    recording = take.append(capture(0));
    if (!recording) return notice("Invalid vehicle pose");
    leave();
    showNotification("CAMStar   /   Recording drive. End finishes the take.");
}
void recordTick(float dt) {
    if (!drivingRecordedCar()) {
        recording = false;
        showNotification("CAMStar   /   Recording stopped. Driver changed.");
        return;
    }
    if (!input.tap[VK_END] && (dt <= 0 || take.append(capture(take.duration() + dt)))) {
        drawRect(.02f, .04f, .16f, .035f, 0x10161DF4);
        drawText(fmt("REC   %.1f s    End to finish", take.duration()).c_str(), .03f, .046f, .016f,
                 0xFF7766FF, 0);
        return;
    }
    recording = false;
    if (!between(ENTITY::GET_ENTITY_SPEED(recordedCar), 0, .5f)) {
        showNotification("CAMStar   /   Drive saved in memory. Park, then press End.");
        return;
    }
    enter();
    if (handle >= 0) {
        currentCar();
        tab = 6;
        row = 1;
        notice(take.ready() ? "Take ready   /   Park before replay" : "Take too short");
    }
}
void startReplay(bool paired = false) {
    if (!take.ready()) return notice("Record at least half a second");
    if (!drivingRecordedCar()) return notice("Use the original car and driver seat");
    if (!replaying) {
        if (!between(ENTITY::GET_ENTITY_SPEED(recordedCar), 0, .5f)) return notice("Park before replay");
        parked = capture(0);
        if (!parked.valid()) return notice("Invalid return pose");
    }
    if (paired && !d.ready()) return notice("Choose a target or add two keys");
    replaying = true;
    take.cursor = 0;
    take.paused = false;
    if (paired) play();
}
void replayTick(float dt) {
    if (!replaying) return;
    if (!drivingRecordedCar()) {
        replaying = false;
        clean = false;
        notice("Replay stopped   /   Driver changed");
        return;
    }
    take.advance(dt);
    place(take.sample(take.cursor));
}
