package com.microsoft.codepush.react;

/**
 * FEAT-2 (T3.2) — Android bundle-diff patcher.
 *
 * Applies a binary `bsdiff` patch (generated server-side; see OTA server
 * createCliDiffEngine) to the device's current bundle bytes to reconstruct the
 * new bundle, avoiding a full download.
 *
 * STATUS: compile-clean placeholder. {@link #IS_INTEGRATED} is false and
 * {@link #applyPatch} throws, so any caller falls back to a full download — the
 * classic flow is fully safe. This file intentionally has NO external dependency
 * so it never breaks the build.
 *
 * To integrate (see FEAT-2-NATIVE-INTEGRATION.md):
 *   1. Add to android/build.gradle: implementation("io.sigpipe:jbsdiff:1.0")
 *      (BSD-licensed bsdiff/bspatch; pulls org.apache.commons:commons-compress).
 *   2. Replace the body of applyPatch with:
 *        java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
 *        io.sigpipe.jbsdiff.Patch.patch(source, patch, out);
 *        return out.toByteArray();
 *   3. Set IS_INTEGRATED = true and wire the call site in CodePushUpdateManager
 *      (verify reconstructed hash via CodePushUpdateUtils before install).
 */
public final class CodePushDiffPatcher {

    private CodePushDiffPatcher() {}

    /** Whether the native patch applier is integrated/available on this build. */
    public static final boolean IS_INTEGRATED = false;

    /**
     * Applies a bsdiff patch to source bytes, returning the reconstructed target.
     *
     * @param source the current bundle bytes (must match the patch's source).
     * @param patch  the bsdiff4 patch bytes downloaded from `diffUrl`.
     * @return the reconstructed target bundle bytes.
     * @throws Exception always, until integrated — callers fall back to full download.
     */
    public static byte[] applyPatch(byte[] source, byte[] patch) throws Exception {
        throw new UnsupportedOperationException(
            "CodePushDiffPatcher is not integrated yet (see FEAT-2-NATIVE-INTEGRATION.md); "
            + "callers must fall back to a full download.");
    }
}
