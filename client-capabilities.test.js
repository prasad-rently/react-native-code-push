/**
 * Standalone unit test for client-capabilities (SHARED-S4).
 * Pure logic, no React Native deps — run directly: `node client-capabilities.test.js`
 */
const assert = require("node:assert");
const { appendClientCapabilities, buildCapabilityValue } = require("./client-capabilities");

const UPDATE_URL = "https://ota.example.com/update_check?deployment_key=k&app_version=1.0.0";

// 1) Default (no capabilities) → URL unchanged (classic behavior preserved)
assert.strictEqual(appendClientCapabilities(UPDATE_URL, []), UPDATE_URL, "no caps → unchanged");
assert.strictEqual(buildCapabilityValue([]), "", "empty caps → empty value");

// 2) With capabilities → appended with '&' (URL already has '?')
assert.strictEqual(
  appendClientCapabilities(UPDATE_URL, ["bundle-diff"]),
  UPDATE_URL + "&client_capabilities=bundle-diff",
  "appends with & when query exists",
);

// 3) Multiple capabilities, comma-joined + encoded
assert.strictEqual(
  appendClientCapabilities("https://h/update_check", ["bundle-diff", "asset-cache"]),
  "https://h/update_check?client_capabilities=bundle-diff%2Casset-cache",
  "appends with ? when no query; comma-encoded",
);

// 4) Non-update_check URLs are never touched
assert.strictEqual(
  appendClientCapabilities("https://h/report_status/deploy", ["bundle-diff"]),
  "https://h/report_status/deploy",
  "non-update_check → unchanged",
);

// 5) Non-string input is safe
assert.strictEqual(appendClientCapabilities(undefined, ["bundle-diff"]), undefined, "undefined → unchanged");

console.log("client-capabilities.test.js: all 6 assertions passed ✓");
