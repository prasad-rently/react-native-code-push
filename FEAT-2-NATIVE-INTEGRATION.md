# FEAT-2 — Native Diff Applier: Integration & Verification Guide

Status of the client (SDK) side of FEAT-2 (differential bundle updates).

## ✅ Done & verified (in this repo, branch `feat/feat-2-bundle-diff`)
- **SHARED-S4** — `client-capabilities.js`: advertises `client_capabilities` on update_check (empty by default). *6 assertions green.*
- **SDK-C1 patch** — `patches/code-push+4.2.2.patch`: forwards `is_diff/diff_url/source_hash/asset_manifest_url` from the server response into `remotePackage`. *Validated: applies clean, valid JS.*
- **T3.1 gate** — `diff-support.js` `shouldAttemptDiff()`: opt-in client gate (`experimental.bundleDiff`). *6 assertions green.*
- **Fields already flow to native:** `package-mixins.js` copies all package fields into `NativeCodePush.downloadUpdate(...)`, so `diffUrl`/`sourceHash` reach native automatically once advertised.

## ✅ Native hook IMPLEMENTED (both platforms) — device-validation pending
- **Android** (`CodePushUpdateManager.downloadPackage` + `CodePushDiffPatcher.java`, `jbsdiff`): when `update_check` offers `diffUrl/sourceHash/bundleHash`, it verifies the current bundle == `sourceHash`, downloads the patch, applies it (jbsdiff), copies the current package (assets) + replaces the bundle, verifies == `bundleHash`, writes metadata. **Any failure ⇒ falls through to the normal full download.**
- **iOS** (`CodePushPackage.downloadPackage` + `CodePushDiffPatcher.{h,m}` + vendored `bsdiff/ota_bspatch.c`, `libbz2`): the exact mirror, using bspatch.

Both reuse the apply core already proven (iOS simulator + jbsdiff format-verified; the vendored `ota_bspatch.c` recompiles to the exact target). The classic full-download path is the default and is preserved by construction.

> **Still required: on-device validation.** This cannot be done in the authoring environment (no Android/iOS app build of the SDK). A mobile dev must build the SDK into an app + point it at the OTA server, then run the device verification checklist below.

## Integration steps (do on a device-capable machine)

### Android
1. Add dependency in `android/build.gradle`: `implementation("io.sigpipe:jbsdiff:1.0")`.
2. In `CodePushUpdateManager.downloadPackage(...)` (or `CodePushNativeModule.downloadUpdate`), **before** the normal full download:
   - if `updatePackage.diffUrl` + `sourceHash` are present **and** the on-disk current package hash == `sourceHash`:
     - download the patch from `diffUrl`,
     - `byte[] target = CodePushDiffPatcher.applyPatch(currentBundleBytes, patchBytes);`
     - write `target` into the new update folder as the bundle,
     - **verify**: compute the package hash via the existing `CodePushUpdateUtils` and assert it equals `updatePackage.packageHash`.
   - on ANY failure or hash mismatch → **fall back** to the existing full download. Never install an unverified bundle.

### iOS
1. Vendor `bspatch.c`/`bspatch.h` (bsdiff project, BSD-2-Clause) into `ios/CodePush/bsdiff/`, exposing `codepush_bspatch(...)` as declared in `CodePushDiffPatcher.m`; add to `CodePush.podspec`; link `libbz2.tbd`.
2. In `CodePushPackage.m` download flow, mirror the Android logic: apply via `CodePushDiffPatcher applyPatch:toSource:error:`, verify hash via `CodePushUpdateUtils`, fall back to full on failure.

### Enable the capability (last)
Only after the native applier is verified on both platforms, add `"bundle-diff"` to `CLIENT_CAPABILITIES` in `client-capabilities.js`. Until then the server never offers diffs (capability not advertised), so everything stays classic.

## Device verification checklist (the real proof)
- [ ] Publish v_n then v_n+1 to a staging deployment (server `OTA_FEATURE_BUNDLE_DIFF=true`).
- [ ] Device on v_n with `experimental.bundleDiff` + `bundle-diff` capability enabled.
- [ ] Update_check returns `diff_url`; device downloads a **few KB** patch (not full).
- [ ] Patched bundle hash == target `packageHash`; app boots on v_n+1; `notifyAppReady` → no rollback.
- [ ] Force a corrupt patch → device **falls back to full download**, installs correctly.
- [ ] Classic build (no capability) → unaffected, full download.
- [ ] Measure bytes transferred vs full; confirm KB-scale.

## Why this split
The server side and JS plumbing are fully unit/integration-tested here. The native appliers require a device toolchain to verify; shipping them un-wired keeps the working OTA path safe while giving the team ready-to-integrate, reviewable code.
