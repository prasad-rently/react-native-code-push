# Patches (patch-package)

Applied automatically on install via the `postinstall: patch-package` script.

## `code-push+4.2.2.patch` — forward optional update_check fields (FEAT-1/FEAT-2)

**Why:** the upstream `code-push@4.2.2` acquisition SDK (`queryUpdateWithCurrentPackage`)
hand-builds `remotePackage` from only 8 known fields and **drops everything else**.
That silently discards the OTA server's optional response fields:

- `is_diff`, `diff_url`, `source_hash` — FEAT-2 (differential bundle updates)
- `asset_manifest_url` — FEAT-1 (asset-decoupled bundles)

This patch forwards those fields (as `isDiff`, `diffUrl`, `sourceHash`, `assetManifestUrl`)
so they reach `CodePush.js` and the native layer. It changes nothing for classic
responses — when the server doesn't send these fields they are simply `undefined`.

**Scope:** query path only; `report_status/*` is untouched.

> ⚠️ **Consumers (e.g. RenterApp) must carry an equivalent patch** for whichever
> `code-push` (or `@code-push-next/...` acquisition) version they resolve — patches
> do not propagate through npm publish. See the app's `patches/` / `.yarn/patches`.

## This is a stopgap — a rewrite is PENDING

Patching a transitive, archived dependency is intentionally temporary. The tracked
plan is to **own the acquisition query path in-repo** (no `code-push` dependency for
`update_check`), forwarding all fields by construction. See:
- `analysis`/`features/client-sdk-rewrite-tracker.md` → §4.1 scoped acquisition rewrite
- `features/ROADMAP.md` → "Client SDK acquisition rewrite (PENDING)"
