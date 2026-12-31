# DeskDots by mowmimejt

Wyświetlacz informacyjny WiFi na biurko, zbudowany z gotowych modułów: płytka **Adafruit Matrix Portal S3** (ESP32-S3) i 1–3 panele LED **HUB75 P2.5 64×64** obok siebie (do 192×64 pikseli, ok. 50 × 21 cm).
Pokazuje czas, pogodę, kursy walut, dane z domu i czujników, powiadomienia i wiele więcej. Wszystko ustawia się z przeglądarki, bez aplikacji i bez chmury.

| Folder | Zawartość |
|---|---|
| [`firmware/`](firmware/) | oprogramowanie urządzenia (PlatformIO, Arduino) z wbudowanym panelem zarządzania (`firmware/web/index.html`) – [instrukcja](firmware/README.md) |
| [`sim/`](sim/) | symulator ekranów w przeglądarce – podgląd bez sprzętu |
| [`obudowa/`](obudowa/) | obudowy do druku 3D (2 albo 3 panele) w trzech wariantach: [`standard`](obudowa/standard/), [`ribbed`](obudowa/ribbed/) (ryflowana), [`wooden`](obudowa/wooden/) (drewniana rama) |

## Co potrafi

**Ekrany** (246 w 17 grupach, do tego ekrany startowe i systemowe; własna kolejność, godziny i czas wyświetlania, ten sam ekran można dodać kilka razy z innymi ustawieniami):
- **Dashboard:** 8 gotowych plansz i 4 własne, układane z kafelków.
- **Czas:** zegar cyfrowy, duży, analogowy, słowny (PL/EN), strefy czasowe i czas wybranego miasta, data, numer tygodnia, dzień roku, pora roku, imieniny.
- **Pogoda** (Open-Meteo, a gdy nie odpowiada – MET Norway, CC BY 4.0; bez klucza): teraz, godzinowa, prognoza na kilka dni, kilka miejsc naraz.
- **Finanse:** kursy NBP z wyborem walut, WIG20, giełdy świata, akcje, kryptowaluty, złoto i metale, inflacja (Eurostat).
- **Dom:** UniFi (sieć, łącze, kto w domu, punkty dostępowe, kamery, goście z kodem QR, test prędkości, zdarzenia), czujniki w obudowie z historią.
- **Kalendarz** (linki iCal z Google, Apple, Outlooka): najbliższe wydarzenie („ZA 40 MIN”), agenda, plan dnia, jutro, tydzień z ikonami, miesiąc i osoby w swoich kolorach. Do tego odliczanie i wywóz śmieci z przypomnieniem.
- **Dojazdy:** czas dojazdu z korkami (TomTom), odjazdy pociągów SKM / PKM / PolRegio z rozkładu GTFS (liczone na urządzeniu), rowery MEVO, komunikaty ZTM Gdańsk.
- **Samoloty nad domem** (adsb.fi, adsb.lol, opcjonalnie FlyItalyADSB): karta lotu, trasa, radar, gdzie patrzeć, przyloty i odloty najbliższego lotniska, historia lotów z 90 dni.
- **Rozrywka:** Spotify „teraz gra” z okładką, statystyki YouTube, Twitch, Steam, podcasty z RSS, wyniki sportowe (TheSportsDB).
- **System:** połączenie, wersja, dziennik zdarzeń; motywy (m.in. świąteczny) i tapety z logo.

**Czujniki** (STEMMA QT / I²C, wykrywane automatycznie):

| Czujnik | Co mierzy |
|---|---|
| SHT40 | temperatura, wilgotność |
| SCD40 / SCD41 | CO₂ |
| BME688 | temperatura, wilgotność, ciśnienie, jakość powietrza |
| TSL2591 / BH1750 | światło – automatyczna jasność |
| LD2410C (radar) / PIR | obecność – wygaszanie, gdy nikogo nie ma |
| APDS9960 | gesty ręką |
| INA228 / INA237 / INA238 (także INA260) | pobór prądu, napięcie, zużycie kWh i koszt |
| LIS3DH (na płytce) | stuknięcia i obrót |

**Archiwum pomiarów** (od doby do 5 lat) z wykresami i eksportem CSV: temperatura, wilgotność, CO₂, światło, obecność, ciśnienie, jakość powietrza i pobór prądu. Osobno zapisywany jest stan urządzenia: temperatura procesora, sygnał Wi-Fi, wolna pamięć i opóźnienia. Dane zostają po restarcie i aktualizacji i są w kopii zapasowej.

**Sterowanie:** przyciski UP/DOWN na płytce, gesty, stuknięcia i panel w przeglądarce. Każdemu zdarzeniu można przypisać akcję: następny ekran, pauza, jasność, czuwanie.

**Powiadomienia:** z czujników, UniFi (Network, Protect, OS) i systemu. Mają trzy rodzaje z własnym czasem: szybkie (3 s, np. drzwi), zwykłe (jak ekran) i ważne (15 s, np. dzwonek). Nowy stan tego samego urządzenia od razu zastępuje stary. Do tego cisza w nocy i wyłącznik migania.

**Powiadomienia z zewnątrz:** `POST /api/notify?k=TOKEN` z JSON-em `{"title":"…","text":"…"}`. Wysyłać mogą np. UniFi Alarm Manager (drzwi, dzwonek, osoba, auto, paczka) albo własny skrypt. Gotowy adres z `TOKEN` pokazuje panel przy integracji UniFi.

**Moduł garażowy** (w przygotowaniu): asystent parkowania z czujnikiem odległości. Ekrany i symulacja wjazdu są gotowe, sam moduł z czujnikiem jeszcze nie.

## Sprzęt

| Element | Uwagi |
|---|---|
| Adafruit Matrix Portal S3 | sterownik, wpinany bezpośrednio w pierwszy panel |
| 1–3 × panel HUB75 P2.5 64×64 (160 × 160 mm) | łączone taśmami HUB75 |
| zasilacz 5 V | ok. 4 A na panel (3 panele: min. 10 A / 50 W); bezpiecznik 10 A przed miernikiem prądu |
| czujniki STEMMA QT + hub 5-portowy | opcjonalnie, dowolny zestaw |
| plexi 3 mm (opal albo dymiona), taśma VHB, pianka EPDM 2 mm | front obudowy, uszczelnienie komory czujników |
| wkręty M3 i M2,5 z wkładkami, kołki, podkładki gumowe | lista w dokumentacji druku |

## Pierwsze uruchomienie – w skrócie

1. Wgraj `deskdots_full.bin` z [najnowszego wydania](https://github.com/dulmateusz/DeskDots/releases/latest) przez https://web.esphome.io (Chrome/Edge, kabel USB-C z transmisją danych).
2. Połącz się telefonem z siecią `DESKDOTS-xxxx` (albo zeskanuj kod QR z ekranu) i wybierz swoją sieć WiFi.
3. Otwórz panel: http://deskdots.local (albo adres IP pokazany na ekranie).

Szczegóły i rozwiązywanie problemów: [firmware/README.md](firmware/README.md).

## Panel zarządzania i symulator

Panel jest wbudowany w firmware i działa pod adresem urządzenia, na komputerze i telefonie, po polsku i angielsku. Zakładki:
- **Start** – pogoda i najbliższe wydarzenia, odczyty czujników z wykresem doby, historia pomiarów, stan urządzenia i usług, dziennik zdarzeń,
- **Kalendarz** – agenda z linków iCal,
- **Ekrany** – co pokazywać; przycisk „Dodaj” i ustawienia każdego ekranu pod miniaturami,
- **Kolejność ekranów** – kolejność, godziny, powielanie,
- **Ustawienia ekranów** – miejsca, waluty, adresy i inne źródła danych,
- **Powiadomienia** i **Ustawienia powiadomień**,
- **Czujniki** i **Integracje** (osobno),
- **Ustawienia** – zakładki: Ogólne (język, liczba paneli, jasność, czuwanie), Przyciski, Wi-Fi, Hasło, Test, Urządzenie (stan i wykresy), Kopia (jeden plik z ustawieniami, kontami zaszyfrowanymi hasłem i historią) i Aktualizacja.

Nad każdą zakładką jest podgląd na żywo ze sterowaniem i szybkie ustawienia: jasność, czas ekranu, tryb nocny i czuwanie. Tę część można zwinąć do jednego paska.

Panel można chronić hasłem. Hasła i klucze (UniFi, TomTom, YouTube, Spotify, Steam, Twitch) zostają w pamięci urządzenia i nigdy nie wracają do przeglądarki.

Ekrany można obejrzeć bez sprzętu: otwórz `sim/index.html` w przeglądarce (ekrany rysuje program urządzenia skompilowany do WebAssembly; składa go `firmware/tools/symulator.py`).

## Obudowa

Są trzy warianty w jednym folderze [`obudowa/`](obudowa/): **standard** (v3.7), **ribbed** (ryflowana, v1.2) i **wooden** (drewniana rama, v1.2). Poniżej opis wariantu standard.

Obudowa jest modułowa, drukowana w częściach na drukarkę ze stołem min. 220 × 180 mm. Ma moduły skrajne (lewy i prawy) oraz środkowy dla wersji 3-panelowej. Model jest generowany skryptami Python (`manifold3d`), więc wymiary i liczbę paneli zmienia się parametrami (`DD_NP=2` albo `3`).

- Front: jedna płyta plexi na równo z obudową, wklejana taśmą VHB. Panele przykręcane do słupków, które łączą moduły.
- Pod panelami listwa z elektroniką: Matrix Portal, miernik prądu, hub STEMMA QT, radar, czujnik gestów.
- Komora powietrza z czujnikami SHT45, SCD41 i BME688 jest oddzielona od ciepła elektroniki i paneli dwoma przelotowymi kanałami. Przewiew zapewniają otwory w kształcie kropek, jak w logo.
- Pokrywa tylna ma otwory w półtonowy wzór kropek, dziurki do powieszenia na ścianie i miejsce na naklejkę.
- Do wyboru nóżki proste albo pochylone o 6°.

Pliki, lista części i sposób generowania: [obudowa/standard/README.md](obudowa/standard/README.md).

## Wydania i aktualizacje automatyczne

Po wypchnięciu tagu `v…` (albo ręcznym uruchomieniu „Wydanie firmware” w zakładce **Actions**) GitHub sam buduje firmware i publikuje wydanie z plikami:

- `firmware.bin` – do aktualizacji przez panel albo automatycznie,
- `deskdots_full.bin` – pełny obraz do pierwszego wgrania od adresu 0x0,
- `deskdots.json` – manifest: `{"version": "...", "url": ".../firmware.bin"}`.

Urządzenie domyślnie sprawdza

```
https://github.com/dulmateusz/DeskDots/releases/latest/download/deskdots.json
```

minutę po starcie i raz na dobę. Z opcją „Instaluj samo” samo wgrywa nowszą wersję. Inny adres albo „off” ustawisz w panelu: **Ustawienia → Aktualizacja**.

Repozytorium musi być **publiczne** (albo przynajmniej wydania muszą być publiczne), bo urządzenie pobiera pliki bez logowania.

## Budowanie lokalnie

```
cd firmware
pio run -e matrixportal_s3          # kompilacja (panel WWW pakowany automatycznie)
pio run -e matrixportal_s3 -t upload
```

Numer wersji ma format `rr.mmdd.nnn` (rok, miesiąc i dzień, numer wydania w danym dniu), np. `26.1231.008`. Następny numer ustawia `python firmware/tools/wersja.py`. Jest w `firmware/src/app.h` (`FW_VERSION`), a historia zmian w [`firmware/CHANGELOG.md`](firmware/CHANGELOG.md).

## API (skrót)

| Adres | Do czego |
|---|---|
| `GET /api/status` | stan urządzenia i wersja (bez logowania) |
| `GET /api/sensors` | bieżące odczyty czujników |
| `GET /api/history` | archiwum pomiarów (też CSV) |
| `GET /api/frame` | aktualna klatka ekranu |
| `POST /api/notify?k=TOKEN` | powiadomienie z zewnątrz |
| `POST /api/next`, `/api/pause`, `/api/sleep` | sterowanie ekranami |

Oprócz `/api/status` i `/api/notify` (chronione tokenem) adresy wymagają zalogowania w panelu.

---

DeskDots by mowmimejt · projekt hobbystyczny, urządzenie nie ma certyfikatów (CE itp.).
