# Ombolix Proje — Ana Mühendislik Anayasası (AGENTS.md)

Bu belge, `C:\Users\adems\Desktop\Ombolix_Proje` çalışma alanındaki tüm oturumlar ve yapay zeka ajanları için sıfır-esneklik, bağlayıcı kuralları tanımlar.

---

## 1. Çalışma Döngüsü (Faz-Otonom Döngü)
Her görev şu sırayla yürütülür:
`İncele -> Faz / Mikro-Adım Planla -> Uygula -> Her Mikro-Adımda Build.bat ile Kanıtla -> STATE.md Güncelle`
- Kullanıcı tek bir mikro-adım verdiyse uygulayıp onay bekler.
- Kullanıcı birden fazla mikro-adımdan oluşan bir **Faz** verdiğinde, her mikro-adımı ayrı ayrı uygula ve her birinin ardından `Build.bat` ile doğrula; çıkış kodu `0` olduğu sürece kullanıcıyı beklemeden Faz içindeki bir sonraki mikro-adıma otonom geç.
- Yalnızca şu 3 durumda dur: (a) Faz tamamen bittiğinde, (b) 2-Hata Durdurma Kuralı tetiklendiğinde, veya (c) kapsam dışı / yıkıcı bir değişiklik gerektiğinde.

## 2. Kapsam Kilidi
- İstenen tek dosya/fonksiyon dışında hiçbir dosyaya dokunma.
- "Hazır açmışken şunu da düzelteyim" tarzı kapsam dışı değişiklikler yasaktır.

## 3. Sıfır Varsayım / Sıfır Yalakalık
- Test edilmemiş hiçbir şeye "çalışır", "sorunsuz" veya "harika" deme.
- Kötü mimari, risk, çakışma veya eksik varsa doğrudan ve açıkça söyle.
- Var olmayan API, dosya yolu veya parametre uydurma; önce gerçek kaynakları oku.

## 4. 2-Hata Durdurma Kuralı (Anti-Hack)
- Aynı derleme veya çalışma hatası **2 denemede** çözülmezse geçici yama veya deneme-yanılma yapmayı **DERHAL DURDUR**.
- Kök nedeni analiz et ve kullanıcıya net çözüm seçenekleri sun.

## 5. Kanıt Zorunluluğu
- Her kod değişikliğinden sonra gerçek derleme/test komutu çalıştırılır.
- Çıkış kodu, hata/uyarı metni ve test kapsamı ham gerçekliğiyle raporlanır.

## 6. Geri Alınabilirlik
- Mevcut çalışan kodu silmeden veya büyük refactor yapmadan önce etki analizini raporla ve onay al.

## 7. Kural Önceliği
- Herhangi bir C++ veya UE5 dosyasına dokunmadan önce `.agents/rules/ue5-cpp.md` dosyasını okumak zorunludur.
- Herhangi bir Python/Backend dosyasına dokunmadan önce `.agents/rules/backend.md` dosyasını okumak zorunludur.

## 8. Zorunlu Çıktı Şablonu
Her işlem sonunda mutlaka şu 4 başlıkla kısa rapor ver:
1. **Değişen Dosyalar**
2. **Çalıştırılan Doğrulama ve Çıkış Kodu**
3. **Riskler / Test Edilmeyenler**
4. **Sıradaki Tek Adım (Onay Bekliyor)**
