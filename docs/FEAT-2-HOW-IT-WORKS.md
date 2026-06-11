# FEAT-2 — Differential JS Bundle Updates: How It Works

> **Common document** for the whole FEAT-2 feature — it describes the **single end-to-end flow** across the OTA **server** (`react-native-ota-updater`) and the **client SDK** (`react-native-code-push`) as one story, not two. The same file lives in both repos.

## 1. What FEAT-2 does (in one paragraph)

Instead of re-downloading the **entire** JS bundle on every OTA, the device tells the server the hash of the bundle it already has. The server finds that bundle in its archive, computes a tiny **binary diff (bsdiff)** against the new bundle, and returns a small **patch** instead of the full bundle. The device applies the patch locally to reconstruct the new bundle, **verifies its hash** matches the server's target, and installs it. A few KB move instead of several MB. It is **entirely optional and backward-compatible**: with the feature off, or for any client/edge case that can't use it, the system serves the classic full bundle unchanged.

## 2. Mental model

```mermaid
flowchart LR
    subgraph Publish
      CLI[CLI: rnota release react] -->|full bundle + packageHash| ARCH[(R2 bundle archive)]
    end
    subgraph "Server (decides full vs diff)"
      UC[/GET update_check/] --> GATE{feature on?\nclient capable?\nsource in archive?}
      GATE -->|no| FULL[serve full download_url]
      GATE -->|yes| DIFF[serve diff_url + source_hash\n+ full download_url]
      DIFF --> ENG[bsdiff engine] --> PCACHE[(R2 patch cache\npatches/Hsrc_Htgt)]
    end
    subgraph "Client (applies)"
      DEV[device] -->|package_hash + client_capabilities| UC
      DEV -->|download tiny patch| PCACHE
      DEV --> APPLY[bspatch: source+patch -> target]
      APPLY --> VERIFY{hash == target?}
      VERIFY -->|yes| INSTALL[install]
      VERIFY -->|no| FALLBACK[download full bundle]
    end
```

**The golden rules** (why it's safe):
- The **full `download_url` is always present** in the response — the diff is *additive*.
- The client **never installs an unverified bundle** — it checks the reconstructed hash equals the server's target `packageHash` before install; any mismatch ⇒ full-bundle fallback.
- **Off by default**: nothing activates unless the server flag is on **and** the client advertises support **and** a usable source exists **and** a patch is worthwhile.

## 3. The APIs involved

### `GET /api/codepush/acquisition/update_check`
The single device-facing endpoint that gains FEAT-2 fields. **Additive only.**

**Request query (existing + new):**
| Param | Role |
|-------|------|
| `deployment_key` | identifies the channel |
| `app_version` | device binary version |
| `package_hash` | **the hash of the bundle the device currently has** → the diff *source* |
| `label` | current release label |
| `client_unique_id` | device id (rollout) |
| **`client_capabilities`** | **NEW** — comma list, e.g. `bundle-diff`; absent ⇒ classic client |

**Response `update_info` (existing + new, snake_case):**
| Field | Role |
|-------|------|
| `download_url` | full bundle URL (**always present**) |
| `package_hash` | the **target** hash (used to verify the patched result) |
| `is_mandatory`, `label`, `package_size`, `description`, `app_version`, `target_binary_range` | classic fields |
| **`is_diff`** | **NEW** — true when a patch is offered |
| **`diff_url`** | **NEW** — URL of the bsdiff patch (`patches/<src>_<tgt>`) |
| **`source_hash`** | **NEW** — the source hash the patch applies to (echo of the device's `package_hash`) |

### Other endpoints (unchanged, reused)
- `GET <diff_url>` — the device downloads the patch bytes from R2/CDN (same mechanism as a full bundle download).
- `POST /report_status/download` and `POST /report_status/deploy` — unchanged status reporting that feeds metrics.

## 4. The complete step-by-step flow (1 → N)

### Phase A — Publish (developer, unchanged)
- **A1.** Developer runs `rnota codepush release react ...` for **v_n**, then later **v_n+1**.
- **A2.** Each release uploads the **full bundle** to R2 and stores a row with its `packageHash` and `blobId`. *(FEAT-2 adds nothing here — the archive of past bundles already exists and is the diff source material.)*

### Phase B — Device checks for an update
- **B1.** The app calls `CodePush.sync()` → `checkForUpdate()` (`CodePush.js`), which reads the native config (deployment key, app version, **current `packageHash`**).
- **B2.** The acquisition SDK builds the `update_check` URL. Our **`request-fetch-adapter.js`** appends **`client_capabilities`** (from `client-capabilities.js`) — *only* the capabilities this build supports. Default list is empty ⇒ classic request.
- **B3.** `GET /update_check` reaches the server with `package_hash = H(v_n)` (the source) and, if enabled, `client_capabilities=bundle-diff`.

### Phase C — Server decides full vs diff
- **C1.** The route (`update_check.route.ts`) resolves the **target** release the device should get (existing acquisition logic) → `updateInfo` with `download_url` + target `packageHash = H(v_n+1)`. *This part is classic and unchanged.*
- **C2.** **Gate** (`computeBundleDiffFields` → `isFeatureActive`): proceed only if `OTA_FEATURE_BUNDLE_DIFF` (env) **AND** `bundle-diff` ∈ `client_capabilities`. Otherwise return `updateInfo` as-is (classic). *No extra DB/R2 work happens when off.*
- **C3.** Resolve blobs: `findReleaseByPackageHash(deployment, H(v_n))` (source) and the target → their R2 `blobId`s. If the source isn't in the archive (e.g. a base bundle) ⇒ no diff, serve full.
- **C4.** **Patch resolution** (`resolvePatchNonBlocking`):
  - Compute cache key `patches/<H(v_n)>_<H(v_n+1)>`.
  - **Cache hit** → attach diff fields (go to C6).
  - **Cache miss** → return **full** now (non-blocking), and **schedule background generation** (deduped by `SingleFlight` so concurrent identical requests generate once).
- **C5.** **Background generation** (`resolvePatch` + `createCliDiffEngine`): fetch source & target bytes (`getObjectBytes`), run **`bsdiff`** to produce the patch, apply the **size-cap** (`shouldServeDiff` — skip if the patch isn't meaningfully smaller), then **cache** the patch to R2 (`putObjectBytes` → `patches/<src>_<tgt>`). The *next* request for this pair gets the diff.
- **C6.** Build the response: classic `updateInfo` **plus** `is_diff/diff_url/source_hash` (only on a cache hit). Record **metrics** (`DiffMetrics`: diff vs full served, bytes saved, hit-rate). Return snake_case JSON.

### Phase D — Client receives the answer
- **D1.** The acquisition SDK parses the response. **Patched** (`patches/code-push+4.2.2.patch`) so it **forwards** `is_diff/diff_url/source_hash` into the `remotePackage` (the stock SDK would drop them).
- **D2.** `checkForUpdate()` returns the `remotePackage` (now carrying `diffUrl`, `sourceHash`).

### Phase E — Client downloads & applies
- **E1.** `sync()` calls `remotePackage.download()`. `package-mixins.js` copies **all** package fields (incl. `diffUrl`/`sourceHash`) into `NativeCodePush.downloadUpdate(...)`.
- **E2.** **Client gate** (`diff-support.js shouldAttemptDiff`): attempt a diff only if opted in (`experimental.bundleDiff`) **and** `diffUrl` + `sourceHash` are present.
- **E3.** **Native applier** (`CodePushDiffPatcher`, Android/iOS — *integration pending, see §7*):
  - locate the on-device current bundle; confirm its hash == `sourceHash`,
  - download the **patch** from `diffUrl` (few KB),
  - `applyPatch(currentBundleBytes, patchBytes)` (bsdiff/bspatch / HDiffPatch `hpatchz`) → reconstructed target bytes,
  - **verify** reconstructed hash == `packageHash` (target) using existing `CodePushUpdateUtils`.
- **E4.** **Fallback ladder** — if *anything* fails (not opted in, no `diffUrl`, source mismatch, download error, patch error, **hash mismatch**) ⇒ download the **full bundle** (classic path). Never install unverified bytes.
- **E5.** `POST /report_status/download`.

### Phase F — Install & confirm
- **F1.** The reconstructed (or full) bundle is staged and installed per install mode; the app restarts onto it.
- **F2.** The app calls `notifyAppReady()` → cancels the rollback timer (unchanged safety net). If the new bundle crashes before this, the native layer auto-rolls-back.
- **F3.** `POST /report_status/deploy` (success/failure) → server increments metrics (active/installed; failed on rollback).

```mermaid
sequenceDiagram
    autonumber
    participant Dev as CLI (publish)
    participant SDK as Device SDK
    participant Nat as Native applier
    participant API as update_check
    participant R2 as R2 (bundles + patches)

    Dev->>R2: A2 upload full bundles v_n, v_n+1 (+ packageHash)
    SDK->>API: B3 GET update_check (package_hash=H(v_n), client_capabilities=bundle-diff)
    API->>API: C1 resolve target (H(v_n+1)) [classic]
    API->>API: C2 gate: server flag AND client capability
    API->>R2: C3/C5 (cache miss) read source+target bytes
    API->>API: C5 bsdiff → patch, size-cap
    API->>R2: C5 cache patch → patches/H(v_n)_H(v_n+1)
    API-->>SDK: C6 update_info { download_url (full), package_hash, [is_diff, diff_url, source_hash] }
    Note over SDK: D1 patched acquisition SDK forwards diff fields
    SDK->>Nat: E1 downloadUpdate(package incl. diffUrl/sourceHash)
    alt diff available + opted-in + source matches
        Nat->>R2: E3 download tiny patch (diff_url)
        Nat->>Nat: E3 apply patch → reconstruct target
        Nat->>Nat: E3 verify hash == package_hash
        alt verified
            Nat-->>SDK: reconstructed bundle
        else mismatch/any error
            Nat->>R2: E4 download FULL bundle (fallback)
        end
    else no diff
        Nat->>R2: E4 download FULL bundle (classic)
    end
    SDK->>API: E5 report_status/download
    SDK->>Nat: F1 install + restart
    SDK->>API: F3 report_status/deploy (after notifyAppReady)
```

## 5. Method & file reference (one table, both halves)

| Step | Concern | Method / file |
|------|---------|---------------|
| B2 | advertise capability | `client-capabilities.js :: appendClientCapabilities`, `request-fetch-adapter.js` |
| B3 | request schema | `packages/api/src/schemas/update-check.ts` (`client_capabilities`) |
| C2 | feature gate | `utils/codepush/capabilities.ts :: isFeatureActive / parseClientCapabilities`; `env.ts :: OTA_FEATURE_BUNDLE_DIFF` |
| C3 | source lookup | `internal/db/.../manager/codepush.ts :: findReleaseByPackageHash` |
| C4 | orchestration | `utils/codepush/diff-service.ts :: resolvePatchNonBlocking / resolvePatch / patchCacheKey` |
| C4 | dedupe | `utils/codepush/single-flight.ts :: SingleFlight` |
| C5 | byte I/O | `internal/aws/src/index.ts :: getObjectBytes / putObjectBytes` |
| C5 | diff engine | `utils/codepush/cli-diff-engine.ts :: createCliDiffEngine` (bsdiff; `OTA_BSDIFF_PATH`) |
| C5 | size-cap | `utils/codepush/diff-policy.ts :: shouldServeDiff` |
| C5 | cache + engine adapters | `utils/codepush/diff-adapters.ts :: createR2PatchCache / getDefaultDiffEngine / patchSingleFlight` |
| C6 | attach + wire | `utils/codepush/diff-attach.ts :: computeBundleDiffFields`; `routes/.../acquisition/update_check.route.ts` |
| C6 | metrics | `utils/codepush/diff-metrics.ts :: DiffMetrics` |
| D1 | forward fields | `patches/code-push+4.2.2.patch` |
| D2/E1 | check + download | `CodePush.js :: checkForUpdate`, `package-mixins.js :: remote.download` |
| E2 | client gate | `diff-support.js :: shouldAttemptDiff` |
| E3 | native apply + verify | `android/.../CodePushDiffPatcher.java`, `ios/CodePush/CodePushDiffPatcher.{h,m}`, `CodePushUpdateManager`, `CodePushUpdateUtils` |
| F2 | rollback safety | `notifyApplicationReady` (unchanged) |

## 6. Feature flags & safety summary

| Layer | Control | Default |
|-------|---------|---------|
| Server | `OTA_FEATURE_BUNDLE_DIFF` (env) | **off** |
| Per-request | client `client_capabilities` contains `bundle-diff` | **absent** |
| Client opt-in | `sync({ experimental: { bundleDiff: true } })` | **off** |
| Client capability published | `CLIENT_CAPABILITIES` includes `bundle-diff` | **empty** (until native applier verified) |

A diff is used only when **every** layer is on **and** a usable source + worthwhile patch exist. Any failure at any point ⇒ classic full bundle. Integrity is guaranteed by the **verify-before-install** hash check.

## 7. Current status (what's live vs pending)

- **Server:** complete + tested (real `bsdiff` engine, e2e integration proof, metrics, single-flight). PR `rently-com/react-native-ota-updater#29`.
- **Client plumbing:** complete (capability advertisement, response-field patch, opt-in gate). PR `prasad-rently/react-native-code-push#1`.
- **Pending (device-gated):** the **native applier** (Android #2, iOS #3) + go-live (parity, RenterApp staging, enable capability — #4). Until those land, `CLIENT_CAPABILITIES` stays empty, so the server never offers diffs and everything is classic. See `FEAT-2-NATIVE-INTEGRATION.md`.

> Because the capability is unpublished until native is verified, **turning on the server flag today changes nothing** — by design.
