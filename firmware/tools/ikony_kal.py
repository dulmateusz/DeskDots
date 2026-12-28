# DeskDots: ikony wydarzeń kalendarza (11×11) i słowa, po których są rozpoznawane.
# Jedno źródło dla urządzenia i symulatora: python3 tools/ikony_kal.py → src/kal_ikony.h oraz blok KAL w ../sim/index.html
# Kolejność ma znaczenie – wygrywa pierwsza pasująca. Słowo pasuje od początku wyrazu; „$” na końcu = cały wyraz.
import os, re
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAL = {'W': (235, 235, 235), 'R': (235, 45, 45), 'Y': (255, 200, 0), 'G': (40, 200, 80), 'C': (60, 190, 255), 'B': (60, 110, 240), 'P': (255, 110, 180), 'O': (255, 140, 20), 'N': (150, 90, 45), 'g': (130, 130, 138), 'D': (80, 80, 92), 'S': (250, 200, 160)}
I = [
('cal', '', """
.WW.....WW.
RRRRRRRRRRR
RRRRRRRRRRR
WWWWWWWWWWW
W.........W
W.gg.gg.g.W
W.........W
W.gg.RR.g.W
W....RR...W
W.........W
WWWWWWWWWWW"""),
('candle', 'wszystkich swiet|zaduszki|rocznica smierci|pogrzeb|cmentarz|znicz|msza za', """
.....Y.....
....YY.....
....YOY....
....YOY....
.....Y.....
...RRRRR...
...RRRRR...
...RRRRR...
...RRRRR...
...RRRRR...
..YYYYYYY.."""),
('heart', 'rocznica|walentynk|slub$|slubu|wesele|wosp$|anniversary|wedding', """
...........
.RRR...RRR.
RRPRR.RRRRR
RPRRRRRRRRR
RRRRRRRRRRR
RRRRRRRRRRR
.RRRRRRRRR.
..RRRRRRR..
...RRRRR...
....RRR....
.....R....."""),
('cake', 'urodzin|birthday|roczek|imienin', """
..Y..Y..Y..
..O..O..O..
..W..W..W..
..W..W..W..
.PPPPPPPPP.
.PWPPWPPWP.
.WWWWWWWWW.
.NNNNNNNNN.
.NNNNNNNNN.
.NNNNNNNNN.
ggggggggggg"""),
('kid', 'przedszkol|zlobek|zlobk|zebranie rodzic|zajecia adaptac|kindergarten', """
...N...N...
..NNN.NNN..
..NNNNNNN..
..NDNNNDN..
..NNNDNNN..
...NSSSN...
..NNNNNNN..
.NNNSSSNNN.
.NNSSSSSNN.
...NNNNN...
..NNN.NNN.."""),
('shirt', 'stroj|ubior|przebrani|mundur', """
.CC.....CC.
CCCCC.CCCCC
CCCCCCCCCCC
CCCCCCCCCCC
.C.CCCCC.C.
...CCCCC...
...CCCCC...
...CCCCC...
...CCCCC...
...CCCCC...
...CCCCC..."""),
('plane', 'lot$|loty$|lotu$|samolot|wylot|przylot|odlot|lotnisk|flight|airport', """
.....W.....
....WCW....
....WWW....
....WWW....
..WWWWWWW..
WWWWWWWWWWW
WW..WWW..WW
....WWW....
....WWW....
...RRRRR...
..RR.R.RR.."""),
('home', 'powrot|wracam|powrac|remont|przeprowadz', """
.....R.....
....RRR....
...RRRRR...
..RRRRRRR..
.RRRRRRRRR.
RRWWWWWWWRR
..WCCWWWW..
..WCCWNNW..
..WWWWNNW..
..WWWWNNW..
..WWWWNNW.."""),
('case', 'wyjazd|wyjezdza|wycieczk|wakacj|urlop|podroz|weekend w|nocleg|hotel|trip$|vacation|holiday', """
...gggg....
...g..g....
.NNNNNNNNN.
NNYNNNNNYNN
NNYNNNNNYNN
NNYNNNNNYNN
NNYNNNNNYNN
NNYNNNNNYNN
NNYNNNNNYNN
.NNNNNNNNN.
..D.....D.."""),
('tree', 'wigili|boze narodzenie|drugi dzien swiat|swieta$|mikolajk|choink|christmas', """
.....Y.....
.....G.....
....GGG....
...GGRGG...
....GGG....
...GYGGG...
..GGGGGRG..
...GGGGG...
..GRGGGYG..
.GGGGYGGGG.
.....N....."""),
('egg', 'wielkanoc|wielka sobota|swieconk|smigus|easter', """
....YYY....
...YYYYY...
..YYYYYYY..
..PPYPPYP..
.YPYPPYPPY.
.YYYYYYYYY.
.CCCCCCCCC.
.YCYCYCYCY.
.YYYYYYYYY.
..YYYYYYY..
....YYY...."""),
('fire', 'sylwester|sylwestr|nowy rok|fajerwerk|new year', """
.....Y.....
.R...Y...C.
..R..Y..C..
...R...C...
.....W.....
PPP.WWW.GGG
.....W.....
...O...B...
..O..Y..B..
.O...Y...B.
.....Y....."""),
('crown', 'trzech kroli|epiphany', """
...........
.....R.....
C....Y....C
Y...YYY...Y
YY..YYY..YY
YYYYYYYYYYY
YYYYYYYYYYY
YRYYYCYYYRY
YYYYYYYYYYY
OOOOOOOOOOO
..........."""),
('plflag', 'niepodleglosci|3 maja|swieto pracy|swieto flagi|swieto wojska|konstytucji', """
g..........
gWWWWWWWWWW
gWWWWWWWWWW
gWWWWWWWWWW
gRRRRRRRRRR
gRRRRRRRRRR
gRRRRRRRRRR
g..........
g..........
g..........
g.........."""),
('church', 'boze cialo|zielone swiatki|wniebowziecie|komuni|chrzest|chrzcin|bierzmowan|kosciol|msza', """
.....Y.....
....YYY....
.....Y.....
....WWW....
...WWWWW...
..WWWWWWW..
..WWWCWWW..
..WWWCWWW..
WWWWWWWWWWW
WCWWNNNWWCW
WWWWNNNWWWW"""),
('vet', 'weterynarz|weteryn|pies$|psa$|kot$|kota$|vet$', """
..NN...NN..
..NN...NN..
NN.......NN
NN..NNN..NN
...NNNNN...
..NNNNNNN..
.NNNNNNNNN.
.NNNNNNNNN.
.NNNNNNNNN.
..NNN.NNN..
..........."""),
('tooth', 'dentyst|stomatolog|ortodon|dentist|zab$|zeby$', """
..WWW.WWW..
.WWWWWWWWW.
.WWWWWWWWW.
.WWWWWWWCW.
.WWWWWWWCW.
..WWWWWWW..
..WWWWWWW..
..WWW.WWW..
..WW...WW..
..WW...WW..
...W...W..."""),
('cross', 'lekarz|pediatr|okulist|dermatolog|kardiolog|ginekolog|ortoped|laryngolog|fizjoterap|rehabilitac|szczepieni|badani|pobranie krwi|przychodni|szpital|usg|rtg|wizyta lekarska|wizyta kontrolna|kontrola$|konsultacja lekar|konsultacja medycz|doctor|hospital', """
.WWWWWWWWW.
WWWWWWWWWWW
WWWWRRRWWWW
WWWWRRRWWWW
WWRRRRRRRWW
WWRRRRRRRWW
WWRRRRRRRWW
WWWWRRRWWWW
WWWWRRRWWWW
WWWWWWWWWWW
.WWWWWWWWW."""),
('pill', 'tabletk|witamin|antybiotyk|leki$', """
...........
......RRR..
.....RRRRR.
....RRPRRR.
...WRRRRRR.
..WWWRRRR..
.WWWWWRR...
.WWWWWW....
.WWWWW.....
..WWW......
..........."""),
('duty', 'dyzur', """
.....g.....
.WWWWgWWWW.
.WWWWWWWWW.
.WWWSSSWWW.
.WWWSSSWWW.
.WWWWSWWWW.
.WWBBBBBWW.
.WWBBBBBWW.
.WWWWWWWWW.
.WgggggggW.
.WWWWWWWWW."""),
('racket', 'padel|tenis|tennis|squash|badminton', """
..BBBB.....
.BWWWWB.YY.
BWBWWBWBYY.
BWWWWWWB...
BWWWWWWB...
BWBWWBWB...
.BWWWWBB...
..BBBB.BB..
........NN.
.........NN
..........N"""),
('snow', 'narty|nart$|narciar|snowboard|ski$', """
...........
....W......
...WWW.....
...WWWW....
..CWWCC....
..CCCCCC.W.
.CCCCCCCWWW
.CCCCCCCCWC
CCCCCCCCCCC
CCCCCCCCCCC
..........."""),
('flag', 'gokart|motocross|rajd|wyscig|formula|f1$', """
g..........
gWWDDWWDDWW
gWWDDWWDDWW
gDDWWDDWWDD
gDDWWDDWWDD
gWWDDWWDDWW
gWWDDWWDDWW
g..........
g..........
g..........
g.........."""),
('sauna', 'sauna|saune|saunowan|spa$|masaz', """
..W..W..W..
.W..W..W...
..W..W..W..
...W..W..W.
..W..W..W..
...........
NNNNNNNNNNN
.NNNNNNNNN.
.NYNNYNNYN.
.NNNNNNNNN.
..NNNNNNN.."""),
('ball', 'mecz|pilka|football', """
...WWWWW...
..WWWDWWW..
.WWWDDDWWW.
WWWWDDDWWWW
WDWWWWWWWDW
WDDWWWWWDDW
WDWWWWWWWDW
WWWWDDDWWWW
.WWWDDDWWW.
..WWWDWWW..
...WWWWW..."""),
('bike', 'rower|bike', """
...........
......CC...
..CC..C....
...C..CC...
..WWCCCWW..
.W.CW.WC.W.
W..C.CC..CW
W..W..W...W
W...W.W...W
.W.W...W.W.
..W.....W.."""),
('sport', 'trening|silowni|basen|joga|yoga|pilates|fitness|bieg|crossfit|lyzwy|lodowisko|gym$|swim', """
...........
.g.......g.
.gg.....gg.
ggg.....ggg
ggg.....ggg
gggYYYYYggg
ggg.....ggg
ggg.....ggg
.gg.....gg.
.g.......g.
..........."""),
('camera', 'sesja|fotograf|zdjecia do', """
...ggggg...
...g...g...
DDDDDDDDDDD
DDDDWWWDRDD
DDDWCCCWDDD
DDWCCCCCWDD
DDWCCWCCWDD
DDWCCCCCWDD
DDDWCCCWDDD
DDDDWWWDDDD
..........."""),
('cut', 'fryzjer|barber|kosmetycz|paznokci|manicure|pedicure|haircut', """
W.........W
WW.......WW
.WW.....WW.
..WW...WW..
...WW.WW...
....WWW....
....RWR....
..RRR.RRR..
.R..R.R..R.
.R..R.R..R.
..RR...RR.."""),
('money', 'przelac|przelew|zaplac|rachunek|rachunki|czynsz|rata$|podatek|skladk|vat$', """
...........
GGGGGGGGGGG
GWGGGGGGGWG
GGGGWWWGGGG
GGGWWGGWGGG
GGGWGGGWGGG
GGGWGGWWGGG
GGGGWWWGGGG
GWGGGGGGGWG
GGGGGGGGGGG
..........."""),
('school', 'studia|obrona|dyplom|egzamin|wyklad|szkoleni|kurs$|uczelni|szkol|lekcj|school', """
.....B.....
...BBBBB...
.BBBBBBBBB.
BBBBBYBBBBB
.BBBBBYBBB.
...BBBBBY..
..CBBBBBY..
..CCCBCCY..
..CCCCCCO..
..CCCCCCO..
...CCCCC..."""),
('doc', 'sad$|sadu$|sadowa|zus$|urzad|urzedu|umowa|umowy|umowe|notariusz|pismo|wniosek|paszport|bank$|banku$', """
.WWWWWWW...
.WWWWWWWg..
.WWWWWWWgg.
.WWWWWWWWW.
.WBBBBBWWW.
.WWWWWWWWW.
.WBBBBBBBW.
.WWWWWWWWW.
.WBBBBBBBW.
.WWWWWWWWW.
.WWWWWWWWW."""),
('cart', 'zakup|sklep|ikea|kupic|handlow|shopping', """
...........
gg.........
..g........
..OOOOOOOOO
..OgOgOgOgO
...OOOOOOO.
...OgOgOgO.
...OOOOOO..
....ggggg..
...........
....g...g.."""),
('car', 'mechanik|przeglad|opon|warsztat|serwis auta|serwis samochod|myjni|auto$', """
...........
...RRRRR...
..RCCRCCR..
..RCCRCCR..
.RRRRRRRRR.
RRRRRRRRRRR
RYRRRRRRRYR
RRRRRRRRRRR
.DD.....DD.
.DD.....DD.
..........."""),
('food', 'obiad|kolacj|sniadani|lunch|brunch|restauracj|grill|pizza|dinner', """
W.W.W....WW
W.W.W...WWW
W.W.W...WWW
W.W.W...WWW
WWWWW...WWW
.WWW....WWW
..W.......W
..W.......W
..W.......W
..W.......W
..W.......W"""),
('glass', 'impreza|imprezy|browar|drink|integracj|wieczor|party', """
.........R.
WWWWWWWWgWW
WOOOOOOgOOW
.WOOOOgOOW.
..WOOOOOW..
...WOOOW...
....WOW....
.....W.....
.....W.....
.....W.....
...WWWWW..."""),
('ticket', 'kino|teatr|koncert|standup|stand up|przedstawieni|spektakl|jaselka|muzeum|wystawa|concert|cinema', """
...........
...........
YYYYYYYYYYY
YYYYYYYDYYY
.YYYRYYYYY.
..YRRRYDY..
.YYYRYYYYY.
YYYYYYYDYYY
YYYYYYYYYYY
...........
..........."""),
('call', 'telefon|zadzwon|call$|rozmowa', """
.GG........
GGGG.......
GGGG.......
.GGG.......
.GG........
..GG.......
...GG...G..
....GG.GGG.
.....GGGGGG
......GGGGG
........GG."""),
('meet', 'spotkanie|meeting|teams|zoom|stand-up|planowanie|review|konferencj|webinar|praca$|narada', """
...........
.CCCCCCC...
CCCCCCCCC..
CWCWCWCCC..
CCCCCCCCC..
.CCCCCCCWW.
..CC..WWWWW
..C...WWWWW
......WWWWW
........WW.
.........W."""),
('people', 'wizyta|odwiedzin|goscie|babci|dziadk|tesc', """
...........
..SSS......
.SSSSS.SSS.
.SSSSSSSSSS
..SSS.SSSSS
.......SSS.
.BBBBB.....
BBBBBBBOOO.
BBBBBBBOOOO
BBBBBBBOOOO
BBBBBBBOOOO"""),
]
rows = []
for k, words, art in I:
    L = art.strip('\n').split('\n'); assert len(L) == 11, (k, len(L)); assert all(len(x) == 11 for x in L), (k, [len(x) for x in L]); s = ''.join(L); assert all(c == '.' or c in PAL for c in s), k; rows.append((k, words, s))
h = '// wygenerowane przez tools/ikony_kal.py – ikony wydarzeń 11×11 i słowa w nazwie\n#pragma once\nstruct KalIk { const char* id; const char* words; const char* px; };\nstatic const KalIk KAL[] = {\n' + ''.join('  {"%s","%s","%s"},\n' % r for r in rows) + '};\nstatic const int KAL_N = %d;\nstatic RGB kalCol(char c) { switch (c) {%s } return RGB{0,0,0}; }\n' % (len(rows), ''.join(" case '%s': return RGB{%d,%d,%d};" % ((c,) + v) for c, v in PAL.items()))
open(os.path.join(R, 'src', 'kal_ikony.h'), 'w').write(h)
f = os.path.join(R, '..', 'sim', 'index.html'); s = open(f).read()
b = '/*KAL*/const KALC={%s},KAL={%s};/*KAL-*/' % (','.join('%s:[%d,%d,%d]' % ((c,) + v) for c, v in PAL.items()), ','.join("%s:'%s'" % (k, p) for k, _, p in rows))
assert '/*KAL*/' in s, 'brak znacznika KAL w symulatorze'
s = re.sub(r'/\*KAL\*/.*?/\*KAL-\*/', lambda m: b, s, flags=re.S); open(f, 'w').write(s); print(len(rows), 'ikon')
