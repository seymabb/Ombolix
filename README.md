# Ombolix — Engineering, Performance Auditing & Undo-Safe Automation for Unreal Engine 5.8

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8.4-0E1128.svg)](#verified-engineering-evidence)
[![UE5 Tests](https://img.shields.io/badge/UE5%20Tests-15%2F15%20Ombolix.*-00E5FF.svg)](#verified-engineering-evidence)
[![Backend CI](https://img.shields.io/badge/Backend%20Tests-17%2F17%20pytest-22C55E.svg)](.github/workflows/ci.yml)

**Ombolix is not another generic chatbot sidebar.** It is an open-source (MIT) **Unreal Engine 5.8 C++20 Editor plugin** paired with a zero-terminal, multi-provider **FastAPI router** that performs deep **VRAM/Texture, StaticMesh LOD, Material shader, Level Lighting/Tick, Transitive Reference Memory Graph, and Blueprint `UEdGraph` performance audits** — plus **multimodal Viewport Vision**, **0–100 Health Score benchmarking**, **headless CI/CD Commandlet reporting**, and **human-approved, single-`Ctrl+Z` (`FScopedTransaction`) scene & asset optimizations** directly inside the Editor.

---

## Core Engineering Capabilities

- **Real Asset & Shader Auditing (`FOmbolixAssetAuditor`)**
  - Time-sliced (`FTSTicker`) GameThread scanning — never freezes the Editor on large `/Game` directories.
  - Detects oversized `UTexture2D` assets (`>= 2048px` / `>= 4096px`), world textures with `TMGS_NoMipmaps`, high-triangle (`> 25,000` tris) single-LOD non-Nanite `UStaticMesh` assets, high-expression (`> 80` expressions / `>= 12` `TextureSample`) `UMaterial` graphs, and `BLEND_Translucent + TwoSided` overdraw risks.
  - **Safe One-Click & Batch Optimization (`Ctrl+Z`):** `OptimizeTextureMaxSize`, `BatchOptimizeTextures` (all targets in one `FScopedTransaction`), and `EnableNaniteForStaticMesh` preserve `LODGroup` and report before/after estimated VRAM savings in MB.
- **Level Lighting & Tick Bottleneck Auditor (`FOmbolixLevelAuditor`)**
  - Detects overlapping `Movable` shadow-casting `UPointLightComponent`/`USpotLightComponent` clusters (`>= 3` overlapping radii -> VSM/Shadow cost) and unnecessary `PrimaryActorTick.bCanEverTick` on `AStaticMeshActor` instances.
  - `DisableUnnecessaryStaticMeshTicks` disables unnecessary static ticks inside a single `FScopedTransaction`.
- **Deep Transitive Reference Memory Graph (`FOmbolixReferenceGraph`)**
  - Cycle-safe BFS over `IAssetRegistry` hard dependencies under `/Game`, computing transitive reference count, deepest chain (`BP_X -> M_Y -> T_Z`), and estimated disk weight (MB) with calibrated UE5 thresholds (`>= 250 MB` / `>= 150` refs `Critical`, `>= 100 MB` / `>= 80` refs `Warning`).
- **Multimodal Viewport Vision (`FOmbolixViewportCapture`)**
  - Captures the active Level Editor viewport (`<= 1024px` JPEG Base64, `<= 2MB` cap) and sends it alongside scene context to multimodal providers (`GeminiProvider`) with graceful text fallback for text-only providers.
- **Blueprint `UEdGraph` Deep Performance Analyzer (`FOmbolixBlueprintAnalyzer`)**
  - Traverses `UbergraphPages` and `FunctionGraphs` via `exec`-pin BFS from `Event Tick` (`ReceiveTick`).
  - Flags `UK2Node_DynamicCast` (`Cast To ...`) and `GetAllActorsOfClass` / `GetAllActorsWithTag` inside Tick chains as **Critical**, and high-complexity / Hard-Reference Cast clusters (`>= 150` nodes or `>= 5` DynamicCasts) as **Warning**.
- **Undo-Safe Autonomous Scene Actions (`FOmbolixActionExecutor`)**
  - Strict GameThread enforcement, JSON schema & bounds validation (`duplicate_selected_actors` capped at `1..20`), and mandatory `FScopedTransaction` + `Modify()` across 7 actions: `get_scene_summary`, `spawn_actor`, `transform_selected_actors`, `set_light_properties`, `rename_selected_actors`, `duplicate_selected_actors`, and `organize_scene_outliner`.
  - **Human-in-the-loop by design:** AI-proposed actions appear as an explicit **Apply (`Ctrl+Z` Undoable) / Reject** card in `SOmbolixPanel`. Nothing mutates the scene without explicit user approval.
- **Health Score Benchmark & Headless Studio CI/CD Commandlet (`UOmbolixAuditCommandlet`)**
  - `FOmbolixBenchmarkTracker` computes a calibrated **0–100 Project Health Score** (with a `35`-point max penalty cap per category) and compares against `baseline.json` for Before/After Delta tables in `.md` and `.html` reports.
  - Run nightly studio CI audits without opening the Editor:
    `UnrealEditor-Cmd.exe "<Project>.uproject" -run=OmbolixAudit -OutputDir="<Dir>" [-FailOnCritical]`
- **Zero-Terminal Local Backend & Multi-Provider Router**
  - `FOmbolixBackendManager` checks `/health` on Editor startup, silently launches hidden `uvicorn` if configured (`Project Settings -> Plugins -> Ombolix`), and cleanly terminates only its owned process on `ShutdownModule`.
  - **Plug-and-Play Multi-Provider Router (`OmbolixBackend`):** Supports `Gemini` (active default + Vision), `Claude (Anthropic)`, `DeepSeek`, `OpenAI`, and local `Ollama` via `.env` keys — unconfigured providers gracefully report `configured: false` at `GET /api/v1/providers`.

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
| **Headless UE 5.8.4 Automation Suite** | `UnrealEditor-Cmd.exe ... -ExecCmds="Automation RunTests Ombolix;Quit" -NullRHI` | **`39` Tests (`15 / 15` `Ombolix.*` `Success`), `0` Failed** (`ExitCode=0`) |
| **Live Headless CI/CD Commandlet** | `UnrealEditor-Cmd.exe ... -run=OmbolixAudit -OutputDir="..." -FailOnCritical -NullRHI` | **`ExitCode=0`** — `OMBOLIX_DarkFantasy_Demo` calibrated score **`82 / 100`** (`0` Critical, `6` Warning, `10` Info) + `.json`/`.md`/`.html`/`baseline.json` |
| **Standalone Plugin Packaging (IWYU)** | `RunUAT.bat BuildPlugin -Plugin="...\Ombolix.uplugin" -TargetPlatforms=Win64 -Rocket` | **`BUILD SUCCESSFUL`** (`ExitCode=0`, `22/22` actions, `0` plugin C++ warnings/errors) |
| **Synthetic 4K VRAM & Shadow Overlap Proofs** | `SyntheticTextureOptimize` (`4096 -> 1024px`) + `LevelAuditorShadowOverlap` (`4` Movable lights) + `ScoreAndDelta` | **`80.00 MB`** VRAM savings, **`4/4`** shadow overlap lights caught, per-category cap (`35` max) verified |
| **Real Project Audit (`OMBOLIX_DarkFantasy_Demo`)** | Headless `/Game` Blueprint, Material & Reference Graph scan | `3` Blueprint Complexity warnings (`BP_CombatCharacter`: 370 nodes), `3` Material warnings (`M_GradientGlow`, `M_SimpleGlow`, `M_PrototypeGrid`), top heavy chain `BP_Combat_EnemySpawner` (`70` transitive refs, `57.21 MB`) |
| **Offline Backend Test Suite** | `python -m pytest -v tests/` (zero external API calls, includes multimodal Vision & 7 actions) | **`17 / 17` Passed** (`0.72s`, `ExitCode=0`) |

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

## Türkçe Özet

**Ombolix**, sıradan bir sohbet eklentisi değil; **Unreal Engine 5.8** için geliştirilmiş, açık kaynaklı (MIT) bir **C++20 performans denetim ve güvenli (`FScopedTransaction` / tek `Ctrl+Z`) otomasyon çalışma alanıdır**:
- **Gerçek Denetimler:** `/Game` altındaki `UTexture2D` (VRAM/Mipmap), `UStaticMesh` (LOD/Nanite), `UMaterial` (shader ifade/overdraw) ve `UBlueprint` (`UEdGraph` `Event Tick` zinciri + Cast karmaşıklığı) analizlerini editörü dondurmadan (`FTSTicker`) yapar.
- **Tek Tıkla Geri Alınabilir Müdahale:** Tüm sahne ve doku optimizasyonları `FScopedTransaction` + `Modify()` ile sarılıdır; yapay zekânın önerdiği aksiyonlar kullanıcı onayı olmadan asla uygulanmaz.
- **Sıfır Terminal & Tak-Çalıştır Çoklu Model:** `FOmbolixBackendManager` arka ucu otomatik başlatır; `Gemini`, `Claude`, `DeepSeek`, `OpenAI` ve yerel `Ollama` `.env` anahtarı girildiği anda devreye girer.
- **Doğrulanmış Kalite (`v0.8.1`):** `15/15` headless UE 5.8.4 `Ombolix.*` testi (`0 Failed`), canlı `-run=OmbolixAudit -FailOnCritical` CI/CD Commandlet (`82/100` kalibre skor, `ExitCode=0`), `17/17` çevrimdışı `pytest` testi ve `RunUAT.bat BuildPlugin` bağımsız paketleme (`ExitCode=0`).

---

## License

Released under the [MIT License](LICENSE) — © 2026 Omer Bolat (OMBOLIX Technologies).
