/* heading [SECONDS]: asks locationd for the compass heading as the Compass app does. armv7s, iOS 6; needs work/live/loc/t.ent-style entitlements (preauthorized, effective_bundle). */
#import <Foundation/Foundation.h>
#import <CoreLocation/CoreLocation.h>
#import <objc/message.h>
static int n;
@interface H : NSObject <CLLocationManagerDelegate> @end
@implementation H
- (void)locationManager:(CLLocationManager *)m didUpdateHeading:(CLHeading *)h { if (n++ % 10 == 0) printf("heading %.0f, accuracy %.0f, field %.0f %.0f %.0f uT\n", h.magneticHeading, h.headingAccuracy, h.x, h.y, h.z); }
- (void)locationManager:(CLLocationManager *)m didFailWithError:(NSError *)e { printf("error %s %ld\n", [[e domain] UTF8String], (long)[e code]); }
- (BOOL)locationManagerShouldDisplayHeadingCalibration:(CLLocationManager *)m { puts("wants calibration"); return NO; }
@end
int main(int c, char **v) { @autoreleasepool { setvbuf(stdout, 0, _IONBF, 0);
    printf("location services %d, heading available %d\n", [CLLocationManager locationServicesEnabled], [CLLocationManager headingAvailable]);
    NSBundle *b = [NSBundle bundleWithPath:@"/System/Library/PrivateFrameworks/AssistantServices.framework"]; CLLocationManager *m = ((id (*)(id, SEL, id))objc_msgSend)([CLLocationManager alloc], sel_registerName("initWithEffectiveBundle:"), b);
    m.delegate = [H new]; m.headingFilter = kCLHeadingFilterNone; [m startUpdatingHeading]; [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:c > 1 ? atoi(v[1]) : 8]]; [m stopUpdatingHeading]; printf("%d headings\n", n); } return 0; }
