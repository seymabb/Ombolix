# Ombolix Faz 1 Başlangıç Paketi — Adım Adım Kurulum Rehberi

Bu paket, **Ombolix**'in Unreal Engine 5 editörü içinde çalışan ilk C++ eklentisini (Slate sohbet paneli + Faz 1 **Hard Reference Bekçisi**) ve arka plandaki **AI Router (FastAPI)** sunucusunu içerir.

---

## Adım 1: Lokal AI Router Sunucusunu Çalıştır (5 Dakika)

1. Bilgisayarında **Python 3.10+** kurulu olduğundan emin ol.
2. Terminal (PowerShell veya CMD) açıp `OmbolixBackend` klasörüne gir:
   ```bash
   cd OmbolixBackend
   pip install -r requirements.txt
   ```
3. `.env.example` dosyasının adını `.env` olarak değiştir ve içine en az bir API anahtarı (örneğin `GEMINI_API_KEY`) yapıştır.
4. Sunucuyu başlat:
   ```bash
   uvicorn main:app --host 127.0.0.1 --port 8000 --reload
   ```
5. Tarayıcıdan `http://127.0.0.1:8000/health` adresini aç. `{"status":"ok","service":"Ombolix AI Router"}` yazısını görüyorsan backend hazır demektir.

---

## Adım 2: Ombolix Eklentisini Unreal Engine 5 Projene Kur

1. Unreal Engine 5'te bir **C++ projesi** oluştur (veya mevcut C++ projeni aç).
2. Projenin ana klasöründe `Plugins` adında bir klasör yoksa oluştur.
3. Bu paketteki **`Ombolix`** klasörünü doğrudan `Projen/Plugins/Ombolix` olacak şekilde kopyala.
4. Proje klasöründeki `.uproject` dosyasına sağ tıkla → **Generate Visual Studio project files** de.
5. `.sln` dosyasını Visual Studio (veya Rider) ile açıp **Build** et, ardından projeyi başlat.

---

## Adım 3: Editör İçinde İlk Testi Yap

1. Unreal Engine 5 açıldığında üst menüden **Window → Ombolix AI Workspace** sekmesine tıkla.
2. Açılan panelde:
   - Üstten modu (`auto`, `instant`, `standard`, `architect`, `pulse`) seçebilirsin.
   - Alttaki kutuya normal bir sohbet/matematik sorusu veya UE5 C++ sorusu yazıp **Gönder**'e bas.
   - **Hard Reference Tara (Faz 1)** butonuna bastığında eklenti `/Game` klasöründeki tüm asset'leri `AssetRegistry` ile tarar, ağır bellek yükü oluşturanları listeler ve bu raporu otomatik olarak yapay zekâ bağlamına ekler. Hemen ardından *"Bu listedeki ilk asset'i Soft Reference yapısına nasıl çeviririm?"* diye sorabilirsin.

---

## Sonraki Geliştirme Adımları (Faz 1'in Devamı)
- `OmbolixFpsInspector` (Sahne İçi FPS & Darboğaz Müfettişi)
- `OmbolixRedirectorShield` (C++ Kırılma Kalkanı + `CoreRedirector`)
- `OmbolixAssetScaffolder` (Enhanced Input & GAS Binary `.uasset` Kurucu)
