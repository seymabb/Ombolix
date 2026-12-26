# Ombolix — Epic MegaGrants Technical Pitch & 3-Minute Demo Script

- **Project Name:** Ombolix (UE 5.8 Engineering, Performance Auditing & Undo-Safe Automation Plugin)
- **Author:** Omer Bolat (OMBOLIX Technologies)
- **License:** MIT (Open Source)
- **Target Engine:** Unreal Engine 5.8.4 (C++20 Editor Plugin + Multi-Provider FastAPI Router)

---

## 1. Executive Summary (For Epic MegaGrants Application)

### The Problem
Small studios, solo developers, and student teams building in Unreal Engine 5 routinely lose days to silent performance regressions: oversized `4096px` textures bloating VRAM, `TMGS_NoMipmaps` world textures, single-LOD high-poly non-Nanite StaticMeshes, `BLEND_Translucent + TwoSided` shader overdraw, and `Event Tick` Blueprint chains containing `Cast To` or `GetAllActorsOfClass` calls. Existing AI assistants for UE5 are largely disconnected chat wrappers that hallucinate APIs, cannot inspect live `UEdGraph` / `AssetRegistry` state, or perform unsafe scene mutations without Editor Undo guarantees.

### The Architectural Difference
Ombolix combines **native UE 5.8 C++20 static/graph analyzers** with a **strictly gated, `FScopedTransaction`-wrapped execution layer**:
1. **Non-Blocking GameThread Safety:** All `/Game` audits (`FOmbolixAssetAuditor`, `FOmbolixBlueprintAnalyzer`, `FOmbolixReferenceGuard`) execute via time-sliced `FTSTicker` batches with `AssetRegistry.IsLoadingAssets()` guards — zero Editor freezes and zero unsafe worker-thread `IAssetRegistry` calls.
2. **Deep Native Inspection:** Inspects `UTexture2D` pixel formats/mipmaps, `UStaticMesh` LODs/Nanite flags, `UMaterial` expression counts/`TextureSample` density/overdraw states, and `UBlueprint` `UEdGraph` `exec`-pin BFS chains from `ReceiveTick`.
3. **Human-in-the-Loop, Single-`Ctrl+Z` Safety:** Every write operation (`OptimizeTextureMaxSize`, `spawn_actor`, `transform_selected_actors`, `set_light_properties`, `rename_selected_actors`, `duplicate_selected_actors`) enforces `IsInGameThread()`, strict bounds checks (e.g., `duplicate_selected_actors` capped at `1..20`), `FScopedTransaction` + `Modify()`, and requires an explicit **Apply / Reject** click before touching the Editor world or assets.
4. **Vendor-Neutral & Zero-Terminal:** `FOmbolixBackendManager` handles local `uvicorn` lifecycle automatically. The FastAPI router supports `Gemini`, `Claude`, `DeepSeek`, `OpenAI`, and local `Ollama` through a clean `BaseLLMProvider` interface — no vendor lock-in and full local/offline capability.

### Open-Source Ecosystem Impact
Released under the **MIT License**, Ombolix gives any UE 5.8 team a drop-in, `RunUAT BuildPlugin`-verified engineering suite with exportable `.md`/`.html` audit reports, headless CI automation tests, and extensible C++ analyzer/action patterns.

### Verified Milestones & Real Evidence (`v1.0.0-rc1` Already Completed)
- **Headless UE 5.8.4 Automation Suite:** `49` tests executed (`0` failed, `UnrealEditor-Cmd.exe -NullRHI`), including **`25 / 25`** dedicated `Ombolix.*` tests (`Success`) covering real `GEditor->UndoTransaction` on Textures, Mipmaps, Overlapping Movable Lights, and Chaos Physics `CTF_UseComplexAsSimple` Collisions, configurable studio rules (`OmbolixRules.json`), positive Blueprint `Event Tick` `Critical` detection, `FOmbolixRuntimeProfiler`, `SARIF 2.1.0` + `JUnit XML` export validation, and `1,000`-finding scale performance (**`0.163 ms`**).
- **Live Headless Studio CI/CD Commandlet:** `UnrealEditor-Cmd.exe "<Project>.uproject" -run=OmbolixAudit -FailOnCritical` passed with **`ExitCode=0`** (`82 / 100` calibrated score, emitting `10,055 B` **SARIF 2.1.0** + `3,379 B` **JUnit XML** + `.json`/`.md`/`.html`), and `-MaxAllowedWarnings=0` verified **`ExitCode=1`**.
- **Standalone Plugin Packaging:** `RunUAT.bat BuildPlugin -TargetPlatforms=Win64 -Rocket` passed with `ExitCode=0` (`1m 3s`, `0` plugin C++ errors or warnings).
- **Offline Backend & Budget Shield CI:** `20 / 20` `pytest` tests passing in `0.43s` (including daily API budget shield `GET /api/v1/budget`, automatic free `gemini` fallback on budget overrun, multimodal Vision guards, and 8 action schemas) + live `uvicorn` + Gemini Vision `HTTP 200` E2E verified.

### Post-Grant Roadmap (Next Milestones)
1. **Automated Blueprint & Material Remediation Assistants:** Undo-safe `Interface` extraction hints, automated LOD preset generation, and `ORM` texture channel packing workflows.
2. **Unreal Insights & Stat-Unit Integration:** Correlating live frame-time spikes with audited Blueprints and Materials.
3. **Cross-Platform Packaging & Fab Distribution:** Linux/macOS `BuildPlugin` verification and official Fab open-source listing.

---

## 2. 3-Minute Before/After Demo Video Script (Shot-by-Shot)

**Total Runtime:** `2:45 – 3:00` | **Resolution:** `1920x1080 @ 60fps` | **Narration Tone:** Calm, technical, evidence-first.

| Time | Scene / Action on Screen | Voiceover / Key Message |
| :--- | :--- | :--- |
| **0:00 – 0:25** | **Cold Editor Launch (Zero Terminal).** Open `OMBOLIX_DarkFantasy_Demo` in UE 5.8.4. Open `Project Settings -> Plugins -> Ombolix` to show `Auto Start Backend`, `Preferred Provider`, `Routing Policy`, and `Hard Reference Threshold`. Open `Window -> Ombolix AI Workspace` showing green `Backend: Bagli`. | *"Ombolix is an open-source C++20 engineering plugin for Unreal Engine 5.8. No terminal setup needed — the plugin manages its local router automatically and exposes every setting cleanly inside Project Settings."* |
| **0:25 – 1:05** | **One-Click Full Performance Audit.** Click **"Proje Performans Denetimi (VRAM + BP)"**. Show the non-blocking `FTSTicker` scan finishing smoothly. Highlight the dedicated Audit Report panel displaying `KRITIK / UYARI / BILGI` counts, estimated VRAM savings (MB), `BP_CombatCharacter` (370 nodes), and `M_GradientGlow` (Translucent + TwoSided). | *"Instead of guessing where performance goes, one click runs a time-sliced audit across Textures, StaticMeshes, Materials, and Blueprint `UEdGraph` Tick chains — without freezing the Editor."* |
| **1:05 – 1:50** | **Content Browser Focus + `Ctrl+Z` Undoable Optimization.** Click a Material/Blueprint finding to jump straight to the asset in `Content Browser` (`SyncBrowserToAssets`). On a 4K texture finding, click **"Guvenli Optimize Et (Ctrl+Z)"**, show the before/after MB savings, then press **`Ctrl+Z`** to prove `MaxTextureSize` reverts instantaneously. | *"Every finding links directly to Content Browser. Texture clamping preserves LODGroup, reports exact estimated VRAM savings, and wraps every change in `FScopedTransaction` — one `Ctrl+Z` reverts everything."* |
| **1:50 – 2:25** | **Report Export + Context-Aware AI Action Card.** Click **"Raporu Disa Aktar (.md/.html)"** and briefly show the styled dark-mode HTML report in a browser. Return to UE5 chat, type *"En kritik 3 sorunu nasil cozerim ve sahneye (100, 0, 300) konumunda ArenaTorch PointLight ekle"*. Show Gemini referencing the real audit findings and presenting the **Apply (`Ctrl+Z`) / Reject** card. Click **Apply**, see `ArenaTorch` spawn, press **`Ctrl+Z`** to undo it. | *"Audit results export to Markdown and HTML for team reviews, and feed directly into the AI context. When the AI proposes a scene change, nothing runs automatically — you explicitly approve it, and `Ctrl+Z` still undoes it."* |
| **2:25 – 2:55** | **Engineering Proof Closing Card.** Show terminal snippet of `UnrealEditor-Cmd.exe` (`25/25 Ombolix.* Passed, 0 Failed`, real `UndoTransaction`, `0.163 ms` scale test), live `-run=OmbolixAudit` (`82/100` + SARIF 2.1.0 & JUnit XML), `pytest` (`20/20 Passed`), and `RunUAT.bat BuildPlugin` (`BUILD SUCCESSFUL`). End with GitHub repo URL & MIT License badge. | *"Ombolix is MIT-licensed, backed by 25 headless UE 5.8 automation tests, real Undo verification, SARIF and JUnit CI/CD exports, an API budget shield, and a clean standalone `BuildPlugin` package — built to make UE5 engineering faster and safer for every developer."* |
