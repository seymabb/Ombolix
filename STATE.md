# Ombolix Proje — Canlı Durum Kilidi (STATE.md)

- **Son Güncelleme:** 26.12.2026 11:47 (UTC+3)
- **Çalışma Alanı:** `C:\Users\adems\Desktop\Ombolix_Proje`
- **Yol Haritası:** `ROADMAP.md`

---

## 1. Doğrulanmış Mevcut Durum

- **Çalışma Modeli:** Faz-Otonom Döngü aktif (`AGENTS.md` + `.agents/rules/ombolix-engineering.md`).
- **Backend (`v0.3.0`):** `OmbolixBackend` — `providers/` (`Gemini` aktif; `Claude`, `DeepSeek`, `OpenAI`, `Ollama` 10 Ocak'ta `.env` anahtarıyla tak-çalıştır), 6 aksiyon Pydantic şeması, `15/15` çevrimdışı `pytest` (`0.60s`, `ExitCode=0`), GitHub Actions CI (`.github/workflows/ci.yml`), `setup_backend.bat`.
- **UE5 Ortamı:** Unreal Engine **5.8.4** (`C:\Program Files\Epic Games\UE_5.8`), Visual Studio **18 Insiders** / **MSVC 14.52.37025** + Windows SDK `10.0.26100.0`.
- **Hedef Proje:** `C:\Users\adems\Documents\Unreal Projects\OMBOLIX_DarkFantasy_Demo\OMBOLIX_DarkFantasy_Demo.uproject`
- **Eklenti Bağlantısı (NTFS Junction):** `...\OMBOLIX_DarkFantasy_Demo\Plugins\Ombolix` -> `C:\Users\adems\Desktop\Ombolix_Proje\Ombolix`
- **Bağımsız Dağıtım Paketi:** `C:\Users\adems\Desktop\Ombolix_Proje\Saved\OmbolixPackage` (`RunUAT.bat BuildPlugin` -> **`ExitCode=0`**, `1m 29s`, 17/17 aksiyon).
- **Depo Hijyeni & Vitrin:** MIT `LICENSE`, UE 5.8 + Python `.gitignore` (`.env` korumalı, `0` sızıntı), İngilizce+Türkçe `README.md`, `MEGAGRANTS_PITCH.md` (3 dk demo senaryosu dahil).

---

## 2. Tamamlanan Fazlar (Faz 0 – Faz 6 Tamamı Mühürlendi)

- **Faz 0 – Faz 1:** Kalıcı kurallar, `OmbolixBridge` incelemesi, NTFS Junction, `LogOmbolix`, `TWeakPtr` + `GameThread`, `FTSTicker` time-sliced `OmbolixReferenceGuard`, IWYU temizliği (Runtime doğrulandı).
- **Faz 2 (2.1 – 2.4):** `UOmbolixSettings` (`Project -> Plugins -> Ombolix`), `FOmbolixActionExecutor` (3 temel aksiyon), tıklanabilir `ContentBrowser` Reference Guard, onaylı aksiyon kartı ve headless Automation testleri.
- **Faz 3 (3.1 – 3.4):** `FOmbolixBackendManager` (otomatik gizli `uvicorn` + durum çubuğu), 3 stüdyo aksiyonu (`set_light_properties`, `rename_selected_actors`, `duplicate_selected_actors`), modüler `providers/` altyapısı (`PreferredProvider`, `RoutingPolicy`).
- **Faz 4 (4.1 – 4.4):** `FOmbolixAssetAuditor` (VRAM/Texture/StaticMesh + `FScopedTransaction` `OptimizeTextureMaxSize`), `FOmbolixBlueprintAnalyzer` (`UEdGraph` `Event Tick` + karmaşıklık), ayrı Denetim Raporu UI + Gemini bağlamı.
- **Faz 5 (5.1 – 5.4):** `AuditMaterials` (`UMaterial`), `FOmbolixReportExporter` (`.md`/`.html`), `30/30` headless UE 5.8.4 Automation testi (`Ombolix.*` `9/9`, sentetik 4K `80.00 MB` VRAM tasarrufu, `3` gerçek Material + `3` gerçek Blueprint uyarısı), `RunUAT.bat BuildPlugin` (`ExitCode=0`).
- **Faz 6 (6.1 – 6.4 — MegaGrants Vitrini, Backend CI & Dağıtım Hijyeni):**
  - **Adım 6.1.1 & 6.1.2:** `OmbolixBackend/tests/test_api.py` (`15/15 passed` in `0.60s`, `PYTEST_EXIT_CODE=0`) + `.github/workflows/ci.yml`.
  - **Adım 6.2.1:** `LICENSE` (MIT), `.gitignore` (UE 5.8 + Python + `.env` koruması), `OmbolixBackend/setup_backend.bat`.
  - **Adım 6.3.1:** `README.md` (İngilizce ana vitrin, Mermaid mimari diyagramı, kanıt tablosu, kurulum/`BuildPlugin`/`.env` rehberi + Türkçe özet).
  - **Adım 6.4.1:** `MEGAGRANTS_PITCH.md` (Epic MegaGrants teknik özeti + saniye saniye 3 dk Önce/Sonra demo senaryosu).
  - **Güvenlik Taraması:** `.env` dışındaki tüm repo dosyalarında **0 gizli anahtar sızıntısı** (`SECRET_SCAN_CLEAN=0_LEAKS`, `GITIGNORE_HAS_ENV=True`).

---

## 3. Sıradaki Tek Adım (Onay Bekliyor)

- Proje artık GitHub'a yüklenmeye, Epic MegaGrants başvurusuna ve 10 Ocak'ta çoklu-sağlayıcı anahtarlarıyla genişlemeye %100 hazır. İstersen burada bitirelim veya Git başlatma / ilk commit / ek bir özellik için talimatını alayım.
