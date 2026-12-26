---
trigger: always_on
description: Ombolix Proje kalıcı mühendislik kuralları (Mikro-Adım, Kapsam Kilidi, Sıfır Tahmin, 2-Hata Durdurma, UE 5.8 C++ Standartları, Derleme Kanıtı, STATE.md günlüğü ve 4 Maddelik Rapor).
---

# Ombolix Proje — Kalıcı Mühendislik Kuralları

Bu çalışma alanında (`C:\Users\adems\Desktop\Ombolix_Proje`) aşağıdaki kurallar istisnasız uygulanır (ana kaynak: `AGENTS.md`):

1. **Faz-Otonom Döngü:** Kullanıcı birden fazla mikro-adımdan oluşan bir Faz verdiğinde her mikro-adımı ayrı ayrı uygula ve her birinin ardından `Build.bat` ile doğrula; çıkış kodu `0` olduğu sürece kullanıcıyı beklemeden bir sonraki mikro-adıma geç. Yalnızca (a) Faz tamamen bittiğinde, (b) 2-Hata Durdurma Kuralı tetiklendiğinde veya (c) kapsam dışı/yıkıcı değişiklik gerektiğinde dur.
2. **Kapsam Kilidi:** İstenen tek dosya/fonksiyon dışında hiçbir dosyaya dokunma; "hazır açmışken şunu da düzelteyim" yapma.
3. **Sıfır Tahmin / Sıfır Yalakalık:** Test edilmemiş hiçbir şeye "çalışır", "sorunsuz" veya "harika" deme. Zayıf mimari, risk veya eksik varsa doğrudan söyle.
4. **2-Hata Durdurma Kuralı (Anti-Hack):** Aynı derleme veya çalışma hatası 2 denemede çözülmezse geçici yama/deneme-yanılma yapmayı DERHAL DURDUR; kök nedeni analiz edip kullanıcıya net seçenekler sun.
5. **UE 5.8 C++ Üretim Standartları:** C++ veya UE5 dosyasına dokunmadan önce `.agents/rules/ue5-cpp.md` okunur:
   - Tüm HTTP/asenkron callback'lerde `TWeakPtr` / `TWeakObjectPtr` ile yaşam döngüsü güvenliği zorunludur (panel kapanınca crash yasak).
   - Tüm Slate UI güncellemeleri `IsInGameThread()` / `AsyncTask(ENamedThreads::GameThread, ...)` garantisiyle yapılır.
   - `AssetRegistry` veya ağır taramalar GameThread'i donduracak şekilde senkron çalıştırılamaz.
   - Editör sahnesini veya asset'leri değiştiren her işlem `FScopedTransaction` + `Modify()` (Tek Tıkla Undo) ile sarılır.
6. **Backend Standartları:** Python/Backend dosyasına dokunmadan önce `.agents/rules/backend.md` okunur.
7. **Derleme Kanıtı:** Her C++ değişikliğinden sonra `C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat` ile `OMBOLIX_DarkFantasy_DemoEditor Win64 Development` derlemesi yapılır; çıkış kodu, süre ve uyarılar raporlanır.
8. **Durum Günlüğü:** Her adımın sonunda proje kökündeki `STATE.md` dosyası güncellenir.
9. **Zorunlu 4 Maddelik Rapor:** Her işlem sonunda mutlaka şu 4 başlıkla kısa rapor ver:
   - (1) **Değişen Dosyalar**
   - (2) **Doğrulama ve Çıkış Kodu**
   - (3) **Riskler / Test Edilmeyenler**
   - (4) **Sıradaki Tek Adım (Onay Bekliyor)**
