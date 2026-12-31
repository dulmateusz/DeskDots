# Obudowy DeskDots

Trzy warianty tej samej konstrukcji. Każdy jest w wersji na 2 albo 3 panele i ma w środku te same mocowania płytek, czujników i paneli.

| [Standard](standard/) v3.7 | [Ribbed](ribbed/) – ryflowana v1.2 | [Wooden](wooden/) – drewniana v1.2 |
|---|---|---|
| [![Standard](standard/podglady/3p_1_przod.png)](standard/) | [![Ribbed](ribbed/podglady/3p_1_przod.png)](ribbed/) | [![Wooden](wooden/podglady/3p_1_przod.png)](wooden/) |
| zaokrąglona, w całości drukowana, jedna plexi na równo z obudową, nóżki | ryflowane boki i góra, jedna przyciemniana plexi na cały front, niska podstawa | rama z litego drewna, w środku drukowany korpus, jedna przyciemniana plexi, podstawa wysunięta do przodu |

## Co jest w każdym folderze

| Folder | Zawartość |
|---|---|
| `README.md` | opis, lista części i ustawienia druku (`ribbed` i `wooden`: także śruby i kolejność montażu) |
| `step/3_panele`, `step/2_panele` | części w STEP, liczba sztuk w nazwie |
| `step/*_zlozenie.step.gz` | całe złożenie, spakowane |
| `stl` | części do druku w STL |
| `plexi` | rysunki DXF do cięcia laserem (`standard`: także PDF z wymiarami) |
| `podglady` | rendery |
| `cad` | skrypty Python, z których powstaje model |

Dodatkowo `wooden/drewno` ma rysunek ramy dla stolarza (PDF, DXF, STEP), a `standard` próbkę pasowań i naklejkę.

Modele sprawdzono w CAD. Wymiary paneli, taśm, płytek i czujników pochodzą z pomiarów prawdziwych części (30.12.2026). Żadna z obudów nie była jeszcze drukowana, zacznij od próbki pasowań.
