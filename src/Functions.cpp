#include "Functions.h"
#include "BuildConfig.h"
#include "ParamManager.h"
#include "ParamStorageManager.h"
#include "ModuleManager.h"
#include "EventBus.h"
#include "LoggerModule.h"
#include "FrameworkLog.h"
#include "TimeManager.h"
#include "HardwareWatchdogModule.h"

extern LoggerModule loggerModule;
extern TimeManager timeManager;
extern ModuleManager moduleManager;
extern ParamStorageManager storageManager;
extern ParamManager paramManager;
extern EventBus eventBus;

static HardwareWatchdogModule* hardwareWatchdog = nullptr;

void initializeSystem(bool useHardwareWatchdog) {
    Serial.begin(DEFAULT_SERIAL_BAUD);

    const bool settingsLoaded = paramManager.init();

    loggerModule.init();
    loggerModule.start();

    if (useHardwareWatchdog && settingsLoaded) {
        static HardwareWatchdogModule watchdog(paramManager);
        if (watchdog.init()) {
            watchdog.start();
            hardwareWatchdog = &watchdog;
            FW_LOG_INFO("HardwareWatchdog", "Feeding WDI on GPIO %ld every %lu ms",
                        static_cast<long>(paramManager.getInt(PARAM_HW_WATCHDOG_GPIO)),
                        static_cast<unsigned long>(paramManager.getUInt(PARAM_HW_WATCHDOG_FEED_INTERVAL_MS)));
        }
    }

    loggerModule.log(LOG_INFO, "SYSTEM", "Framework boot started");

    registerModules();

    moduleManager.initModules(hardwareWatchdog);
    moduleManager.startModules(hardwareWatchdog);

    if (hardwareWatchdog)
        hardwareWatchdog->loop();
    timeManager.init();
    timeManager.start();

    loggerModule.log(LOG_INFO, "SYSTEM", "System initialization complete");
    if (hardwareWatchdog)
        hardwareWatchdog->loop();
}

void processCoreTasks() {
    moduleManager.loopModules();
    eventBus.process();
    storageManager.process();
    if (hardwareWatchdog)
        hardwareWatchdog->loop();
}

String formatUptime(unsigned long ms) {
    unsigned long seconds = ms / 1000;
    unsigned long minutes = seconds / 60;
    unsigned long hours = minutes / 60;

    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%02lu:%02lu:%02lu",
             hours,
             minutes % 60,
             seconds % 60);

    return String(buffer);
}

String boolToString(bool value) {
    return value ? "true" : "false";
}

void safeRestart() {
    ESP.restart();
}