# DeskDots by mowmimejt

Wyświetlacz informacyjny WiFi na biurko: Adafruit Matrix Portal S3 (ESP32-S3) i 1–3 panele LED HUB75 P2.5 64×64.

- `firmware/` – oprogramowanie urządzenia (PlatformIO), z wbudowanym panelem zarządzania (`firmware/web/index.html`)
- `sim/` – symulator ekranów w przeglądarce
- `obudowa/` – pliki obudowy

## Wydania i aktualizacje automatyczne

Po wypchnięciu tagu `v…` (albo ręcznym uruchomieniu „Wydanie firmware” w zakładce **Actions**) GitHub sam buduje firmware i publikuje wydanie z plikami:

- `firmware.bin` – do aktualizacji przez panel albo automatycznie,
- `deskdots_full.bin` – pełny obraz do pierwszego wgrania od adresu 0x0,
- `deskdots.json` – manifest: `{"version": "...", "url": ".../firmware.bin"}`.

Urządzenie domyślnie sprawdza

```
https://github.com/dulmateusz/DeskDots/releases/latest/download/deskdots.json
```

(inny adres albo „off” – w panelu: **Ustawienia → Aktualizacja**).

Urządzenie sprawdza go minutę po starcie i raz na dobę; z opcją „Instaluj samo” samo wgrywa nowszą wersję.

Repozytorium musi być **publiczne** (albo przynajmniej wydania muszą być publiczne), bo urządzenie pobiera pliki bez logowania. Klucze i hasła nie są w repozytorium – zostają w pamięci urządzenia.

## Budowanie lokalnie

```
cd firmware
pio run -e matrixportal_s3
```

Numer wersji: `rr.00ddmm.ggmm.nnn` w `firmware/src/app.h` (`FW_VERSION`), historia w `firmware/CHANGELOG.md`.
