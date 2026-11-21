#pragma once
#include <Arduino.h>
#include <math.h>

// Gaits ported from ../code/lib/Kame/kame.cpp (home, walk, turnL, turnR).
// Angles are in degrees with 90 = servo centre. Index order follows the
// original Kame numbering, mapped to channels by config::GaitServos.
namespace gait {
enum class Mode : uint8_t { None, Home, Walk, TurnLeft, TurnRight, Jump };

constexpr uint8_t Count = 8;

constexpr float HomePose[Count] = {90 + 20, 90 - 20, 90 - 35, 90 + 35,
                                   90 - 20, 90 + 20, 90 + 35, 90 - 35};

// Kame::jump: crouch ("sentado"), then snap all legs to the leap pose
// ("salto"), then back to home.
constexpr float CrouchPose[Count] = {90 + 15, 90 - 15, 90 - 65, 90 + 65,
                                     90 + 20, 90 - 20, 90 + 10, 90 - 10};
constexpr float LeapPose[Count] = {90 + 20, 90 - 20, 90 - 35, 90 + 35,
                                   90 - 60, 90 + 60, 90 + 35, 90 - 35};

// A pose sequence: move linearly to pose over moveMs (0 = snap), then hold.
struct Keyframe {
    const float *pose;
    uint16_t moveMs, holdMs;
};
constexpr Keyframe JumpFrames[] = {
    {CrouchPose, 150, 200},
    {LeapPose, 0, 100},
    {HomePose, 0, 0},
};

struct Wave {
    float offset, amplitude, phase;
    uint8_t periodDivider; // 1 = gait period, 2 = half period
};

// Kame::walk: x_amp 15, z_amp 20, ap 20, front_x 12. WalkHeight was 10 in the
// original (body close to the ground); Home uses 35.
constexpr float WalkHeight = 25;
constexpr Wave WalkWaves[Count] = {
    {90 + 20 - 12, 15, 90, 1},      {90 - 20 + 12, 15, 90, 1},
    {90 - WalkHeight, 20, 270, 2},  {90 + WalkHeight, 20, 90, 2},
    {90 - 20 - 12, 15, 270, 1},     {90 + 20 + 12, 15, 270, 1},
    {90 + WalkHeight, 20, 90, 2},   {90 - WalkHeight, 20, 270, 2},
};

// Kame::turnR / Kame::turnL: x_amp 15, z_amp 15, ap 15, hi 23.
constexpr float TurnOffsets[Count] = {90 + 15, 90 - 15, 90 - 23, 90 + 23,
                                      90 - 15, 90 + 15, 90 + 23, 90 - 23};
constexpr float TurnAmplitudes[Count] = {15, 15, 15, 15, 15, 15, 15, 15};
constexpr float TurnRightPhases[Count] = {0, 180, 90, 90, 180, 0, 90, 90};
constexpr float TurnLeftPhases[Count] = {180, 0, 90, 90, 0, 180, 90, 90};

inline float wave(float offset, float amplitude, float phaseDeg, uint32_t elapsedMs, uint32_t periodMs) {
    const float t = static_cast<float>(elapsedMs % periodMs) / periodMs;
    return offset + amplitude * sinf(2.0f * PI * t + phaseDeg * PI / 180.0f);
}

// Fills angles for a periodic gait. update[i] is false for servos that keep
// their previous position this tick (walk lifts diagonal knees alternately).
inline bool periodic(Mode mode, uint32_t elapsedMs, uint32_t periodMs, float angles[Count], bool update[Count]) {
    if (periodMs < 2) return false;
    switch (mode) {
        case Mode::Walk: {
            const bool secondHalf = (elapsedMs / (periodMs / 2)) % 2;
            for (uint8_t i = 0; i < Count; ++i) {
                const auto &w = WalkWaves[i];
                angles[i] = wave(w.offset, w.amplitude, w.phase, elapsedMs, periodMs / w.periodDivider);
            }
            update[0] = update[1] = update[4] = update[5] = true;
            update[3] = update[6] = !secondHalf;
            update[2] = update[7] = secondHalf;
            return true;
        }
        case Mode::TurnLeft:
        case Mode::TurnRight: {
            const float *phases = mode == Mode::TurnLeft ? TurnLeftPhases : TurnRightPhases;
            for (uint8_t i = 0; i < Count; ++i) {
                angles[i] = wave(TurnOffsets[i], TurnAmplitudes[i], phases[i], elapsedMs, periodMs);
                update[i] = true;
            }
            return true;
        }
        default:
            return false;
    }
}

inline bool parse(const char *name, Mode &mode) {
    if (strcmp(name, "home") == 0) mode = Mode::Home;
    else if (strcmp(name, "walk") == 0) mode = Mode::Walk;
    else if (strcmp(name, "left") == 0) mode = Mode::TurnLeft;
    else if (strcmp(name, "right") == 0) mode = Mode::TurnRight;
    else if (strcmp(name, "jump") == 0) mode = Mode::Jump;
    else return false;
    return true;
}
} // namespace gait
