// FEAT-2 — iOS bundle-diff patcher (interface).
//
// Applies a bsdiff (BSDIFF40) patch to the current JS bundle to reconstruct the
// new bundle (avoiding a full download), and computes file hashes for verification.
// Format-compatible with the OTA server's `bsdiff` output (validated).
//
// All methods fail safe — callers MUST treat failure as "fall back to full
// download" and never install an unverified bundle.

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface CodePushDiffPatcher : NSObject

/// Applies the bsdiff patch at @c patchPath to the file at @c sourcePath, writing
/// the reconstructed file to @c outputPath. Returns YES on success; NO (with
/// @c error set) on any failure.
+ (BOOL)applyPatchAtPath:(NSString *)patchPath
          toSourceAtPath:(NSString *)sourcePath
              outputPath:(NSString *)outputPath
                   error:(NSError *_Nullable *_Nullable)error;

/// Lowercase hex SHA-256 of the file at @c path, or nil if it cannot be read.
+ (nullable NSString *)sha256OfFileAtPath:(NSString *)path;

@end

NS_ASSUME_NONNULL_END
