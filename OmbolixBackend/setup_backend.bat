@echo off
setlocal enabledelayedexpansion

echo ============================================================
echo   OmbolixBackend - Quick Windows Setup
echo ============================================================

cd /d "%~dp0"

where python >nul 2>nul
if errorlevel 1 (
    echo [ERROR] Python bulunamadi. Lutfen Python 3.9+ kurup PATH'e ekleyin.
    exit /b 1
)

if not exist ".venv\Scripts\python.exe" (
    echo [1/3] Virtual environment (.venv) olusturuluyor...
    python -m venv .venv
    if errorlevel 1 (
        echo [ERROR] .venv olusturulamadi.
        exit /b 1
    )
) else (
    echo [1/3] Mevcut .venv bulundu.
)

echo [2/3] Bagimliliklar (requirements.txt) kuruluyor...
".venv\Scripts\python.exe" -m pip install --upgrade pip -q
".venv\Scripts\python.exe" -m pip install -r requirements.txt
if errorlevel 1 (
    echo [ERROR] Bagimlilik kurulumu basarisiz oldu.
    exit /b 1
)

if not exist ".env" (
    if exist ".env.example" (
        copy /Y ".env.example" ".env" >nul
        echo [3/3] .env dosyasi .env.example uzerinden olusturuldu.
        echo       Lutfen .env dosyasina en az bir API anahtari (orn. GEMINI_API_KEY) ekleyin.
    ) else (
        echo [WARN] .env.example bulunamadi; .env olusturulamadi.
    )
) else (
    echo [3/3] Mevcut .env korundu (uzerine yazilmadi).
)

echo.
echo [OK] Kurulum tamamlandi! Sunucuyu baslatmak icin:
echo      .venv\Scripts\python.exe -m uvicorn main:app --host 127.0.0.1 --port 8000
echo ============================================================
exit /b 0
