/**
 * Standalone unit test for diff-support (FEAT-2-T3.1).
 * Pure logic, no React Native deps — run: `node diff-support.test.js`
 */
const assert = require("node:assert");
const { shouldAttemptDiff } = require("./diff-support");

const withDiff = { diffUrl: "https://cdn/patch", sourceHash: "Hsrc", packageHash: "Htgt" };
const optsOn = { experimental: { bundleDiff: true } };

// Opt-in + server offered a diff → attempt
assert.strictEqual(shouldAttemptDiff(withDiff, optsOn), true, "opt-in + diff offered → true");

// Not opted in → classic full download (default safe)
assert.strictEqual(shouldAttemptDiff(withDiff, {}), false, "no opt-in → false");
assert.strictEqual(shouldAttemptDiff(withDiff, undefined), false, "no options → false");

// Opted in but server offered no diff → full
assert.strictEqual(shouldAttemptDiff({ packageHash: "Htgt" }, optsOn), false, "no diffUrl → false");
assert.strictEqual(shouldAttemptDiff({ diffUrl: "u", sourceHash: "" }, optsOn), false, "empty sourceHash → false");

// Bad input is safe
assert.strictEqual(shouldAttemptDiff(null, optsOn), false, "null pkg → false");

console.log("diff-support.test.js: all 6 assertions passed ✓");
