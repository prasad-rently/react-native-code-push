/**
 * Client-side bundle-diff support (FEAT-2 · T3.1)
 *
 * The optional diff fields (`diffUrl`, `sourceHash`) reach the native layer
 * automatically: `package-mixins.js` copies every field of the remote package
 * into the object passed to `NativeCodePush.downloadUpdate`, and the SDK-C1
 * patch makes the upstream acquisition SDK forward those fields.
 *
 * This module only provides the OPT-IN GATE: the client attempts a diff download
 * exactly when the server offered one AND the app enabled it. Native (T3.2/T3.3)
 * mirrors this check before applying a patch. Default (no opt-in) ⇒ classic full
 * download, unchanged.
 *
 * @module diff-support
 */

/**
 * Whether the client should attempt a differential (patch) download for a
 * remote package, instead of a full download.
 *
 * @param {object} remotePackage - The remote package (may carry diffUrl/sourceHash).
 * @param {object} [syncOptions] - Sync options; diff is opt-in via experimental.bundleDiff.
 * @returns {boolean} true ⇒ attempt diff; false ⇒ full download (classic).
 */
function shouldAttemptDiff(remotePackage, syncOptions) {
  if (!remotePackage || typeof remotePackage !== "object") return false;
  const enabled = !!(syncOptions && syncOptions.experimental && syncOptions.experimental.bundleDiff);
  if (!enabled) return false;
  // Server must have offered a usable diff against the client's current bundle.
  return typeof remotePackage.diffUrl === "string" && remotePackage.diffUrl.length > 0
    && typeof remotePackage.sourceHash === "string" && remotePackage.sourceHash.length > 0;
}

module.exports = { shouldAttemptDiff };
