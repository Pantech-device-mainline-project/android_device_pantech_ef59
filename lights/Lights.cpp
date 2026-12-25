/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "lights-ef59"

#include "Lights.h"

#include <dirent.h>

#include <algorithm>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>

using ::android::base::ParseInt;
using ::android::base::ReadFileToString;
using ::android::base::Trim;
using ::android::base::WriteStringToFile;

namespace aidl {
namespace android {
namespace hardware {
namespace light {

namespace {

constexpr const char* kBacklightClass = "/sys/class/backlight";

/*
 * The LP5523 of the Pantech driver. A write to a channel only records its
 * brightness; a command to channel 8 then applies them:
 *  - channels 0 and 1, 2 and 3: the green and blue of the two indicator LEDs,
 *    6 and 7 their red;
 *  - channels 4 and 5: the key backlight of the menu and back keys.
 */
constexpr const char* kChannel = "/sys/class/leds/lp5523:channel%d/brightness";
constexpr int kCommand = 8;
constexpr int kRed[] = {6, 7};
constexpr int kGreen[] = {0, 2};
constexpr int kBlue[] = {1, 3};
constexpr int kKeys[] = {4, 5};

// The commands of channel 8
constexpr int kIndicatorOff = 0;     // EF59_LED_OFF: the indicator only
constexpr int kKeysApply = 1;        // PWM_TK_ON_OFF
constexpr int kIndicatorApply = 3;   // PWM_HOMEKEY_ON_OFF
constexpr int kIndicatorBlink = 8;   // DIMMING_ON_OFF_COLOR

bool writeInt(const std::string& path, int value) {
    if (!WriteStringToFile(std::to_string(value), path)) {
        PLOG(ERROR) << "Failed to write " << value << " to " << path;
        return false;
    }
    return true;
}

bool writeChannel(int channel, int value) {
    char path[64];

    snprintf(path, sizeof(path), kChannel, channel);
    return writeInt(path, value);
}

bool isLit(const HwLightState& state) {
    return state.color & 0x00ffffff;
}

// Brightness of an ARGB color, the alpha scaling the color as the framework intends
uint32_t argbToBrightness(uint32_t color) {
    uint32_t alpha = (color >> 24) & 0xff;
    uint32_t red = (color >> 16) & 0xff;
    uint32_t green = (color >> 8) & 0xff;
    uint32_t blue = color & 0xff;

    if (alpha != 0xff) {
        red = red * alpha / 0xff;
        green = green * alpha / 0xff;
        blue = blue * alpha / 0xff;
    }
    return (77 * red + 150 * green + 29 * blue) >> 8;
}

// The first backlight device, as the panel driver registers it, if any
std::string findBacklight() {
    std::unique_ptr<DIR, decltype(&closedir)> dir(opendir(kBacklightClass), closedir);

    if (!dir) return "";

    while (struct dirent* entry = readdir(dir.get())) {
        if (entry->d_name[0] == '.') continue;
        return std::string(kBacklightClass) + "/" + entry->d_name;
    }
    return "";
}

#define LIGHT(t) {.id = static_cast<int>(t), .ordinal = 0, .type = t}

const std::vector<HwLight> kLights = {
        LIGHT(LightType::BACKLIGHT),
        LIGHT(LightType::BUTTONS),
        LIGHT(LightType::BATTERY),
        LIGHT(LightType::NOTIFICATIONS),
        LIGHT(LightType::ATTENTION),
};

}  // namespace

Lights::Lights() : mBacklightMax(255) {
    std::string value;
    int max;

    mBacklight = findBacklight();
    if (mBacklight.empty()) {
        LOG(WARNING) << "No backlight device";
    } else if (ReadFileToString(mBacklight + "/max_brightness", &value) &&
               ParseInt(Trim(value), &max) && max > 0) {
        mBacklightMax = max;
    }
    LOG(INFO) << "Backlight " << mBacklight << ", max brightness " << mBacklightMax;
}

ndk::ScopedAStatus Lights::setLightState(int id, const HwLightState& state) {
    switch (static_cast<LightType>(id)) {
        case LightType::BACKLIGHT:
            setBacklight(state);
            break;
        case LightType::BUTTONS:
            setButtons(state);
            break;
        case LightType::BATTERY: {
            std::lock_guard<std::mutex> lock(mLock);
            mBattery = state;
            updateIndicatorLocked();
            break;
        }
        case LightType::NOTIFICATIONS: {
            std::lock_guard<std::mutex> lock(mLock);
            mNotification = state;
            updateIndicatorLocked();
            break;
        }
        case LightType::ATTENTION: {
            std::lock_guard<std::mutex> lock(mLock);
            mAttention = state;
            // PowerManager turns the attention light off with an empty flash
            if (mAttention.flashOnMs == 0 && mAttention.flashOffMs == 0) {
                mAttention.color = 0;
            }
            updateIndicatorLocked();
            break;
        }
        default:
            return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Lights::getLights(std::vector<HwLight>* lights) {
    *lights = kLights;
    return ndk::ScopedAStatus::ok();
}

void Lights::setBacklight(const HwLightState& state) {
    if (mBacklight.empty()) return;

    writeInt(mBacklight + "/brightness",
             argbToBrightness(state.color) * mBacklightMax / 0xff);
}

void Lights::setButtons(const HwLightState& state) {
    int value = argbToBrightness(state.color);
    std::lock_guard<std::mutex> lock(mLock);

    for (int channel : kKeys) writeChannel(channel, value);
    commandLocked(kKeysApply);
}

void Lights::commandLocked(int command) {
    writeChannel(kCommand, command);
}

void Lights::updateIndicatorLocked() {
    if (isLit(mAttention)) {
        setIndicatorLocked(mAttention);
    } else if (isLit(mNotification)) {
        setIndicatorLocked(mNotification);
    } else {
        setIndicatorLocked(mBattery);
    }
}

void Lights::setIndicatorLocked(const HwLightState& state) {
    uint32_t color = state.color;
    uint32_t alpha = (color >> 24) & 0xff;
    bool blink = state.flashMode == FlashMode::TIMED && state.flashOnMs > 0 &&
                 state.flashOffMs > 0;
    int red = (color >> 16) & 0xff;
    int green = (color >> 8) & 0xff;
    int blue = color & 0xff;

    if (alpha != 0xff && alpha != 0) {
        red = red * alpha / 0xff;
        green = green * alpha / 0xff;
        blue = blue * alpha / 0xff;
    }

    if (!red && !green && !blue) {
        commandLocked(kIndicatorOff);
        return;
    }

    /*
     * The blink is a pattern of the driver that ramps the lit channels to
     * the full current with its own timing: it keeps the hue only, so light
     * the channels of at least half the strongest one.
     */
    if (blink) {
        int half = (std::max({red, green, blue}) + 1) / 2;

        red = red >= half ? 0xff : 0;
        green = green >= half ? 0xff : 0;
        blue = blue >= half ? 0xff : 0;
    }

    for (int channel : kRed) writeChannel(channel, red);
    for (int channel : kGreen) writeChannel(channel, green);
    for (int channel : kBlue) writeChannel(channel, blue);
    commandLocked(blink ? kIndicatorBlink : kIndicatorApply);
}

}  // namespace light
}  // namespace hardware
}  // namespace android
}  // namespace aidl
