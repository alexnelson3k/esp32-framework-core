#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <Arduino.h>
#include "BuildConfig.h"

void initializeSystem(bool useHardwareWatchdog = ENABLE_HW_WATCHDOG_MODULE == YES);
void registerModules();
void processCoreTasks();

String formatUptime(unsigned long ms);
String boolToString(bool value);

void safeRestart();

#endif