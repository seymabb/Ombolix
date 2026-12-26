# Ombolix Custom Rules & Platform Profiles Guide

`FOmbolixRulesConfig` decouples studio performance thresholds from C++ source code. You can select a built-in platform profile or override individual fields in a project-level JSON file without recompiling the plugin.

---

## Resolution Precedence

When `UOmbolixAuditCommandlet` (or the Editor panel) loads rules:
1. **`-RulesFile=<path>`** (Commandlet CLI flag — highest priority).
2. **`-Profile=<PC_AAA|Mobile_VR|Indie_Strict>`** (Commandlet CLI flag — loads `Plugins/Ombolix/Config/Profiles/<Name>.json`).
3. **`<ProjectDir>/Config/OmbolixRules.json`** (automatic project-wide override in Editor and Commandlet).
4. **Built-in safe defaults** (identical to `Ombolix/Config/OmbolixRules.default.json`).

If a JSON file is missing, partially specified, or malformed, `FOmbolixRulesConfig::LoadRules()` never crashes — any missing or out-of-range field silently falls back to its built-in default.

---

## JSON Schema Reference

| JSON Key | Type | Valid Bounds | Default (`OmbolixRules.default.json`) | Audited By |
| :--- | :---: | :---: | :---: | :--- |
| `max_texture_dimension` | `int` | `256 .. 8192` | `2048` | `FOmbolixAssetAuditor` (`Warning` at `>= N`, `Critical` at `>= 2*N`) |
| `max_material_instructions` | `int` | `>= 10` | `80` | `FOmbolixAssetAuditor` (`UMaterial::GetExpressions()` count; `Critical` at `> 2*N`) |
| `max_material_texture_samples` | `int` | `>= 1` | `12` | `FOmbolixAssetAuditor` (`TextureSample` node count; `Critical` at `>= N + 4`) |
| `max_allowed_overlapping_lights` | `int` | `>= 0` | `2` | `FOmbolixLevelAuditor` (`Warning` at `N + 1` overlapping Movable shadow lights, `Critical` at `N + 2`) |
| `ref_chain_critical_mb` | `float` | `>= 1.0` | `250.0` | `FOmbolixReferenceGraph` (transitive package disk weight threshold for `Critical`) |
| `ref_chain_warning_mb` | `float` | `>= 1.0` | `100.0` | `FOmbolixReferenceGraph` (transitive package disk weight threshold for `Warning`) |
| `high_poly_complex_collision_tris` | `int` | `>= 100` | `5000` | `FOmbolixPackagingAuditor` (`CTF_UseComplexAsSimple` triangle count for `Critical`) |
| `max_non_streaming_audio_mb` | `float` | `>= 0.5` | `5.0` | `FOmbolixPackagingAuditor` (non-streaming `USoundWave` RAM threshold for `Warning`) |

---

## Built-In Platform Profiles Comparison

All three profiles live under `Ombolix/Config/Profiles/` and are automatically included in packaged releases via `Ombolix/Config/FilterPlugin.ini`:

| JSON Key | `Mobile_VR.json` | `Indie_Strict.json` | `PC_AAA.json` |
| :--- | :---: | :---: | :---: |
| `max_texture_dimension` | **`1024`** | `2048` | `4096` |
| `max_material_instructions` | **`50`** | `80` | `120` |
| `max_material_texture_samples` | **`8`** | `12` | `16` |
| `max_allowed_overlapping_lights` | **`1`** | `2` | `3` |
| `ref_chain_critical_mb` | **`120.0`** | `250.0` | `350.0` |
| `ref_chain_warning_mb` | **`50.0`** | `100.0` | `150.0` |
| `high_poly_complex_collision_tris` | **`2000`** | `5000` | `10000` |
| `max_non_streaming_audio_mb` | **`2.0`** | `5.0` | `8.0` |

> **Verified Live Profile Difference (`OMBOLIX_DarkFantasy_Demo`):**
> Running `-run=OmbolixAudit` with default (`Indie_Strict`) yields **`82 / 100`** (`16` findings: `0` Critical, `6` Warning, `10` Info), while `-Profile=Mobile_VR` flags mobile-excessive textures/materials/chains and scores **`5 / 100`** (`31` findings: `1` Critical, `30` Warning).

---

## Creating a Custom Studio Rules File (Step-by-Step)

### Step 1 — Copy the Default Template
Copy `Plugins/Ombolix/Config/OmbolixRules.default.json` into your project's `Config/` folder and rename it to `OmbolixRules.json`:

```powershell
Copy-Item "Plugins\Ombolix\Config\OmbolixRules.default.json" "Config\OmbolixRules.json"
```

### Step 2 — Customize Only the Thresholds You Care About
You do not need to list every key; omitted keys safely inherit their defaults. For example, a stylized AA game targeting 60 FPS on mid-range GPUs:

```json
{
  "max_texture_dimension": 2048,
  "max_material_instructions": 95,
  "max_material_texture_samples": 12,
  "max_allowed_overlapping_lights": 2,
  "ref_chain_critical_mb": 200.0,
  "ref_chain_warning_mb": 80.0,
  "high_poly_complex_collision_tris": 4000,
  "max_non_streaming_audio_mb": 4.0
}
```

### Step 3 — Run in Editor or Override in CI via `-RulesFile`
- **Inside Unreal Editor:** Simply keep the file at `<ProjectDir>/Config/OmbolixRules.json` — Ombolix loads it automatically.
- **In CI/CD (overriding `-Profile`):** Pass `-RulesFile` explicitly to `UnrealEditor-Cmd.exe`:

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "C:\Path\To\YourProject.uproject" `
  -run=OmbolixAudit `
  -RulesFile="C:\Path\To\YourProject\Config\OmbolixRules.json" `
  -OutputDir="C:\Path\To\Reports" `
  -FailOnCritical `
  -unattended -nopause -NullRHI
```
