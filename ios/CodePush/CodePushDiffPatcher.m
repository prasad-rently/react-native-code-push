// FEAT-2 (T3.3) — iOS bundle-diff patcher (implementation).
//
// ⚠️ UNVERIFIED IN THE AUTHORING ENVIRONMENT — requires an Xcode build + on-device
//    test. Additive; NOT yet wired into the working download path.
//
// This wraps a vendored, public-domain `bspatch` C core (from the bsdiff project,
// Colin Percival; BSD-2-Clause). To complete:
//   1. Vendor `bspatch.c` + `bspatch.h` (exposing the function declared below) into
//      ios/CodePush/bsdiff/ and add them to the CodePush.podspec source files.
//   2. iOS ships libbz2 (used by bspatch) — link `libbz2.tbd`.
// The patch format matches the server's `bsdiff` output (bsdiff4), applied on
// device here (HDiffPatch `hpatchz` is an alternative applier — same format).

#import "CodePushDiffPatcher.h"

// Provided by the vendored bspatch core (see step 1 above):
//   int codepush_bspatch(const uint8_t *old, int64_t oldsize,
//                        const uint8_t *patch, int64_t patchsize,
//                        uint8_t **newp, int64_t *newsize);
// Returns 0 on success; non-zero on failure. Caller frees *newp with free().
extern int codepush_bspatch(const uint8_t *old, long long oldsize,
                            const uint8_t *patch, long long patchsize,
                            unsigned char **newp, long long *newsize);

static NSError *CodePushDiffError(NSInteger code, NSString *message) {
    return [NSError errorWithDomain:@"CodePushDiffPatcher"
                               code:code
                           userInfo:@{NSLocalizedDescriptionKey: message}];
}

@implementation CodePushDiffPatcher

+ (nullable NSData *)applyPatch:(NSData *)patch
                       toSource:(NSData *)source
                          error:(NSError *_Nullable *_Nullable)error {
    if (patch == nil || source == nil) {
        if (error) *error = CodePushDiffError(1, @"source and patch must be non-nil");
        return nil;
    }

    unsigned char *newBytes = NULL;
    long long newSize = 0;
    int rc = codepush_bspatch((const uint8_t *)source.bytes, (long long)source.length,
                              (const uint8_t *)patch.bytes, (long long)patch.length,
                              &newBytes, &newSize);
    if (rc != 0 || newBytes == NULL) {
        if (newBytes) free(newBytes);
        if (error) *error = CodePushDiffError(2, [NSString stringWithFormat:@"bspatch failed (rc=%d)", rc]);
        return nil;
    }

    // Take ownership of the malloc'd buffer; NSData frees it via free() on dealloc.
    return [NSData dataWithBytesNoCopy:newBytes length:(NSUInteger)newSize freeWhenDone:YES];
}

@end
