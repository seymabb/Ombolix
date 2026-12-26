# Changelog

All notable changes to **Ombolix (UE 5.8 Engineering, Performance Auditing & Undo-Safe Automation Plugin)** are documented in this file.

---

## [v1.0.0-rc5] — 2026-12-26
### Added
- **Real GPU-Compressed VRAM Calculation (`OmbolixAssetAuditor`):** Replaced the fixed 4-byte RGBA fallback in headless/uncooked mode with real `CompressionSettings` & `EPixelFormat` BPP calculation (`BC1/BC4=0.5`, `BC3/BC5/BC6H/BC7=1.0`, `RGBA8=4.0`, `HDR FloatRGBA=8.0`, `HDR_F32=16.0` × `1.3333` mip-chain). Verified by new `Ombolix.AssetAuditor.CompressedVramEstimate` automation test.
- **Calibrated Two-Regime Exponential Health Score (`OmbolixBenchmarkTracker`):** Replaced linear clipping with a diminishing-returns per-category exponential curve (`MaxPenaltyPerCategory = 35`) so small scenes still feel Critical bugs immediately (`1` Crit -> `92/100`) while large AAA projects keep clear, non-zero separation between profiles. Verified by new `Ombolix.Scoring.CalibratedCurve` test (**`30 / 30`** `Ombolix.*` UE5 tests, `0 Failed`).
- **Full-Project Unlimited Scan Mode (`OmbolixAuditCommandlet`):** Added `-MaxAssets=0` (unlimited full `/Game` scan across AssetAuditor, BlueprintAnalyzer, PackagingAuditor, and ReferenceGraph) while keeping fast default caps when omitted.
- **Drop-In Studio CI/CD PR Regression Gate (`examples/ci/ombolix-pr-gate.yml`):** Ready-to-copy Windows self-hosted GitHub Actions workflow comparing `-MaxAssets=0` audits against `.ombolix/baseline.json` (fails PRs only on **new** regressions) and uploading `SARIF 2.1.0` to GitHub Code Scanning.

### Verified — Full-Project Epic `LyraStarterGame` (UE 5.8.4, `-MaxAssets=0`, Zero C++ Build)
- Scanned 100% of Lyra `/Game` (**`419`** assets, **`127`** Blueprints, Packaging, and **`2,840`** Reference Graph root packages) in **`~10–11s`**:
  - **`PC_AAA`:** `11.22s`, **`45 / 100`**, `96` findings (`7` Crit / `89` Warn), **`635.98 MB`** real GPU-compressed VRAM savings (`SARIF 51.8 KB`, `JUnit 33.6 KB`).
  - **`Mobile_VR`:** `10.38s`, **`31 / 100`**, `155` findings (`90` Crit / `65` Warn), **`849.99 MB`** real GPU-compressed VRAM savings (`SARIF 82.8 KB`, `JUnit 53.7 KB`).

---

## [v1.0.0-rc4] — 2026-12-26
### Changed
- **3-Tab Slate Workspace Overhaul (`SOmbolixPanel.h/.cpp`):** Replaced the single crowded top bar with a clean `SWidgetSwitcher` 3-tab layout separating **100% offline C++ tooling** from optional AI features:
  - **Tab 1 — `1. Denetim (Offline)`:** Platform profile selector (`Indie_Strict`, `PC_AAA`, `Mobile_VR`), prominent `Projeyi Tara (Offline Audit)` button, color-coded Health Score (`XX / 100`) + Critical/Warning/Info counters, clickable findings list (`Content Browser` focus + inline texture `Optimize Et (Ctrl+Z)`), and one-click `Rapor Disa Aktar (HTML / MD / SARIF)` exporting paths directly to the status bar.
  - **Tab 2 — `2. Onarim & Olcum (Offline)`:** Four single-`FScopedTransaction` (`Ctrl+Z` undoable) solver buttons (`BatchFixTextureMipmaps`, `OptimizeOverlappingMovableLights`, `FixComplexCollisionToDefault`, `DisableUnnecessaryStaticMeshTicks`) reporting exact fixed counts, plus `Anlik FPS / Darbogaz Olc` (`FOmbolixRuntimeProfiler`).
  - **Tab 3 — `3. AI & Vision`:** Live Backend status indicator, one-click `Backend Baslat / Yeniden Baslat`, `GET /api/v1/budget` daily spend display, explicit offline banner when backend is stopped, chat, Viewport Vision, and `<OMBOLIX_ACTION>` Apply/Reject card.

### Fixed
- **Backend Discovery & Clean Process Teardown (`OmbolixBackendManager.h/.cpp`, `Ombolix.cpp`):** Added `std::filesystem::weakly_canonical` resolution so NTFS junction/symlink plugin installs locate sibling `OmbolixBackend`, automatic local `.venv` Python detection, explicit `LastErrorMessage` surfaced in the UI, and `FCoreDelegates::OnPreExit` + `ShutdownModule()` cleanup calling `TerminateProc(..., true)`.

### Documentation
- **`docs/MEGAGRANTS_APPLICATION_PACK.md`:** Finalized live GitHub repository & `v1.0.0-rc4` release URLs, added *"Why Not Built-In UE5 Tools?"* comparison table (`Unreal Insights`, `Size Map`, `Data Validation` vs Ombolix), and added *"Explicit v1.0 Non-Goals & v2.0 Roadmap"* (Blender `bpy` LOD/Decimate/Collision bridge).

---

## [v1.0.0-rc3] — 2026-12-26
### Fixed
- **Clean-Room Packaging (`Ombolix/Config/FilterPlugin.ini` + `scripts/build_release.ps1`):** Added `/Config/OmbolixRules.default.json` and `/Config/Profiles/...` to `FilterPlugin.ini` so `RunUAT.bat BuildPlugin` natively bundles all JSON rule profiles, and added an automated release integrity gate verifying DLL + all 4 config JSONs before zipping. Verified via zero-compile clean-room Blueprint-only UE 5.8 project install (`ExitCode=0`, `0` profile warnings).
- **Backend Chaos & Security Hardening (`OmbolixBackend/budget_guard.py`, `main.py`):**
  - Fixed `HTTP 500` crash on wrong-typed/corrupted `daily_ledger.json` (`_load_ledger` strict type/NaN guard).
  - Added `sanitize_error_text()` to redact API keys (`[REDACTED_KEY]`) and strip tracebacks from `HTTP 503` responses.
  - Added strict Base64 `@field_validator` on `ChatRequest.viewport_image_base64` (`HTTP 422` on malformed or `> 2MB` input).
  - Hardened `extract_proposed_action()` to strip malformed or unclosed `<OMBOLIX_ACTION>` blocks cleanly.

### Added
- **6-Scenario Backend Chaos Suite (`OmbolixBackend/tests/test_resilience.py`):** Expanded offline backend test suite to **`26 / 26` Passed**.
- **Studio & MegaGrants Documentation Pack (`docs/`):** Added `docs/ARCHITECTURE.md`, `docs/CI_CD_INTEGRATION.md` (GitHub Actions SARIF, GitLab JUnit, Jenkins), `docs/CUSTOM_RULES_GUIDE.md`, `docs/MEGAGRANTS_APPLICATION_PACK.md`, and `docs/DEMO_VIDEO_SCRIPT.md`, all bundled into the release `.zip`.

---

## [v1.0.0-rc2] — 2026-12-26
### Added
- **Built-in Platform Rule Profiles (`Ombolix/Config/Profiles/`):** `PC_AAA.json`, `Mobile_VR.json`, `Indie_Strict.json` + `FOmbolixRulesConfig::LoadProfile()` + `-Profile=<Name>` flag in `UOmbolixAuditCommandlet`.
- **Full Packaging Positive Stress Tests (`28/28 Ombolix.*`):** Added `Ombolix.Rules.BuiltInProfiles`, `Ombolix.Stress.RedirectorDetection`, and `Ombolix.Stress.LargeAudioStreamingWarning`.
- **Automated Release Packager (`scripts/build_release.ps1`):** Assembles `Saved/Releases/Ombolix_v1.0.0-rc2_UE5.8_Win64.zip` + `.sha256` with automated `.env` and secret-key leak blocking.
- **Hardened GitHub Actions CI (`.github/workflows/ci.yml`):** Added `Ombolix.uplugin` + `Ombolix/Config/**/*.json` JSON validation and secret leak scan.

### Fixed
- **`OmbolixPackagingAuditor::AuditSoundWaveObject`:** Replaced `USoundWave::GetResourceSizeBytes()` with `RawPCMDataSize` + package disk size lookup to prevent synchronous BINKA DDC cooking during audits.

### Verified
- `52` headless UE 5.8.4 tests (`28/28` `Ombolix.*` `Success`, `0 Failed`), `20/20` `pytest`, live `-Profile=Mobile_VR` (`5/100`) vs default (`82/100`), `RunUAT.bat BuildPlugin` (`ExitCode=0`), release `.zip` (`17,422,591 B`, `SECRET_SCAN_CLEAN=True`).

---

## [v1.0.0-rc1] — 2026-12-26 (`809305c`)
- **Studio Rules Engine (`FOmbolixRulesConfig` + `Config/OmbolixRules.default.json`):** Customizable thresholds with `-RulesFile=<path>` and field-level safe JSON fallback.
- **Physics, Audio & Packaging Auditor (`FOmbolixPackagingAuditor`):** Chaos Physics `CTF_UseComplexAsSimple` (`Critical`) + `FixComplexCollisionToDefault` (single `FScopedTransaction`, real `UndoTransaction` verified), `UObjectRedirector` (`Warning`), non-streaming `USoundWave` (`Warning`).
- **Industry-Standard CI Exports (`FOmbolixReportExporter`):** `SARIF 2.1.0` (`ombolix_ci_report.sarif`) + `JUnit XML` (`ombolix_ci_report.junit.xml`).

---

## [v0.9.0] — 2026-12-26 (`72c9320`)
- **Real-Time Frame-Time Telemetry (`FOmbolixRuntimeProfiler`):** `CaptureCurrentFrameSample`, `AnalyzeSamples` (`AvgFps`, `P95FrameMs`, `>16.67ms` `SpikeCount`, `BottleneckType`), AI & report integration.
- **Auto-Fix Solvers (`FScopedTransaction`):** `BatchFixTextureMipmaps`, `OptimizeOverlappingMovableLights`, and `fix_overlapping_lights` action (8 total actions, real `UndoTransaction` verified).
- **API Budget Shield (`OmbolixBackend/budget_guard.py`):** Daily USD budget tracking (`GET /api/v1/budget`) with automatic fallback to free `gemini`/`ollama` on overrun or paid-provider error.
- **Scale Stress Proof:** `1,000`-finding scoring + JSON summary completed in `0.163 ms`.

---

## [v0.8.2] — 2026-12-26 (`a736031`)
- **Red-Team Hardening & Live E2E:** Hardened `OmbolixHttpClient.cpp` callbacks with `IsInGameThread()` / `AsyncTask`, verified real `GEditor->UndoTransaction` on transient textures, verified positive `Event Tick -> DynamicCast/GetAllActorsOfClass` `Critical` detection, verified live `uvicorn` + Gemini Vision `HTTP 200` E2E, and proved `-MaxAllowedWarnings=0` CI `ExitCode=1`.

---

## [v0.8.1] — 2026-12-26 (`258a488`)
- **Calibrated UE5 Scoring:** Raised Reference Graph thresholds (`>= 250 MB` / `>= 150` refs `Critical`, `>= 100 MB` / `>= 80` refs `Warning`), added `35`-point per-category penalty cap in `FOmbolixBenchmarkTracker`, and added `Ombolix.Audit.LevelAuditorShadowOverlap`.

---

## [v0.8.0] — 2026-12-26 (`a38b4fd`)
- **Level Auditor, Health Score & CI/CD Commandlet:** Added `FOmbolixLevelAuditor` (VSM shadow overlap + static mesh tick detection/fix), `FOmbolixBenchmarkTracker` (`0–100` score + `baseline.json` delta), and `UOmbolixAuditCommandlet` (`-run=OmbolixAudit`).

---

## [v0.7.0] — 2026-12-26 (`3318350`)
- **Multimodal Viewport Vision, Reference Memory Graph & Batch Auto-Repair:** Added `FOmbolixViewportCapture` (`ImageWrapper` JPEG Base64 `<= 2MB`), `FOmbolixReferenceGraph` (cycle-safe BFS transitive disk weight), `BatchOptimizeTextures`, `EnableNaniteForStaticMesh`, and `organize_scene_outliner`.

---

## [v0.6.0] — 2026-12-26 (`8ce5de8`)
- **Initial Sealed Baseline (Phases 0–6):** Core UE 5.8.4 C++20 plugin (`UOmbolixSettings`, `FOmbolixBackendManager`, `FOmbolixHttpClient`, `FOmbolixActionExecutor`, `FOmbolixAssetAuditor`, `FOmbolixBlueprintAnalyzer`, `FOmbolixReferenceGuard`, `FOmbolixReportExporter`, `SOmbolixPanel`), multi-provider `OmbolixBackend`, MIT `LICENSE`, `README.md`, `MEGAGRANTS_PITCH.md`, and offline `pytest` CI.
