# DeskDots – obudowa v3.5 (druk 3D)

Obudowa jest modułowa. Ma dwa moduły skrajne: lewy z elektroniką i prawy z komorą powietrza. Dla 3 paneli dochodzi moduł środkowy. Moduły skrajne, ich pokrywy i słupki skrajne są identyczne w obu wersjach.

![Widok z przodu](podglady/3p_1_przod.png)

## Foldery

| Folder | Zawartość |
|---|---|
| [`stl/3_panele`](stl/3_panele) | wszystkie części do druku – wersja na 3 panele (ok. 504 × 210 × 50 mm) |
| [`stl/2_panele`](stl/2_panele) | wersja na 2 panele (ok. 344 × 210 × 50 mm) |
| [`stl/probka`](stl/probka) | próbka pasowań (ok. 1 h druku) – wydrukuj ją **przed** całością |
| [`step/3_panele`](step/3_panele), [`step/2_panele`](step/2_panele) | te same części w STEP, liczba sztuk w nazwie (`_x2` = dwie sztuki) |
| [`step`](step) | całe złożenia STEP (spakowane `.gz`): obudowa, płytki, panele, przewody |
| [`plexi`](plexi) | szybka do cięcia laserem (DXF), jedna na każdy panel |
| [`podglady`](podglady) | rendery: przód, tył, wnętrze, widok rozłożony, zbliżenia |
| [`naklejka`](naklejka) | naklejka 64 × 32 mm na lewą pokrywę (PDF do druku, PNG 600 dpi ze spadem) |
| [`cad`](cad) | skrypty, z których powstaje model (Python) |
| [`DeskDots_druk_3D_obudowy_v3.5.pdf`](DeskDots_druk_3D_obudowy_v3.5.pdf) | instrukcja druku i montażu |
| [`POPRAWKI_CAD.md`](POPRAWKI_CAD.md) | historia poprawek modelu (punkty 1–62) |

## Części

| Plik | 3 panele | 2 panele | Na stole |
|---|---|---|---|
| `modul_lewy`, `modul_prawy` | 1 + 1 | 1 + 1 | czołem w dół, podpory pod blokami słupków |
| `modul_srodkowy` | 1 | – | czołem w dół |
| `pokrywa_lewy`, `pokrywa_prawy`, `pokrywa_srodkowy` | 1 + 1 + 1 | 1 + 1 | zewnętrzną stroną w dół |
| `slupek_1` … `slupek_4` (`slupek_3` w wersji 2p) | 4 | 3 | płasko, zaczepami do góry |
| `wspornik_matrix_portal`, `grzebien_popychaczy` | 1 + 1 | 1 + 1 | płasko |
| `popychacz_1..3` (DOWN, UP, RESET) | 3 | 3 | kołnierzem w dół |
| `listewka_blokujaca_czujniki` | 1 | 1 | płasko |
| `nozka_prosta` albo `nozka_pochylona_6st` | 2 | 2 | spodem w dół |
| `kolek_3mm` (albo stalowy Ø 3 × 10) | 4 | 2 | na leżąco |
| `plexi_1..3` | – | – | **nie drukować**: plexi 3 mm cięta laserem, 159,7 × 159,4 mm |
| `pianka_komory_wzor_EPDM` | – | – | **nie drukować**: wzór do wycięcia pianki EPDM 2 mm |

Materiał: biały PETG, warstwa 0,2 mm, 3 obrysy, 15 % gyroid. Potrzebny stół min. 220 × 180 mm. Razem ok. 0,8 kg i 30 h druku (3 panele) albo ok. 0,58 kg i 22 h (2 panele).
Pełna instrukcja (ustawienia druku, kolejność montażu, mocowanie płytek, lista śrub i zakupów): [DeskDots_druk_3D_obudowy_v3.5.pdf](DeskDots_druk_3D_obudowy_v3.5.pdf).

## Co jest w środku

- **Lewy moduł** (z przodu po lewej): Matrix Portal S3 na wsporniku z kropkami, trzy popychacze przycisków w lewym boku z oznaczeniami ○ RESET (schowany), ▲ UP i ▼ DOWN, a także INA260 z mostkiem odciążającym przewód zasilania, hub STEMMA QT, radar LD2410C za ścianką 1,2 mm i APDS9960 (gesty).
- **Prawy moduł**: komora powietrza z SCD41, BME688 i SHT40 w rowkach, z listewką blokującą przykręcaną od spodu. Od elektroniki oddzielają ją podwójna półka i pianka. Do tego TSL2591 (światło) z podparciem i logo z 6 otworów, które jest też wlotem powietrza.
- Kropki w dnie, w boku i w pokrywach to wentylacja i jednocześnie motyw logo.
- Pokrywy przykręca się do tulejek o jednakowej długości, z żebrami 45°. W górnych rogach pokryw są dziurki do powieszenia na ścianie.

| | |
|---|---|
| ![Wnętrze](podglady/3p_2_wnetrze.png) | ![Komora](podglady/3p_10_komora.png) |
| ![Wspornik](podglady/3p_9_wspornik.png) | ![Przyciski](podglady/3p_13_przyciski.png) |

## Próbka pasowań

`stl/probka` to płytka 84 × 40 mm. Są na niej:

- okienko Ø 7 i otwory logo,
- tulejka na wkładkę M3 i otwór M3,
- rowek płytki czujnika,
- ścianka z otworem popychacza,
- blok z otworem na kołek.

Osobno są popychacz i kołek. Jeśli coś jest za ciasne albo za luźne, zmień `FIT` w `cad/obudowa3.py` (domyślnie 0,3 mm) i wygeneruj pliki od nowa.

## Generowanie plików

Wymagania: Python 3, `manifold3d`, `numpy`, `trimesh`. Do STEP i renderów dodatkowo `cadquery-ocp` i `Pillow` oraz kompilator C.

```
cd obudowa/standard/cad
DD_NP=3 python3 obudowa3.py        # STL → ../stl/3_panele
DD_NP=2 python3 obudowa3.py        # STL → ../stl/2_panele
python3 probka.py                  # próbka → ../stl/probka
DD_NP=3 python3 zlozenie3.py       # złożenie STEP (potrzebne modele płytek, niżej)
gcc -O3 -o tools/rast tools/rast.c && DD_NP=3 python3 render3c.py ../podglady
```

Złożenie STEP korzysta z modeli płytek Adafruit (Matrix Portal S3, APDS9960, SHT40, BME688, SCD-40, hub STEMMA QT) z repozytorium [Adafruit_CAD_Parts](https://github.com/adafruit/Adafruit_CAD_Parts). Pobierz je do `cad/adafruit_step/` albo wskaż ich folder zmienną `DD_STEP_DIR`.

Układ współrzędnych w skryptach: x rośnie w prawo **patrząc od tyłu** (z przodu w lewo), y w górę, z w głąb (czoło z = 0). Wszystkie wymiary są w mm.
