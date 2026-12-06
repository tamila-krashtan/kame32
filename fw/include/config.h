#pragma once
#include <Arduino.h>

namespace config {
constexpr bool StartupLedEnabled = true;
constexpr uint8_t StartupLedBrightness = 16; // 0..255
constexpr uint32_t StartupLedHoldMs = 1500;
constexpr int Sda = 0;
constexpr int Scl = 1;
constexpr int OutputEnable = 2; // PCA9685 OE, active low; external 10k pull-up
constexpr int BootButton = 9; // Active-low onboard BOOT button
constexpr uint8_t PcaAddress = 0x40;
constexpr uint8_t DisplayAddress = 0x3C;
constexpr bool DisplayEnabled = true; // 0.91-inch SSD1306 128x32 I2C display
constexpr bool RangeEnabled = true;
constexpr uint8_t RangeAddress = 0x29;
constexpr uint16_t RangePeriodMs = 100;
constexpr uint32_t RangeStaleMs = 500;
constexpr bool BatteryEnabled = true;
constexpr int BatteryPin = 3; // ADC1_CH3; external voltage divider required
constexpr uint32_t BatteryTopOhms = 100000; // 2S Li-ion/LiPo (8.4 V full): battery positive -> ADC
constexpr uint32_t BatteryBottomOhms = 22000; // ADC -> ground
constexpr float BatteryCalibration = 1.0f; // multimeter voltage / reported voltage
constexpr uint32_t BatterySampleMs = 25;
constexpr uint8_t BatterySamples = 8;
constexpr uint32_t BatteryAdcLimitMv = 2400; // conservative measurement ceiling
constexpr uint8_t BatteryCells = 2; // series cells, for the web page charge estimate
constexpr uint32_t BatteryLowMv = 7400; // web page warning, 3.7 V per cell (~13% charge)
static_assert(BatteryTopOhms > 0 && BatteryBottomOhms > 0 && BatterySamples > 0);
static_assert(BatteryCalibration > 0 && BatterySampleMs > 0);
struct ServoLocation {
    uint8_t channel;
    const char *name;
};

constexpr ServoLocation RFC{0, "RFC"};
constexpr ServoLocation RFF{13, "RFF"};
constexpr ServoLocation LFC{1, "LFC"};
constexpr ServoLocation LFF{4, "LFF"};
constexpr ServoLocation RBC{12, "RBC"};
constexpr ServoLocation RBF{14, "RBF"};
constexpr ServoLocation LBC{2, "LBC"};
constexpr ServoLocation LBF{3, "LBF"};

// Keep this order for the BLE Pose characteristic.
constexpr ServoLocation ServoLocations[] = {
    RFC, LFC, LBC, LBF, LFF, RBC, RFF, RBF,
};
constexpr uint8_t ServoCount = sizeof(ServoLocations) / sizeof(ServoLocations[0]);
constexpr bool isServoChannel(unsigned channel) {
    for (const auto &servo : ServoLocations)
        if (channel == servo.channel) return true;
    return false;
}
constexpr uint16_t MinPulseUs = 500;
constexpr uint16_t MaxPulseUs = 2500;

// Gaits (include/gait.h). Index order is the original Kame numbering, top view,
// front up (see ../code/src/calibration.cpp):
//   (2)LFF (0)LFC  front  (1)RFC (3)RFF
//   (6)LBF (4)LBC  back   (5)RBC (7)RBF
// Angle 90 maps to 1500 µs + trimUs; one degree is about 11.1 µs.
// direction and trimUs are defaults; adjust them live on the /tune web page.
struct GaitServo {
    ServoLocation servo;
    int8_t direction;
    int16_t trimUs;
};
constexpr GaitServo GaitServos[] = {
    {LFC, 1, 0}, {RFC, 1, 0}, {LFF, 1, 0}, {RFF, 1, 0},
    {LBC, 1, 0}, {RBC, 1, 0}, {LBF, 1, 0}, {RBF, 1, 0},
};
static_assert(sizeof(GaitServos) / sizeof(GaitServos[0]) == 8);
constexpr uint16_t GaitCenterUs = 1500;
// Walk/turn defaults (degrees, ms); also adjustable on /tune.
constexpr int16_t GaitWalkHeight = 25;
constexpr int16_t GaitWalkStride = 15;
constexpr int16_t GaitWalkLift = 20;
constexpr int16_t GaitWalkSpread = 20;
constexpr int16_t GaitWalkFront = 12;
constexpr int16_t GaitWalkPeriodMs = 650;  // one full step cycle
constexpr int16_t GaitTurnPeriodMs = 1000;
constexpr int16_t GaitWalkSteer = 0;        // + = curve right, - = curve left
constexpr uint32_t GaitHomeMoveMs = 500;    // smooth move into the home pose
constexpr uint32_t GaitTickMs = 20;
constexpr uint16_t PwmHz = 50;
constexpr uint32_t TimeoutMs = 2000;
constexpr char DeviceName[] = "Kame32";
constexpr char Hostname[] = "kame32"; // Wi-Fi/DHCP name and mDNS: http://kame32.local/
constexpr char ServiceUuid[] = "6e400001-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char RxUuid[] = "6e400002-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char TxUuid[] = "6e400003-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char PoseUuid[] = "6e400004-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char WifiUuid[] = "6e400006-b5a3-f393-e0a9-e50e24dcca9e";
constexpr char OtaUuid[] = "6e400005-b5a3-f393-e0a9-e50e24dcca9e";
}
