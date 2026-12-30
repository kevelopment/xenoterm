// Keeps the Mac awake for the "Keep computer awake" setting (awake.blood).
//
// Idle sleep: an IOKit assertion held by the app. powerd drops it when the app ends, however it ends.
// The display may still turn off.
//
// Lid: no assertion of an ordinary program stops lid sleep. kPMSetClamshellSleepState does and needs no
// root, but it is one flag in the kernel that outlives whoever set it, and macOS uses the same flag for
// an external display. So only a small process of its own, the guard, sets it, and that one clears it
// when the app says so or is gone. See `xeno_lid_guard`.
#include <ApplicationServices/ApplicationServices.h>
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/IOMessage.h>
#include <IOKit/ps/IOPowerSources.h>
#include <IOKit/pwr_mgt/IOPMLib.h>
#include <IOKit/pwr_mgt/IOPMLibDefs.h>
#include <dispatch/dispatch.h>
#include <errno.h>
#include <fcntl.h>
#include <mach-o/dyld.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

enum { AWAKE = 1, AWAKE_LID = 2 };

// MARK: The app's side

static IOPMAssertionID awake_id = kIOPMNullAssertionID;
static int guard_fd = -1;
static pid_t guard_pid;
static bool lid_wanted;
static bool guard_start(void);
static bool guard_tell(bool on);

static void guard_drop(void) {
    if (guard_fd >= 0) close(guard_fd);
    guard_fd = -1;
}

/// Collects the guard when it ends, and replaces one that was killed while it was needed. One that ends
/// right away is not started again.
static void guard_watch(pid_t child) {
    dispatch_time_t settled = dispatch_time(DISPATCH_TIME_NOW, 5 * (int64_t)NSEC_PER_SEC);
    dispatch_source_t end = dispatch_source_create(DISPATCH_SOURCE_TYPE_PROC, (uintptr_t)child, DISPATCH_PROC_EXIT,
        dispatch_get_main_queue());
    dispatch_source_set_event_handler(end, ^{
        waitpid(child, NULL, 0);
        dispatch_source_cancel(end);
        dispatch_release(end);
        if (child != guard_pid || guard_fd < 0) return;
        guard_drop();
        if (lid_wanted && dispatch_time(DISPATCH_TIME_NOW, 0) > settled && guard_start()) guard_tell(true);
    });
    dispatch_resume(end);
}

/// Starts the guard. The shell around it is there for the case that the guard itself is killed: it then
/// runs a second one that only clears the flag.
static bool guard_start(void) {
    char exe[4096], pid[16];
    uint32_t size = sizeof exe;
    int fds[2];
    if (_NSGetExecutablePath(exe, &size) != 0 || socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0) return false;
    // A shell in a tab must not inherit the socket. One forked right now could, so the guard also
    // watches the pid.
    fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    fcntl(fds[1], F_SETFD, FD_CLOEXEC);
    int no_sigpipe = 1;
    setsockopt(fds[0], SOL_SOCKET, SO_NOSIGPIPE, &no_sigpipe, sizeof no_sigpipe);
    snprintf(pid, sizeof pid, "%d", getpid());
    char *argv[] = { "sh", "-c", "\"$0\" --lid-guard \"$1\" || exec \"$0\" --lid-guard 0", exe, pid, NULL };

    posix_spawn_file_actions_t files;
    posix_spawnattr_t attr;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_adddup2(&files, fds[1], 0);
    posix_spawn_file_actions_addopen(&files, 1, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&files, 2, "/dev/null", O_WRONLY, 0);
    posix_spawnattr_init(&attr);
    posix_spawnattr_setflags(&attr, POSIX_SPAWN_CLOEXEC_DEFAULT | POSIX_SPAWN_SETSID);
    int err = posix_spawn(&guard_pid, "/bin/sh", &files, &attr, argv, environ);
    posix_spawn_file_actions_destroy(&files);
    posix_spawnattr_destroy(&attr);
    close(fds[1]);
    if (err != 0) {
        close(fds[0]);
        return false;
    }
    guard_fd = fds[0];
    guard_watch(guard_pid);
    return true;
}

/// Tells the guard whether the lid must be ignored and waits for its answer.
static bool guard_tell(bool on) {
    char word = on ? '1' : '0', answer = 0;
    struct pollfd wait = { .fd = guard_fd, .events = POLLIN };
    return write(guard_fd, &word, 1) == 1 && poll(&wait, 1, 3000) == 1 && read(guard_fd, &answer, 1) == 1
        && answer == word;
}

static bool set_lid(bool on) {
    lid_wanted = on;
    if (!on) {
        // Without a guard nothing was set. One that does not answer clears the flag at the hang-up.
        if (guard_fd >= 0 && !guard_tell(false)) guard_drop();
        return true;
    }
    // A guard that was killed since then is replaced.
    if (guard_fd >= 0) {
        if (guard_tell(true)) return true;
        guard_drop();
    }
    if (guard_start() && guard_tell(true)) return true;
    guard_drop();
    return false;
}

/// Prevents idle sleep while `on`, and sleep at closing the lid while `lid` too. Returns what holds:
/// AWAKE, AWAKE_LID.
uint64_t xeno_keep_awake(uint64_t on, uint64_t lid) {
    if (on && awake_id == kIOPMNullAssertionID
        && IOPMAssertionCreateWithName(kIOPMAssertPreventUserIdleSystemSleep, kIOPMAssertionLevelOn,
            CFSTR("Agents are active in Xenoterm"), &awake_id) != kIOReturnSuccess) {
        awake_id = kIOPMNullAssertionID;
    }
    // The lid first when letting go: with the lid closed the Mac sleeps right then.
    bool lid_held = set_lid(on && lid) && on && lid;
    if (!on && awake_id != kIOPMNullAssertionID) {
        IOPMAssertionRelease(awake_id);
        awake_id = kIOPMNullAssertionID;
    }
    return (awake_id != kIOPMNullAssertionID ? AWAKE : 0) | (lid_held ? AWAKE_LID : 0);
}

/// Whether this Mac has a lid.
uint64_t xeno_has_lid(void) {
    io_service_t root = IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("IOPMrootDomain"));
    if (!root) return 0;
    CFTypeRef state = IORegistryEntryCreateCFProperty(root, CFSTR("AppleClamshellState"), kCFAllocatorDefault, 0);
    IOObjectRelease(root);
    if (!state) return 0;
    CFRelease(state);
    return 1;
}

// MARK: The guard

static io_connect_t root_port;
static bool want, held, app_gone;

static bool write_flag(bool ignore_lid) {
    uint64_t in = ignore_lid;
    return IOConnectCallScalarMethod(root_port, kPMSetClamshellSleepState, &in, 1, NULL, NULL) == kIOReturnSuccess;
}

/// Whether macOS itself ignores the lid now, because an external display is in use on mains power.
/// It then relies on the same flag and clears it when that ends.
static bool lid_ignored_by_macos(void) {
    if (IOPSGetTimeRemainingEstimate() != kIOPSTimeRemainingUnlimited) return false;
    CGDirectDisplayID ids[16];
    uint32_t n = 0;
    if (CGGetOnlineDisplayList(16, ids, &n) != kCGErrorSuccess) return false;
    for (uint32_t i = 0; i < n; i++) if (!CGDisplayIsBuiltin(ids[i])) return true;
    return false;
}

static bool guard_apply(void) {
    bool ok = true;
    if (want) {
        ok = write_flag(true);
        held = held || ok;
    } else if (held && !lid_ignored_by_macos()) {
        ok = write_flag(false);
        held = !ok;
    }
    if (app_gone && (!held || !ok)) exit(ok ? 0 : 1);
    return ok;
}

/// macOS writes the flag on its own after a wake and when a display or the power supply comes or goes,
/// so it is written again once that settled.
static bool guard_events(void) {
    bool ok = guard_apply();
    int seconds[] = { 1, 5, 30 };
    for (int i = 0; i < 3; i++) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, seconds[i] * (int64_t)NSEC_PER_SEC),
            dispatch_get_main_queue(), ^{ guard_apply(); });
    }
    return ok;
}

static void on_power_source(void *ctx) { (void)ctx; guard_events(); }

static void on_display(CGDirectDisplayID id, CGDisplayChangeSummaryFlags flags, void *ctx) {
    (void)id; (void)ctx;
    if (!(flags & kCGDisplayBeginConfigurationFlag)) guard_events();
}

static void on_system_power(void *ctx, io_service_t service, natural_t type, void *arg) {
    (void)ctx; (void)service;
    if (type == kIOMessageCanSystemSleep || type == kIOMessageSystemWillSleep) IOAllowPowerChange(root_port, (long)arg);
    if (type == kIOMessageSystemHasPoweredOn) guard_events();
}

static void on_app_gone(void) {
    if (app_gone) return;
    app_gone = true;
    want = false;
    guard_apply();
}

/// Runs as its own process (`xeno --lid-guard <pid>`) and sets the flag while the app `pid` wants it.
/// The app sends '1' and '0'. Its end shows as a hang-up on standard input and as the end of `pid`. With
/// pid 0 the flag is left over from a killed guard and is only cleared.
uint64_t xeno_lid_guard(uint64_t pid) {
    signal(SIGTERM, SIG_IGN);
    signal(SIGINT, SIG_IGN);
    signal(SIGHUP, SIG_IGN);
    signal(SIGPIPE, SIG_IGN);
    IONotificationPortRef port = NULL;
    io_object_t notifier = 0;
    root_port = IORegisterForSystemPower(NULL, &port, on_system_power, &notifier);
    if (!root_port) return 1;
    CFRunLoopRef loop = CFRunLoopGetMain();
    CFRunLoopAddSource(loop, IONotificationPortGetRunLoopSource(port), kCFRunLoopDefaultMode);
    CFRunLoopSourceRef supply = IOPSNotificationCreateRunLoopSource(on_power_source, NULL);
    if (supply) CFRunLoopAddSource(loop, supply, kCFRunLoopDefaultMode);
    CGDisplayRegisterReconfigurationCallback(on_display, NULL);

    dispatch_source_t input = NULL, app = NULL;
    if (pid == 0) {
        held = true;
        on_app_gone();
    } else {
        dispatch_queue_t main = dispatch_get_main_queue();
        input = dispatch_source_create(DISPATCH_SOURCE_TYPE_READ, 0, 0, main);
        dispatch_source_set_event_handler(input, ^{
            char word;
            ssize_t n = read(0, &word, 1);
            if (n < 0 && (errno == EINTR || errno == EAGAIN)) return;
            if (n <= 0) {
                dispatch_source_cancel(input);
                on_app_gone();
                return;
            }
            if (app_gone) return;
            want = word == '1';
            // Again a little later too, as a guard before this one may only just be clearing the flag.
            char answer = (want ? guard_events() : guard_apply()) ? word : 'e';
            (void)write(0, &answer, 1);
        });
        dispatch_resume(input);
        app = dispatch_source_create(DISPATCH_SOURCE_TYPE_PROC, (uintptr_t)pid, DISPATCH_PROC_EXIT, main);
        dispatch_source_set_event_handler(app, ^{ on_app_gone(); });
        dispatch_resume(app);
        // It may have ended before the watch began.
        if (kill((pid_t)pid, 0) != 0) dispatch_async(main, ^{ on_app_gone(); });
    }
    CFRunLoopRun();
    return 1;
}
