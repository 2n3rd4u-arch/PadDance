/* kccount: does the keychain answer, and does it still hold Wi-Fi passwords? Prints only how many and whether they can be decrypted, never a value. */
#include <stdio.h>
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
int main(void) {
    const void *k[] = { kSecClass, kSecAttrService, kSecMatchLimit, kSecReturnAttributes, kSecReturnData }, *v[] = { kSecClassGenericPassword, CFSTR("AirPort"), kSecMatchLimitAll, kCFBooleanTrue, kCFBooleanTrue };
    for (int n = 4; n <= 5; n++) { CFDictionaryRef q = CFDictionaryCreate(0, k, v, n, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks); CFTypeRef r = 0; OSStatus s = SecItemCopyMatching(q, &r);
        printf("Wi-Fi passwords %s: status %d, count %ld\n", n == 4 ? "listed" : "decrypted", (int)s, r ? CFArrayGetCount(r) : 0L); }
    return 0;
}
