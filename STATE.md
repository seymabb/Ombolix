# Ombolix Proje — Canlı Durum Kilidi (STATE.md)

- **Son Güncelleme:** 26.12.2026 12:30 (UTC+3)
- **Çalışma Alanı:** `C:\Users\adems\Desktop\Ombolix_Proje`
- **Yol Haritası:** `ROADMAP.md`

---

## 1. Doğrulanmış Mevcut Durum

- **Çalışma Modeli:** Faz-Otonom Döngü aktif (`AGENTS.md` + `.agents/rules/ombolix-engineering.md`).
- **Git Deposu:** Yerel `main` dalı aktif — `v0.6.0` (`8ce5de8`) -> `v0.7.0` (`3318350`) -> `v0.8.0` (`a38b4fd`) -> `v0.8.1` (`fix: Ombolix v0.8.1 - calibrated UE5 audit scoring, shadow overlap test, and v0.8 docs`); `.env`, `Saved/`, `Binaries/`, `Intermediate/` hariç.
- **Backend (`v0.3.0` + Multimodal Vision):** `OmbolixBackend` — `providers/` (`Gemini` aktif + multimodal `inlineData`; `Claude`, `DeepSeek`, `OpenAI`, `Ollama` 10 Ocak'ta `.env` anahtarıyla tak-çalıştır), 7 aksiyon Pydantic şeması, `17/17` çevrimdışı `pytest` (`0.72s`, `ExitCode=0`), GitHub Actions CI.
- **UE5 Ortamı:** Unreal Engine **5.8.4** (`C:\Program Files\Epic Games\UE_5.8`), Visual Studio **18 Insiders** / **MSVC 14.52.37025** + Windows SDK `10.0.26100.0`.
- **Hedef Proje:** `C:\Users\adems\Documents\Unreal Projects\OMBOLIX_DarkFantasy_Demo\OMBOLIX_DarkFantasy_Demo.uproject`
- **Eklenti Bağlantısı (NTFS Junction):** `...\OMBOLIX_DarkFantasy_Demo\Plugins\Ombolix` -> `C:\Users\adems\Desktop\Ombolix_Proje\Ombolix`
- **Bağımsız Dağıtım Paketi (`v0.8.1`):** `C:\Users\adems\Desktop\Ombolix_Proje\Saved\OmbolixPackage` (`RunUAT.bat BuildPlugin -TargetPlatforms=Win64 -Rocket` -> **`ExitCode=0`**, `1m 4s`, `BUILD SUCCESSFUL`).
- **Headless UE5 Testleri (`v0.8.1`):** `UnrealEditor-Cmd.exe` (`Ombolix`) -> **`TEST_EXIT_CODE=0`** (`39` test: `36` succeeded + `3` warnings, **`0 Failed`**; eklentinin **`15/15`** `Ombolix.*` testi tam `Success`).
- **Canlı CI/CD Commandlet (`-run=OmbolixAudit -FailOnCritical`):** `UnrealEditor-Cmd.exe` -> **`COMMANDLET_FAILONCRIT_EXIT_CODE=0`** (`OMBOLIX_DarkFantasy_Demo` kalibre Skor: **`82/100`**, `16` bulgu [`0` Kritik, `6` Uyarı Material/BP, `10` Bilgi Reference Chain], çıktılar: `Saved/OmbolixCI_v081/`).
- **Dokümanlar:** `README.md` ve `MEGAGRANTS_PITCH.md` `v0.8.1` gerçek kanıtlarıyla güncellendi.

---

## 2. Tamamlanan Fazlar (Faz 0 – Faz 8.5 Tamamı Mühürlendi)

- **Faz 0 – Faz 8:** Kalıcı kurallar, `OmbolixBridge` incelemesi, NTFS Junction, `LogOmbolix`, `TWeakPtr`/`GameThread`, `FTSTicker` Reference Guard, `UOmbolixSettings`, `FOmbolixActionExecutor` (7 aksiyon), `FOmbolixBackendManager`, modüler `providers/`, `FOmbolixAssetAuditor` (VRAM/StaticMesh/Material + `BatchOptimizeTextures` + `EnableNaniteForStaticMesh`), `FOmbolixBlueprintAnalyzer`, `FOmbolixViewportCapture` (Multimodal Vision), `FOmbolixReferenceGraph`, `FOmbolixLevelAuditor`, `FOmbolixBenchmarkTracker`, `UOmbolixAuditCommandlet`, `FOmbolixReportExporter`.
- **Faz 8.5 (Kalibrasyon, Eksik Stres Testleri & `v0.8.1` Doküman Eşitleme):**
  - `FOmbolixReferenceGraph` UE5 üretim eşikleri (`>= 250 MB` / `>= 150` ref `Critical`, `>= 100 MB` / `>= 80` ref `Warning`, altı `Info`).
  - `FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings`: kategori başına max `35` puan ceza tavanı (`MaxPenaltyPerCategory = 35`).
  - `Ombolix.Audit.LevelAuditorShadowOverlap` (`SpawnedLights=4, LightingFindings=4`) + `Ombolix.Benchmark.ScoreAndDelta` (`SingleCatFloodScore=65/100`) eklendi ve doğrulandı (`15/15` `Ombolix.*` `Success`).
  - Canlı `-run=OmbolixAudit -FailOnCritical` -> `ExitCode=0`, kalibre skor **`82/100`** (`0` Kritik, `6` Uyarı, `10` Bilgi).
  - `README.md` ve `MEGAGRANTS_PITCH.md` `v0.8.1` kanıtlarıyla eşitlendi; `RunUAT.bat BuildPlugin` `ExitCode=0`.

---

## 3. Sıradaki Tek Adım (Onay Bekliyor)

- `v0.8.1` yerel Git'e mühürlendi; proje artık doğrudan GitHub'a (`git remote add origin` + `git push`), Epic MegaGrants başvurusuna veya UE 5.8.4 Editör içi 3 dakikalık demo çekimine hazır.
