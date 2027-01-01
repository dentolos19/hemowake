#import <AppKit/AppKit.h>
#include "hemowake.h"

#define PORT_NAME CFSTR("me.dennise.hemowake.tray")

static int32_t news = NOTHING;
static NSStatusItem *item;
static NSString *shown_menu;

static void tell(int32_t code) {
    news = code;
    [NSApp postEvent:[NSEvent otherEventWithType:NSEventTypeApplicationDefined
                                        location:NSZeroPoint
                                   modifierFlags:0
                                       timestamp:0
                                    windowNumber:0
                                         context:nil
                                         subtype:0
                                           data1:0
                                           data2:0]
             atStart:YES];
}

void hemowake_tray_wake(bool is_urgent) {
    // An open menu holds up the app until the user closes it.
    if (is_urgent) [item.menu cancelTrackingWithoutAnimation];
    // What the user chose matters more, and leads to the same check.
    if (news == NOTHING) tell(CHANGED);
}

@interface HemowakeTray : NSObject
@end
@implementation HemowakeTray
- (void)choose:(NSMenuItem *)sender {
    tell((int32_t)sender.tag);
}
- (void)reopen:(NSAppleEventDescriptor *)event reply:(NSAppleEventDescriptor *)reply {
    (void)event, (void)reply;
    tell(OPENED);
}
@end
static HemowakeTray *target;

static CFDataRef receive(CFMessagePortRef port, SInt32 code, CFDataRef data, void *info) {
    (void)port, (void)code, (void)data, (void)info;
    tell(OPENED);
    return NULL;
}

int32_t hemowake_tray_open(void) {
    @autoreleasepool {
        // Only one process can have the port, and it goes away with the app.
        CFMessagePortRef other = CFMessagePortCreateRemote(NULL, PORT_NAME);
        if (other) {
            CFMessagePortSendRequest(other, 0, NULL, 5.0, 0.0, NULL, NULL);
            CFRelease(other);
            return 0;
        }
        CFMessagePortRef port = CFMessagePortCreateLocal(NULL, PORT_NAME, receive, NULL, NULL);
        if (!port) return 0;
        CFRunLoopSourceRef source = CFMessagePortCreateRunLoopSource(NULL, port, 0);
        CFRunLoopAddSource(CFRunLoopGetMain(), source, kCFRunLoopCommonModes);
        CFRelease(source);
        [NSApplication.sharedApplication setActivationPolicy:NSApplicationActivationPolicyAccessory];
        [NSApp finishLaunching];
        target = [HemowakeTray new];
        item = [NSStatusBar.systemStatusBar statusItemWithLength:NSSquareStatusItemLength];
        hemowake_power_watch();
        return 1;
    }
}

int32_t hemowake_tray_is_shown(void) {
    return item != nil;
}

void hemowake_tray_set(const uint8_t *menu, size_t menu_len, int32_t is_awake) {
    @autoreleasepool {
        NSString *lines = [[NSString alloc] initWithBytes:menu length:menu_len encoding:NSUTF8StringEncoding];
        if (!lines || [lines isEqualToString:shown_menu]) return;
        shown_menu = lines;
        item.button.image = [NSImage imageWithSystemSymbolName:is_awake ? @"drop.fill" : @"drop"
                                      accessibilityDescription:@(TIP(is_awake))];
        item.button.toolTip = @(TIP(is_awake));
        NSMenu *next = [NSMenu new], *nested = nil;
        next.autoenablesItems = NO;
        NSInteger tag = 0;
        for (NSString *line in [lines componentsSeparatedByString:@"\n"]) {
            if (line.length < 2) continue;
            unichar mark = [line characterAtIndex:1];
            bool is_nested = [line characterAtIndex:0] == '1';
            if (is_nested && !nested) {
                nested = [NSMenu new];
                nested.autoenablesItems = NO;
                next.itemArray.lastObject.submenu = nested;
            } else if (!is_nested) {
                nested = nil;
            }
            NSMenuItem *entry = mark == MARK_SEPARATOR ? NSMenuItem.separatorItem : [NSMenuItem new];
            if (mark != MARK_SEPARATOR) {
                entry.title = [line substringFromIndex:2];
                entry.action = @selector(choose:);
                entry.target = target;
                entry.state = mark == MARK_CHECKED ? NSControlStateValueOn : NSControlStateValueOff;
                entry.enabled = mark != MARK_DISABLED;
            }
            entry.tag = tag++;
            [is_nested ? nested : next addItem:entry];
        }
        item.menu = next;
    }
}

int32_t hemowake_tray_poll(void) {
    int32_t code = news;
    news = NOTHING;
    return code;
}

int32_t hemowake_tray_wait(int32_t ms) {
    @autoreleasepool {
        // A window hears by itself that the user opened the app again, and takes this over from here.
        [NSAppleEventManager.sharedAppleEventManager setEventHandler:target
                                                         andSelector:@selector(reopen:reply:)
                                                       forEventClass:kCoreEventClass
                                                          andEventID:kAEReopenApplication];
        NSDate *until = ms < 0 ? NSDate.distantFuture : [NSDate dateWithTimeIntervalSinceNow:ms / 1000.0];
        while (news == NOTHING) {
            NSEvent *event = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:until inMode:NSDefaultRunLoopMode dequeue:YES];
            if (!event) break;
            [NSApp sendEvent:event];
        }
        return hemowake_tray_poll();
    }
}

// macOS always draws the title bar.
int32_t hemowake_frame_is_own(void) {
    return 0;
}

void hemowake_frame_act(int32_t act) {
    (void)act;
}
