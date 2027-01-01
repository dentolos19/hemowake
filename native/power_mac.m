#import <AppKit/AppKit.h>
#import <IOKit/IOKitLib.h>
#import <IOKit/ps/IOPowerSources.h>
#import <IOKit/ps/IOPSKeys.h>
#import <IOKit/pwr_mgt/IOPM.h>
#import <IOKit/pwr_mgt/IOPMLib.h>
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <signal.h>
#include <spawn.h>
#include <unistd.h>
#include "hemowake.h"

// `kPMSetClamshellSleepState` of Apple's RootDomainUserClient.h, which is not in the SDK. See docs/decisions/0002.
#define SET_LID 12

static io_service_t root_domain(void) {
    static io_service_t root;
    if (!root) root = IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("IOPMrootDomain"));
    return root;
}

// Keeps a shut lid from putting the Mac to sleep. This outlives the process, unlike an assertion.
static bool hold_lid(bool is_held) {
    static io_connect_t connection;
    if (!connection && IOServiceOpen(root_domain(), mach_task_self(), 0, &connection) != KERN_SUCCESS) return false;
    uint64_t value = is_held;
    uint32_t count = 0;
    return IOConnectCallScalarMethod(connection, SET_LID, &value, 1, NULL, &count) == KERN_SUCCESS;
}

static int guard = -1;

static bool start_guard(void) {
    char path[4096];
    uint32_t size = sizeof(path);
    int ends[2];
    if (_NSGetExecutablePath(path, &size) != 0 || pipe(ends) != 0) return false;
    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_adddup2(&files, ends[0], STDIN_FILENO);
    posix_spawn_file_actions_addopen(&files, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&files, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    posix_spawnattr_t options;
    posix_spawnattr_init(&options);
    // It must not hold the other end itself, and Control + C in a terminal must not reach it.
    posix_spawnattr_setflags(&options, POSIX_SPAWN_CLOEXEC_DEFAULT | POSIX_SPAWN_SETSID);
    char *arguments[] = {path, "guard", NULL};
    bool is_started = posix_spawn(NULL, path, &files, &options, arguments, NULL) == 0;
    posix_spawnattr_destroy(&options);
    posix_spawn_file_actions_destroy(&files);
    close(ends[0]);
    if (!is_started) {
        close(ends[1]);
        return false;
    }
    fcntl(ends[1], F_SETFD, FD_CLOEXEC);
    guard = ends[1];
    return true;
}

// Tells the guard what to clean up after.
static bool tell_guard(bool is_held) {
    signal(SIGPIPE, SIG_IGN);
    uint8_t byte = is_held;
    if (guard >= 0 && write(guard, &byte, 1) == 1) return true;
    if (guard >= 0) close(guard);
    guard = -1;
    return start_guard() && write(guard, &byte, 1) == 1;
}

void hemowake_power_guard(void) {
    signal(SIGHUP, SIG_IGN);
    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
    uint8_t is_held = 0;
    while (read(STDIN_FILENO, &is_held, 1) == 1) {}
    if (is_held) hold_lid(false);
}

static bool hold_idle(IOPMAssertionID *held, CFStringRef type, bool is_held) {
    if (is_held == (*held != kIOPMNullAssertionID)) return true;
    if (is_held) return IOPMAssertionCreateWithName(type, kIOPMAssertionLevelOn, CFSTR("Hemowake"), held) == kIOReturnSuccess;
    IOPMAssertionRelease(*held);
    *held = kIOPMNullAssertionID;
    return true;
}

int32_t hemowake_power_hold(int32_t level) {
    static IOPMAssertionID system, screen;
    static bool is_lid_held;
    bool is_held = hold_idle(&system, kIOPMAssertPreventUserIdleSystemSleep, level >= 1);
    is_held &= hold_idle(&screen, kIOPMAssertPreventUserIdleDisplaySleep, level >= 2);
    if (level > 0) {
        if (!is_lid_held) is_lid_held = tell_guard(true);
        // Every time, because macOS can take it back when the charger or a display comes or goes.
        is_held &= is_lid_held && hold_lid(true);
    } else if (is_lid_held) {
        // The guard stays responsible when this fails.
        is_lid_held = !hold_lid(false);
        if (!is_lid_held) tell_guard(false);
    }
    return is_held;
}

static void power_changed(void *info) {
    (void)info;
    hemowake_tray_wake(false);
}

static void lid_changed(void *info, io_service_t service, natural_t message, void *argument) {
    (void)info, (void)service, (void)argument;
    if (message == kIOPMMessageClamshellStateChange) hemowake_tray_wake(true);
}

void hemowake_power_watch(void) {
    IONotificationPortRef port = IONotificationPortCreate(kIOMainPortDefault);
    io_object_t notification;
    IOServiceAddInterestNotification(port, root_domain(), kIOGeneralInterest, lid_changed, NULL, &notification);
    CFRunLoopAddSource(CFRunLoopGetMain(), IONotificationPortGetRunLoopSource(port), kCFRunLoopCommonModes);
    CFRunLoopSourceRef source = IOPSNotificationCreateRunLoopSource(power_changed, NULL);
    if (source) CFRunLoopAddSource(CFRunLoopGetMain(), source, kCFRunLoopCommonModes);
}

int32_t hemowake_power_is_shut(void) {
    CFTypeRef state = IORegistryEntryCreateCFProperty(root_domain(), CFSTR("AppleClamshellState"), NULL, 0);
    bool is_shut = state == kCFBooleanTrue;
    if (state) CFRelease(state);
    if (!is_shut) return 0;
    CGDirectDisplayID displays[16];
    uint32_t count = 0;
    if (CGGetActiveDisplayList(16, displays, &count) != kCGErrorSuccess) return 1;
    for (uint32_t i = 0; i < count; i++) {
        if (!CGDisplayIsBuiltin(displays[i])) return 0;
    }
    return 1;
}

int32_t hemowake_power_battery(void) {
    @autoreleasepool {
        id info = CFBridgingRelease(IOPSCopyPowerSourcesInfo());
        if (!info || !CFEqual(IOPSGetProvidingPowerSourceType((__bridge CFTypeRef)info), CFSTR(kIOPMBatteryPowerKey))) return -1;
        for (id source in (NSArray *)CFBridgingRelease(IOPSCopyPowerSourcesList((__bridge CFTypeRef)info))) {
            NSDictionary *about = (__bridge NSDictionary *)IOPSGetPowerSourceDescription((__bridge CFTypeRef)info, (__bridge CFTypeRef)source);
            int full = [about[@kIOPSMaxCapacityKey] intValue];
            if (![about[@kIOPSTypeKey] isEqual:@kIOPSInternalBatteryType] || full <= 0) continue;
            return [about[@kIOPSCurrentCapacityKey] intValue] * 100 / full;
        }
        return -1;
    }
}

void hemowake_power_shut(int32_t is_locking) {
    if (is_locking) {
        // Apple has no public way to lock the screen at once.
        void *login = dlopen("/System/Library/PrivateFrameworks/login.framework/Versions/Current/login", RTLD_LAZY);
        int (*lock)(void) = login ? (int (*)(void))dlsym(login, "SACLockScreenImmediate") : NULL;
        if (lock) lock();
    }
    // Nothing else is sure to turn the screen off while the lid cannot put the Mac to sleep.
    char *arguments[] = {"pmset", "displaysleepnow", NULL};
    pid_t process;
    if (posix_spawn(&process, "/usr/bin/pmset", NULL, NULL, arguments, NULL) == 0) waitpid(process, NULL, 0);
}
