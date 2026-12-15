# DeskDots by mowmimejt – obudowa na 1, 2 lub 3 panele P2.5 (160,3 mm)

Obudowa jest modułowa: każdy panel ma własny segment, a segmenty łączy się łącznikami.
Te same pliki służą do wersji 1, 2 i 3 panele.

## Co wydrukować

| Plik | 1 panel | 2 panele | 3 panele |
|---|---|---|---|
| segment_panel.stl | 1 | 2 | 3 |
| lacznik.stl | 0 | 1 | 2 |
| zaslepka_lewa.stl | 1 | 1 | 1 |
| zaslepka_prawa.stl | 1 | 1 | 1 |
| nozka.stl (podstawka) | 1–2 | 2 | 2 |

Wersja smukła (zasilacz na zewnątrz): ramka 4 mm, głębokość 37 mm.
Wymiary: 1 panel 166 × 169 mm, 2 panele 326 × 169 mm, 3 panele 487 × 169 mm.
Segment ma 160,6 × 168,7 × 37,1 mm – mieści się na stole 180 × 180 mm i większym.

## Ustawienia druku

- PLA lub PETG (PETG lepiej znosi ciepło paneli), czarny lub ciemnoszary – nie prześwituje.
- Warstwa 0,2 mm, 3 obrysy, wypełnienie 15–20 %.
- **Segment drukuj plecami do stołu** (przód do góry). Bez podpór.
- Zaślepki drukuj bokiem do stołu, łączniki i nóżki na płasko / na boku. Bez podpór.

## Śruby i drobnica (na 3 panele)

- Tulejki wtapiane M3 (śr. zewn. ok. 4,2–4,5 mm, dł. 5–6 mm): 4 na segment → 3 panele: 12 szt.
- Śruby M3 × 8 mm do łączników i zaślepek: 4 na łącznik/zaślepkę → 3 panele: 16 szt.
- Opcjonalnie pianka/taśma piankowa 1 mm na listwy dociskowe.

## Montaż

1. Wtop tulejki M3 lutownicą w otwory w rogach z tyłu segmentu.
2. **Wsuń panel z boku** w rowek segmentu (diody do przodu, strzałki danych w prawo, wszystkie panele tak samo).
3. Ustaw segmenty obok siebie, panele stykają się bez szczeliny.
4. Przykręć łączniki na złączach od tyłu, a zaślepki z lewej i prawej strony.
5. Podłącz taśmy HUB75 i zasilanie przez otwory w plecach, Matrix Portal S3 wpinasz w panel 1 (z lewej, patrząc od przodu).
6. Postaw obudowę w szczelinach podstawek – bez śrub, odchylenie 10° do tyłu. Zasilacz stoi osobno, kabel wchodzi przez otwór w plecach.

## Zanim wydrukujesz – zmierz panel

W pliku `obudowa.py` jest parametr `PANEL_T = 14.0` – grubość panelu od czoła diod do tylnej krawędzi plastikowej ramki.
Zmierz suwmiarką swój panel. Jeśli wynik jest inny, popraw wartość i uruchom `python3 obudowa.py`
(potrzebne: `pip install manifold3d trimesh numpy`) albo podaj wymiar – wygeneruję pliki ponownie.

Opcjonalnie `DIFF` = grubość przyciemnianej plexi przed panelem (np. 2 lub 3 mm) – dyfuzor wygładza piksele.

## Listwa z czujnikami (pod środkowym panelem)
- `listwa_czujnikow.stl` – 150 × 28 × 37 mm, przykręcana 2 śrubami M3 od środka listwy do tulejek w dolnej ścianie środkowego segmentu (tulejki są w każdym segmencie, nieużywane nie przeszkadzają).
- Komory: radar LD2410C (za ścianką 1,2 mm, bez otworu) | APDS9960 gesty (okienko Ø 8) + TSL2591 światło (okienko Ø 6), płytki wsuwane od góry w prowadnice | BME688 + SCD41 w osobnej komorze z kratkami z przodu i od spodu, z dala od ciepła paneli.
- Kabel STEMMA QT z listwy przez otwór w jej plecach do otworu w plecach segmentu i dalej do Matrix Portala.
- Z listwą używaj `nozka_wysoka.stl` (2 szt.) – wyświetlacz stoi wyżej o 28 mm, a listwa wisi ok. 5 mm nad blatem.
- `DeskDots_zlozenie_3_panele.step` – całe złożenie (AP214, nazwy i kolory części; płaskie ściany scalone, otwory i walce jako fasetki).
