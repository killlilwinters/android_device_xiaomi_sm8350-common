/*
 * Copyright (C) 2024 LibreMobileOS Foundation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "CameraProviderExtension"

#include "CameraProviderExtension.h"

#include <log/log.h>

#include <atomic>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <string>

#define TORCH_BRIGHTNESS "brightness"
#define TOGGLE_SWITCH "/sys/devices/platform/soc/c440000.qcom,spmi/spmi-0/spmi0-02/c440000.qcom,spmi:qcom,pm8350c@2:qcom,flash_led@ee00/leds/led:switch_2/brightness"
static const std::string kTorchLedPath = "/sys/devices/platform/soc/c440000.qcom,spmi/spmi-0/spmi0-02/c440000.qcom,spmi:qcom,pm8350c@2:qcom,flash_led@ee00/leds/led:torch_0";

static constexpr int32_t kDefaultTorchStrengthLevel = 59;
static constexpr int32_t kMaxTorchStrengthLevel = 255;

static std::atomic<int32_t> sTorchStrengthLevel{kDefaultTorchStrengthLevel};

/**
 * Write value to path and close file.
 */
template <typename T>
static bool set(const std::string& path, const T& value) {
    std::ofstream file(path);
    if (!file.is_open()) {
        ALOGE("Failed to open %s: %s", path.c_str(), strerror(errno));
        return false;
    }
    file << value;
    file.flush();
    if (file.fail()) {
        ALOGE("Failed to write to %s: %s", path.c_str(), strerror(errno));
        return false;
    }
    return true;
}

bool supportsTorchStrengthControlExt() {
    return true;
}

int32_t getTorchDefaultStrengthLevelExt() {
    // Sysfs brightness values are in mA (PM8350C hardware max is 500 mA).
    return kDefaultTorchStrengthLevel;
}

int32_t getTorchMaxStrengthLevelExt() {
    // Cap at 255 mA out of 500 mA hardware max for LED thermal safety.
    return kMaxTorchStrengthLevel;
}

int32_t getTorchStrengthLevelExt() {
    return sTorchStrengthLevel.load();
}

void setTorchStrengthLevelExt(int32_t torchStrength, bool enabled) {
    sTorchStrengthLevel.store(torchStrength);
    set(TOGGLE_SWITCH, 0);
    if (!enabled) {
        // Return without writing torch_0 so leds-qpnp-flash-v2 does not leave
        // torch_0 armed (led_on = true) before the next camera flash shot.
        return;
    }
    auto node = kTorchLedPath + "/" + TORCH_BRIGHTNESS;
    if (set(node, torchStrength)) {
        set(TOGGLE_SWITCH, 255);
    }
}
