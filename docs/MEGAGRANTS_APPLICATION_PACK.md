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

Ombolix already ships as a clean-room verified precompiled Win64 plugin backed by `28` headless UE 5.8.4 automation tests and `26` backend/chaos tests (`0` failures). MegaGrants funding will accelerate heavy-scene Lyra GPU benchmarking, polished Slate UX, Linux/macOS cross-compilation, and long-term open-source maintenance for the Unreal Engine community.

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
| **Headless UE 5.8.4 Automation Suite** | `UnrealEditor-Cmd.exe ... -ExecCmds="Automation RunTests Ombolix;Quit" -NullRHI` | **`52` tests (`28 / 28` `Ombolix.*` `Success`), `0 Failed`** (`ExitCode=0`) |
| **Real `GEditor->UndoTransaction` Solvers (4x)** | `TextureOptimizeAndUndo`, `MipmapFixAndUndo`, `OverlappingLightsFixAndUndo`, `ComplexCollisionFixAndUndo` | **All 4 verified in headless UE 5.8.4:** properties mutated inside `FScopedTransaction` and reverted identically on `UndoTransaction(false)` |
| **1,000-Finding Scale Benchmark** | `Ombolix.Stress.ScalePerformance` (`1,000` synthetic findings across 5 categories) | **Scoring + JSON serialization in `0.163 ms`** (`< 100 ms` target) |
| **Platform Profile Calibration Proof** | Live `-run=OmbolixAudit` on `OMBOLIX_DarkFantasy_Demo` (Default `Indie_Strict` vs `-Profile=Mobile_VR`) | **Default: `82 / 100`** (`0` Crit, `6` Warn, `10` Info) vs **`Mobile_VR`: `5 / 100`** (`1` Crit, `30` Warn) |
| **CI/CD Gate & Standard Artifacts** | Live `-run=OmbolixAudit -FailOnCritical` (`ExitCode=0`) and `-MaxAllowedWarnings=0` (`ExitCode=1`) | Verified **SARIF 2.1.0** (`10,055 B`), **JUnit XML** (`3,379 B`), `.json`, `.md`, `.html`, `baseline.json` |
| **Clean-Room Blueprint-Only ZIP Install** | Extracted `Ombolix_v1.0.0-rc2_UE5.8_Win64.zip` into empty UE 5.8 Blueprint project (zero C++ build) | **`ExitCode=0`**, precompiled DLL + `Mobile_VR.json` loaded cleanly with `0` warnings, all `6` CI reports emitted |
| **Backend API, Budget Shield & Chaos Suite** | `python -m pytest -v tests/` (20 API/Budget/Vision + 6 chaos scenarios: corrupt ledger, 429/500/timeout fallback, secret redaction, bad Base64, broken action tags, 0-key mode) | **`26 / 26` Passed** (`0.71s`, `ExitCode=0`) |
| **Live GPU / Lyra Sample Benchmark** | Heavy sample scene (`Lyra` / `City Sample`) live GPU VRAM & frame-time before/after measurement | `[PENDING: LIVE_GPU_OR_LYRA_BENCHMARK]` |

---

## 6. `$20,000` Milestone & Budget Breakdown

| Milestone | Timeline | Concrete Deliverables | Allocation (USD) |
| :--- | :---: | :--- | :---: |
| **M1 — Heavy-Scene Benchmarks, Slate UX Polish & Fab Release** | Months 1–2 | Run reproducible before/after VRAM, DrawCall, and `stat unit` GPU benchmarks on **Lyra Starter Game** & a large open-world sample (`[PENDING: LIVE_GPU_OR_LYRA_BENCHMARK]`); refactor `SOmbolixPanel` into a polished, responsive Slate workspace with inline batch-fix cards and filterable audit categories; publish free MIT package on **Fab** & GitHub Releases. | **`$7,500`** |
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
- [ ] **Verify Precompiled Release ZIP & Green CI:** Confirm `Ombolix_v1.0.0-rc4_UE5.8_Win64.zip` + `.sha256` are attached to the `v1.0.0-rc4` release page and GitHub Actions CI (`26/26` pytest + JSON/secret hygiene) is green.
- [ ] **Heavy-Scene Live GPU Benchmark (`[PENDING: LIVE_GPU_OR_LYRA_BENCHMARK]`):** Open Lyra Starter Game (or a dense UE 5.8 GPU project), capture live `stat unit` FPS/GPU ms + VRAM pool before and after applying Ombolix fixes, and replace the `[PENDING]` tag above with measured numbers.
- [ ] **Record 3-Minute Demo Video (`[PENDING: DEMO_VIDEO_URL]`):** Follow `docs/DEMO_VIDEO_SCRIPT.md` (`1920x1080 @ 60fps`), upload unlisted to YouTube/Vimeo, and paste the link above.
- [ ] **Visual Interactive Editor Check:** Confirm live 3-tab `SOmbolixPanel` layout, `FViewport::ReadPixels` Vision capture, and `Ctrl+Z` Slate workflow on a GPU-enabled Unreal Editor session.
