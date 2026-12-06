#pragma once
#include <Arduino.h>
#include <math.h>

// Gaits ported from ../code/lib/Kame/kame.cpp (home, walk, turn, jump, wave).
// Angles are in degrees with 90 = servo centre. Index order follows the
// original Kame numbering, mapped to channels by config::GaitServos.
namespace gait {
enum class Mode : uint8_t { None, Home, Walk, TurnLeft, TurnRight, Jump, Wave };

constexpr uint8_t Count = 8;

constexpr float HomePose[Count] = {90 + 20, 90 - 20, 90 - 35, 90 + 35,
                                   90 - 20, 90 + 20, 90 + 35, 90 - 35};

// Kame::jump: crouch ("sentado"), then snap all legs to the leap pose
// ("salto"), then back to home.
constexpr float CrouchPose[Count] = {90 + 15, 90 - 15, 90 - 65, 90 + 65,
                                     90 + 20, 90 - 20, 90 + 10, 90 - 10};
constexpr float LeapPose[Count] = {90 + 20, 90 - 20, 90 - 35, 90 + 35,
                                   90 - 60, 90 + 60, 90 + 35, 90 - 35};

// Servos oscillating around a keyframe's pose: pose + amplitude * sin(phase).
struct Swing {
    const float *amplitudes, *phases;
    uint16_t periodMs;
};

// A pose sequence: move linearly to pose over moveMs (0 = snap), then hold.
// With a swing, the servos instead oscillate around pose for moveMs.
struct Keyframe {
    const float *pose;
    uint16_t moveMs, holdMs;
    const Swing *swing = nullptr;
};
constexpr Keyframe JumpFrames[] = {
    {CrouchPose, 150, 200},
    {LeapPose, 0, 100},
    {HomePose, 0, 0},
};

// Kame::hello: crouch, wave the right front leg (hip and knee 90° apart) for
// four 350 ms cycles, rise onto the back legs ("goingUp"), then go home.
constexpr float WavePose[Count] = {90 + 15, 40, 90 - 65, 90,
                                   90 + 20, 90 - 20, 90 + 10, 90 - 10};
constexpr float WaveAmplitudes[Count] = {0, 50, 0, 50, 0, 0, 0, 0};
constexpr float WavePhases[Count] = {0, 0, 0, 90, 0, 0, 0, 0};
constexpr Swing WaveSwing = {WaveAmplitudes, WavePhases, 350};
constexpr float RisePose[Count] = {160, 20, 90, 90, 90 - 20, 90 + 20, 90 + 10, 90 - 10};
constexpr Keyframe WaveFrames[] = {
    {CrouchPose, 150, 200},
    {WavePose, 4 * 350, 0, &WaveSwing},
    {RisePose, 500, 200},
    {HomePose, 500, 0},
};

// Settings adjustable on the /tune web page and saved in flash.
// Walk values are degrees (Kame::walk names in brackets); periods are ms.
struct Tuning {
    int16_t trimUs[Count];   // centre correction per servo
    int8_t direction[Count]; // 1 or -1
    int16_t walkHeight;      // knee bend from centre [hi]; Home uses 35
    int16_t walkStride;      // hip swing amplitude [x_amp]
    int16_t walkLift;        // knee lift amplitude [z_amp]
    int16_t walkSpread;      // hip splay from centre [ap]
    int16_t walkFront;       // front/back hip shift [front_x]
    int16_t walkPeriodMs;    // one full step cycle
    int16_t turnPeriodMs;
    int16_t walkSteer;       // + = longer left stride (curves right), - = curves left
};

struct Field {
    const char *name, *label;
    int16_t Tuning::*member;
    int16_t minimum, maximum;
};
constexpr int16_t MaxTrimUs = 300;
constexpr Field TuningFields[] = {
    {"walk-height", "Walk height (°)", &Tuning::walkHeight, 0, 60},
    {"walk-stride", "Stride (°)", &Tuning::walkStride, 0, 40},
    {"walk-lift", "Step lift (°)", &Tuning::walkLift, 0, 45},
    {"walk-spread", "Leg spread (°)", &Tuning::walkSpread, 0, 45},
    {"walk-front", "Front/back shift (°)", &Tuning::walkFront, -30, 30},
    {"walk-period", "Walk step time (ms)", &Tuning::walkPeriodMs, 300, 3000},
    {"turn-period", "Turn step time (ms)", &Tuning::turnPeriodMs, 300, 3000},
    {"walk-steer", "Walk steering (°, + = right)", &Tuning::walkSteer, -15, 15},
};

inline bool valid(const Tuning &t) {
    for (uint8_t i = 0; i < Count; ++i) {
        if (t.trimUs[i] < -MaxTrimUs || t.trimUs[i] > MaxTrimUs) return false;
        if (t.direction[i] != 1 && t.direction[i] != -1) return false;
    }
    for (const auto &field : TuningFields) {
        const int16_t value = t.*field.member;
        if (value < field.minimum || value > field.maximum) return false;
    }
    return true;
}

// Kame::walk phases; knees run at half the period.
constexpr float WalkPhases[Count] = {90, 90, 270, 90, 270, 270, 90, 270};
constexpr uint8_t WalkDividers[Count] = {1, 1, 2, 2, 1, 1, 2, 2};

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
inline bool periodic(Mode mode, uint32_t elapsedMs, const Tuning &t, float angles[Count], bool update[Count]) {
    const uint32_t periodMs = mode == Mode::Walk ? t.walkPeriodMs : t.turnPeriodMs;
    if (periodMs < 2) return false;
    switch (mode) {
        case Mode::Walk: {
            const float spread = t.walkSpread, front = t.walkFront, height = t.walkHeight;
            const float offsets[Count] = {90 + spread - front, 90 - spread + front, 90 - height, 90 + height,
                                          90 - spread - front, 90 + spread + front, 90 + height, 90 - height};
            // Hips 0 and 4 are left, 1 and 5 right; steer shifts stride between the sides.
            const float stride[Count] = {
                fmaxf(0, t.walkStride + t.walkSteer), fmaxf(0, t.walkStride - t.walkSteer), 0, 0,
                fmaxf(0, t.walkStride + t.walkSteer), fmaxf(0, t.walkStride - t.walkSteer), 0, 0};
            const bool secondHalf = (elapsedMs / (periodMs / 2)) % 2;
            for (uint8_t i = 0; i < Count; ++i) {
                const bool knee = WalkDividers[i] == 2;
                angles[i] = wave(offsets[i], knee ? t.walkLift : stride[i], WalkPhases[i], elapsedMs,
                                 periodMs / WalkDividers[i]);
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

// Inverse of parse(); "none" when no gait is running.
inline const char *name(Mode mode) {
    switch (mode) {
        case Mode::Home: return "home";
        case Mode::Walk: return "walk";
        case Mode::TurnLeft: return "left";
        case Mode::TurnRight: return "right";
        case Mode::Jump: return "jump";
        case Mode::Wave: return "wave";
        default: return "none";
    }
}

inline bool parse(const char *name, Mode &mode) {
    if (strcmp(name, "home") == 0) mode = Mode::Home;
    else if (strcmp(name, "walk") == 0) mode = Mode::Walk;
    else if (strcmp(name, "left") == 0) mode = Mode::TurnLeft;
    else if (strcmp(name, "right") == 0) mode = Mode::TurnRight;
    else if (strcmp(name, "jump") == 0) mode = Mode::Jump;
    else if (strcmp(name, "wave") == 0) mode = Mode::Wave;
    else return false;
    return true;
}
} // namespace gait
