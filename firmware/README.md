# DeskDots by mowmimejt – firmware

Adafruit Matrix Portal S3 + 1, 2 lub 3 panele HUB75 64×64 P2.5 obok siebie.
Bieżąca wersja i zmiany: [CHANGELOG.md](CHANGELOG.md)

## Pierwsze wgranie (przez USB-C)

Najprościej przez przeglądarkę Chrome/Edge:
1. Otwórz https://web.esphome.io i podłącz Matrix Portal S3 kablem USB-C z transmisją danych.
2. Kliknij **Connect**, wybierz port, potem **Install** i wskaż plik `deskdots_full.bin`.
3. Jeśli płytka nie jest widoczna: przytrzymaj przycisk **BOOT**, naciśnij **RESET**, puść BOOT i spróbuj ponownie.

Albo z PlatformIO: `pio run -t upload` w tym folderze.

## Pierwsze uruchomienie

1. Na wyświetlaczu pojawi się logo i wersja, a potem ekran **KONFIGURACJA** z kodem QR.
2. Zeskanuj kod telefonem (albo połącz się z siecią `DESKDOTS-xxxx` bez hasła).
3. Otworzy się panel DeskDots (albo wejdź na http://192.168.4.1). Zakładka **WiFi** → wybierz sieć, wpisz hasło, **Połącz**.
4. Urządzenie uruchomi się ponownie, połączy z WiFi i pokaże adres IP oraz kod QR do panelu.
5. Panel zarządzania: http://deskdots.local albo http://ADRES-IP

## Panel zarządzania (przeglądarka)

Opis zakładek jest w [głównym README](../README.md#panel-zarządzania-i-symulator). Najczęściej potrzebne:
- **Ustawienia → Ogólne:** język, liczba paneli 1/2/3, jasność, tryb nocny, czuwanie, kolejność i obrót paneli, FM6126A.
- **Czujniki → Światło:** zakres automatycznej jasności.
- **Ustawienia → Aktualizacja:** instalacja nowej wersji z GitHuba albo z pliku `firmware.bin`.
- **Ustawienia → Kopia:** przeniesienie wszystkiego na drugą płytkę jednym plikiem.
- **Ustawienia → Przyciski:** co robią przyciski UP i DOWN na płytce.
- **Start → dziennik zdarzeń:** błędy, przyczyny restartów i wolna pamięć.

## Gdy coś wygląda źle

- Obraz z paneli zamieniony miejscami → Ustawienia → „Odwrotna kolejność paneli”.
- Do góry nogami → „Obrót o 180°”.
- Panel czarny albo losowe kropki → „Panele z układem FM6126A”.
- Pół panelu ciemne → zworka linii E na Matrix Portal (pin 8/16) musi pasować do panelu.

## Budowanie

`pio run` – panel WWW z `web/index.html` jest automatycznie pakowany do firmware (tools/embed_web.py).
Żeby panel zajmował mniej pamięci, zainstaluj raz narzędzia: `npm install` w `tools/min` i `pip install zopfli`. Bez nich firmware też się zbuduje, tylko panel będzie większy.
Podgląd ekranów bez płytki: `python3 host/build.py` (PC) i `python3 host/build.py wasm` (symulator).
Pliki: `src/screens.cpp` i `src/screens_*.inc` ekrany, `src/data.cpp` pogoda/powietrze (Open-Meteo) i kursy (NBP), `src/net.cpp` WiFi i tryb konfiguracji,
`src/web.cpp` panel WWW + API, `src/display.cpp` sterowanie panelami.
