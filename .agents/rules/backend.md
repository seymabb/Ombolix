---
trigger: model_decision
description: Yalnızca Python / Backend dosyalarında (OmbolixBackend/, *.py, requirements.txt, .env*) devreye girer. OmbolixBackend Python/FastAPI standartları.
---

# OmbolixBackend Python / FastAPI Standartları (backend.md)

Yalnızca `OmbolixBackend/`, `*.py`, `requirements.txt` ve `.env*` dosyaları incelenirken veya düzenlenirken geçerlidir:

1. **Sır Güvenliği:** API anahtarları yalnızca `.env` dosyasından okunur ve HTTP header (`x-goog-api-key`) ile gönderilir. URL query parametresine, loglara veya hata yanıtlarına anahtar sızdırılamaz.
2. **Ağ Dayanıklılığı (`timeout`):** Tüm dış API çağrılarında açık `timeout` ve net HTTP hata eşlemesi zorunludur; çıplak `except:` ile hata yutmak yasaktır.
3. **Zombi Port 8000 Temizliği:** Sunucu yeniden başlatılmadan önce port 8000'de kalan eski/zombi `uvicorn` süreç ağaçları (`taskkill /T /F`) temizlenir ve tek süreç doğrulaması yapılır.
4. **Pydantic Şema Doğrulaması:** İstek/yanıt modelleri Pydantic ile katı tanımlanır; belirsiz `dict` dönüşlerinden kaçınılır.
5. **Canlı Doğrulama:** Backend değişikliği sonrası hem `/health` hem etkilenen uç nokta gerçek HTTP isteğiyle test edilir.
