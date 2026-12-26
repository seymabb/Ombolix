# Ombolix Proje — Canlı Durum Kilidi (STATE.md)

- **Son Güncelleme:** 26.12.2026 12:04 (UTC+3)
- **Çalışma Alanı:** `C:\Users\adems\Desktop\Ombolix_Proje`
- **Yol Haritası:** `ROADMAP.md`

---

## 1. Doğrulanmış Mevcut Durum

- **Çalışma Modeli:** Faz-Otonom Döngü aktif (`AGENTS.md` + `.agents/rules/ombolix-engineering.md`).
- **Git Deposu:** Yerel `main` dalı aktif — `v0.6.0` baseline (`8ce5de8`) + `v0.7.0` Faz 7 commit'i (`feat: Ombolix v0.7.0 - viewport vision, reference memory graph, and batch auto-repair`); `.env`, `Saved/`, `Binaries/`, `Intermediate/` hariç tutulduğu doğrulandı.
- **Backend (`v0.3.0` + Multimodal Vision):** `OmbolixBackend` — `providers/` (`Gemini` aktif + multimodal `inlineData` görsel desteği; `Claude`, `DeepSeek`, `OpenAI`, `Ollama` 10 Ocak'ta `.env` anahtarıyla tak-çalıştır, görsel yoksa/desteklemiyorsa zarif metin fallback), 7 aksiyon Pydantic şeması (`organize_scene_outliner` dahil), `17/17` çevrimdışı `pytest` (`0.72s`, `ExitCode=0`), GitHub Actions CI (`.github/workflows/ci.yml`), `setup_backend.bat`.
- **UE5 Ortamı:** Unreal Engine **5.8.4** (`C:\Program Files\Epic Games\UE_5.8`), Visual Studio **18 Insiders** / **MSVC 14.52.37025** + Windows SDK `10.0.26100.0`.
- **Hedef Proje:** `C:\Users\adems\Documents\Unreal Projects\OMBOLIX_DarkFantasy_Demo\OMBOLIX_DarkFantasy_Demo.uproject`
- **Eklenti Bağlantısı (NTFS Junction):** `...\OMBOLIX_DarkFantasy_Demo\Plugins\Ombolix` -> `C:\Users\adems\Desktop\Ombolix_Proje\Ombolix`
- **Bağımsız Dağıtım Paketi (`v0.7.0`):** `C:\Users\adems\Desktop\Ombolix_Proje\Saved\OmbolixPackage` (`RunUAT.bat BuildPlugin -TargetPlatforms=Win64 -Rocket` -> **`ExitCode=0`**, `57s`, 19/19 aksiyon).
- **Headless UE5 Testleri:** `UnrealEditor-Cmd.exe` (`Ombolix`) -> **`TEST_EXIT_CODE=0`** (`36` test: `33` succeeded + `3` warnings, **`0 Failed`**; eklentinin `12/12` `Ombolix.*` testi tam `Success`).

---

## 2. Tamamlanan Fazlar (Faz 0 – Faz 7 Tamamı Mühürlendi)

- **Faz 0 – Faz 6:** Kalıcı kurallar, `OmbolixBridge` incelemesi, NTFS Junction, `LogOmbolix`, `TWeakPtr`/`GameThread`, `FTSTicker` Reference Guard, `UOmbolixSettings`, `FOmbolixActionExecutor` (6 aksiyon), `FOmbolixBackendManager`, modüler `providers/`, `FOmbolixAssetAuditor` (VRAM/StaticMesh/Material + `FScopedTransaction` `OptimizeTextureMaxSize`), `FOmbolixBlueprintAnalyzer` (`UEdGraph`), `FOmbolixReportExporter` (`.md`/`.html`), `RunUAT.bat BuildPlugin`, `LICENSE`/`README.md`/`MEGAGRANTS_PITCH.md` ve `v0.6.0` Git baseline (`8ce5de8`).
- **Faz 7 (7.1 – 7.4 — Multimodal Viewport Vision, Transitive Referans Bellek Zinciri & Toplu Otomatik Onarım):**
  - **Adım 7.1.1 (`Ombolix.Build.cs`, `OmbolixViewportCapture.h/.cpp`):** `ImageWrapper` eklendi; `CaptureActiveViewportAsBase64` (`<=1024px`) + `EncodeRgbaBufferToBase64Jpeg` (`<=2MB` Base64 sınırı). `Build.bat` `ExitCode=0` (`14.61s`).
  - **Adım 7.1.2 (`OmbolixBackend`):** `ChatRequest.viewport_image_base64` (`<=2MB`) + `GeminiProvider` multimodal `inlineData` + diğer sağlayıcılarda zarif metin fallback. `pytest` `16/16` (`0.55s`, `ExitCode=0`).
  - **Adım 7.1.3 (`OmbolixHttpClient`, `SOmbolixPanel`):** **"Sahneyi Gor ve Analiz Et (Vision)"** butonu ve multimodal gönderim. `Build.bat` `ExitCode=0` (`10.13s`).
  - **Adım 7.2.1 (`OmbolixReferenceGraph.h/.cpp`, `SOmbolixPanel.cpp`):** Döngü korumalı BFS transitive hard reference + disk boyutu (MB) + en derin zincir (`A -> B -> C`) analizi, proje denetimine ve `LastProjectContext`'e bağlı. `Build.bat` `ExitCode=0` (`11.79s`).
  - **Adım 7.3.1 (`OmbolixAssetAuditor`, `OmbolixActionExecutor`, `OmbolixBackend`):** Tek `FScopedTransaction` içinde `BatchOptimizeTextures`, `EnableNaniteForStaticMesh` ve `organize_scene_outliner` (`Ombolix/Lighting|Meshes|Gameplay|Volumes`). `Build.bat` `ExitCode=0` (`11.21s`), `pytest` `17/17` (`0.72s`, `ExitCode=0`).
  - **Adım 7.4.1 (`OmbolixAutomationTests.cpp`):** `Ombolix.Vision.SyntheticJpegEncode` (`64x64 -> 1304 char`), `Ombolix.Audit.ReferenceGraphSafety` (`10` zincir, en ağır `BP_Combat_EnemySpawner`: `70` ref / `57.21 MB`) ve `Ombolix.ActionExecutor.OutlinerGuard` (`2` aktör düzenlendi). `Build.bat` `ExitCode=0` (`5.82s`), headless `UnrealEditor-Cmd.exe` `TEST_EXIT_CODE=0` (`0 Failed`).

---

## 3. Sıradaki Tek Adım (Onay Bekliyor)

- `v0.7.0` yerel Git'e mühürlendi ve `RunUAT.bat BuildPlugin` (`Win64 -Rocket`) `ExitCode=0` ile doğrulandı. İsteğe bağlı olarak GitHub uzak deposuna (`git remote add origin` + `git push`) yükleme veya UE 5.8.4 Editör içinde canlı Vision + Outliner + `Ctrl+Z` demosu çekilebilir.
