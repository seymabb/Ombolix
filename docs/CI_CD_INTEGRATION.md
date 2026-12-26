# Ombolix Studio CI/CD Integration Guide

Ombolix ships with a native headless Unreal Engine 5.8 commandlet (`UOmbolixAuditCommandlet`) that runs full asset, Blueprint, Physics/Audio/Packaging, and transitive Reference Graph audits without opening the Editor UI or calling any AI API.

---

## Commandlet CLI Reference

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "C:\Path\To\YourProject.uproject" `
  -run=OmbolixAudit `
  -Profile=Indie_Strict `
  -OutputDir="C:\Path\To\Reports" `
  -FailOnCritical `
  -unattended -nopause -NullRHI
```

### Supported Flags

| Flag | Required | Default | Behavior |
| :--- | :---: | :--- | :--- |
| `-run=OmbolixAudit` | Yes | — | Invokes `UOmbolixAuditCommandlet::Main`. |
| `-Profile=<Name>` | No | — | Loads a built-in profile from `Plugins/Ombolix/Config/Profiles/<Name>.json` (`PC_AAA`, `Mobile_VR`, or `Indie_Strict`). |
| `-RulesFile=<Path>` | No | `Config/OmbolixRules.json` | Loads a custom studio JSON rules file. **Takes priority over `-Profile` if both are supplied.** |
| `-OutputDir=<Dir>` | No | `<Project>/Saved/OmbolixReports` | Target directory for all 6 generated CI artifacts. |
| `-FailOnCritical` | No | Disabled | Causes the commandlet to return **exit code `1`** if `critical_count > 0`. |
| `-MaxAllowedWarnings=<N>` | No | `-1` (disabled) | Causes the commandlet to return **exit code `1`** if `warning_count > N` (e.g., `-MaxAllowedWarnings=0`). |
| `-unattended -nopause -NullRHI` | Recommended | — | Standard UE 5.8 headless CI flags (no modal popups, no GPU required). |

### Exit Codes

| Exit Code | Meaning |
| :---: | :--- |
| **`0`** | Audit completed, all report files were written, and neither `-FailOnCritical` nor `-MaxAllowedWarnings` threshold was breached. |
| **`1`** | Output directory/report write failed, **or** `-FailOnCritical` triggered (`critical_count > 0`), **or** `-MaxAllowedWarnings=<N>` triggered (`warning_count > N`). |

### Generated Output Files (`-OutputDir`)

| File | Purpose |
| :--- | :--- |
| `ombolix_ci_report.sarif` | **SARIF 2.1.0** JSON for GitHub Code Scanning / PR annotations (`error` / `warning` / `note`). |
| `ombolix_ci_report.junit.xml` | **JUnit XML** (`<testsuite>` / `<testcase>` / `<failure>`) for GitLab CI, Jenkins, and CI dashboards. |
| `ombolix_ci_report.json` | Machine-readable summary (`health_score`, counts, findings array, report paths). |
| `OmbolixCI_<YYYYMMDD_HHMMSS>.md` | Human-readable Markdown report with Health Score and Before/After baseline table. |
| `OmbolixCI_<YYYYMMDD_HHMMSS>.html` | Styled dark-mode HTML report for team review. |
| `baseline.json` | Saved snapshot used to compute Before/After deltas on subsequent runs. |

---

## Pipeline Templates

### 1. GitHub Actions (Windows Self-Hosted UE 5.8 Runner + SARIF Code Scanning)

```yaml
name: UE5 Nightly Ombolix Audit

on:
  pull_request:
    branches: [ main ]
  schedule:
    - cron: "0 2 * * *"

permissions:
  contents: read
  security-events: write

jobs:
  ombolix-audit:
    runs-on: [ self-hosted, windows, ue58 ]
    steps:
      - name: Checkout project
        uses: actions/checkout@v4

      - name: Run Ombolix headless audit
        shell: pwsh
        run: |
          & "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
            "${{ github.workspace }}\YourProject.uproject" `
            -run=OmbolixAudit `
            -Profile=Indie_Strict `
            -OutputDir="${{ github.workspace }}\Saved\OmbolixCI" `
            -FailOnCritical `
            -unattended -nopause -NullRHI
          exit $LASTEXITCODE

      - name: Upload SARIF to GitHub Code Scanning
        if: always()
        uses: github/codeql-action/upload-sarif@v3
        with:
          sarif_file: Saved/OmbolixCI/ombolix_ci_report.sarif

      - name: Archive HTML & JSON reports
        if: always()
        uses: actions/upload-artifact@v4
        with:
          name: ombolix-audit-reports
          path: Saved/OmbolixCI/
```

---

### 2. GitLab CI (`.gitlab-ci.yml` + JUnit Test Report)

```yaml
stages:
  - audit

ue5_ombolix_audit:
  stage: audit
  tags:
    - windows
    - ue58
  script:
    - '& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$CI_PROJECT_DIR\YourProject.uproject" -run=OmbolixAudit -Profile=PC_AAA -OutputDir="$CI_PROJECT_DIR\Saved\OmbolixCI" -FailOnCritical -unattended -nopause -NullRHI'
  artifacts:
    when: always
    paths:
      - Saved/OmbolixCI/
    reports:
      junit: Saved/OmbolixCI/ombolix_ci_report.junit.xml
```

---

### 3. Jenkins (`Jenkinsfile` + JUnit Publisher)

```groovy
pipeline {
    agent { label 'windows-ue58' }

    stages {
        stage('Ombolix UE 5.8 Audit') {
            steps {
                powershell '''
                    & "C:\\Program Files\\Epic Games\\UE_5.8\\Engine\\Binaries\\Win64\\UnrealEditor-Cmd.exe" `
                      "$env:WORKSPACE\\YourProject.uproject" `
                      -run=OmbolixAudit `
                      -Profile=Mobile_VR `
                      -OutputDir="$env:WORKSPACE\\Saved\\OmbolixCI" `
                      -FailOnCritical `
                      -MaxAllowedWarnings=10 `
                      -unattended -nopause -NullRHI
                    exit $LASTEXITCODE
                '''
            }
        }
    }

    post {
        always {
            junit allowEmptyResults: false, testResults: 'Saved/OmbolixCI/ombolix_ci_report.junit.xml'
            archiveArtifacts artifacts: 'Saved/OmbolixCI/**', fingerprint: true
        }
    }
}
```
