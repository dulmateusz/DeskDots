# Zasilanie: zasilacz na zewnątrz, dwie wersje lewej pokrywy

Zasilacz 5 V 10 A stoi poza obudową. Do wyboru, dla wszystkich trzech obudów:

1. **Przewód z tyłu:** `pokrywa_lewy.stl`. Krótki przewód wychodzi wycięciem 8 mm na dole i kończy się złączem XT60. Opaską przypnij go do mostka za wejściem.
2. **Gniazdo w pokrywie:** `pokrywa_lewy_gniazdo_XT60.stl`. Drukujesz ją zamiast `pokrywa_lewy.stl`, reszta bez zmian.

## Gniazdo: co kupić
- Amass **XT60E-M** (do panelu, męskie) i 2 śruby M2.5 × 8. Na przewodzie zasilacza **XT60 żeńskie (XT60H-F)**, żeby styki pod napięciem były osłonięte.
- Sklepy podają różne wymiary, model przyjmuje 27.1 × 12.1 mm i otwory co 20.5 mm. **Najpierw wydrukuj `probka_gniazda_XT60.stl`** i przymierz.

## Montaż
- Gniazdo wkładasz od środka, śruby od zewnątrz. Zostaw 15 cm przewodu, żeby dało się zdjąć pokrywę.
- Plus i minus są oznaczone na gnieździe. Sprawdź biegunowość miernikiem przed podłączeniem paneli.
- Kabel QT od INA228 do huba poprowadź po dnie, pod gniazdem.
- Bezpiecznik 10 A na przewodzie od zasilacza, przed miernikiem. Przewód do 1 m, 2 × 2.5 mm².
- Druk: jak pozostałe pokrywy, zewnętrzną stroną do stołu, bez podpór.

Pliki tworzy `gniazdo_xt60.py` (`DD_NP=2|3`, argument `standard`, `ribbed` albo `wooden`).
