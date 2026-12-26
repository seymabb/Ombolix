# Ombolix — Engineering, Performance Auditing & Undo-Safe Automation for Unreal Engine 5.8

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8.4-0E1128.svg)](#verified-engineering-evidence)
[![Backend CI](https://img.shields.io/badge/Backend%20Tests-15%2F15%20pytest-22C55E.svg)](.github/workflows/ci.yml)

**Ombolix is not another generic chatbot sidebar.** It is an open-source (MIT) **Unreal Engine 5.8 C++20 Editor plugin** paired with a zero-terminal, multi-provider **FastAPI router** that performs deep **VRAM/Texture, StaticMesh LOD, Material shader, Hard Reference, and Blueprint `UEdGraph` performance audits** — and executes **human-approved, single-`Ctrl+Z` (`FScopedTransaction`) scene & asset optimizations** directly inside the Editor.

---

## Core Engineering Capabilities

- **Real Asset & Shader Auditing (`FOmbolixAssetAuditor`)**
  - Time-sliced (`FTSTicker`) GameThread scanning — never freezes the Editor on large `/Game` directories.
  - Detects oversized `UTexture2D` assets (`>= 2048px` / `>= 4096px`), world textures with `TMGS_NoMipmaps`, high-triangle (`> 25,000` tris) single-LOD non-Nanite `UStaticMesh` assets, high-expression (`> 80` expressions / `>= 12` `TextureSample`) `UMaterial` graphs, and `BLEND_Translucent + TwoSided` overdraw risks.
  - **Safe One-Click Texture Optimization (`Ctrl+Z`):** `OptimizeTextureMaxSize` wraps `Modify()` + `PostEditChange()` + `MarkPackageDirty()` inside `FScopedTransaction`, preserves `LODGroup`, and reports before/after estimated VRAM savings in MB.
- **Blueprint `UEdGraph` Deep Performance Analyzer (`FOmbolixBlueprintAnalyzer`)**
  - Traverses `UbergraphPages` and `FunctionGraphs` via `exec`-pin BFS from `Event Tick` (`ReceiveTick`).
  - Flags `UK2Node_DynamicCast` (`Cast To ...`) and `GetAllActorsOfClass` / `GetAllActorsWithTag` inside Tick chains as **Critical**, and high-complexity / Hard-Reference Cast clusters (`>= 150` nodes or `>= 5` DynamicCasts) as **Warning**.
- **Undo-Safe Autonomous Scene Actions (`FOmbolixActionExecutor`)**
  - Strict GameThread enforcement, JSON schema & bounds validation (`duplicate_selected_actors` capped at `1..20`), and mandatory `FScopedTransaction` + `Modify()` across 6 actions: `get_scene_summary`, `spawn_actor`, `transform_selected_actors`, `set_light_properties`, `rename_selected_actors`, `duplicate_selected_actors`.
  - **Human-in-the-loop by design:** AI-proposed actions appear as an explicit **Apply (`Ctrl+Z` Undoable) / Reject** card in `SOmbolixPanel`. Nothing mutates the scene without explicit user approval.
- **Zero-Terminal Local Backend & Exportable Reports**
  - `FOmbolixBackendManager` checks `/health` on Editor startup, silently launches hidden `uvicorn` if configured (`Project Settings -> Plugins -> Ombolix`), and cleanly terminates only its owned process on `ShutdownModule`.
  - `FOmbolixReportExporter` exports full audit findings to timestamped **Markdown (`.md`)** and styled **HTML (`.html`)** reports under `Saved/OmbolixReports/`.
  - **Plug-and-Play Multi-Provider Router (`OmbolixBackend`):** Supports `Gemini` (active default), `Claude (Anthropic)`, `DeepSeek`, `OpenAI`, and local `Ollama` via `.env` keys — unconfigured providers gracefully report `configured: false` at `GET /api/v1/providers`.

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
| **Headless UE 5.8.4 Automation Suite** | `UnrealEditor-Cmd.exe ... -ExecCmds="Automation RunTests Ombolix;Quit" -NullRHI` | **`30 / 30` Passed, `0` Failed** (`9 / 9` `Ombolix.*` + `21` project tests, `ExitCode=0`) |
| **Standalone Plugin Packaging (IWYU)** | `RunUAT.bat BuildPlugin -Plugin="...\Ombolix.uplugin" -TargetPlatforms=Win64 -Rocket` | **`BUILD SUCCESSFUL`** (`ExitCode=0`, `17/17` actions, `0` plugin C++ warnings/errors) |
| **Synthetic 4K VRAM Optimization Proof** | `Ombolix.Audit.SyntheticTextureOptimize` (`4096x4096 -> 1024px`, `LODGroup` preserved) | **Passed — `80.00 MB` estimated VRAM savings** |
| **Real Project Audit (`OMBOLIX_DarkFantasy_Demo`)** | Headless `/Game` Blueprint & Material scan | Detected **3 Blueprint Complexity** warnings (`BP_CombatCharacter`: 370 nodes / 2 Casts; `BP_CombatEnemy`: 239 nodes; `BP_DoorFrame`: 165 nodes) & **3 Material** warnings (`M_GradientGlow`, `M_SimpleGlow` Translucent+TwoSided; `M_PrototypeGrid`: 104 expressions) |
| **Offline Backend Test Suite** | `python -m pytest -v tests/` (zero external API calls) | **`15 / 15` Passed** (`0.60s`, `ExitCode=0`) |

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
- **Doğrulanmış Kalite:** `30/30` headless UE 5.8.4 Automation testi (`0 Failed`), `15/15` çevrimdışı `pytest` testi ve `RunUAT.bat BuildPlugin` bağımsız paketleme (`ExitCode=0`).

---

## License

Released under the [MIT License](LICENSE) — © 2026 Omer Bolat (OMBOLIX Technologies).
