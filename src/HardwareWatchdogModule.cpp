#include "HardwareWatchdogModule.h"
#include "FrameworkLog.h"
#include <driver/gpio.h>
#if __has_include(<esp_private/esp_gpio_reserve.h>)
#include <esp_private/esp_gpio_reserve.h>
#endif

HardwareWatchdogModule::HardwareWatchdogModule(ParamManager& params)
    : BaseModule("HardwareWatchdog"), params(params) {}

bool HardwareWatchdogModule::init() {
    stop();
    initialized = false;
    if (!params.getBool(PARAM_HW_WATCHDOG_ENABLED))
        return false;

    const int32_t gpio = params.getInt(PARAM_HW_WATCHDOG_GPIO);
    const auto& gpioParam = system_params[PARAM_HW_WATCHDOG_GPIO].int8Param;
    if (gpio < 0 || gpio >= GPIO_NUM_MAX || !GPIO_IS_VALID_OUTPUT_GPIO(gpio) ||
        gpio < gpioParam.min || gpio > gpioParam.max) {
        FW_LOG_ERROR("HardwareWatchdog", "Invalid WDI GPIO %ld", static_cast<long>(gpio));
        return false;
    }

    const uint64_t pinMask = UINT64_C(1) << gpio;
#if __has_include(<esp_private/esp_gpio_reserve.h>)
    if (esp_gpio_is_reserved(pinMask)) {
        FW_LOG_ERROR("HardwareWatchdog", "WDI GPIO %ld is reserved", static_cast<long>(gpio));
        return false;
    }
#endif

    const uint32_t interval = params.getUInt(PARAM_HW_WATCHDOG_FEED_INTERVAL_MS);
    const auto& intervalParam = system_params[PARAM_HW_WATCHDOG_FEED_INTERVAL_MS].uint32Param;
    if (interval < intervalParam.min || interval > intervalParam.max) {
        FW_LOG_ERROR("HardwareWatchdog", "Invalid WDI interval %lu ms",
                     static_cast<unsigned long>(interval));
        return false;
    }

    const auto pin = static_cast<gpio_num_t>(gpio);
    gpio_config_t config{};
    config.pin_bit_mask = pinMask;
    config.mode = GPIO_MODE_OUTPUT;
    if (gpio_set_level(pin, 0) != ESP_OK || gpio_config(&config) != ESP_OK) {
        FW_LOG_ERROR("HardwareWatchdog", "WDI GPIO setup failed on GPIO %ld", static_cast<long>(gpio));
        return false;
    }

    wdiGpio = static_cast<int8_t>(gpio);
    feedIntervalMs = interval;
    wdiHigh = false;
    initialized = true;
    return true;
}

void HardwareWatchdogModule::start() {
    if (!initialized || enabled)
        return;

    enabled = true;
    feed(millis());
}

void HardwareWatchdogModule::stop() {
    enabled = false;
}

void HardwareWatchdogModule::loop() {
    if (!enabled)
        return;

    const uint32_t now = millis();
    if (now - lastFeedMs < feedIntervalMs)
        return;

    feed(now);
}

void HardwareWatchdogModule::feed(uint32_t now) {
    wdiHigh = !wdiHigh;
    gpio_set_level(static_cast<gpio_num_t>(wdiGpio), wdiHigh);
    lastFeedMs = now;
}
