# Ombolix System Architecture

Ombolix is designed as a **two-layer Unreal Engine 5.8 engineering platform**: every static/graph analyzer, runtime profiler, undo-safe solver, and CI/CD commandlet works **100% offline with zero AI dependency**, while the optional local FastAPI router adds multimodal Viewport Vision and human-approved scene actions.

---

## High-Level Data Flow

```mermaid
flowchart TB
    subgraph L1["Layer 1: Zero-AI / Offline UE 5.8 C++20 Engine"]
        Rules["FOmbolixRulesConfig<br/>(OmbolixRules.json / Profiles)"]
        Assets["FOmbolixAssetAuditor<br/>(Texture VRAM, Mipmaps, StaticMesh, Material)"]
        BP["FOmbolixBlueprintAnalyzer<br/>(UEdGraph Event Tick BFS & Cast Density)"]
        RefGraph["FOmbolixReferenceGraph<br/>(Cycle-Safe Transitive HardRef BFS)"]
        Level["FOmbolixLevelAuditor<br/>(Movable Shadow Overlap & StaticMesh Tick)"]
        Pkg["FOmbolixPackagingAuditor<br/>(Chaos Complex Collision, Redirectors, Audio)"]
        Prof["FOmbolixRuntimeProfiler<br/>(FStatUnitData / P95 / Bottleneck)"]
        Bench["FOmbolixBenchmarkTracker<br/>(0-100 Score, 35/Cat Cap, baseline.json)"]
        Export["FOmbolixReportExporter<br/>(.md, .html, SARIF 2.1.0, JUnit XML)"]
        Cmd["UOmbolixAuditCommandlet<br/>(-run=OmbolixAudit)"]

        Rules --> Assets & Level & RefGraph & Pkg
        Assets & BP & RefGraph & Level & Pkg --> Bench
        Prof --> Export
        Bench --> Export
        Cmd --> Rules & Assets & BP & RefGraph & Pkg & Bench & Export
    end

    subgraph L2["Layer 2: Optional Multimodal AI & Undo-Safe Action Layer"]
        Vision["FOmbolixViewportCapture<br/>(JPEG Base64 <= 1024px, <= 2MB)"]
        Http["FOmbolixHttpClient<br/>(AsyncTask GameThread Guard)"]
        Backend["OmbolixBackend (127.0.0.1:8000)<br/>FastAPI + BudgetGuard + Free Fallback + sanitize_error_text"]
        Panel["SOmbolixPanel (Slate UI)<br/>Explicit Apply / Reject Approval Card"]
        Exec["FOmbolixActionExecutor<br/>(8 Actions, FScopedTransaction / Ctrl+Z)"]

        Vision --> Http
        Bench -->|"JSON Context"| Http
        Prof -->|"Telemetry JSON"| Http
        Http -->|"POST /api/v1/chat"| Backend
        Backend -->|"reply + proposed_action"| Panel
        Panel -->|"User Clicks Apply"| Exec
    end
```

---

## Layer 1 — Zero-AI / Offline UE 5.8 C++20 Engine

All modules in Layer 1 execute natively inside Unreal Engine 5.8 (`Ombolix` Editor module) without requiring Python, internet access, or API keys:

| C++ Class | Responsibility | Thread & Undo Model |
| :--- | :--- | :--- |
| **`FOmbolixRulesConfig`** | Loads thresholds from `ProjectConfigDir/OmbolixRules.json`, built-in `Config/Profiles/<Name>.json` (`PC_AAA`, `Mobile_VR`, `Indie_Strict`), or `-RulesFile=<path>`. Field-level safe fallback on missing/malformed JSON. | Read-only config cache |
| **`FOmbolixAssetAuditor`** | Scans `/Game` `UTexture2D` (VRAM, oversized dimensions, `TMGS_NoMipmaps`), `UStaticMesh` (single-LOD high-poly non-Nanite), and `UMaterial` (expression count, `TextureSample` count, `BLEND_Translucent + TwoSided`). Provides `OptimizeTextureMaxSize`, `BatchOptimizeTextures`, `BatchFixTextureMipmaps`, and `EnableNaniteForStaticMesh`. | Time-sliced `FTSTicker` on GameThread; all writes wrapped in `FScopedTransaction` + `Modify()` |
| **`FOmbolixBlueprintAnalyzer`** | Traverses `UbergraphPages` and `FunctionGraphs` via `exec`-pin BFS starting at `ReceiveTick` (`Event Tick`). Flags `UK2Node_DynamicCast` and `GetAllActorsOfClass`/`GetAllActorsWithTag` inside Tick as `Critical`, and high node/cast complexity as `Warning`. | Time-sliced `FTSTicker` on GameThread; read-only |
| **`FOmbolixReferenceGraph`** | Performs cycle-safe (`TSet<FName>`) BFS over `IAssetRegistry` hard dependencies under `/Game`, computing transitive reference count, deepest chain (`A -> B -> C`), and cached package disk weight (MB). | GameThread with `AssetRegistry.IsLoadingAssets()` guard |
| **`FOmbolixLevelAuditor`** | Detects overlapping `Movable` shadow-casting `UPointLightComponent`/`USpotLightComponent` clusters (VSM/Shadow cost) and unnecessary `PrimaryActorTick.bCanEverTick` on `AStaticMeshActor`. Provides `DisableUnnecessaryStaticMeshTicks` and `OptimizeOverlappingMovableLights`. | GameThread; writes wrapped in single `FScopedTransaction` + `Modify()` |
| **`FOmbolixPackagingAuditor`** | Detects Chaos Physics `CTF_UseComplexAsSimple` on high-poly `UStaticMesh` (`Critical`), unfixed `UObjectRedirector` leftovers (`Warning`), and large non-streaming `USoundWave` assets (`Warning`, using `RawPCMDataSize`/disk size without triggering BINKA DDC cook). Provides `FixComplexCollisionToDefault`. | GameThread; collision fix wrapped in `FScopedTransaction` + `Modify()` |
| **`FOmbolixRuntimeProfiler`** | Captures `FStatUnitData` / frame delta (`CaptureCurrentFrameSample`, safe under `-NullRHI`), computes `AvgFps`, `P95FrameMs`, `> 16.67ms` `SpikeCount`, `BottleneckType` (`Balanced`, `CPU-GameThread`, `CPU-RenderThread`, `GPU`), and `r.Streaming.PoolSize` (`TexturePoolMB`). | GameThread read-only |
| **`FOmbolixBenchmarkTracker`** | Computes calibrated `0–100` Project Health Score (`Critical = -12`, `Warning = -3`, capped at `MaxPenaltyPerCategory = 35`) and Before/After deltas against `baseline.json`. | Deterministic pure computation + JSON persistence |
| **`FOmbolixReportExporter`** | Exports Markdown (`.md`), styled dark-mode HTML (`.html`), **SARIF 2.1.0** (`.sarif`), and XML-escaped **JUnit XML** (`.junit.xml`). | Disk I/O to `Saved/OmbolixReports/` or `-OutputDir` |
| **`UOmbolixAuditCommandlet`** | Headless CI/CD runner (`-run=OmbolixAudit`) orchestrating `RulesConfig`, `AssetAuditor`, `BlueprintAnalyzer`, `PackagingAuditor`, `ReferenceGraph`, `BenchmarkTracker`, and all 5 report formats. | Headless `UnrealEditor-Cmd.exe` (`-NullRHI`) |

---

## Layer 2 — Optional Multimodal AI & Undo-Safe Action Layer

1. **`FOmbolixViewportCapture`**: Reads active Level Editor viewport pixels on the GameThread (`FViewport::ReadPixels`), downscales to `<= 1024px`, encodes JPEG Base64 via `ImageWrapper`, and enforces a hard `2 MB` Base64 ceiling.
2. **`FOmbolixHttpClient`**: Sends JSON chat requests to `UOmbolixSettings::GetChatEndpointUrl()` (`http://127.0.0.1:8000/api/v1/chat`) with configurable timeout (`5..300s`). Every `OnProcessRequestComplete` completion path dispatches back to `ENamedThreads::GameThread` via `AsyncTask`.
3. **`OmbolixBackend` (FastAPI Router)**:
   - **Plug-and-Play Providers (`providers/`):** `Gemini` (active default + multimodal Vision), `Claude`, `DeepSeek`, `OpenAI`, `Ollama`.
   - **Budget Shield (`budget_guard.py`):** Tracks estimated daily USD spend in `Saved/OmbolixBudget/daily_ledger.json` against `OMBOLIX_DAILY_BUDGET_USD` (default `$2.00`), exposed at `GET /api/v1/budget`. Recovers cleanly from corrupted/wrong-typed ledger JSON without throwing `HTTP 500`.
   - **Automatic Free Fallback:** If a paid provider exceeds the daily budget or fails (`Timeout`, `HTTP 429`, `HTTP 500`), the router automatically falls back to free `gemini`/`ollama` and sets `fallback_used: true` + `fallback_reason`.
   - **Input & Error Hardening:** `@field_validator("viewport_image_base64")` validates strict Base64 (`422` on invalid or `> 2MB`), `extract_proposed_action()` strips malformed or unclosed `<OMBOLIX_ACTION>` blocks, and `sanitize_error_text()` redacts API keys (`[REDACTED_KEY]`) and tracebacks before returning `HTTP 503`.
4. **`SOmbolixPanel` (Human-in-the-Loop Gate)**: Uses `TWeakPtr<SOmbolixPanel>` on all Slate lambdas and async callbacks. When `proposed_action` arrives, renders an explicit **Apply (`Ctrl+Z` Undoable) / Reject** card — no scene write ever executes automatically.
5. **`FOmbolixActionExecutor`**: Enforces `IsInGameThread()`, strict JSON/bounds validation (`duplicate_selected_actors` capped at `1..20`), and mandatory `FScopedTransaction` + `Modify()` across 8 actions:
   - `get_scene_summary`, `spawn_actor`, `transform_selected_actors`, `set_light_properties`, `rename_selected_actors`, `duplicate_selected_actors`, `organize_scene_outliner`, `fix_overlapping_lights`.

---

## Security & Privacy Guarantees

- **Localhost-Only Backend:** `FOmbolixBackendManager` binds `uvicorn` strictly to `127.0.0.1:8000`, never `0.0.0.0`, and only terminates the process handle it spawned during `ShutdownModule`.
- **Header-Only Credentials & Redaction:** Provider API keys live solely in `OmbolixBackend/.env` (excluded by `.gitignore`, blocked by `scripts/build_release.ps1` and `.github/workflows/ci.yml`), are sent strictly via HTTP headers (never URL query strings), and are redacted by `sanitize_error_text()` on upstream errors.
- **Zero Unapproved Scene Mutations:** Every mutating action requires explicit user approval and is wrapped in `FScopedTransaction` + `Modify()` for deterministic single-step `Ctrl+Z` reversal (verified headlessly via `GEditor->UndoTransaction(false)` across Textures, Mipmaps, Overlapping Lights, and Chaos Collisions).
- **Offline CI Compatibility:** Running `UOmbolixAuditCommandlet` (`-run=OmbolixAudit`) never starts `uvicorn` and never makes outbound network calls.
