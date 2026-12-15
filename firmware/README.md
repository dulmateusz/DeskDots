# DeskDots by mowmimejt – firmware

Adafruit Matrix Portal S3 + 1, 2 lub 3 panele HUB75 64×64 P2.5 obok siebie.
Wersja: 26.001312.1350.001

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

- **Ekrany:** grupy i warianty do rotacji, kliknięcie nazwy pokazuje ekran na 30 s, podgląd na żywo u góry.
- **Wyświetlacz:** język PL/EN, liczba paneli 1/2/3, jasność, czas ekranu, tryb nocny, kolejność/obrót paneli, FM6126A.
- **WiFi**, **Lokalizacja** (domyślnie Gdynia), **Moduł garażowy** (domyślnie wyłączony), **System** (wersja, aktualizacja OTA plikiem `firmware.bin`, restart).

Przyciski na płytce: górny = jaśniej, dolny = ciemniej.

## Gdy coś wygląda źle

- Obraz z paneli zamieniony miejscami → Wyświetlacz → „Odwrotna kolejność paneli”.
- Do góry nogami → „Obrót o 180°”.
- Panel czarny albo losowe kropki → „Panele z układem FM6126A”.
- Pół panelu ciemne → zworka linii E na Matrix Portal (pin 8/16) musi pasować do panelu.

## Budowanie

`pio run` – panel WWW z `web/index.html` jest automatycznie pakowany do firmware (tools/embed_web.py).
Pliki: `src/screens.cpp` ekrany, `src/data.cpp` pogoda/powietrze (Open-Meteo) i kursy (NBP), `src/net.cpp` WiFi i tryb konfiguracji,
`src/web.cpp` panel WWW + API, `src/display.cpp` sterowanie panelami.
