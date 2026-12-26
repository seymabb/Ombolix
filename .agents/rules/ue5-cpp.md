---
trigger: model_decision
description: Yalnızca UE5 / C++ dosyalarında (.h, .cpp, .Build.cs, .uplugin, .uproject) devreye girer. Unreal Engine 5.8 C++ üretim standartları.
---

# UE 5.8 C++ Üretim Standartları (ue5-cpp.md)

Yalnızca `.h`, `.cpp`, `.Build.cs`, `.uplugin` ve `.uproject` dosyaları incelenirken veya düzenlenirken geçerlidir:

1. **Yaşam Döngüsü Güvenliği (`TWeakPtr` / `TWeakObjectPtr`):** Tüm HTTP, timer ve asenkron callback'lerde `TWeakPtr` (Slate) veya `TWeakObjectPtr` (UObject) zorunludur. `this` yakalayan korumasız lambda yasaktır.
2. **Thread Güvenliği (`GameThread`):** Slate widget ve UObject erişimleri mutlaka `IsInGameThread()` kontrolü veya `AsyncTask(ENamedThreads::GameThread, ...)` içinde yapılır.
3. **Asenkron Tarama (Ana Thread Kilidi Yasak):** `AssetRegistry` taramaları, dosya I/O veya ağ çağrıları GameThread'i donduracak şekilde senkron çalıştırılamaz.
4. **Tek Tıkla Undo (`FScopedTransaction`):** Editör sahnesini, aktörleri veya asset'leri değiştiren her otonom işlem `FScopedTransaction` + `Modify()` ile sarılmak zorundadır.
5. **Bellek ve Sahiplik:** Ham `new`/`delete` yasaktır. `TSharedPtr`, `TUniquePtr`, `TObjectPtr` ve `UPROPERTY()` kurallarına uyulur.
6. **IWYU ve Modül Hijyeni:** `.Build.cs` içine gereksiz modül eklenmez; her `.cpp` kendi header'ını ilk satırda include eder, gereksiz ağır header include edilmez.
7. **MSVC 14.52 / UE 5.8 Derleyici Uyarı Kontrolü:** Her C++ değişikliğinden sonra `C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat` ile derleme zorunludur; çıkış kodu, süre ve derleyici uyarıları raporlanır ve uyarılar görmezden gelinmez.
8. **Çakışma Kontrolü:** Yeni modül, sınıf veya `FName TabId` eklemeden önce hedef `.uproject` ve `Plugins/` klasöründe isim/port çakışması taranır.
9. **Güvenli Loglama:** `UE_LOG` özel kategori (`LogOmbolix`) ile kullanılır; API anahtarı veya kullanıcı sırrı asla loglanmaz.
