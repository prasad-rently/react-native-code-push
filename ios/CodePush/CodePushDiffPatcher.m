// FEAT-2 (T3.3) — iOS bundle-diff patcher (implementation).
//
// STATUS: compile-clean placeholder. `applyPatch` returns nil with an error so
// any caller falls back to a full download — the classic flow is fully safe.
// This file has NO undefined symbols / external refs, so it never breaks the build.
//
// To integrate (see FEAT-2-NATIVE-INTEGRATION.md):
//   1. Vendor a public-domain `bspatch` C core (bsdiff project, Colin Percival;
//      BSD-2-Clause) into ios/CodePush/bsdiff/, exposing:
//        int codepush_bspatch(const uint8_t *old, long long oldsize,
//                             const uint8_t *patch, long long patchsize,
//                             unsigned char **newp, long long *newsize);
//      Add the files to CodePush.podspec source_files and link `libbz2.tbd`.
//   2. Replace the body of applyPatch with a call to codepush_bspatch(...),
//      wrapping the malloc'd output in NSData (freeWhenDone:YES).
//   3. Wire the call site in CodePushPackage.m (verify reconstructed hash via
//      CodePushUpdateUtils before install; fall back to full on any failure).

#import "CodePushDiffPatcher.h"

@implementation CodePushDiffPatcher

+ (nullable NSData *)applyPatch:(NSData *)patch
                       toSource:(NSData *)source
                          error:(NSError *_Nullable *_Nullable)error {
    if (error) {
        *error = [NSError errorWithDomain:@"CodePushDiffPatcher"
                                     code:-1
                                 userInfo:@{NSLocalizedDescriptionKey:
                                                @"CodePushDiffPatcher not integrated yet "
                                                @"(see FEAT-2-NATIVE-INTEGRATION.md); "
                                                @"falling back to a full download."}];
    }
    return nil;
}

@end
