# Ombolix — Epic MegaGrants Application Pack

- **Project Name:** Ombolix — Open-Source Performance Auditing, Undo-Safe Remediation & CI/CD Quality Gate for Unreal Engine 5.8
- **Author / Maintainer:** Omer Bolat (OMBOLIX Technologies)
- **License:** MIT (Open Source)
- **Target Version:** Unreal Engine 5.8.4 (C++20 Editor Plugin + Optional Local FastAPI Router)
- **Funding Requested:** `$20,000 USD`
- **Repository URL:** https://github.com/seymabb/Ombolix
- **Release Tag URL:** https://github.com/seymabb/Ombolix/releases/tag/v1.0.0-rc4
- **3-Minute Demo Video URL:** `[PENDING: DEMO_VIDEO_URL]`

---

## 1. Project Pitch — Short Form (~100 Words)

**Ombolix** is an MIT-licensed **Unreal Engine 5.8 C++20 performance engineering and CI/CD auditing plugin**—not a generic AI chatbot wrapper. Its core C++ engine runs **100% offline with zero AI dependency**, auditing `/Game` Textures (VRAM/Mipmaps), StaticMeshes (LOD/Nanite), Materials (expression/overdraw cost), Blueprint `UEdGraph` `Event Tick` chains, Chaos Physics `CTF_UseComplexAsSimple` collisions, `UObjectRedirector` leftovers, non-streaming audio, Movable shadow-light overlaps, and transitive hard-reference memory chains. Every remediation executes inside a single `FScopedTransaction` (`Ctrl+Z` undoable). A headless `UOmbolixAuditCommandlet` outputs **SARIF 2.1.0** and **JUnit XML** for GitHub/GitLab/Jenkins pipelines, paired with an optional local multimodal AI router featuring a daily API budget shield.

---

## 2. Project Pitch — Full Form (~300 Words)

Indie teams, solo developers, and small studios using Unreal Engine 5 routinely lose weeks late in production to silent performance and packaging regressions: uncompressed 4K textures with `TMGS_NoMipmaps`, single-LOD high-poly non-Nanite StaticMeshes, `BLEND_Translucent + TwoSided` shader overdraw, `Event Tick` Blueprint chains executing `Cast To` or `GetAllActorsOfClass`, high-poly meshes accidentally set to `CTF_UseComplexAsSimple` in Chaos Physics, overlapping Movable shadow-casting lights, and hidden transitive hard-reference memory chains. Enterprise studios build internal C++ commandlets and custom validators to catch these issues nightly; smaller teams rarely have the engineering bandwidth to build and maintain that infrastructure.

**Ombolix** delivers that studio-grade engineering stack as a drop-in, **MIT-licensed UE 5.8 C++20 plugin**. Crucially, Ombolix is architected in two strictly decoupled layers:

1. **Layer 1 — Zero-AI / 100% Offline UE 5.8 C++20 Engine:** Ten native C++ modules (`FOmbolixAssetAuditor`, `FOmbolixBlueprintAnalyzer`, `FOmbolixReferenceGraph`, `FOmbolixLevelAuditor`, `FOmbolixPackagingAuditor`, `FOmbolixRuntimeProfiler`, `FOmbolixRulesConfig`, `FOmbolixBenchmarkTracker`, `FOmbolixReportExporter`, and `UOmbolixAuditCommandlet`) inspect assets via non-blocking `FTSTicker` GameThread batches, score project health (`0–100` with a `35`-point per-category cap), and resolve bottlenecks atomically inside `FScopedTransaction` (`Ctrl+Z` reversible). Studios customize thresholds via `OmbolixRules.json` or built-in platform profiles (`PC_AAA`, `Mobile_VR`, `Indie_Strict`) and gate PRs in GitHub Actions, GitLab CI, or Jenkins using native **SARIF 2.1.0** and **JUnit XML** outputs.
2. **Layer 2 — Optional Multimodal AI & Undo-Safe Action Layer:** Teams who want conversational guidance can optionally enable a localhost-only (`127.0.0.1:8000`) FastAPI router supporting `Gemini`, `Claude`, `DeepSeek`, `OpenAI`, and local `Ollama`. Viewport screenshots (`<= 1024px`, `<= 2MB`) and audit JSON summaries flow into provider-agnostic prompts guarded by a daily spend cap (`BudgetGuard` with automatic free fallback) and strict secret redaction (`sanitize_error_text`). Every AI-proposed scene action (`8` whitelisted actions) requires explicit human approval via an **Apply (`Ctrl+Z`) / Reject** card—nothing mutates the Editor world autonomously.

Ombolix already ships as a clean-room verified precompiled Win64 plugin backed by `30` headless UE 5.8.4 automation tests and `26` backend/chaos tests (`0` failures). MegaGrants funding will accelerate heavy-scene Lyra GPU benchmarking, polished Slate UX, Linux/macOS cross-compilation, and long-term open-source maintenance for the Unreal Engine community.

---

## 3. Why Not Built-In UE5 Tools?

Unreal Engine ships strong single-purpose diagnostic tools (`Unreal Insights`, `Size Map`, and `Data Validation`). Ombolix complements rather than replaces them by closing three operational gaps that smaller studios hit daily:

| Capability | `Unreal Insights` | `Size Map` | `Data Validation` | **Ombolix (`v1.0`)** |
| :--- | :--- | :--- | :--- | :--- |
| **Atomic One-Click `Ctrl+Z` Remediation** | Read-only trace profiler (manual fixes required) | Read-only reference/disk viewer | Reports warnings/errors; no built-in cross-domain solvers | **4 verified `FScopedTransaction` solvers** (`MaxTextureSize`, `NoMipmaps`, `Movable` shadow overlaps, Chaos `CTF_UseComplexAsSimple`, plus unused StaticMesh `Tick`)—every change reverts cleanly with a single `Ctrl+Z` |
| **Cross-Domain Unified Health Score** | Runtime CPU/GPU timing only | Single-asset reference tree only | Per-asset save-time rules; no unified project score | **Single `0–100` calibrated score** (35-pt per-category cap) combining Textures, StaticMeshes, Materials, Blueprint `UEdGraph` Tick chains, Level lights/ticks, Chaos Physics, Audio/Redirectors, and Transitive Hard-Ref memory weight |
| **Zero-Editor CI/CD (`SARIF 2.1.0` & `JUnit XML`)** | Requires trace capture + Insights UI review | Editor GUI only | No native `SARIF 2.1.0` PR annotations or `JUnit XML` gate | **Headless `UOmbolixAuditCommandlet`** (`-NullRHI`) emits **SARIF 2.1.0** (GitHub Code Scanning) + **JUnit XML** (GitLab/Jenkins) with platform profiles (`PC_AAA`, `Mobile_VR`, `Indie_Strict`) and `-FailOnCritical` / `-MaxAllowedWarnings` exit codes |

---

## 4. Explicit v1.0 Non-Goals & v2.0 Roadmap

### Explicit v1.0 Non-Goals (Intentional Engineering Boundaries)
- **No Unapproved Scene Mutations:** Ombolix never modifies levels, actors, or assets silently in the background. Every editor mutation requires an explicit user trigger or **Apply (`Ctrl+Z`)** confirmation and executes inside an atomic `FScopedTransaction`.
- **No Generative 3D / Art Asset Synthesis:** Ombolix does not generate meshes, textures, or art assets from third-party models with unclear copyright provenance. It is strictly an engineering, auditing, profiling, and deterministic remediation tool for the studio's own assets.
- **No Runtime Player API Costs:** Ombolix is an **Editor-only** plugin. Nothing ships into packaged games, no runtime network calls are added to builds, and players never incur cloud AI API bills.

### v2.0 Roadmap
- **Blender (`bpy`) Automated Mesh Optimization Bridge:** Add an optional offline headless Blender (`bpy`) pipeline for heavy non-Nanite StaticMeshes—automating LOD generation, silhouette-preserving Decimate passes, and clean convex collision hull authoring with automated UE5 re-import and `FScopedTransaction` rollback safety.

---

## 5. Verified Engineering Proof Table (Current Repository State)

Every metric below is directly reproducible from this repository on **Unreal Engine 5.8.4** (`MSVC 14.52.37025`, Windows 11 x64):

| Verification Gate | Exact Evidence / Command | Verified Result |
| :--- | :--- | :--- |
| **Headless UE 5.8.4 Automation Suite** | `UnrealEditor-Cmd.exe ... -ExecCmds="Automation RunTests Ombolix;Quit" -NullRHI` | **`54` tests (`30 / 30` `Ombolix.*` `Success`), `0 Failed`** (`ExitCode=0`), incl. `CompressedVramEstimate` (`BC1/BC7/RGBA8/HDR`) and `CalibratedCurve` |
| **Real `GEditor->UndoTransaction` Solvers (4x)** | `TextureOptimizeAndUndo`, `MipmapFixAndUndo`, `OverlappingLightsFixAndUndo`, `ComplexCollisionFixAndUndo` | **All 4 verified in headless UE 5.8.4:** properties mutated inside `FScopedTransaction` and reverted identically on `UndoTransaction(false)` |
| **1,000-Finding Scale Benchmark** | `Ombolix.Stress.ScalePerformance` (`1,000` synthetic findings across 5 categories) | **Scoring + JSON serialization in `0.163 ms`** (`< 100 ms` target) |
| **Platform Profile Calibration Proof** | Live `-run=OmbolixAudit` on `OMBOLIX_DarkFantasy_Demo` and full-project `LyraStarterGame` | Diminishing-returns exponential scoring keeps AAA profiles readable without collapsing to `0`: Lyra `PC_AAA` **`45 / 100`** vs `Mobile_VR` **`31 / 100`** |
| **CI/CD Gate & Standard Artifacts** | Live `-run=OmbolixAudit -FailOnCritical` (`ExitCode=0`), `-MaxAllowedWarnings=0` (`ExitCode=1`), and drop-in PR regression gate (`examples/ci/ombolix-pr-gate.yml`) | Verified **SARIF 2.1.0**, **JUnit XML**, `.json`, `.md`, `.html`, `baseline.json` (fails PRs only on NEW regressions) |
| **Clean-Room Blueprint-Only ZIP Install** | Extracted `Ombolix_v1.0.0-rc4_UE5.8_Win64.zip` into empty UE 5.8 Blueprint project (zero C++ build) | **`ExitCode=0`**, precompiled DLL + `Mobile_VR.json` loaded cleanly with `0 error(s), 0 warning(s)`, all `6` CI reports emitted |
| **Backend API, Budget Shield & Chaos Suite** | `python -m pytest -v tests/` (20 API/Budget/Vision + 6 chaos scenarios: corrupt ledger, 429/500/timeout fallback, secret redaction, bad Base64, broken action tags, 0-key mode) | **`26 / 26` Passed** (`1.09s`, `ExitCode=0`, GitHub Actions CI run `51947906000` green in `16s`) |
| **Real AAA Full-Scan Benchmark: Epic `LyraStarterGame` (UE 5.8.4)** | Drop-in precompiled plugin into `LyraStarterGame\Plugins\Ombolix` (zero C++ build) -> `-run=OmbolixAudit -MaxAssets=0 -Profile=PC_AAA` & `-Profile=Mobile_VR` (`-NullRHI`) | **Full `/Game` (`419` assets, `127` Blueprints, `2,840` root packages):** **`PC_AAA`: `11.22s`, `45 / 100`, `96` findings (`7` Crit / `89` Warn), `635.98 MB` real GPU-compressed VRAM savings** (`SARIF 51.8 KB`) · **`Mobile_VR`: `10.38s`, `31 / 100`, `155` findings (`90` Crit / `65` Warn), `849.99 MB` real GPU-compressed VRAM savings** (`SARIF 82.8 KB`) |

### Real-World AAA Full-Project Benchmark: Epic's `LyraStarterGame` (UE 5.8.4, `-MaxAssets=0`)

Executed directly on Epic's unmodified **Lyra Starter Game (`5.8`)** with **zero C++ compilation** (`ExitCode=0`, `0` errors) using `-MaxAssets=0` (unlimited full `/Game` scan: **`419`** Textures/StaticMeshes/Materials, **`127`** Blueprints, Packaging redirectors/audio/physics, and **`2,840`** root Reference Graph packages) with real GPU compression-aware BPP (`BC1=0.5`, `BC3/BC5/BC7=1.0`, `RGBA8=4.0`, `HDR=8.0` × `1.3333` mip chain) and calibrated diminishing-returns scoring:

| Profile | Commandlet Audit Time | Wall Clock (Incl. Boot) | Peak Phys RAM | Calibrated Health Score | Findings (`Crit / Warn / Info`) | Real GPU-Compressed VRAM Savings | CI Artifacts (`JSON / SARIF / JUnit`) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **`PC_AAA`** (`MaxTex=4096`, `MaxMatExpr=120`) | **`11.22 s`** | `32.44 s` | `2,917 MB` | **`45 / 100`** | **`96`** (`7 / 89 / 0`) | **`635.98 MB`** | `39.8 KB` / `51.8 KB` / `33.6 KB` |
| **`Mobile_VR`** (`MaxTex=1024`, `MaxMatExpr=50`) | **`10.38 s`** | `27.41 s` | `2,920 MB` | **`31 / 100`** | **`155`** (`90 / 65 / 0`) | **`849.99 MB`** | `63.3 KB` / `82.8 KB` / `53.7 KB` |

**Concrete Real Findings Caught Across Full `LyraStarterGame` (`/Game`):**
- **8K Compressed, HDR & 4K Normalmap GPU VRAM (`55` in `PC_AAA`, `88` in `Mobile_VR`):** `SmokeSwirl_3_Flipbook_CHANNELPACK` (`8192×8192`, `~85.33 MB` real GPU VRAM; `64.00 MB` saved at `4096`, `84.00 MB` at `1024`), `T_FootStep_Decal` (`4096×2048` HDR, `~85.33 MB` real GPU VRAM; `80.00 MB` saved at `1024`), and 4K BC5 normal maps (`T_Shotgun_N`, `T_Quinn_01_N`, `T_Manny_01_N`, `T_Manny_02_N` at `~21.33 MB` each).
- **Heavy Transitive Reference Memory Chains (`2,840` root packages analyzed in ~`0.10s`):** `B_CharacterSelection` (`110` transitive Hard References, **`~512.13 MB`** total dependency weight, Depth `6`: `B_CharacterSelection -> B_Manny -> SKM_Manny -> MI_Manny_01_Blue -> M_Mannequin -> CA_Mannequin_new -> ChromaticCurve2`, `Critical` in both profiles).
- **Material Shader Complexity (`22` in `PC_AAA`, `48` in `Mobile_VR`):** `M_UI_Base_HealthBar` (`320` expressions, `Critical`), `M_MannequinSmear` (`270` expressions, `9` `TextureSample`, `Critical`), `M_UI_Base_BordersAndButtons` (`263` expressions, `Critical`), and `M_Mannequin` (`244` expressions, `9` `TextureSample`, `Critical`).
- **Non-UI `TMGS_NoMipmaps` (`2` warnings):** `/Game/Effects/Textures/LaunchPad/launchbar_mask` and `launchbar_normal` (`1028×1028`).
- **Blueprint `UEdGraph` Complexity (`127` scanned, `5` warnings, `0` false-positive Tick Criticals):** `B_Tool_AdvancedWindow` (`249` nodes), `B_WeaponImpacts` (`194` nodes), `B_Tool_Repeater` (`161` nodes), and `GCNL_Character_DamageTaken` (`160` nodes, `5` `DynamicCast`).
- **Packaging Redirector Leftovers (`2` warnings):** `UObjectRedirector` assets at `/Game/UI/Foundation/Materials/Functions/MF_UI_Viewport_UI_Scale` and `MF_UI_CursorPosition`.

---

## 6. `$20,000` Milestone & Budget Breakdown

| Milestone | Timeline | Concrete Deliverables | Allocation (USD) |
| :--- | :---: | :--- | :---: |
| **M1 — Heavy-Scene GPU Benchmarks, Slate UX Polish & Fab Release** | Months 1–2 | Extend the completed headless **Lyra Starter Game** audit benchmark (`11.97s` `PC_AAA` / `10.91s` `Mobile_VR`) with live GPU `stat unit` FPS/VRAM before/after measurements on Lyra & an open-world sample; polish the 3-tab `SOmbolixPanel` Slate workspace with inline batch-fix cards and filterable audit categories; publish free MIT package on **Fab** & GitHub Releases. | **`$7,500`** |
| **M2 — Cross-Platform Builds (Linux/macOS) & UE 5.x LTS** | Months 3–4 | Automate `RunUAT BuildPlugin` verification for **Win64, Linux, and macOS**; add Unreal Insights trace correlation hooks; ensure seamless forward compatibility with upcoming UE 5.9+ releases and add non-destructive Blueprint/Material remediation assistants. | **`$7,000`** |
| **M3 — Studio CI/CD Ecosystem & Community v1.1 Release** | Months 5–6 | Ship ready-to-use GitHub Action & GitLab CI templates with PR comment summaries, sample custom rule packs (`VR_Quest3`, `Console_60FPS`, `Switch_Strict`), full contributor guide, video tutorials, and 12 months of community issue triage. | **`$5,500`** |
| **Total** | **6 Months** | **MIT-Licensed Open-Source Release for All UE5 Developers** | **`$20,000`** |

### Transparent Cost Allocation
- **Core C++ Engineering, Cross-Platform Porting & Benchmark Work:** `$14,000` (70%)
- **CI/CD Runner Infrastructure (Windows/Linux/macOS UE5 Build Agents & Testing Hardware):** `$3,500` (17.5%)
- **Documentation, Sample Rule Packs & Tutorial Production:** `$1,500` (7.5%)
- **Community Testing, Security Audits & Contingency:** `$1,000` (5%)

---

## 7. Pre-Submission Checklist (Human Action Required Before Submitting)

- [x] **Push GitHub Repository & Tag:** `main` and `v1.0.0-rc4` published at https://github.com/seymabb/Ombolix and https://github.com/seymabb/Ombolix/releases/tag/v1.0.0-rc4.
- [x] **Verify Precompiled Release ZIP & Green CI:** `Ombolix_v1.0.0-rc4_UE5.8_Win64.zip` (`18.47 MB`) + `.sha256` published as `Latest` release and GitHub Actions CI (`51947906000`, `26/26` pytest + JSON/secret hygiene) verified green (`16s`).
- [x] **Real AAA Full-Project Audit Benchmark (`LyraStarterGame`, UE 5.8.4, `-MaxAssets=0`):** Executed full `/Game` (`419` assets, `127` Blueprints, `2,840` root packages) headless audits on Epic's unmodified `LyraStarterGame` with real GPU-compressed BPP VRAM and calibrated scoring (`PC_AAA`: `11.22s`, `45/100`, `96` findings, `635.98 MB` GPU VRAM savings; `Mobile_VR`: `10.38s`, `31/100`, `155` findings, `849.99 MB` GPU VRAM savings).
- [ ] **Record 3-Minute Demo Video (`[PENDING: DEMO_VIDEO_URL]`):** Follow `docs/DEMO_VIDEO_SCRIPT.md` (`1920x1080 @ 60fps`), upload unlisted to YouTube/Vimeo, and paste the link above.
- [ ] **Visual Interactive Editor & Live GPU `stat unit` Check:** Confirm live 3-tab `SOmbolixPanel` layout, `FViewport::ReadPixels` Vision capture, `Ctrl+Z` Slate workflow, and live GPU `stat unit` frame-time capture on a GPU-enabled Unreal Editor session.
