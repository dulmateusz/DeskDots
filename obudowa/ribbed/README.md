# DeskDots Ryflowany v1.2 (druk 3D)

Osobny model obudowy DeskDots: jedna przyciemniana płyta plexi na cały front, ryflowane boki i góra, niska podstawa zamiast nóżek. Wnętrze i mocowania pochodzą z obudowy v3.5, która zostaje bez zmian w folderze [`standard`](../standard).

![Widok z przodu](podglady/3p_1_przod.png)

| Folder | Zawartość |
|---|---|
| `step/3_panele`, `step/2_panele` | części do druku w STEP, liczba sztuk w nazwie (`_x2` = dwie sztuki) |
| `step/DeskDots_Ryflowany_v1.2_3p_zlozenie.step.gz`, `…_2p_…` | całe złożenie z płytkami, panelami i przewodami (spakowane, rozpakuj przed otwarciem) |
| `stl/3_panele`, `stl/2_panele` | te same części w STL |
| `plexi` | rysunki DXF do cięcia laserem |
| `podglady` | rendery i przekrój |
| `cad` | skrypty, z których powstaje model |

Wymiary z podstawą: 507 × 220 × 72 mm (3 panele), 347 × 220 × 72 mm (2 panele).

## Części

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
| `popychacz_RESET`, `popychacz_UP`, `popychacz_DOWN` | po 1 | po 1 | kołnierzem w dół |
| `kolek_3mm` (albo stalowy Ø 3 × 10) | 4 | 2 | na leżąco |
| `przymiar_do_klejenia_plexi` | 2 | 2 | płytą w dół; tylko do montażu |
| `plexi_front` | 1 | 1 | **nie drukować**, ciąć z plexi 3 mm |

Największa część ma 174 × 212 mm, więc stół musi mieć co najmniej 220 × 180 mm. Filament: szacunkowo 1 kg (3 panele) albo 0,7 kg (2 panele).

Druk: PETG, dysza 0,4, warstwa 0,2 mm, 3 obrysy, 15 % gyroid (podstawa i słupki 20 %).

**Czoło modułów na czarno.** Pierwsze 3 warstwy (0,6 mm) modułów wydrukuj czarnym filamentem i dopiero wtedy zmień na biały. Jasne czoło prześwitywałoby przez przyciemnianą plexi. Boki pozostają białe.

## Plexi

Płyta 3 mm, przyciemniana („smoked”), 504,6 × 210,3 mm (3 panele) albo 344,6 × 210,3 mm (2 panele), rogi R 8,3. Rysunek pokazuje widok z przodu.

- `…_plexi_3p.dxf`, `…_plexi_2p.dxf`: do zakładu. Warstwa `CIECIE` to obrys, `GRAWER_LOGO` to 6 kropek logo.
- `…_opcje.dxf`: dodatkowo granica czarnego druku od tyłu i otwór Ø 7 dla czujnika gestów. Otwór wytnij tylko wtedy, gdy gesty nie zadziałają przez plexi.

## Śruby i dodatki

| Element | 3 panele | 2 panele | Do czego |
|---|---|---|---|
| M3 × 12 | 12 | 8 | panele do słupków |
| M3 × 8 | 26 | 18 | słupki, pokrywy, wspornik, grzebień |
| M2,5 × 16 + nakrętka nylonowa | 4 | 4 | SCD40 i BME688, od spodu |
| M2,5 × 12 + nakrętka nylonowa | 2 | 2 | SHT45, od spodu |
| M3 × 6, łeb stożkowy | 1 | 1 | górny zaczep wspornika, we wnęce słupka |
| M3 × 10, łeb na imbus | 8 | 4 | podstawa, od środka |
| Wkładka M3 (otwór Ø 4) | 37 | 25 | jak wyżej |
| M2,5 × 6, wprost w plastik (otwór 2,1 mm, bez wkładki) | 18 | 18 | płytki |
| Taśma VHB 0,5 × 8 mm | ok. 2 m | ok. 1,5 m | plexi do czoła |
| Podkładki gumowe Ø 12,7 × 1,6 mm | 8 | 4 | pod podstawę |

## Kolejność montażu

1. Wtop wkładki. Ustaw moduły czołem do stołu, włóż kołki i dosuń moduły.
2. Zrób próbę na sucho: skręć moduły słupkami bez paneli i sprawdź linijką, czy czoło jest równe na łączeniach. Potem odkręć słupki.
3. Włóż panele od tyłu, przykręć do nich słupki, a słupki do modułów.
4. Zamontuj czujniki, Matrix Portal, INA228 i przewody (opis niżej). Uruchom całość i sprawdź każdy panel, **zanim przykleisz plexi**.
5. Odtłuść czoło i plexi. Naklej taśmę VHB: rama dookoła i dwa pasy na dole. Górny z nich odcina światło paneli od okienek czujników.
6. Załóż oba przymiary na górne rogi i dociśnij plexi. Zdejmij przymiary.
7. Przykręć podstawę od środka wkrętami M3 × 10, krótkim ramieniem klucza imbusowego (nad łbem jest ok. 29 mm). Jej przedni rant wchodzi przed plexi i trzyma ją także wtedy, gdyby taśma puściła.
8. Załóż pokrywy.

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

## Sprawdź przed drukiem i cięciem

- **Panele.** Model zakłada grubość do 15 mm (zmierzone 14,5–15) i otwory w rozstawie 95 × 140 mm. Inne panele: `PT` i `PANEL_SCREWS` w `cad/ryflowany.py`.
- **Gesty i czujnik światła przez plexi.** Przyłóż kawałek przyciemnianej plexi do APDS9960 i TSL2591. Radar działa przez plexi.
- **Próbka pasowań** z [`standard/stl/probka`](../standard/stl/probka) pasuje też do tego modelu.

## Co sprawdzono w modelu

- brak kolizji części, płytek i przewodów, także przy wsuwaniu; jedyny styk to celowe żeberka dociskające radar,
- każda część to jedna zamknięta bryła, a objętość STEP zgadza się z siatką co do 0,5 %,
- wtyczka taśmy w Matrix Portalu ma ok. 2 mm luzu do pokrywy (wysokość wtyczki 18 mm, oszacowana ze zdjęć),
- obudowa przewraca się do przodu dopiero po przechyleniu o ok. 18°, do tyłu o ok. 15° (obliczenia: `cad/obliczenia.py`).

Nie sprawdzono na wydruku.

## Generowanie

```
cd obudowa/ribbed/cad
DD_NP=3 python3 ryflowany.py       # STL
DD_NP=3 python3 zlozenie_r.py      # STEP części i złożenia
DD_NP=3 python3 plexi_dxf.py       # DXF
DD_NP=3 python3 kontrola.py        # kolizje
DD_NP=3 python3 render_r.py ../podglady
```

`DD_NP=2` daje wersję na 2 panele. Modele płytek: jak w [`standard/README.md`](../standard/README.md).

## Wersje

- **v1.2** (31.12.2026): komora powietrza i tył „Kropki” takie jak w Standardzie. Szczeliny z boku przy komorze są w dnach ryfli, więc z daleka ich nie widać. Czujniki światła i gestów są o 2 mm bliżej okienek, dolny zaczep wspornika jest grubszy (3,5 mm). Listewki czujników już nie ma.
- **v1.1** (30.12.2026): wymiary z pomiarów części. Otwory paneli 95 × 140 mm i grubość 15 mm, Matrix Portal i przyciski 45 mm niżej, miejsce na wtyczki taśm i kątową wtyczkę USB-C, INA228 zamiast INA260, TSL2591 na 4 otworach, niższa listewka czujników. Podstawa o 15 mm dłuższa z przodu, żeby obudowa trudniej się przewracała.
- **v1.0** (22.12.2026): pierwsza wersja.
