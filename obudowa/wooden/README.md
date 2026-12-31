# DeskDots Drewniany v1.2

Rama z litego drewna, a w niej drukowany korpus z elektroniką i jedna przyciemniana płyta plexi na cały front. Wnętrze i mocowania pochodzą z obudowy v3.5. To osobny model; v3.5 i Ryflowany zostają bez zmian.

![Widok z przodu](podglady/3p_1_przod.png)

| Folder | Zawartość |
|---|---|
| `drewno/3_panele`, `drewno/2_panele` | rysunek dla stolarza (PDF), deski z otworami (DXF) i modele desek (STEP) |
| `step/3_panele`, `step/2_panele` | części do druku w STEP, liczba sztuk w nazwie (`_x2` = dwie sztuki) |
| `step/DeskDots_Drewniany_v1.2_3p_zlozenie.step.gz`, `…_2p_…` | całe złożenie (spakowane, rozpakuj przed otwarciem) |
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
| `wspornik_matrix_portal`, `grzebien_popychaczy` | po 1 | po 1 | płasko |
| `pianka_komory_wzor_EPDM` | – | – | **nie drukować**: wzór do wycięcia pianki EPDM 2 mm |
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
| M3 × 8 | 26 | 18 | słupki, pokrywy, wspornik, grzebień |
| M3 × 6, łeb stożkowy | 1 | 1 | górny zaczep wspornika, we wnęce słupka |
| M2,5 × 16 + nakrętka nylonowa | 4 | 4 | SCD40 i BME688, od spodu |
| M2,5 × 12 + nakrętka nylonowa | 2 | 2 | SHT45, od spodu |
| Wkładka M3 (otwór Ø 4) | 37 | 25 | jak wyżej |
| M2,5 × 6, wprost w plastik (otwór 2,1 mm, bez wkładki) | 18 | 18 | płytki |
| Taśma VHB 0,5 × 8 mm | ok. 2 m | ok. 1,5 m | plexi do czoła korpusu |
| Płaskownik stalowy 30 × 5 × 130 mm | 2 | 1 | obciążenie w podstawie (opcja) |
| Podkładki gumowe Ø 12,7 × 1,6 mm | 8 | 4 | pod podstawę |

## Kolejność montażu

1. Wtop wkładki; te na wkręty M3 × 25 wchodzą od spodu korpusu. Połącz moduły kołkami.
2. Włóż panele, przykręć do nich słupki, a słupki do modułów.
3. Zamontuj czujniki komory (opis niżej, śruby od spodu, zanim korpus wejdzie w ramę), pozostałe płytki, INA228, hub i przewody. Matrix Portal, grzebień i popychacze na razie tylko podłącz na próbę. Uruchom całość i sprawdź każdy panel.
4. Odłącz i wyjmij Matrix Portal ze wspornikiem, grzebień i popychacze.
5. Odtłuść czoło i plexi, naklej taśmę VHB, załóż przymiary na górne rogi i dociśnij plexi. Zdejmij przymiary.
6. Połóż ramę frontem w dół na miękkim podłożu i wsuń korpus od tyłu, aż jego tył będzie 3 mm poniżej krawędzi ramy (tyle ma pokrywa).
7. Włóż płaskowniki w podstawę i przykręć ją od spodu wkrętami M3 × 25. Wkręty nie mogą wyginać deski, dokręcaj z wyczuciem.
8. Od środka wkręć 3 × 12 w górną deskę, po jednym nad każdym panelem.
9. Wsuń popychacze od środka przez korpus i drewno, potem przykręć grzebień i wspornik z Matrix Portalem.
10. Załóż pokrywy.

**Bez podstawy** (jak na wizualizacji): dolna deska ma pogłębienia na łby, więc wystarczą wkręty M3 × 16 i cztery podkładki gumowe naklejone na drewno. Obudowa jest wtedy łatwiejsza do przewrócenia, więc tak montuj ją tylko na ścianie albo w półce.

## Komora powietrza

SHT45 ma osobną celę przy boku. Obok, w drugiej celi, leżą SCD40 i BME688. Wszystkie trzy są skierowane czujnikami w dół, nad dnem z kropkami.

1. Połącz SHT45, SCD40 i BME688 krótkimi kablami QT.
2. Wsuń płytki od tyłu pod przednie zaczepy i przykręć każdą od spodu 2 śrubami M2,5.
3. Ułóż kable w wycięciach ścianek i naklej piankę EPDM 2 mm na krawędzie ścianek, które dotykają pokrywy.

**Śruba pod grzebieniem.** Dolną śrubę skrajnego panelu, która jest za grzebieniem popychaczy, dokręć przed założeniem grzebienia. Później nie ma do niej dojścia.

Słupki wydrukuj z czarnego filamentu. Jasne widać przez kropki w pokrywach.

## Podłączenie i ułożenie przewodów

- **Panele:** gniazdo J1 (wejście, przy trójkącie z dłonią) po stronie Matrix Portala. Taśma: Matrix Portal → J1 pierwszego panelu, J2 → J1 następnego. Zapas taśmy złóż na płasko za panelami.
- **Matrix Portal:** zasilanie kątową wtyczką USB-C, przewód w górę wzdłuż ściany. Pod wtyczką jest wnęka w słupku. Listwa goldpin: piny od spodu przytnij do 1,5 mm.
- **INA228:** zaciskami do tyłu, przy wejściu zasilania. Przewody przykręć przed włożeniem płytki.
- **Zasilacz 5 V 10 A** stoi poza obudową. Przewód wychodzi wycięciem na dole albo wpinasz go w gniazdo XT60 (druga wersja lewej pokrywy): [opis](../gniazdo_xt60/README.md).
- Przewody z listwy do Matrix Portala przechodzą przepustem w półce, otwartym od tyłu.

## Sprawdź przed zamówieniem

- **Panele.** Model zakłada grubość do 15 mm (zmierzone 14,5–15) i otwory w rozstawie 95 × 140 mm (`PT` i `PANEL_SCREWS` w `cad/drewniany.py`).
- **Otwory przycisków** w lewej desce są w innym miejscu niż w v1.0. Nie używaj starego rysunku.
- **Czujnik gestów i światła** przez kawałek przyciemnianej plexi.
- **Najpierw zmierz gotową ramę**, potem drukuj duże części. Jeśli światło wyszło inne, zmień luz `WG` w `cad/drewniany.py`.

## Co sprawdzono w modelu

- brak kolizji części, płytek, przewodów i drewna, także przy wsuwaniu korpusu i popychaczy; jedyny styk to celowe żeberka dociskające radar,
- przewrócenie do przodu: po przechyleniu o ok. 16°, z płaskownikami ok. 17–18°; do tyłu ok. 13–14°,
- wtyczka taśmy w Matrix Portalu ma ok. 2 mm luzu do pokrywy (wysokość wtyczki 18 mm, oszacowana ze zdjęć).

Nie sprawdzono na wydruku ani na gotowej ramie: to nadal model bez wydruku próbnego.

## Wersje

- **v1.2** (31.12.2026): komora powietrza i tył „Kropki” takie jak w Standardzie. W dolnej desce jest 6 szczelin 7 mm wzdłuż słojów zamiast 4 w poprzek. **Rysunek ramy się zmienił: nie używaj tego z v1.1.** Czujniki światła i gestów są o 2 mm bliżej okienek, dolny zaczep wspornika jest grubszy (3,5 mm). Listewki czujników już nie ma.
- **v1.1** (30.12.2026): wymiary z pomiarów części. Otwory paneli 95 × 140 mm i grubość 15 mm, Matrix Portal i przyciski 45 mm niżej, miejsce na wtyczki taśm i kątową wtyczkę USB-C, INA228 zamiast INA260, TSL2591 na 4 otworach, niższa listewka czujników.
- **v1.0** (22.12.2026): pierwsza wersja.
