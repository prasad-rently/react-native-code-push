package com.microsoft.codepush.react;

import java.io.ByteArrayOutputStream;

/**
 * FEAT-2 (T3.2) — Android bundle-diff patcher.
 *
 * Applies a binary `bsdiff` patch (generated server-side; see OTA server
 * createCliDiffEngine) to the device's current bundle bytes to reconstruct the
 * new bundle, without downloading the full bundle.
 *
 * ⚠️ UNVERIFIED IN THE AUTHORING ENVIRONMENT — requires an Android NDK/Gradle
 *    build + on-device test. This file is additive and is NOT yet wired into the
 *    working download path (see FEAT-2-NATIVE-INTEGRATION.md). The classic full
 *    download path is unchanged.
 *
 * Implementation uses the pure-Java bsdiff/bspatch library `io.sigpipe:jbsdiff`
 * (BSD-licensed; transitively pulls org.apache.commons:commons-compress), which
 * applies the bsdiff4 patch format produced by the server's `bsdiff`. Add to
 * android/build.gradle:
 *
 *     implementation("io.sigpipe:jbsdiff:1.0")
 *
 * Verification of the reconstructed bundle's hash against the target packageHash
 * is performed by the CALLER using the existing CodePushUpdateUtils hashing, so a
 * corrupt result is never installed (it falls back to a full download).
 */
public final class CodePushDiffPatcher {

    private CodePushDiffPatcher() {}

    /**
     * Applies a bsdiff patch to source bytes, returning the reconstructed target bytes.
     *
     * @param source the current bundle bytes (must match the patch's source).
     * @param patch  the bsdiff4 patch bytes downloaded from `diffUrl`.
     * @return the reconstructed target bundle bytes.
     * @throws Exception if the patch is invalid or cannot be applied (caller falls
     *                   back to a full download).
     */
    public static byte[] applyPatch(byte[] source, byte[] patch) throws Exception {
        if (source == null || patch == null) {
            throw new IllegalArgumentException("source and patch must be non-null");
        }
        ByteArrayOutputStream out = new ByteArrayOutputStream(Math.max(source.length, 1024));
        // io.sigpipe.jbsdiff.Patch.patch(byte[] oldData, byte[] patchData, OutputStream out)
        io.sigpipe.jbsdiff.Patch.patch(source, patch, out);
        return out.toByteArray();
    }
}
