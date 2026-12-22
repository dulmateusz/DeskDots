# DeskDots Drewniany v1.0

Rama z litego drewna, a w niej drukowany korpus z elektroniką i jedna przyciemniana płyta plexi na cały front. Wnętrze i mocowania pochodzą z obudowy v3.5. To osobny model; v3.5 i Ryflowany zostają bez zmian.

![Widok z przodu](podglady/3p_1_przod.png)

| Folder | Zawartość |
|---|---|
| `drewno/3_panele`, `drewno/2_panele` | rysunek dla stolarza (PDF), deski z otworami (DXF) i modele desek (STEP) |
| `step/3_panele`, `step/2_panele` | części do druku w STEP, liczba sztuk w nazwie (`_x2` = dwie sztuki) |
| `step/DeskDots_Drewniany_v1.0_3p_zlozenie.step.gz`, `…_2p_…` | całe złożenie (spakowane, rozpakuj przed otwarciem) |
| `stl` | części do druku w STL |
| `plexi` | rysunki DXF do cięcia laserem |
| `podglady`, `cad` | rendery, skrypty modelu |

Wymiary z podstawą: 529 × 244 × 70 mm (3 panele), 369 × 244 × 70 mm (2 panele). Sama rama ma 55 mm głębokości. Masa gotowego urządzenia: szacunkowo 3 kg i 2,1 kg.

## Rama

Cztery deski 12 × 55 mm sklejone na ucios 45° w jedną ramę: 2 × 529,2 mm (albo 369,2 mm) i 2 × 235,2 mm. Rogi zewnętrzne R 12. Światło w środku: 505,2 × 211,2 mm (albo 345,2 × 211,2 mm), tolerancja +0,5 / 0. Korpus ma 0,6 mm luzu z każdej strony. Modele STEP desek pokazują je już po zaokrągleniu rogów, dlatego mierzą o 7 mm mniej; do cięcia używaj długości z rysunku.

## Części drukowane

| Plik | 3 panele | 2 panele | Na stole |
|---|---|---|---|
| `modul_lewy`, `modul_prawy` | 1 + 1 | 1 + 1 | czołem w dół, podpory pod blokami słupków |
| `modul_srodkowy_dol`, `modul_srodkowy_gora` | 1 + 1 | – | czołem w dół, podpory pod blokami słupków |
| `pokrywa_lewy`, `pokrywa_prawy`, `pokrywa_srodkowy` | 1 + 1 + 1 | 1 + 1 | zewnętrzną stroną w dół |
| `slupek_skrajny_lewy`, `slupek_skrajny_prawy` | 1 + 1 | 1 + 1 | płasko, zaczepami do góry |
| `slupek_laczenie` | 2 | 1 | płasko, zaczepami do góry |
| `podstawa_160` | 2 | 1 | spodem w dół |
| `wspornik_matrix_portal`, `grzebien_popychaczy`, `listewka_blokujaca_czujniki` | po 1 | po 1 | płasko |
| `popychacz_RESET`, `popychacz_UP`, `popychacz_DOWN` | po 1 | po 1 | na leżąco, z podporą |
| `kolek_3mm` (albo stalowy Ø 3 × 10) | 4 | 2 | na leżąco |
| `przymiar_do_klejenia_plexi` | 2 | 2 | płytą w dół; tylko do montażu |

Cały wydruk zrób z **czarnego PETG**. Widać go tylko od tyłu, przez plexi i w wąskiej szczelinie przy ramie, więc zmiana koloru w trakcie druku nie jest potrzebna. Ustawienia: dysza 0,4, warstwa 0,2 mm, 3 obrysy, 15 % gyroid (podstawa i słupki 20 %). Stół co najmniej 220 × 180 mm.

## Plexi

Płyta 3 mm, przyciemniana, 504 × 210 mm albo 344 × 210 mm, rogi R 2. `CIECIE` to obrys, `GRAWER_LOGO` to 6 kropek logo. Plik `_opcje` zawiera też otwór Ø 7 na czujnik gestów; wytnij go tylko wtedy, gdy gesty nie zadziałają przez plexi.

## Śruby i dodatki

| Element | 3 panele | 2 panele | Do czego |
|---|---|---|---|
| M3 × 25 | 8 | 4 | od spodu: podstawa + dolna deska + korpus |
| M3 × 16 | (8) | (4) | zamiast M3 × 25, gdy montujesz bez podstawy |
| Wkręt do drewna 3 × 12, łeb płaski od spodu | 3 | 2 | górna deska, od środka |
| M3 × 12 | 12 | 8 | panele do słupków |
| M3 × 8 | 27 | 19 | słupki, pokrywy, wspornik, grzebień |
| M3 × 8, łeb stożkowy | 2 | 2 | listewka czujników, od spodu korpusu |
| Wkładka M3 (otwór Ø 4) | 37 | 25 | jak wyżej |
| M2.5 × 6 z wkładką | 16 | 16 | płytki |
| Taśma VHB 0,5 × 8 mm | ok. 2 m | ok. 1,5 m | plexi do czoła korpusu |
| Płaskownik stalowy 30 × 5 × 130 mm | 2 | 1 | obciążenie w podstawie (opcja) |
| Podkładki gumowe Ø 12,7 × 1,6 mm | 8 | 4 | pod podstawę |

## Kolejność montażu

1. Wtop wkładki; te na wkręty M3 × 25 wchodzą od spodu korpusu. Połącz moduły kołkami.
2. Włóż panele, przykręć do nich słupki, a słupki do modułów.
3. Zamontuj czujniki i listewkę (wkręty stożkowe, łby równo z dnem), INA260, hub i przewody. Matrix Portal, grzebień i popychacze na razie tylko podłącz na próbę. Uruchom całość i sprawdź każdy panel.
4. Odłącz i wyjmij Matrix Portal ze wspornikiem, grzebień i popychacze.
5. Odtłuść czoło i plexi, naklej taśmę VHB, załóż przymiary na górne rogi i dociśnij plexi. Zdejmij przymiary.
6. Połóż ramę frontem w dół na miękkim podłożu i wsuń korpus od tyłu, aż jego tył będzie 3 mm poniżej krawędzi ramy (tyle ma pokrywa).
7. Włóż płaskowniki w podstawę i przykręć ją od spodu wkrętami M3 × 25. Wkręty nie mogą wyginać deski, dokręcaj z wyczuciem.
8. Od środka wkręć 3 × 12 w górną deskę, po jednym nad każdym panelem.
9. Wsuń popychacze od środka przez korpus i drewno, potem przykręć grzebień i wspornik z Matrix Portalem.
10. Załóż pokrywy.

**Bez podstawy** (jak na wizualizacji): dolna deska ma pogłębienia na łby, więc wystarczą wkręty M3 × 16 i cztery podkładki gumowe naklejone na drewno. Obudowa jest wtedy łatwiejsza do przewrócenia, więc tak montuj ją tylko na ścianie albo w półce.

## Sprawdź przed zamówieniem

- **Grubość panelu z tulejami.** Model zakłada 13 mm; powyżej 14 mm panel oprze się o plexi (`PT` w `cad/drewniany.py`).
- **Czujnik gestów i światła** przez kawałek przyciemnianej plexi.
- **Najpierw zmierz gotową ramę**, potem drukuj duże części. Jeśli światło wyszło inne, zmień luz `WG` w `cad/drewniany.py`.

## Co sprawdzono w modelu

- brak kolizji części, płytek, przewodów i drewna, także przy wsuwaniu korpusu i popychaczy; jedyny styk to celowe żeberka dociskające radar,
- przewrócenie do przodu: po przechyleniu o ok. 16°, z płaskownikami ok. 17–18°; do tyłu ok. 13–14°,
- nad Matrix Portalem zostaje 9,3 mm do pokrywy.

Nie sprawdzono na wydruku ani na gotowej ramie: to pierwsza wersja modelu.

## Wersje

- **v1.0** (22.12.2026): pierwsza wersja.
