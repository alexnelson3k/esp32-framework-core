#ifndef HARDWARE_WATCHDOG_MODULE_H
#define HARDWARE_WATCHDOG_MODULE_H

#include "BaseModule.h"
#include "ParamManager.h"

class HardwareWatchdogModule : public BaseModule {
public:
    explicit HardwareWatchdogModule(ParamManager& params);

    bool init() override;
    void start() override;
    void stop() override;
    void loop() override;

private:
    void feed(uint32_t now);

    ParamManager& params;
    int8_t wdiGpio = -1;
    uint32_t feedIntervalMs = 0;
    uint32_t lastFeedMs = 0;
    bool wdiHigh = false;
};

#endif
