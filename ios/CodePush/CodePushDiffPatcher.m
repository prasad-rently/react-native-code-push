// FEAT-2 — iOS bundle-diff patcher (implementation).
//
// Uses the vendored, public-domain bspatch core (bsdiff project, Colin Percival,
// BSD-2-Clause) in bsdiff/ota_bspatch.c. Linked against libbz2 (see CodePush.podspec).

#import "CodePushDiffPatcher.h"
#import <CommonCrypto/CommonDigest.h>
#import "bsdiff/ota_bspatch.h"

@implementation CodePushDiffPatcher

+ (BOOL)applyPatchAtPath:(NSString *)patchPath
          toSourceAtPath:(NSString *)sourcePath
              outputPath:(NSString *)outputPath
                   error:(NSError *_Nullable *_Nullable)error {
    int rc = ota_bspatch(sourcePath.fileSystemRepresentation,
                         outputPath.fileSystemRepresentation,
                         patchPath.fileSystemRepresentation);
    if (rc != 0) {
        if (error) {
            *error = [NSError errorWithDomain:@"CodePushDiffPatcher"
                                         code:rc
                                     userInfo:@{NSLocalizedDescriptionKey:
                                                    [NSString stringWithFormat:@"bspatch failed (rc=%d)", rc]}];
        }
        return NO;
    }
    return YES;
}

+ (nullable NSString *)sha256OfFileAtPath:(NSString *)path {
    NSData *data = [NSData dataWithContentsOfFile:path];
    if (data == nil) {
        return nil;
    }
    unsigned char digest[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256(data.bytes, (CC_LONG)data.length, digest);
    NSMutableString *hex = [NSMutableString stringWithCapacity:CC_SHA256_DIGEST_LENGTH * 2];
    for (int i = 0; i < CC_SHA256_DIGEST_LENGTH; i++) {
        [hex appendFormat:@"%02x", digest[i]];
    }
    return [hex copy];
}

@end
