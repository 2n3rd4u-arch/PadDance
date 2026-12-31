#import <Foundation/Foundation.h>
#import <objc/runtime.h>
#import <objc/message.h>
#include <dispatch/dispatch.h>
#include <stdio.h>

static void logline(const char *s) {
    FILE *f = fopen("/private/var/tmp/a5s_unlock.log", "a");
    if (f) { fprintf(f, "%s\n", s); fclose(f); }
}

static void tryUnlock(void) {
    Class c = objc_getClass("SBAwayController");
    id ac = c ? ((id (*)(id, SEL))objc_msgSend)(c, @selector(sharedAwayController)) : nil;
    if (ac && [ac respondsToSelector:@selector(isLocked)] && ((BOOL (*)(id, SEL))objc_msgSend)(ac, @selector(isLocked))) {
        if ([ac respondsToSelector:@selector(unlockWithSound:bypassPinLock:)])
            ((void (*)(id, SEL, BOOL, BOOL))objc_msgSend)(ac, @selector(unlockWithSound:bypassPinLock:), YES, YES);
        else if ([ac respondsToSelector:@selector(unlockWithSound:)])
            ((void (*)(id, SEL, BOOL))objc_msgSend)(ac, @selector(unlockWithSound:), YES);
        logline("unlock called");
    }
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(2 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{ tryUnlock(); });
}

__attribute__((constructor)) static void init(void) {
    logline("a5s_unlock loaded");
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{ tryUnlock(); });
}
