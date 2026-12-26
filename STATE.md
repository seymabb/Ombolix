# Ombolix Proje — Canlı Durum Kilidi (STATE.md)

- **Son Güncelleme:** 26.12.2026 13:56 (UTC+3)
- **Çalışma Alanı:** `C:\Users\adems\Desktop\Ombolix_Proje`
- **Yol Haritası:** `ROADMAP.md`

---

## 1. Doğrulanmış Mevcut Durum

- **Çalışma Modeli:** Faz-Otonom Döngü aktif (`AGENTS.md` + `.agents/rules/ombolix-engineering.md`).
- **Git Deposu:** Yerel `main` dalı aktif — `v0.6.0` (`8ce5de8`) -> `v0.7.0` (`3318350`) -> `v0.8.0` (`a38b4fd`) -> `v0.8.1` (`258a488`) -> `v0.8.2` (`a736031`) -> `v0.9.0` (`72c9320`) -> `v1.0.0-rc1` (`feat: Ombolix v1.0.0-rc1 - configurable rules engine, physics/packaging auditor, and SARIF/JUnit CI exports`); `.env`, `Saved/`, `Binaries/`, `Intermediate/` hariç.
- **Backend (`v0.3.0` + Vision + Budget Shield):** `OmbolixBackend` — `budget_guard.py` (`OMBOLIX_DAILY_BUDGET_USD`, `GET /api/v1/budget`, otomatik ücretsiz fallback), 8 aksiyon Pydantic şeması, **`20/20` `pytest` (`0.43s`, `ExitCode=0`)**.
- **UE5 Ortamı:** Unreal Engine **5.8.4** (`C:\Program Files\Epic Games\UE_5.8`), Visual Studio **18 Insiders** / **MSVC 14.52.37025** + Windows SDK `10.0.26100.0`.
- **Hedef Proje:** `C:\Users\adems\Documents\Unreal Projects\OMBOLIX_DarkFantasy_Demo\OMBOLIX_DarkFantasy_Demo.uproject`
- **Eklenti Bağlantısı (NTFS Junction):** `...\OMBOLIX_DarkFantasy_Demo\Plugins\Ombolix` -> `C:\Users\adems\Desktop\Ombolix_Proje\Ombolix`
- **Bağımsız Dağıtım Paketi (`v1.0.0-rc1`):** `C:\Users\adems\Desktop\Ombolix_Proje\Saved\OmbolixPackage` (`RunUAT.bat BuildPlugin -TargetPlatforms=Win64 -Rocket` -> **`ExitCode=0`**, `1m 3s`, `BUILD SUCCESSFUL`).
- **Headless UE5 Testleri (`v1.0.0-rc1`):** `UnrealEditor-Cmd.exe` (`Ombolix`) -> **`TEST_EXIT_CODE=0`** (`49` test: `45` succeeded + `4` warnings, **`0 Failed`**; eklentinin **`25/25`** `Ombolix.*` testi tam `Success`).
- **Canlı CI/CD Commandlet (`v1.0.0-rc1`):** `-run=OmbolixAudit -FailOnCritical` -> **`ExitCode=0`**, Skor **`82/100`** (`0` Kritik, `6` Uyarı, `10` Bilgi), çıktılar: `ombolix_ci_report.sarif` (`10,055 B`), `ombolix_ci_report.junit.xml` (`3,379 B`), `.json`, `.md`, `.html`, `baseline.json`.

---

## 2. Tamamlanan Fazlar (Faz 0 – Faz 10 `v1.0.0-rc1` Tamamı Mühürlendi)

- **Faz 0 – Faz 9 (`v0.9.0`):** Çekirdek eklenti, 8 `FScopedTransaction` aksiyonu, VRAM/Mesh/Material/Blueprint/Level/ReferenceGraph denetçileri, Multimodal Vision, Runtime Profiler, Sağlık Skoru, API Bütçe Kalkanı, Red-Team stres sertleştirmesi.
- **Faz 10 (`v1.0.0-rc1` — Stüdyo Kural Motoru, Fizik/Ses/Paketleme Denetçisi & SARIF/JUnit CI):**
  - **Adım 10.1.1 (`OmbolixRulesConfig.h/.cpp`, `Config/OmbolixRules.default.json`):** Özelleştirilebilir eşikler + `-RulesFile=<path>` + bozuk JSON'da güvenli varsayılan (`Build.bat` `ExitCode=0`, `7.19s`).
  - **Adım 10.2.1 (`OmbolixPackagingAuditor.h/.cpp`):** Chaos Physics `CTF_UseComplexAsSimple` (`Critical`), `UObjectRedirector` (`Warning`), streaming kapalı büyük `USoundWave` (`Warning`) + tek `FScopedTransaction` içinde `FixComplexCollisionToDefault` (`Build.bat` `ExitCode=0`, `10.16s`).
  - **Adım 10.3.1 (`OmbolixReportExporter`, `OmbolixAuditCommandlet`):** **SARIF 2.1.0** + **JUnit XML** dışa aktarıcıları (`Build.bat` `ExitCode=0`, `9.27s`).
  - **Adım 10.4.1 (`OmbolixAutomationTests.cpp` + Doğrulama):** `Rules.CustomOverrideAndFallback`, `Stress.ComplexCollisionFixAndUndo` (`CaughtCrit=1, Fixed=1, UndoOk=1, RevertedToComplex=1`), `Export.SarifAndJUnitValid` -> `Build.bat` `0` (`7.82s`), `pytest` `20/20` (`0.43s`), headless `49` test (`25/25` `Ombolix.*` `Success`, `0 Failed`), canlı Commandlet SARIF/JUnit (`ExitCode=0`), `RunUAT.bat BuildPlugin` (`ExitCode=0`, `1m 3s`).

---

## 3. Sıradaki Tek Adım (Onay Bekliyor)

- `v1.0.0-rc1` yerel Git'e mühürlendi; 10 Ocak'taki UI makyajı ve ücretli sağlayıcı aktivasyonu öncesi çekirdek UE 5.8 C++ + CI/CD platformu sürüm adayı seviyesinde hazır. İstersen GitHub uzak deposuna (`git push`) çıkabiliriz.
