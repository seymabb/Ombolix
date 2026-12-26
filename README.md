# Ombolix — Engineering, Performance Auditing & Undo-Safe Automation for Unreal Engine 5.8

[![Ombolix Backend CI](https://github.com/seymabb/Ombolix/actions/workflows/ci.yml/badge.svg)](https://github.com/seymabb/Ombolix/actions/workflows/ci.yml)
[![Latest Release](https://img.shields.io/github/v/release/seymabb/Ombolix?label=Latest%20Release&color=00E5FF)](https://github.com/seymabb/Ombolix/releases/latest)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8.4-0E1128.svg)](#verified-engineering-evidence)
[![UE5 Tests](https://img.shields.io/badge/UE5%20Tests-30%2F30%20Ombolix.*-22C55E.svg)](#verified-engineering-evidence)

**Ombolix is not another generic chatbot sidebar.** It is an open-source (MIT) **Unreal Engine 5.8 C++20 Editor plugin** paired with a zero-terminal, multi-provider **FastAPI router** that performs deep **VRAM/Texture, StaticMesh LOD, Material shader, Level Lighting/Tick, Transitive Reference Memory Graph, and Blueprint `UEdGraph` performance audits** — plus **multimodal Viewport Vision**, **0–100 Health Score benchmarking**, **headless CI/CD Commandlet reporting**, and **human-approved, single-`Ctrl+Z` (`FScopedTransaction`) scene & asset optimizations** directly inside the Editor.

---

## Core Engineering Capabilities

- **Real Asset & Shader Auditing (`FOmbolixAssetAuditor`)**
  - Time-sliced (`FTSTicker`) GameThread scanning — never freezes the Editor on large `/Game` directories.
  - Detects oversized `UTexture2D` assets (`>= 2048px` / `>= 4096px`), world textures with `TMGS_NoMipmaps`, high-triangle (`> 25,000` tris) single-LOD non-Nanite `UStaticMesh` assets, high-expression (`> 80` expressions / `>= 12` `TextureSample`) `UMaterial` graphs, and `BLEND_Translucent + TwoSided` overdraw risks.
  - **Safe One-Click & Batch Optimization (`Ctrl+Z`):** `OptimizeTextureMaxSize`, `BatchOptimizeTextures` (all targets in one `FScopedTransaction`), `BatchFixTextureMipmaps` (`TMGS_NoMipmaps -> TMGS_FromTextureGroup`), and `EnableNaniteForStaticMesh` preserve `LODGroup` and report before/after estimated VRAM savings in MB.
- **Real-Time Frame-Time Telemetry (`FOmbolixRuntimeProfiler`)**
  - Captures live `FStatUnitData` / frame delta metrics safely (`FrameTimeMs`, `GameThreadMs`, `RenderThreadMs`, `GpuTimeMs`, `TexturePoolMB`), computes `AvgFps`, `P95FrameMs`, `> 16.67ms` spike counts, and dominant bottleneck (`Balanced | CPU-GameThread | CPU-RenderThread | GPU`), and injects telemetry into AI context and `.md`/`.html` reports.
- **Level Lighting & Tick Bottleneck Auditor & Solvers (`FOmbolixLevelAuditor`)**
  - Detects overlapping `Movable` shadow-casting `UPointLightComponent`/`USpotLightComponent` clusters (`>= 3` overlapping radii -> VSM/Shadow cost) and unnecessary `PrimaryActorTick.bCanEverTick` on `AStaticMeshActor` instances.
  - `DisableUnnecessaryStaticMeshTicks` and `OptimizeOverlappingMovableLights` resolve both bottlenecks inside a single `FScopedTransaction` (`Ctrl+Z` undoable).
- **Deep Transitive Reference Memory Graph (`FOmbolixReferenceGraph`)**
  - Cycle-safe BFS over `IAssetRegistry` hard dependencies under `/Game`, computing transitive reference count, deepest chain (`BP_X -> M_Y -> T_Z`), and estimated disk weight (MB) with calibrated UE5 thresholds (`>= 250 MB` / `>= 150` refs `Critical`, `>= 100 MB` / `>= 80` refs `Warning`).
- **Multimodal Viewport Vision (`FOmbolixViewportCapture`)**
  - Captures the active Level Editor viewport (`<= 1024px` JPEG Base64, `<= 2MB` cap) and sends it alongside scene context to multimodal providers (`GeminiProvider`) with graceful text fallback for text-only providers.
- **Blueprint `UEdGraph` Deep Performance Analyzer (`FOmbolixBlueprintAnalyzer`)**
  - Traverses `UbergraphPages` and `FunctionGraphs` via `exec`-pin BFS from `Event Tick` (`ReceiveTick`).
  - Flags `UK2Node_DynamicCast` (`Cast To ...`) and `GetAllActorsOfClass` / `GetAllActorsWithTag` inside Tick chains as **Critical**, and high-complexity / Hard-Reference Cast clusters (`>= 150` nodes or `>= 5` DynamicCasts) as **Warning**.
- **Undo-Safe Autonomous Scene Actions (`FOmbolixActionExecutor`)**
  - Strict GameThread enforcement, JSON schema & bounds validation (`duplicate_selected_actors` capped at `1..20`), and mandatory `FScopedTransaction` + `Modify()` across 8 actions: `get_scene_summary`, `spawn_actor`, `transform_selected_actors`, `set_light_properties`, `rename_selected_actors`, `duplicate_selected_actors`, `organize_scene_outliner`, and `fix_overlapping_lights`.
  - **Human-in-the-loop by design:** AI-proposed actions appear as an explicit **Apply (`Ctrl+Z` Undoable) / Reject** card in `SOmbolixPanel`. Nothing mutates the scene without explicit user approval.
- **Configurable Studio Rules Engine (`FOmbolixRulesConfig`) & Physics/Audio/Packaging Auditor (`FOmbolixPackagingAuditor`)**
  - Studio-customizable thresholds via `OmbolixRules.json` (template at `Ombolix/Config/OmbolixRules.default.json`) or `-RulesFile=<path>` in CI, with field-level safe fallback on missing/malformed JSON.
  - Detects high-poly `CTF_UseComplexAsSimple` Chaos Physics bottlenecks (`Critical`, with single-`FScopedTransaction` `FixComplexCollisionToDefault`), unfixed `UObjectRedirector` leftovers (`Warning`), and large non-streaming `USoundWave` RAM hogs (`Warning`).
- **Health Score Benchmark & Industry-Standard CI/CD Commandlet (`UOmbolixAuditCommandlet`)**
  - `FOmbolixBenchmarkTracker` computes a calibrated **0–100 Project Health Score** (with a `35`-point max penalty cap per category) and compares against `baseline.json` for Before/After Delta tables in `.md` and `.html` reports.
  - Emits **SARIF 2.1.0** (`ombolix_ci_report.sarif`, GitHub Code Scanning ready) and **JUnit XML** (`ombolix_ci_report.junit.xml`, Jenkins/GitLab/GitHub Actions ready) alongside `.json`, `.md`, and `.html`:
    `UnrealEditor-Cmd.exe "<Project>.uproject" -run=OmbolixAudit -OutputDir="<Dir>" [-RulesFile="<Rules>.json"] [-FailOnCritical] [-MaxAllowedWarnings=N]`
- **Zero-Terminal Local Backend & Multi-Provider Router**
  - `FOmbolixBackendManager` checks `/health` on Editor startup, silently launches hidden `uvicorn` if configured (`Project Settings -> Plugins -> Ombolix`), and cleanly terminates only its owned process on `ShutdownModule`.
  - **Plug-and-Play Multi-Provider Router + Daily API Budget Shield (`OmbolixBackend`):** Supports `Gemini` (active default + Vision), `Claude (Anthropic)`, `DeepSeek`, `OpenAI`, and local `Ollama` via `.env` keys; `BudgetGuard` (`OMBOLIX_DAILY_BUDGET_USD`, default `$2.00`, `GET /api/v1/budget`) automatically falls back to free `gemini`/`ollama` when daily spend is exceeded or a paid provider fails.

---

## System Architecture

```mermaid
flowchart LR
    Panel["SOmbolixPanel (Slate UI)"] --> Auditor["FOmbolixAssetAuditor & FOmbolixBlueprintAnalyzer (FTSTicker)"]
    Panel --> Executor["FOmbolixActionExecutor (FScopedTransaction / Ctrl+Z)"]
    Panel --> Exporter["FOmbolixReportExporter (.md / .html)"]
    Panel --> HttpClient["FOmbolixHttpClient (TWeakPtr + GameThread)"]
    Module["FOmbolixModule"] --> BackendMgr["FOmbolixBackendManager (Auto-Start / Health)"]
    HttpClient -->|"POST /api/v1/chat + Audit/Scene Context"| Router["OmbolixBackend (FastAPI + Pydantic)"]
    BackendMgr -->|"GET /health"| Router
    Router --> Providers["Providers: Gemini / Claude / DeepSeek / OpenAI / Ollama"]
```

---

## Verified Engineering Evidence

All checks below were executed directly on **Unreal Engine 5.8.4** (`MSVC 14.52.37025`, Windows 11 x64):

| Verification Gate | Command / Scope | Result |
| :--- | :--- | :--- |
| **Headless UE 5.8.4 Automation Suite** | `UnrealEditor-Cmd.exe ... -ExecCmds="Automation RunTests Ombolix;Quit" -NullRHI` | **`54` Tests (`30 / 30` `Ombolix.*` `Success`), `0` Failed** (`ExitCode=0`), incl. `CompressedVramEstimate` (`BC1/BC7/RGBA8/HDR`) & `CalibratedCurve` |
| **Live Headless CI/CD Commandlet & Profiles** | `UnrealEditor-Cmd.exe ... -run=OmbolixAudit [-Profile=PC_AAA \| Mobile_VR] [-MaxAssets=0] [-FailOnCritical \| -MaxAllowedWarnings=0]` | Full-project (`-MaxAssets=0`) + calibrated diminishing-returns scoring, **SARIF 2.1.0**, **JUnit XML**, and PR regression template ([`examples/ci/ombolix-pr-gate.yml`](examples/ci/ombolix-pr-gate.yml)) |
| **Standalone Packaging & Release Zip** | `RunUAT.bat BuildPlugin -TargetPlatforms=Win64 -Rocket` + `scripts/build_release.ps1` | **`BUILD SUCCESSFUL`** (`ExitCode=0`) + clean `.zip` + `.sha256` (`SECRET_SCAN_CLEAN=True`) |
| **Red-Team Positive Detection, Real Undo & Scale Proofs** | `TextureOptimizeAndUndo`, `MipmapFixAndUndo`, `OverlappingLightsFixAndUndo`, `ComplexCollisionFixAndUndo`, `CompressedVramEstimate`, `CalibratedCurve`, `ScalePerformance` (`1,000` findings) | **Real `GEditor->UndoTransaction` verified** across Textures, Mipmaps, Lights & Chaos Physics Collisions; `1,000`-finding scoring + JSON in **`0.163 ms`** |
| **Offline Backend, Chaos & Budget Shield Suite** | `python -m pytest -v tests/` (API, BudgetGuard, Vision + 6 chaos/resilience scenarios) | **`26 / 26` Passed** (`1.09s`, `ExitCode=0`, GitHub Actions CI green) |
| **Real AAA Full-Scan Benchmark (`LyraStarterGame`, UE 5.8.4)** | Drop-in precompiled plugin into Epic's `LyraStarterGame` (zero C++ build) -> `-run=OmbolixAudit -MaxAssets=0 -Profile=PC_AAA` & `-Profile=Mobile_VR` (`-NullRHI`) | **Full `/Game` (`419` assets, `127` Blueprints, `2,840` root packages):** **`PC_AAA`: `11.22s`, `45 / 100`, `96` findings (`7` Crit / `89` Warn), `635.98 MB` real GPU-compressed VRAM savings** · **`Mobile_VR`: `10.38s`, `31 / 100`, `155` findings (`90` Crit / `65` Warn), `849.99 MB` real GPU-compressed VRAM savings** (caught `8192×8192` `SmokeSwirl_3_Flipbook_CHANNELPACK` `85.33 MB`, `T_FootStep_Decal` HDR `85.33 MB`, `B_CharacterSelection` `512.13 MB` Depth-6 chain, `M_MannequinSmear` `270` expr, `2× TMGS_NoMipmaps`, `2× UObjectRedirector`) |

---

## Quick Start

### 1. Set Up the Backend (10 Seconds on Windows)
```bat
cd OmbolixBackend
setup_backend.bat
```
Edit `OmbolixBackend/.env` and add at least one provider key (keys are sent strictly via HTTP headers, never URL query strings):
```env
GEMINI_API_KEY=your_gemini_api_key
# Optional plug-and-play providers:
ANTHROPIC_API_KEY=
DEEPSEEK_API_KEY=
OPENAI_API_KEY=
OLLAMA_BASE_URL=
```

### 2. Install the UE 5.8 Plugin
- Copy `Ombolix/` (or create an NTFS Junction) into `<YourProject>/Plugins/Ombolix`.
- Build your Editor target or package standalone with:
```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildPlugin `
  -Plugin="C:\Path\To\Ombolix\Ombolix.uplugin" `
  -Package="C:\Path\To\Output\OmbolixPackage" `
  -TargetPlatforms=Win64 -Rocket
```
- Open **Project Settings -> Plugins -> Ombolix** to configure `BackendBaseUrl`, `bAutoStartBackend`, `PreferredProvider`, `RoutingPolicy`, and `HardReferenceThreshold`.
- Open **Window -> Ombolix AI Workspace** inside Unreal Editor.

---

## Documentation

- [**System Architecture (`docs/ARCHITECTURE.md`)**](docs/ARCHITECTURE.md) — Two-layer design (Zero-AI UE 5.8 C++ Engine vs. Optional Multimodal AI & Undo-Safe Action Layer) and security/privacy guarantees.
- [**Studio CI/CD Integration (`docs/CI_CD_INTEGRATION.md`)**](docs/CI_CD_INTEGRATION.md) — `UOmbolixAuditCommandlet` CLI flags, exit codes, SARIF/JUnit artifacts, and copy-paste pipelines for GitHub Actions, GitLab CI, and Jenkins.
- [**Drop-In PR Regression Gate Workflow (`examples/ci/ombolix-pr-gate.yml`)**](examples/ci/ombolix-pr-gate.yml) — Ready-to-copy GitHub Actions workflow comparing full-scan `-MaxAssets=0` audits against `.ombolix/baseline.json` (blocks PRs only on **new** regressions) and uploading `SARIF 2.1.0` annotations to GitHub Code Scanning.
- [**Custom Rules & Profiles Guide (`docs/CUSTOM_RULES_GUIDE.md`)**](docs/CUSTOM_RULES_GUIDE.md) — Complete JSON schema, side-by-side comparison of `Mobile_VR`, `Indie_Strict`, and `PC_AAA`, and `-RulesFile` override workflow.
- [**Epic MegaGrants Application Pack (`docs/MEGAGRANTS_APPLICATION_PACK.md`)**](docs/MEGAGRANTS_APPLICATION_PACK.md) — 100/300-word pitches, verified engineering proof table, `$20,000` milestone budget, and pre-submission checklist.
- [**180-Second Demo Video Script (`docs/DEMO_VIDEO_SCRIPT.md`)**](docs/DEMO_VIDEO_SCRIPT.md) — Shot-by-shot 3-minute recording flow covering offline auditing, `Ctrl+Z` solvers, CI/CD profiles, and optional Vision.
- [**Changelog (`CHANGELOG.md`)**](CHANGELOG.md) — Sealed release history and verified benchmarks.

---

## Türkçe Özet

**Ombolix**, sıradan bir sohbet eklentisi değil; **Unreal Engine 5.8** için geliştirilmiş, açık kaynaklı (MIT) bir **C++20 performans denetim ve güvenli (`FScopedTransaction` / tek `Ctrl+Z`) otomasyon çalışma alanıdır**:
- **Gerçek Denetimler:** `/Game` altındaki `UTexture2D` (VRAM/Mipmap), `UStaticMesh` (LOD/Nanite), `UMaterial` (shader ifade/overdraw) ve `UBlueprint` (`UEdGraph` `Event Tick` zinciri + Cast karmaşıklığı) analizlerini editörü dondurmadan (`FTSTicker`) yapar.
- **Tek Tıkla Geri Alınabilir Müdahale:** Tüm sahne ve doku optimizasyonları `FScopedTransaction` + `Modify()` ile sarılıdır; yapay zekânın önerdiği aksiyonlar kullanıcı onayı olmadan asla uygulanmaz.
- **Sıfır Terminal & Tak-Çalıştır Çoklu Model:** `FOmbolixBackendManager` arka ucu otomatik başlatır; `Gemini`, `Claude`, `DeepSeek`, `OpenAI` ve yerel `Ollama` `.env` anahtarı girildiği anda devreye girer.
- **Doğrulanmış Kalite (`v1.0.0-rc4+`):** `30/30` headless UE 5.8.4 `Ombolix.*` testi (`0 Failed`, gerçek GPU sıkıştırılmış BPP VRAM + kalibre üstel skor eğrisi + 4 gerçek `UndoTransaction` çözücüsü + `0.163 ms` 1.000 bulgu ölçek testi), Epic **Lyra Starter Game** tam proje (`-MaxAssets=0`, `419` asset + `127` Blueprint + `2,840` kök paket) AAA denetimi (`PC_AAA`: `11.22s`, `45/100`, `96` bulgu, `635.98 MB` gerçek GPU VRAM tasarrufu; `Mobile_VR`: `10.38s`, `31/100`, `155` bulgu, `849.99 MB`), tak-çalıştır PR regresyon kapısı (`examples/ci/ombolix-pr-gate.yml`), canlı `-run=OmbolixAudit` (**SARIF 2.1.0** + **JUnit XML**), `26/26` `pytest` (GitHub Actions CI yeşil) ve `RunUAT.bat BuildPlugin`.

---

## License

Released under the [MIT License](LICENSE) — © 2026 Omer Bolat (OMBOLIX Technologies).
