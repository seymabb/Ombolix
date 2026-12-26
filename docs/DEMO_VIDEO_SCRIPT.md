# Ombolix — 180-Second Demo Video Script

- **Target Runtime:** `3:00` (`180 seconds`)
- **Format:** `1920x1080 @ 60fps`, clean desktop capture + terminal overlay + crisp voiceover.
- **Core Positioning:** Show offline UE 5.8 C++ engineering value in the first 20 seconds—before mentioning AI at all.
- **Note on Live GPU Numbers:** Replace `[PENDING: LIVE_GPU_OR_LYRA_BENCHMARK]` on screen only with real numbers measured during recording.

---

## Shot-by-Shot Script

### Segment 1 — `0:00 – 0:20` (Hook: Zero-AI Instant Project Health Score)
- **Visual:** Unreal Engine 5.8.4 Editor is open with `OMBOLIX_DarkFantasy_Demo` (or Lyra). Show **Backend: Kapali** (intentionally offline to prove Layer 1 needs zero AI). Open **Window -> Ombolix AI Workspace** and click **"Proje Performans Denetimi (VRAM + BP)"**.
- **On-Screen Overlay:** `Layer 1: 100% Offline C++20 | Zero AI Required | Non-Blocking FTSTicker`.
- **Expected Result on Screen:** Audit finishes smoothly without freezing the viewport, showing **`Skor: 82/100`**, `6` real Material/Blueprint warnings (`M_GradientGlow`, `M_PrototypeGrid`, `BP_CombatCharacter`), and the top transitive Reference Memory Chains (`BP_Combat_EnemySpawner — 70 refs / 57.21 MB`).
- **Voiceover:** *"Ombolix is not another AI chatbot sidebar. Even completely offline with zero API keys, one click runs a native C++20 audit across Textures, StaticMeshes, Materials, Blueprint Event Tick graphs, Chaos Physics, and Reference Memory Chains—scoring your project out of 100 without freezing the Editor."*

---

### Segment 2 — `0:20 – 0:55` (From Detector to Solver + Instant `Ctrl+Z` Undo)
- **Visual:**
  1. Click a Material/Texture finding to jump straight to it in the Content Browser (`SyncBrowserToAssets`).
  2. Trigger a real remediation (4K/`TMGS_NoMipmaps` texture fix, overlapping Movable shadow-casting lights `OptimizeOverlappingMovableLights`, or high-poly `CTF_UseComplexAsSimple` collision fix -> `[PENDING: LIVE_GPU_OR_LYRA_BENCHMARK]`).
  3. Show the updated property in the Details panel / Texture Editor, then press **`Ctrl+Z`** once—show the property reverting instantaneously.
- **On-Screen Overlay:** `Every Fix Wrapped in FScopedTransaction + Modify() -> Single Ctrl+Z Reversal`.
- **Voiceover:** *"Detection alone isn't enough. Ombolix includes atomic C++ solvers for oversized textures, missing mipmaps, unnecessary StaticMesh ticks, overlapping Movable shadow lights, and expensive Chaos complex-as-simple collisions. Every fix runs inside a single `FScopedTransaction`—press `Ctrl+Z` once, and everything reverts cleanly."*

---

### Segment 3 — `0:55 – 1:30` (Studio CI/CD Commandlet, Platform Profiles & SARIF/JUnit)
- **Visual:** Switch to PowerShell terminal. Run two back-to-back headless commands on `OMBOLIX_DarkFantasy_Demo`:
  1. `UnrealEditor-Cmd.exe "...\OMBOLIX_DarkFantasy_Demo.uproject" -run=OmbolixAudit -OutputDir="...\OutDefault" -FailOnCritical -unattended -nopause -NullRHI` -> show **`ExitCode=0`**, **`HealthScore=82/100`**.
  2. `UnrealEditor-Cmd.exe "...\OMBOLIX_DarkFantasy_Demo.uproject" -run=OmbolixAudit -Profile=Mobile_VR -OutputDir="...\OutVR" -unattended -nopause -NullRHI` -> show **`HealthScore=5/100`** (`31` findings) immediately catching mobile-excessive assets.
  3. Briefly open `ombolix_ci_report.sarif` (`"version": "2.1.0"`) and `ombolix_ci_report.junit.xml` (`<testsuite>`), plus the styled `.html` report with Before/After baseline delta.
- **On-Screen Overlay:** `Indie_Strict: 82/100 vs Mobile_VR: 5/100 | SARIF 2.1.0 + JUnit XML Ready`.
- **Voiceover:** *"For studio pipelines, `UOmbolixAuditCommandlet` runs headlessly in seconds. Switch from `Indie_Strict` to `Mobile_VR` with a single flag, customize thresholds in `OmbolixRules.json`, fail builds on `-FailOnCritical` or `-MaxAllowedWarnings`, and feed native SARIF 2.1 and JUnit XML straight into GitHub Actions, GitLab, or Jenkins."*

---

### Segment 4 — `1:30 – 2:15` (Optional Multimodal Viewport Vision, Human Approval Card & Budget Shield)
- **Visual:**
  1. Return to UE 5.8 Editor; show green `Backend: Bagli` (`127.0.0.1:8000`) and `Project Settings -> Plugins -> Ombolix` (`PreferredProvider`, `RoutingPolicy`).
  2. Click **"Sahneyi Gor ve Analiz Et (Vision)"** with a prompt asking to inspect scene lighting and propose a `PointLight` or `organize_scene_outliner` action.
  3. Highlight the **Apply (`Ctrl+Z` Undoable) / Reject** approval card appearing in `SOmbolixPanel`. Click **Apply**, show the scene change happen, press **`Ctrl+Z`** to undo it.
  4. Flash a 3-second overlay of `GET /api/v1/budget` JSON showing daily spend cap (`OMBOLIX_DAILY_BUDGET_USD`) and automatic fallback to free Gemini/Ollama on limit or upstream failure.
- **On-Screen Overlay:** `Optional Layer 2: Multimodal Vision | Human Approval Required | Daily API Budget Shield`.
- **Voiceover:** *"When teams opt into Layer 2, Ombolix captures the active viewport and combines it with your live audit context across Gemini, Claude, DeepSeek, OpenAI, or local Ollama. Proposed scene actions never run silently—you explicitly approve them, `Ctrl+Z` still undoes them, and the built-in Budget Shield automatically falls back to free models if daily spend limits are reached."*

---

### Segment 5 — `2:15 – 3:00` (Engineering Proof & Open-Source Closing Card)
- **Visual:** Clean dark-mode summary slide with real terminal proofs:
  - `UnrealEditor-Cmd.exe Automation RunTests Ombolix` -> **`28 / 28` `Ombolix.*` `Success`, `0 Failed`** (including 4 real `UndoTransaction` proofs + **`0.163 ms`** 1,000-finding scale test).
  - `pytest -v tests/` -> **`26 / 26` Passed** (API + Budget Shield + 6 chaos/resilience scenarios).
  - `RunUAT.bat BuildPlugin` + Clean-Room Blueprint-only ZIP install -> **`ExitCode=0`**, `SECRET_SCAN_CLEAN=True`.
  - End card: **OMBOLIX** logo, MIT License badge, `[PENDING: GITHUB_REPO_AND_RELEASE_URL]`.
- **Voiceover:** *"Ombolix is open-source under the MIT License—verified by 28 headless UE 5.8 automation tests, 26 backend chaos tests, and clean-room zero-compile ZIP installs. Built to bring studio-grade Unreal Engine 5 performance auditing and safe automation to every developer."*
