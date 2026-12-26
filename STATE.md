# Ombolix Proje — Canlı Durum Kilidi (STATE.md)

- **Son Güncelleme:** 26.12.2026 18:22 (UTC+3)
- **Çalışma Alanı:** `C:\Users\adems\Desktop\Ombolix_Proje`
- **Yol Haritası:** `ROADMAP.md` | **Değişiklik Günlüğü:** `CHANGELOG.md` | **Dokümanlar:** `docs/` (`5` belge: `ARCHITECTURE`, `CI_CD_INTEGRATION`, `CUSTOM_RULES_GUIDE`, `MEGAGRANTS_APPLICATION_PACK`, `DEMO_VIDEO_SCRIPT`)

---

## 1. Doğrulanmış Mevcut Durum

- **Çalışma Modeli:** Faz-Otonom Döngü aktif (`AGENTS.md` + `.agents/rules/ombolix-engineering.md`).
- **Git Deposu:** Yerel `main` dalı + GitHub `origin/main` (`https://github.com/seymabb/Ombolix.git`) senkron — **`v1.0.0-rc5`** (`Latest` Release; `v1.0.0-rc4` ve `v1.0.0-rc3` `Pre-release`); `.env`, `Saved/`, `Binaries/`, `Intermediate/` hariç.
- **Backend (`v0.3.0` + Vision + Budget Shield + Chaos-Hardened):** `OmbolixBackend` — **`26/26` `pytest` (`1.09s`, `ExitCode=0`)** (`20` API/bütçe + `6` kaos senaryosu).
- **UE5 Ortamı:** Unreal Engine **5.8.4** (`C:\Program Files\Epic Games\UE_5.8`), Visual Studio **18 Insiders** / **MSVC 14.52.37025** + Windows SDK `10.0.26100.0`.
- **Hedef Proje:** `C:\Users\adems\Documents\Unreal Projects\OMBOLIX_DarkFantasy_Demo\OMBOLIX_DarkFantasy_Demo.uproject`
- **Final Dağıtım & Release Arşivi (`v1.0.0-rc5` — Gerçek GPU VRAM + Kalibre Skor + `-MaxAssets=0` + Clean-Room Doğrulandı):**
  - `RunUAT.bat BuildPlugin -TargetPlatforms=Win64 -Rocket` -> **`ExitCode=0`** (`BUILD SUCCESSFUL`).
  - `Saved/Releases/Ombolix_v1.0.0-rc5_UE5.8_Win64.zip` (`18,515,329` bayt, `SHA256: 075678925e69082ad37dc6183b1f060855a42e9db7a097250673a02938b13175`, `INTEGRITY_GATE_PASSED=True`, `SECRET_SCAN_CLEAN=True`).
  - **Clean-Room Sıfır Blueprint-Only Proje Testi (`v1.0.0-rc5`):** C++ derlemesi olmadan `-run=OmbolixAudit -Profile=Mobile_VR -MaxAssets=0` -> **`ExitCode=0`**, `Success - 0 error(s), 0 warning(s)`, `Mobile_VR.json` (`MaxAssets=UNLIMITED`) yüklendi, `6` çıktı dosyası üretildi ve geçici test klasörü silindi.
- **Headless UE5 Testleri:** `UnrealEditor-Cmd.exe` (`Ombolix`) -> **`TEST_EXIT_CODE=0`** (`54` test: `50` succeeded + `4` warnings, **`0 Failed`**; eklentinin **`30/30`** `Ombolix.*` testi tam `Success`, yeni `CompressedVramEstimate` + `CalibratedCurve` dahil).
- **Gerçek AAA Tam Proje Benchmark (`LyraStarterGame`, UE 5.8.4 — `-MaxAssets=0`, Gerçek GPU Sıkıştırılmış VRAM & Kalibre Skor):**
  - Tarama Kapsamı: **`419`** asset (`UTexture2D`/`UStaticMesh`/`UMaterial`) + **`127`** Blueprint + Packaging + **`2,840`** Reference Graph kök paketi (`0` C++ derleme).
  - **`PC_AAA` (`-MaxAssets=0`):** `ExitCode=0`, commandlet süresi **`11.22s`** (duvar saati `32.44s`, Peak RAM `2,917 MB`), **`45/100`**, **`96` bulgu** (`7` Kritik, `89` Uyarı, `0` Bilgi), **`635.98 MB`** gerçek GPU sıkıştırılmış VRAM tasarrufu (`SARIF 51.8 KB`, `JUnit 33.6 KB`).
  - **`Mobile_VR` (`-MaxAssets=0`):** `ExitCode=0`, commandlet süresi **`10.38s`** (duvar saati `27.41s`, Peak RAM `2,920 MB`), **`31/100`**, **`155` bulgu** (`90` Kritik, `65` Uyarı, `0` Bilgi), **`849.99 MB`** gerçek GPU sıkıştırılmış VRAM tasarrufu (`SARIF 82.8 KB`, `JUnit 53.7 KB`).
  - **Öne Çıkan Gerçek Lyra Bulguları:** `SmokeSwirl_3_Flipbook_CHANNELPACK` (`8192×8192`, `85.33 MB` gerçek GPU VRAM), `T_FootStep_Decal` (`4096×2048` HDR, `85.33 MB`), `T_Quinn_01_N`/`T_Manny_01_N`/`T_Shotgun_N` (`4096×4096` BC5, `21.33 MB`), `B_CharacterSelection` (`110` zincirleme HardRef, **`512.13 MB`**, Derinlik `6`), `M_MannequinSmear` (`270` ifade), `M_UI_Base_HealthBar` (`320` ifade), `2× TMGS_NoMipmaps`, `2× UObjectRedirector`.

---

## 2. Tamamlanan Fazlar ve Görevler (Faz 0 – Faz 11 + Görev 1–4 `v1.0.0-rc3`)

- **Faz 0 – Faz 11 (`v1.0.0-rc2`):** Tüm çekirdek eklenti modülleri, 8 `FScopedTransaction` aksiyonu, 4 gerçek `UndoTransaction` çözücüsü, VRAM/Mesh/Material/Blueprint/Level/ReferenceGraph/Packaging denetçileri, Multimodal Vision, Runtime Profiler, Sağlık Skoru, API Bütçe Kalkanı, Platform Profilleri, SARIF 2.1 + JUnit XML.
- **Görev 1 (Clean-Room ZIP Doğrulaması — `a5e4b43`):** `FilterPlugin.ini` JSON profil paketi düzeltmesi + `build_release.ps1` bütünlük kapısı + sıfır Blueprint-only proje kanıtı.
- **Görev 2 (Backend Kaos & Dayanıklılık — `aacb43d`):** 6 kaos senaryosu (`26/26` `pytest`) + 4 gerçek güvenlik/çökme yaması (`budget_guard` tip/NaN koruması, `sanitize_error_text` anahtar maskeleme, Base64 doğrulayıcı, bozuk `<OMBOLIX_ACTION>` temizliği).
- **Görev 3 (Stüdyo Doküman Paketi — `61c9400`):** `docs/ARCHITECTURE.md`, `docs/CI_CD_INTEGRATION.md`, `docs/CUSTOM_RULES_GUIDE.md` + link/JSON doğrulama.
- **Görev 4 (MegaGrants Paketi, Demo Senaryosu & Final `v1.0.0-rc3`):** `docs/MEGAGRANTS_APPLICATION_PACK.md`, `docs/DEMO_VIDEO_SCRIPT.md`, güncellenen `README.md`/`CHANGELOG.md`, `test_resilience.py` sentetik anahtar false-positive düzeltmesi, `Ombolix_v1.0.0-rc3_UE5.8_Win64.zip` + `.sha256` + `v1.0.0-rc3` tag (`origin/main` push edildi).
- **UI & Backend Bağlantı İyileştirmesi (3 Sekmeli Slate Panel):**
  - `SOmbolixPanel` 3 temiz sekmeye (`SWidgetSwitcher`) ayrıldı: (1) **Denetim (Offline)** — Profil seçici (`Indie_Strict`/`PC_AAA`/`Mobile_VR`), `Projeyi Tara (Offline Audit)`, Sağlık Skoru (`XX / 100`) + Kritik/Uyarı/Bilgi sayaçları, kaydırılabilir renkli bulgular, `HTML/MD/SARIF` rapor dışa aktarma; (2) **Onarım & Ölçüm (Offline)** — `BatchFixTextureMipmaps`, `OptimizeOverlappingMovableLights`, `FixComplexCollisionToDefault`, `DisableUnnecessaryStaticMeshTicks` (tek `FScopedTransaction` / `Ctrl+Z`) ve `Anlik FPS / Darbogaz Olc` (`OmbolixRuntimeProfiler`); (3) **AI & Vision (Opsiyonel)** — Canlı Backend durumu, `Backend Baslat / Yeniden Baslat`, `GET /api/v1/budget` günlük bütçe özeti, açık çevrimdışı uyarı bandı, sohbet, Viewport Vision ve `<OMBOLIX_ACTION>` Onayla/Reddet kartı.
  - `FOmbolixBackendManager`: `FetchBudgetAsync`, detaylı `LastErrorMessage`, NTFS Junction/symlink (`std::filesystem::weakly_canonical`) + `.venv` Python otomatik algılama ve `FCoreDelegates::OnPreExit` + `ShutdownModule` güvenli `TerminateProc(..., true)` kapanış garantisi eklendi.
  - Doğrulama: `Build.bat` (`BUILD_EXIT_CODE=0`, `6.58s`, `0` hata/uyarı) + `UnrealEditor-Cmd.exe` (`TEST_EXIT_CODE=0`, `28/28` `Ombolix.*` `Success`, `0 Failed`, port 8000 `uvicorn` artığı `0`).
- **MegaGrants Başvuru Paketi Güncellemesi:** `docs/MEGAGRANTS_APPLICATION_PACK.md` içine gerçek GitHub repo/release URL'leri (`https://github.com/seymabb/Ombolix`, `.../releases/tag/v1.0.0-rc3`), *"Why Not Built-In UE5 Tools?"* karşılaştırma tablosu (`Unreal Insights`, `Size Map`, `Data Validation` vs Ombolix) ve *"Explicit v1.0 Non-Goals & v2.0 Roadmap"* (Blender `bpy` LOD/Decimate/Collision köprüsü) eklendi; `4c3c422` UI commit'i ile birlikte `origin/main`'e push edildi.

- **Release `v1.0.0-rc4` (3 Sekmeli UI + Sertleştirilmiş Win64 Paketi):** `CHANGELOG.md` ve `docs/MEGAGRANTS_APPLICATION_PACK.md` (`v1.0.0-rc4` linki) güncellendi; `RunUAT.bat BuildPlugin` (`ExitCode=0`), `build_release.ps1 -Version v1.0.0-rc4` (`18,474,410 B`, `INTEGRITY_GATE_PASSED=True`, `SECRET_SCAN_CLEAN=True`), Clean-Room Blueprint-only testi (`ExitCode=0`, `0` hata/uyarı, `6` rapor) ve `pytest` (`26/26`) doğrulandı; GitHub Actions CI (`51947906000`, `16s`) **yeşil (`completed / success`)**, `v1.0.0-rc4` `Latest` Release olarak yayınlandı (`v1.0.0-rc3` `Pre-release`), repo açıklaması/8 etiket ve canlı `README.md` rozetleri eklendi.

- **Gerçek AAA Lyra Starter Game Benchmark (`v1.0.0-rc4`):** Önceden derlenmiş `Ombolix_v1.0.0-rc4_UE5.8_Win64.zip` `LyraStarterGame\Plugins\Ombolix` içine kopyalanarak C++ derlemesiz `-Profile=PC_AAA` (`11.97s`, `3/100`, `60` bulgu, `2,079.95 MB`) ve `-Profile=Mobile_VR` (`10.91s`, `0/100`, `91` bulgu, `2,733.00 MB`) ölçümleri alındı; `docs/MEGAGRANTS_APPLICATION_PACK.md` ve `README.md` gerçek verilerle güncellendi.

- **Gerçek GPU VRAM + Kalibre Skor + Tam Tarama (`-MaxAssets=0`) + CI PR Kapısı:** `OmbolixAssetAuditor` gerçek `CompressionSettings`/`PixelFormat` BPP hesabı (`BC1=0.5`, `BC3/BC5/BC7=1.0`, `RGBA8=4.0`, `HDR=8.0`), `OmbolixBenchmarkTracker` 2-rejimli üstel azalan skor eğrisi, `OmbolixAuditCommandlet` `-MaxAssets=0` tam tarama modu, `examples/ci/ombolix-pr-gate.yml` PR regresyon kapısı şablonu ve 2 yeni test (`30/30` `Ombolix.*` `Success`, `26/26` `pytest`) ile tam-tarama Lyra sonuçları (`PC_AAA: 45/100, 635.98 MB`; `Mobile_VR: 31/100, 849.99 MB`) mühürlendi.

- **Release `v1.0.0-rc5` (Gerçek GPU VRAM + Kalibre Skor + `-MaxAssets=0` Win64 Paketi):** `CHANGELOG.md` ve `docs/MEGAGRANTS_APPLICATION_PACK.md` `v1.0.0-rc5` olarak güncellendi; `Ombolix_v1.0.0-rc5_UE5.8_Win64.zip` (`18,515,329 B`, `INTEGRITY_GATE_PASSED=True`, `SECRET_SCAN_CLEAN=True`), Clean-Room `-Profile=Mobile_VR -MaxAssets=0` testi (`ExitCode=0`, `0` hata/uyarı, `6` rapor) doğrulandı; `v1.0.0-rc5` `Latest` olarak yayınlandı (`v1.0.0-rc4` `Pre-release`).

---

## 3. Sıradaki Tek Adım (Onay Bekliyor)

- **`Ombolix v1.0.0-rc5`** GitHub'da `Latest` Release olarak yayınlandı. MegaGrants başvurusu öncesi kalan tek insan adımı: Unreal Editor'de Lyra üzerinde 3 sekmeli `SOmbolixPanel` ile canlı görsel doğrulama ve [DEMO_VIDEO_SCRIPT.md](file:///c:/Users/adems/Desktop/Ombolix_Proje/docs/DEMO_VIDEO_SCRIPT.md) ile 3 dakikalık demo video kaydı (`[PENDING: DEMO_VIDEO_URL]`).
