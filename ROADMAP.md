# Ombolix Proje — Kalıcı Yol Haritası (ROADMAP.md)

- **Oluşturulma Tarihi:** 25.12.2026 22:43 (UTC+3)
- **Çalışma Alanı:** `C:\Users\adems\Desktop\Ombolix_Proje`
- **Tamamlanan Fazlar:** Faz 0 (Altyapı & Denetim), Faz 1 (C++ Güvenlik/Thread/IWYU — Runtime Doğrulandı), Faz 2.1 (`UDeveloperSettings` Entegrasyonu — Derleme Doğrulandı).

---

## Faz 2.2 — `FScopedTransaction` Otonom Editör Aksiyon Katmanı (Aktif Faz)
- **Adım 2.2.1 (`Ombolix.Build.cs` + `OmbolixActionExecutor.h/.cpp`):**
  - `Ombolix.Build.cs` içine yalnızca gerekli editör modüllerini (`Engine`, `UnrealEd`) ekle.
  - `FOmbolixActionResult` yapısı (`bool bSuccess`, `FString Message`, `FString DataJson`) ve `FOmbolixActionExecutor` sınıfını oluştur.
  - Tüm aksiyonlarda `IsInGameThread()` kontrolü ve geçersiz JSON/parametre reddi zorunlu olsun.
  - 3 güvenli aksiyonu implemente et:
    1. `get_scene_summary` (salt-okunur): Aktif editör dünyasındaki (`GEditor->GetEditorWorldContext().World()`) level adı, toplam aktör sayısı ve seçili aktör listesini JSON olarak döndürür.
    2. `spawn_actor` (yazma — `FScopedTransaction` zorunlu): `PointLight`, `SpotLight`, `EmptyActor` tiplerinden birini verilen `label`, `location` (`x,y,z`) ile sahneye spawn eder; `FScopedTransaction` + `Modify()` + `SetActorLabel()` kullanır (tek `Ctrl+Z` ile tamamen silinir).
    3. `transform_selected_actors` (yazma — `FScopedTransaction` zorunlu): Seçili aktörlere `delta_location` veya `scale` uygular; her aktörde `Actor->Modify()` çağırır ve tek `Ctrl+Z` ile geri alınır.
  - `Build.bat` ile doğrula.
- **Adım 2.2.2 (`SOmbolixPanel` Güvenli Aksiyon Önizleme ve Onay Butonu):**
  - `SOmbolixPanel` içine "Sahne Ozeti Al" (read-only) ve test için güvenli bir "Test Isigi Ekle (Ctrl+Z)" aksiyon tetikleyicisi / JSON aksiyon yürütücü bağlantısı ekle; sonuçları sohbet akışına `LogOmbolix` ile yaz.
  - `Build.bat` ile doğrula.

---

## Faz 2.3 — Etkileşimli Reference Guard + UE5 Automation Testleri (Sonraki Faz)
- **Adım 2.3.1:** `SOmbolixPanel`'de bulunan yüksek Hard Reference asset'lerini düz metin yerine tıklanabilir satırlar yap; tıklandığında `ContentBrowser` modülü (`SyncBrowserToAssets`) ile ilgili asset'e doğrudan odaklan.
- **Adım 2.3.2:** `Source/Ombolix/Private/Tests/OmbolixAutomationTests.cpp` içinde UE5 `IMPLEMENT_SIMPLE_AUTOMATION_TEST` testlerini yaz (`UOmbolixSettings` varsayılanları, `FOmbolixActionExecutor` geçersiz JSON reddi ve `get_scene_summary` güvenliği).

---

## Faz 2.4 — Gemini Backend <-> UE5 Yapılandırılmış Aksiyon Köprüsü (Tamamlandı)
- **Adım 2.4.1 (`OmbolixBackend`):** `/api/v1/chat` uç noktasında Gemini'ye sahne özetini opsiyonel bağlam olarak gönder ve Gemini bir sahne aksiyonu önerdiğinde yapılandırılmış `proposed_action` JSON alanı döndür (Pydantic şemasıyla).
- **Adım 2.4.2 (`SOmbolixPanel`):** Backend'den `proposed_action` geldiğinde kullanıcıya **"Önerilen Aksiyonu Uygula (Ctrl+Z ile Geri Alınabilir)"** ve **"Reddet"** butonları göster; kullanıcı onaylamadan sahneye hiçbir yazma yapma.

---

## Faz 3.1 — Sıfır Terminal: Otomatik Backend Yönetimi + Durum Göstergesi (Aktif Faz)
- **Adım 3.1.1 (`OmbolixSettings.h/.cpp` + `OmbolixBackendManager.h/.cpp`):**
  - `UOmbolixSettings` içine `bAutoStartBackend` (`true`), `BackendDirectory` (boşsa otomatik tespit) ve `PythonExecutable` (`python`) ekle.
  - `FOmbolixBackendManager` ile `/health` kontrolü, kapalıysa gizli (`bLaunchHidden = true`) `uvicorn` başlatma ve `ShutdownModule` sırasında yalnızca kendi başlattığı süreci kapatma.
- **Adım 3.1.2 (`SOmbolixPanel` Durum Çubuğu):**
  - Panel üst barına canlı backend durumu (`Bagli` / `Kapali`) ve tek tık `Backend Yeniden Baslat` butonu ekle.

---

## Faz 3.2 — Stüdyo Seviyesi Otonom Aksiyonlar (`FScopedTransaction`)
- **Adım 3.2.1 (`OmbolixActionExecutor.h/.cpp`):** `set_light_properties`, `rename_selected_actors`, `duplicate_selected_actors` (`count` güvenlik sınırı `1..20`, `IsInGameThread()`, `FScopedTransaction` + `Modify()`).
- **Adım 3.2.2 (`OmbolixBackend/main.py`):** `ProposedActionParams` Pydantic şemasını ve sistem promptunu bu 3 yeni aksiyonla genişlet.

---

## Faz 3.3 — 10 Ocak'a Hazır Modüler Çoklu-Sağlayıcı Altyapısı (Tak-Çalıştır)
- **Adım 3.3.1 (`OmbolixBackend/providers/`):** `BaseLLMProvider`, aktif `GeminiProvider`, tak-çalıştır `AnthropicProvider`, `DeepSeekProvider`, `OpenAIProvider`, `OllamaProvider` + `GET /api/v1/providers`.
- **Adım 3.3.2 (`UOmbolixSettings` + `OmbolixHttpClient`):** `PreferredProvider` (`Auto`, `Gemini`, `Claude`, `DeepSeek`, `OpenAI`, `Ollama`) ve `RoutingPolicy` (`Auto`, `Fast`, `Coding`, `Architecture`) ayarlarını ekle ve `/api/v1/chat` isteğine bağla.

---

## Faz 3.4 — Tam Otomatik Headless UE5 Doğrulama Paketi (Tamamlandı)
- **Adım 3.4.1 (`OmbolixAutomationTests.cpp`):** Yeni ayar varsayılanları + yeni aksiyonların güvenlik/reddetme sınırları (`count > 20`, geçersiz `intensity`, boş `prefix`) testleri -> `Build.bat` + `UnrealEditor-Cmd.exe` headless koşumu (`0 Failed`).

---

## Faz 4.1 — Gerçek VRAM, Texture & StaticMesh Denetçisi + Güvenli Optimize Edici (Aktif Faz)
- **Adım 4.1.1 (`OmbolixAssetAuditor.h/.cpp`):** `/Game` altındaki `UTexture2D` (`>= 2048px/4096px`, `TMGS_NoMipmaps`) ve `UStaticMesh` (`LOD <= 1`, `> 25.000` üçgen, Nanite kapalı) analizi + `FScopedTransaction` destekli `OptimizeTextureMaxSize` (önce/sonra tahmini MB tasarrufu).

## Faz 4.2 — Blueprint `UEdGraph` Derin Performans Analiz Motoru
- **Adım 4.2.1 (`Ombolix.Build.cs` + `OmbolixBlueprintAnalyzer.h/.cpp`):** `/Game` altındaki `UBlueprint` grafiklerinde `Event Tick` yürütme zincirinde `UK2Node_DynamicCast`, `GetAllActorsOfClass`/`GetAllActorsWithTag` (`Critical`) ve yüksek düğüm/Cast yoğunluğu (`Warning`) tespiti.

## Faz 4.3 — Mühendislik Denetim Arayüzü & Gemini Bağlam Entegrasyonu
- **Adım 4.3.1 (`SOmbolixPanel.h/.cpp` + `OmbolixBackend/main.py`):** "Proje Performans Denetimi (VRAM + BP)" butonu, ayrı Denetim Raporu Listesi (`KRITIK`/`UYARI`/`BILGI` + Toplam Tahmini VRAM Tasarrufu MB), `ContentBrowser` odaklanma, tek tık "Guvenli Optimize Et (Ctrl+Z)" ve Gemini `[UE_CONTEXT]` bağlam bağlantısı.

## Faz 4.4 — Headless UE5 Doğrulama Paketi (Tamamlandı)
- **Adım 4.4.1 (`OmbolixAutomationTests.cpp`):** `Ombolix.Audit.AssetAuditorSafety` + `Ombolix.Audit.BlueprintAnalyzerSafety` -> `Build.bat` + `UnrealEditor-Cmd.exe` headless koşumu (`0 Failed` + gerçek proje bulgu özeti).

---

## Faz 5.1 — Materyal & Shader Maliyet Denetçisi (Aktif Faz)
- **Adım 5.1.1 (`OmbolixAssetAuditor.h/.cpp`):** `/Game` altındaki `UMaterial` asset'lerinde yüksek ifade (`> 80`) / `TextureSample` (`>= 12`) yoğunluğu (`Warning`/`Critical`) ve `BLEND_Translucent` + `TwoSided` overdraw riski (`Warning`) tespiti (`AuditMaterials` + ana denetim entegrasyonu).

## Faz 5.2 — Tek Tıkla Dışa Aktarılabilir Performans Raporu (`.md` + `.html`)
- **Adım 5.2.1 (`OmbolixReportExporter.h/.cpp` + `SOmbolixPanel.h/.cpp`):** `Saved/OmbolixReports` altına tarih damgalı `.md` + `.html` rapor ihracı ve panelde `"Raporu Disa Aktar (.md/.html)"` butonu.

## Faz 5.3 — Sentetik 4K Doku Optimizasyon + Rapor İhraç Headless Kanıt Testleri
- **Adım 5.3.1 (`OmbolixAutomationTests.cpp`):** `Ombolix.Audit.SyntheticTextureOptimize`, `Ombolix.Audit.MaterialAuditSafety`, `Ombolix.Export.ReportFilesCreated` -> `Build.bat` + `UnrealEditor-Cmd.exe` headless koşumu (`0 Failed`).

## Faz 5.4 — Bağımsız Dağıtım Paketi Doğrulaması (`RunUAT.bat BuildPlugin`) (Tamamlandı)
- **Adım 5.4.1:** `RunUAT.bat BuildPlugin -Plugin="...\Ombolix.uplugin" -Package="...\Saved\OmbolixPackage" -TargetPlatforms=Win64 -Rocket` ile bağımsız derleme/IWYU doğrulaması (`exit code 0`).

---

## Faz 6.1 — Backend Otomatik Test Paketi (`pytest`) + GitHub Actions CI (Aktif Faz)
- **Adım 6.1.1 (`OmbolixBackend/tests/test_api.py` + `requirements.txt`):** Çevrimdışı `pytest` + `fastapi.testclient` test paketi (`/health`, `/api/v1/providers`, `<OMBOLIX_ACTION>` + 6 aksiyon Pydantic şema doğrulaması ve bozuk/eksik JSON reddi).
- **Adım 6.1.2 (`.github/workflows/ci.yml`):** `push` ve `pull_request` üzerinde otomatik Python + `pytest` CI iş akışı.

## Faz 6.2 — Depo Hijyeni, Lisans ve Tek Tıkla Kurulum Betiği
- **Adım 6.2.1 (`LICENSE`, `.gitignore`, `OmbolixBackend/setup_backend.bat`):** MIT Lisansı, UE 5.8 + Python tam `.gitignore`, 10 saniyelik Windows kurulum betiği.

## Faz 6.3 — Profesyonel `README.md` (İngilizce Ana Vitrin + Türkçe Özet)
- **Adım 6.3.1 (`README.md`):** Değer önerisi, Mermaid mimari diyagramı, gerçek doğrulama kanıtları tablosu, kurulum/`BuildPlugin`/`.env` rehberi + Türkçe özet.

## Faz 6.4 — MegaGrants Başvuru Taslağı & 3 Dakikalık Demo Senaryosu (Tamamlandı)
- **Adım 6.4.1 (`MEGAGRANTS_PITCH.md`):** Epic MegaGrants teknik özeti ve saniye saniye 3 dakikalık Önce/Sonra demo çekim akışı.

---

## Faz 7.1 — Multimodal Viewport Vision (Aktif Faz)
- **Adım 7.1.1 (`Ombolix.Build.cs` + `OmbolixViewportCapture.h/.cpp`):** `ImageWrapper` ile `CaptureActiveViewportAsBase64` (`<= 1024px`) ve headless test edilebilir `EncodeRgbaBufferToBase64Jpeg` (`<= 2MB` güvenlik sınırı).
- **Adım 7.1.2 (`OmbolixBackend` Multimodal + `pytest`):** `viewport_image_base64` (boyut korumalı), `GeminiProvider` multimodal görüntü iletimi, `pytest` doğrulaması.
- **Adım 7.1.3 (`OmbolixHttpClient` + `SOmbolixPanel`):** `"Sahneyi Gor ve Analiz Et (Vision)"` butonu.

## Faz 7.2 — Derin Transitive Referans & Bellek Ağırlığı Analizi (`OmbolixReferenceGraph`)
- **Adım 7.2.1 (`OmbolixReferenceGraph.h/.cpp`):** Döngü korumalı BFS/DFS ile transitive hard reference sayısı, en derin bağımlılık zinciri ve tahmini MB ağırlığı (ilk 10 ağır zincir + ana denetim entegrasyonu).

## Faz 7.3 — Toplu Otomatik Onarım & Sahne Düzenleyici (`FScopedTransaction`)
- **Adım 7.3.1:** `BatchOptimizeTextures` (tek `FScopedTransaction`), `EnableNaniteForStaticMesh`, `organize_scene_outliner` (`Ombolix/Lighting`, `Meshes`, `Gameplay`, `Volumes`) + backend şeması + `pytest`.

## Faz 7.4 — Headless UE5 Doğrulama Paketi (Tamamlandı)
- **Adım 7.4.1 (`OmbolixAutomationTests.cpp`):** `SyntheticJpegEncode`, `ReferenceGraphSafety`, `OutlinerGuard` -> `Build.bat` + `UnrealEditor-Cmd.exe` headless koşumu (`0 Failed`).

---

## Faz 8.1 — Sahne Işık & Tick Darboğaz Denetçisi (`OmbolixLevelAuditor`) (Aktif Faz)
- **Adım 8.1.1 (`OmbolixLevelAuditor.h/.cpp`):**
  - Aktif Editör dünyasını (`UWorld*`) güvenli analiz eder (dünya yoksa çökmeden boş rapor döner).
  - VSM / Gölge Çakışması (`Lighting`): `CastShadows == true` ve `Mobility == Movable` olan `UPointLightComponent` / `USpotLightComponent` ışıklarının `AttenuationRadius` yarıçaplarının `>= 3` ışıkla üst üste binmesi (`Critical`/`Warning`).
  - Gereksiz `Actor Tick` (`Performance`): `AStaticMeshActor` vb. statik dekoratif aktörlerde `PrimaryActorTick.bCanEverTick == true` açık kalması (`Warning`).
  - Güvenli onarım: `DisableUnnecessaryStaticMeshTicks(UWorld* World)` — tek `FScopedTransaction` + `Modify()` içinde gereksiz `bCanEverTick` bayraklarını kapatır.

## Faz 8.2 — Proje Sağlık Skoru (0–100) & Önce/Sonra Benchmark Takibi (`OmbolixBenchmarkTracker`)
- **Adım 8.2.1 (`OmbolixBenchmarkTracker.h/.cpp` + `OmbolixReportExporter` + `SOmbolixPanel`):**
  - Deterministik Sağlık Skoru (`max(0, 100 - Critical*12 - Warning*3)`), `Saved/OmbolixReports/baseline.json` anlık görüntüsü ve Önce/Sonra Delta raporu (`ScoreDelta`, `CriticalDelta`, `WarningDelta`, `SavedVramMB`).
  - `FOmbolixReportExporter` `.md`/`.html` üstüne Sağlık Skoru + Önce/Sonra tablosu, `SOmbolixPanel` özetinde canlı `Skor: XX/100`.

## Faz 8.3 — Stüdyo CI/CD Headless Commandlet (`UOmbolixAuditCommandlet`)
- **Adım 8.3.1 (`OmbolixAuditCommandlet.h/.cpp`):**
  - `UnrealEditor-Cmd.exe "<Project>.uproject" -run=OmbolixAudit -OutputDir="<Dir>" [-FailOnCritical]`
  - AssetAuditor + BlueprintAnalyzer + ReferenceGraph + Sağlık Skoru koşar; `ombolix_ci_report.json`, `.md`, `.html` üretir; `-FailOnCritical` + `CriticalCount > 0` ise `1`, aksi halde `0` döner.

## Faz 8.4 — Headless Test + Canlı Commandlet Koşumu + `BuildPlugin` + `v0.8.0` Commit (Tamamlandı)
- **Adım 8.4.1 (`OmbolixAutomationTests.cpp`):** `LevelAuditorTickFix` + `ScoreAndDelta` -> `Build.bat` + `UnrealEditor-Cmd.exe` headless testler + canlı `-run=OmbolixAudit` koşumu + `RunUAT.bat BuildPlugin` + `v0.8.0` / `v0.8.1` / `v0.8.2` Red-Team mühürleme.

---

## Faz 9.1 — Gerçek Zamanlı Performans Telemetrisi (`OmbolixRuntimeProfiler`) (Aktif Faz)
- **Adım 9.1.1 (`OmbolixRuntimeProfiler.h/.cpp`):**
  - `FOmbolixFrameSample` (`FrameTimeMs`, `GameThreadMs`, `RenderThreadMs`, `GpuTimeMs`, `Fps`) ve `FOmbolixProfileSummary` (`AvgFps`, `P95FrameMs`, `SpikeCount`, `BottleneckType`, `TexturePoolMB`).
  - `CaptureCurrentFrameSample()` (headless/`-NullRHI` güvenli), `AnalyzeSamples(...)`, `ExportSummaryJson()` -> AI bağlamı (`LastProjectContext`) ve `.md/.html` rapor entegrasyonu.

## Faz 9.2 — Tespitçiden Çözücüye: Güvenli Toplu Onarıcılar (`FScopedTransaction`)
- **Adım 9.2.1 (`OmbolixAssetAuditor` + `OmbolixLevelAuditor` + `OmbolixActionExecutor` + `OmbolixBackend`):**
  - `BatchFixTextureMipmaps` (`TMGS_NoMipmaps -> TMGS_FromTextureGroup`, tek `FScopedTransaction`).
  - `OptimizeOverlappingMovableLights(UWorld*, MaxAllowedOverlaps = 2)` (taşan gölgeli `Movable` ışıklarda `CastShadows = false`, tek `FScopedTransaction`).
  - `fix_overlapping_lights` aksiyonu (`OmbolixActionExecutor` + `OmbolixBackend/main.py`).

## Faz 9.3 — 10 Ocak API Bütçe Kalkanı & Otomatik Fallback (`OmbolixBackend`)
- **Adım 9.3.1 (`OmbolixBackend/budget_guard.py` + `main.py` + `tests/test_api.py`):**
  - Sağlayıcı bazlı maliyet tahmini + günlük limit (`OMBOLIX_DAILY_BUDGET_USD`, varsayılan `2.0`) + `.gitignore` korumalı yerel JSON defter.
  - Bütçe aşımı veya ücretli sağlayıcı hatasında otomatik `gemini`/`ollama` fallback (`fallback_used`, `fallback_reason`) + `GET /api/v1/budget` + `pytest`.

## Faz 9.4 — Stüdyo Ölçeği Stres Testleri + `BuildPlugin` + `v0.9.0` Mühürleme (Tamamlandı)
- **Adım 9.4.1 (`OmbolixAutomationTests.cpp`):** `Profiler.BottleneckAndP95`, `Stress.MipmapFixAndUndo`, `Stress.OverlappingLightsFixAndUndo`, `Stress.ScalePerformance` (`1.000` bulgu `< 100 ms`) -> `Build.bat`, `pytest`, headless UE5 testleri, `RunUAT.bat BuildPlugin`, `README.md`/`MEGAGRANTS_PITCH.md`/`STATE.md` + `v0.9.0` commit.

---

## Faz 10.1 — Özelleştirilebilir Stüdyo Kural Motoru (`OmbolixRulesConfig`) (Aktif Faz)
- **Adım 10.1.1 (`OmbolixRulesConfig.h/.cpp` + `Config/OmbolixRules.default.json`):** `FOmbolixAuditRules` + `LoadRules` (eksik/bozuk JSON'da güvenli alan bazlı varsayılan) + `OmbolixAssetAuditor`, `OmbolixLevelAuditor`, `OmbolixReferenceGraph` ve `UOmbolixAuditCommandlet` (`-RulesFile=<path>`) entegrasyonu.

## Faz 10.2 — Fizik, Ses & Paketleme Denetçisi (`OmbolixPackagingAuditor`)
- **Adım 10.2.1 (`OmbolixPackagingAuditor.h/.cpp`):** Chaos Physics (`CTF_UseComplexAsSimple` yüksek üçgenli mesh -> `Critical`), `UObjectRedirector` kalıntıları (`Warning`), streaming kapalı büyük `USoundWave` (`Warning`) + tek `FScopedTransaction` içinde `FixComplexCollisionToDefault`.

## Faz 10.3 — Endüstri Standardı CI Çıktıları (`SARIF 2.1` + `JUnit XML`)
- **Adım 10.3.1 (`OmbolixReportExporter` + `OmbolixAuditCommandlet`):** `ExportSarif` (SARIF 2.1.0) + `ExportJUnitXml` (XML kaçışlı `<testsuite>`/`<testcase>`/`<failure>`) -> Commandlet her koşumda `ombolix_ci_report.sarif` ve `ombolix_ci_report.junit.xml` üretir.

## Faz 10.4 — Headless Stres Testleri + Canlı Commandlet SARIF/JUnit + `BuildPlugin` + `v1.0.0-rc1` (Tamamlandı)
- **Adım 10.4.1 (`OmbolixAutomationTests.cpp`):** `Rules.CustomOverrideAndFallback`, `Stress.ComplexCollisionFixAndUndo`, `Export.SarifAndJUnitValid` -> `Build.bat`, `pytest`, headless `25/25` `Ombolix.*` testi, canlı `-run=OmbolixAudit` SARIF/JUnit kanıtı, `RunUAT.bat BuildPlugin` + `v1.0.0-rc1` commit.

---

## Faz 11.1 — Hazır Platform Kural Profilleri (`Config/Profiles/`) (Aktif Faz)
- **Adım 11.1.1:** `PC_AAA.json`, `Mobile_VR.json`, `Indie_Strict.json` + `FOmbolixRulesConfig::LoadProfile(ProfileName)` + `UOmbolixAuditCommandlet` `-Profile=<Name>` (`-RulesFile` öncelikli).

## Faz 11.2 — Kalan 2 Pozitif Test Kolu (`Redirector`, `Audio`, `Profiles`)
- **Adım 11.2.1:** `Ombolix.Rules.BuiltInProfiles`, `Ombolix.Stress.RedirectorDetection`, `Ombolix.Stress.LargeAudioStreamingWarning` -> headless `28/28` `Ombolix.*` `Success` + canlı `-run=OmbolixAudit -Profile=Mobile_VR` skor farkı kanıtı.

## Faz 11.3 — Tek Komutluk Release Paketleyici & CI Sertleştirme
- **Adım 11.3.1 (`scripts/build_release.ps1` + `.github/workflows/ci.yml`):** Temiz `Saved/Releases/Ombolix_v1.0.0-rc2_UE5.8_Win64.zip` + `.sha256` üretimi, otomatik `.env`/sır sızıntı taraması ve CI JSON/uplugin/sır kontrolü.

## Faz 11.4 — `CHANGELOG.md` + `v1.0.0-rc2` Git Mühürleme & Tag
- **Adım 11.4.1:** `CHANGELOG.md` (`v0.6.0` -> `v1.0.0-rc2`), `README.md`/`STATE.md`, `pytest`, temiz commit + `git tag -a v1.0.0-rc2`.
