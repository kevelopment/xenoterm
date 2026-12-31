// Keeps the Mac awake for the "Keep computer awake" setting (awake.blood).
//
// An IOKit assertion against idle sleep, held by the app. powerd drops it when the app ends, however it
// ends. The display may still turn off. Closing the lid still puts a laptop to sleep, unless macOS keeps
// it awake for an external display on mains power.
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/pwr_mgt/IOPMLib.h>
#include <stdint.h>

static IOPMAssertionID awake_id = kIOPMNullAssertionID;

/// Prevents idle sleep while `on`. Returns whether it is prevented now.
uint64_t xeno_keep_awake(uint64_t on) {
    if (on && awake_id == kIOPMNullAssertionID
        && IOPMAssertionCreateWithName(kIOPMAssertPreventUserIdleSystemSleep, kIOPMAssertionLevelOn,
            CFSTR("Agents are active in Xenoterm"), &awake_id) != kIOReturnSuccess) {
        awake_id = kIOPMNullAssertionID;
    }
    if (!on && awake_id != kIOPMNullAssertionID) {
        IOPMAssertionRelease(awake_id);
        awake_id = kIOPMNullAssertionID;
    }
    return awake_id != kIOPMNullAssertionID;
}
