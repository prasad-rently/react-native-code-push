// FEAT-2 (T3.3) — iOS bundle-diff patcher (interface).
//
// Applies a binary `bsdiff` patch (generated server-side) to the device's
// current bundle to reconstruct the new bundle, avoiding a full download.
//
// ⚠️ UNVERIFIED IN THE AUTHORING ENVIRONMENT — requires an Xcode build + on-device
//    test. Additive; NOT yet wired into the working download path
//    (see FEAT-2-NATIVE-INTEGRATION.md). The classic full download is unchanged.

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface CodePushDiffPatcher : NSObject

/// Applies a bsdiff4 patch to @c source, returning the reconstructed target bytes,
/// or nil (with @c error set) on failure — in which case the caller falls back to a
/// full download. The caller verifies the result hash against the target packageHash
/// using the existing CodePushUpdateUtils before installing.
+ (nullable NSData *)applyPatch:(NSData *)patch
                       toSource:(NSData *)source
                          error:(NSError *_Nullable *_Nullable)error;

@end

NS_ASSUME_NONNULL_END
