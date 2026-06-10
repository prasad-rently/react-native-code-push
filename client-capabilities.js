/**
 * Client Capability Advertisement (SHARED-S4)
 *
 * The SDK tells the OTA server which OPTIONAL features this build can actually
 * handle, via the `client_capabilities` query param on `/update_check`. The
 * server only returns an optimized response when the client advertised support
 * (see server `isFeatureActive`); otherwise it returns the classic response.
 *
 * IMPORTANT: a capability is added to {@link CLIENT_CAPABILITIES} ONLY once its
 * full client-side implementation (including native code) is shipped — never
 * before. This guarantees the server never sends an optimization the client
 * cannot use. The list is therefore EMPTY by default ⇒ classic behavior, no
 * change to existing apps.
 *
 * This intercepts at our own request adapter (request-fetch-adapter.js), so no
 * change to the upstream `code-push` acquisition SDK is required.
 */

/**
 * Optional-feature capabilities THIS SDK build can handle.
 * Uncomment a capability only when its client implementation is complete.
 * @type {string[]}
 */
const CLIENT_CAPABILITIES = [
  // "bundle-diff",  // FEAT-2 — enable after native bspatch (FEAT-2-T3.2/T3.3) ships
  // "asset-cache",  // FEAT-1 — enable after native asset cache ships
];

/**
 * Builds the comma-separated capability value.
 * @param {string[]} [caps]
 * @returns {string} e.g. "bundle-diff,asset-cache" (empty string if none)
 */
function buildCapabilityValue(caps) {
  const list = caps || CLIENT_CAPABILITIES;
  return list.filter(Boolean).join(",");
}

/**
 * Appends `client_capabilities` to an `/update_check` URL.
 * No-op when there are no capabilities, the input is not a string, or the URL is
 * not an update_check request — so the classic request is byte-for-byte unchanged
 * by default.
 *
 * @param {string} url - The fully-built request URL from the acquisition SDK.
 * @param {string[]} [caps] - Override capability list (for tests).
 * @returns {string} The URL, possibly with `client_capabilities` appended.
 */
function appendClientCapabilities(url, caps) {
  const value = buildCapabilityValue(caps);
  if (!value) return url;
  if (typeof url !== "string") return url;
  if (url.indexOf("/update_check") === -1) return url;

  const separator = url.indexOf("?") === -1 ? "?" : "&";
  return url + separator + "client_capabilities=" + encodeURIComponent(value);
}

module.exports = {
  CLIENT_CAPABILITIES,
  buildCapabilityValue,
  appendClientCapabilities,
};
