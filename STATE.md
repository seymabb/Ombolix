# Ombolix Proje — Canlı Durum Kilidi (STATE.md)

- **Son Güncelleme:** 26.12.2026 13:48 (UTC+3)
- **Çalışma Alanı:** `C:\Users\adems\Desktop\Ombolix_Proje`
- **Yol Haritası:** `ROADMAP.md`

---

## 1. Doğrulanmış Mevcut Durum

- **Çalışma Modeli:** Faz-Otonom Döngü aktif (`AGENTS.md` + `.agents/rules/ombolix-engineering.md`).
- **Git Deposu:** Yerel `main` dalı aktif — `v0.6.0` (`8ce5de8`) -> `v0.7.0` (`3318350`) -> `v0.8.0` (`a38b4fd`) -> `v0.8.1` (`258a488`) -> `v0.8.2` (`a736031`) -> `v0.9.0` (`feat: Ombolix v0.9.0 - runtime frame profiler, auto-fix solvers, and API budget shield`); `.env`, `Saved/`, `Binaries/`, `Intermediate/` hariç.
- **Backend (`v0.3.0` + Vision + Budget Shield):** `OmbolixBackend` — `budget_guard.py` (`OMBOLIX_DAILY_BUDGET_USD`, varsayılan `$2.00`, `GET /api/v1/budget`, bütçe aşımı/hata durumunda otomatik `gemini`/`ollama` fallback), 8 aksiyon Pydantic şeması (`fix_overlapping_lights` dahil), **`20/20` `pytest` (`0.49s`, `ExitCode=0`)**.
- **UE5 Ortamı:** Unreal Engine **5.8.4** (`C:\Program Files\Epic Games\UE_5.8`), Visual Studio **18 Insiders** / **MSVC 14.52.37025** + Windows SDK `10.0.26100.0`.
- **Hedef Proje:** `C:\Users\adems\Documents\Unreal Projects\OMBOLIX_DarkFantasy_Demo\OMBOLIX_DarkFantasy_Demo.uproject`
- **Eklenti Bağlantısı (NTFS Junction):** `...\OMBOLIX_DarkFantasy_Demo\Plugins\Ombolix` -> `C:\Users\adems\Desktop\Ombolix_Proje\Ombolix`
- **Bağımsız Dağıtım Paketi (`v0.9.0`):** `C:\Users\adems\Desktop\Ombolix_Proje\Saved\OmbolixPackage` (`RunUAT.bat BuildPlugin -TargetPlatforms=Win64 -Rocket` -> **`ExitCode=0`**, `55s`, `BUILD SUCCESSFUL`).
- **Headless UE5 Testleri (`v0.9.0`):** `UnrealEditor-Cmd.exe` (`Ombolix`) -> **`TEST_EXIT_CODE=0`** (`46` test: `43` succeeded + `3` warnings, **`0 Failed`**; eklentinin **`22/22`** `Ombolix.*` testi tam `Success`).

---

## 2. Tamamlanan Fazlar (Faz 0 – Faz 9 `v0.9.0` Tamamı Mühürlendi)

- **Faz 0 – Faz 8.5 & Red-Team (`v0.8.2`):** Tüm çekirdek eklenti modülleri, denetçiler, Viewport Vision, Sağlık Skoru, CI/CD Commandlet, thread-safety sertleştirmesi ve canlı Gemini Vision E2E.
- **Faz 9 (`v0.9.0` — Runtime Telemetri, Otomatik Çözücüler & API Bütçe Kalkanı):**
  - **Adım 9.1.1 (`OmbolixRuntimeProfiler.h/.cpp` + `OmbolixReportExporter` + `SOmbolixPanel`):** `CaptureCurrentFrameSample()` (headless güvenli), `AnalyzeSamples` (`AvgFps`, `P95FrameMs`, `>16.67ms` `SpikeCount`, `BottleneckType`), `ExportSummaryJson` -> AI bağlamı ve `.md`/`.html` raporlara bağlandı (`Build.bat` `ExitCode=0`, `10.57s`).
  - **Adım 9.2.1 (`OmbolixAssetAuditor`, `OmbolixLevelAuditor`, `OmbolixActionExecutor`):** Tek `FScopedTransaction` içinde `BatchFixTextureMipmaps`, `OptimizeOverlappingMovableLights` ve `fix_overlapping_lights` aksiyonu (`Build.bat` `ExitCode=0`, `13.51s`).
  - **Adım 9.3.1 (`OmbolixBackend/budget_guard.py`, `main.py`, `tests/test_api.py`):** Günlük maliyet defteri, `GET /api/v1/budget`, bütçe aşımında otomatik ücretsiz fallback (`pytest` **`20/20`**, `0.49s`, `ExitCode=0`).
  - **Adım 9.4.1 (`OmbolixAutomationTests.cpp` + Paketleme):** `Profiler.BottleneckAndP95` (`AvgFps=75.2, P95=25.00ms, Spikes=10, Bottleneck=GPU`), `Stress.MipmapFixAndUndo` (`Fixed=1, UndoOk=1, RevertedToNoMipmaps=1`), `Stress.OverlappingLightsFixAndUndo` (`Optimized=1, RemainingOverlap=0, UndoOk=1, RestoredCastShadows=1`), `Stress.ScalePerformance` (`1000` bulgu -> **`0.163 ms`**) -> `Build.bat` `ExitCode=0` (`5.36s`), headless `46` test (`0 Failed`, `22/22` `Ombolix.*` `Success`), `RunUAT.bat BuildPlugin` `ExitCode=0` (`55s`).

---

## 3. Sıradaki Tek Adım (Onay Bekliyor)

- `v0.9.0` yerel Git'e mühürlendi; 10 Ocak'ta ücretli sağlayıcı anahtarlarını `.env`'e ekleyip UI görsel makyajını yapmak veya şimdi GitHub'a push / UE 5.8.4 Editör içi canlı görsel doğrulamaya geçmek için hazır.
