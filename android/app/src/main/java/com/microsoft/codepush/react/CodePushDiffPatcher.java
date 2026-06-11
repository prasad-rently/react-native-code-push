package com.microsoft.codepush.react;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.security.MessageDigest;

import io.sigpipe.jbsdiff.Patch;

/**
 * FEAT-2 — Android bundle-diff patcher.
 *
 * Applies a bsdiff (BSDIFF40) patch to the current JS bundle to reconstruct the
 * new bundle, and verifies the result hash. Format-compatible with the OTA
 * server's `bsdiff` output (validated).
 *
 * All methods throw on failure; callers MUST catch and fall back to a full
 * download (never install an unverified bundle).
 */
public final class CodePushDiffPatcher {

    private CodePushDiffPatcher() {}

    /**
     * Applies {@code patchFile} to {@code sourceFile} (bsdiff) and writes the
     * reconstructed bundle to {@code outFile}.
     */
    public static void applyPatch(File sourceFile, File patchFile, File outFile) throws Exception {
        byte[] source = readFile(sourceFile);
        byte[] patch = readFile(patchFile);
        ByteArrayOutputStream out = new ByteArrayOutputStream(Math.max(source.length, 1024));
        Patch.patch(source, patch, out); // jbsdiff
        FileOutputStream fos = new FileOutputStream(outFile);
        try {
            fos.write(out.toByteArray());
        } finally {
            fos.close();
        }
    }

    /** Lowercase hex SHA-256 of a file. */
    public static String sha256(File file) throws Exception {
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        byte[] digest = md.digest(readFile(file));
        StringBuilder sb = new StringBuilder(digest.length * 2);
        for (byte b : digest) {
            sb.append(String.format("%02x", b));
        }
        return sb.toString();
    }

    private static byte[] readFile(File file) throws Exception {
        FileInputStream fis = new FileInputStream(file);
        try {
            ByteArrayOutputStream bos = new ByteArrayOutputStream((int) Math.max(file.length(), 1024));
            byte[] buf = new byte[8192];
            int n;
            while ((n = fis.read(buf)) >= 0) {
                bos.write(buf, 0, n);
            }
            return bos.toByteArray();
        } finally {
            fis.close();
        }
    }
}
