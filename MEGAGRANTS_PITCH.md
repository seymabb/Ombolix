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

### Verified Milestones & Real Evidence (`v0.8.1` Already Completed)
- **Headless UE 5.8.4 Automation Suite:** `39` tests executed (`0` failed, `UnrealEditor-Cmd.exe -NullRHI`), including **`15 / 15`** dedicated `Ombolix.*` tests (`Success`) covering Settings, 7 Action Guards, Outliner organization, Viewport Vision JPEG encoding, Reference Memory Graph, Level Lighting Shadow Overlap (`4/4`), StaticMesh Tick auto-fix, Synthetic 4K VRAM optimization, and Health Score category-capped delta benchmarking.
- **Live Headless Studio CI/CD Commandlet:** `UnrealEditor-Cmd.exe "<Project>.uproject" -run=OmbolixAudit -OutputDir="..." -FailOnCritical -NullRHI` passed with **`ExitCode=0`**, scoring `OMBOLIX_DarkFantasy_Demo` at **`82 / 100`** (`0` Critical, `6` Warning, `10` Info) and emitting `ombolix_ci_report.json`, `.md`, `.html`, and `baseline.json`.
- **Standalone Plugin Packaging:** `RunUAT.bat BuildPlugin -TargetPlatforms=Win64 -Rocket` passed with `ExitCode=0` (`22/22` actions, `0` plugin C++ errors or warnings).
- **Synthetic 4K VRAM Proof:** `4096x4096 -> 1024px` `OptimizeTextureMaxSize` verified `MaxTextureSize == 1024`, preserved `TEXTUREGROUP_World`, and reported **`80.00 MB`** estimated VRAM savings.
- **Real Project Findings (`OMBOLIX_DarkFantasy_Demo`):** Automatically surfaced `3` high-complexity Blueprints (`BP_CombatCharacter`: 370 nodes / 2 DynamicCasts; `BP_CombatEnemy`: 239 nodes; `BP_DoorFrame`: 165 nodes), `3` Material risks (`M_GradientGlow` & `M_SimpleGlow` Translucent+TwoSided overdraw; `M_PrototypeGrid`: 104 expressions), and top transitive reference chain `BP_Combat_EnemySpawner` (`70` hard refs, `57.21 MB`).
- **Offline Backend CI:** `17 / 17` `pytest` tests passing in `0.72s` (including multimodal Viewport Vision payload guards and 7 action schemas) with GitHub Actions workflow (`.github/workflows/ci.yml`).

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
| **2:25 – 2:55** | **Engineering Proof Closing Card.** Show terminal snippet of `UnrealEditor-Cmd.exe` (`15/15 Ombolix.* Passed, 0 Failed`), live `-run=OmbolixAudit -FailOnCritical` (`82/100`), `pytest` (`17/17 Passed`), and `RunUAT.bat BuildPlugin` (`BUILD SUCCESSFUL`). End with GitHub repo URL & MIT License badge. | *"Ombolix is MIT-licensed, backed by 15 headless UE 5.8 automation tests, a studio CI/CD audit commandlet, offline backend CI, and a clean standalone `BuildPlugin` package — built to make UE5 engineering faster and safer for every developer."* |
