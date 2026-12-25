# Song-Generierung: Literatur und Messung (25.12.2026)

Auftrag des Nutzers: den Stand der Literatur zur Song-Generierung studieren und Arrangement, Melodik, Harmonik und Rhythmik
daran anpassen. Hier steht, was die Quellen sagen, was 155 ganze Trance-Stücke (Transkriptionen, 126 bis 150 BPM; behalten
sind nur Zahlen) messen und was Parhelion daraus macht.

## Was die Literatur sagt

| Thema | Befund | Quelle |
|---|---|---|
| Länge der Teile | 8 bis 13 Segmente je Track, am häufigsten 16 Takte, Wechsel auf Vielfachen von 4 und 8 | Raveform, TISMIR 2026; EDM-CUE, ISMIR 2024 |
| Grenzen | hängen an Energie, Onset-Zahl und Helligkeit, nicht an der Harmonik | EDMFormer 2026 |
| Wiederholung | über die Hälfte der Phrasen kehrt sofort wieder; 15 bis 35 % der Dauer ist neues Material; Neues kommt um ein Fünftel der Länge und noch einmal kurz vor Schluss (Pop) | Dai, Yu, Dannenberg 2022 |
| Bauweise | wenige Kernideen, je Teil verwandelt; gleich benannte Teile ähnlich, verschiedene deutlich verschieden | TOMI 2025; Whole-Song Generation, ICLR 2024 |
| Harmonie | eine Schleife erst lernen lassen, dann einen Akkord anders | Cheung u. a. 2019; Gold u. a. 2019; Agres u. a. 2017 (Uplifting Trance) |
| Drop | Kick und Bass weg und wieder da, Uplifter, dichter werdender Wirbel; spätere Drops mindestens so stark | Solberg 2014; Solberg und Dibben 2019; Osborn 2023 |
| Wege in den Drop | Spannung entsteht durch Hinzufügen; gelöst ist sie, wenn der ganze Grundgroove wieder da ist. Gebaut wird mit dem Snare-Wirbel, mit wirbelnder Kick, mit einem Rauschen ohne Schlagzeug, mit einem Riff, dessen Einheit schrumpft, und mit einer falschen Ankunft; durchlaufende Hi-Hats schwächen die Ankunft | Iler 2011 (22 transkribierte Trance- und House-Stücke) |
| Bewegung | stetige Verläufe (Filter, Tonhöhe, Dichte) tragen die Form | Smith 2021 |
| Melodie | gewöhnliche Kontur, einzelne ungewöhnliche Intervalle | Jakubowski u. a. 2017 |
| Groove | mittlere Synkopierung bewegt am meisten | Witek u. a. 2014 |

## Was die Stücke messen

| Maß (Median) | echte Stücke | Parhelion vorher | jetzt |
|---|---|---|---|
| Grundtonwechsel je Takt, erstes Achtel des Stücks | 0,11 | 1,0 (Uplifting) | 0,11 |
| Grundtonwechsel je Takt, zweite Hälfte | 0,40 | 1,0 | 0,49 |
| Takte des Basses in seinem Hauptrhythmus | 82 % | 100 % (die inneren Takte) | 50 % |
| neue viertaktige Phrasen, Bass | 18 % | 2 bis 10 % | 9 bis 18 % |
| neue viertaktige Phrasen, Melodie | 25 % | 10 % | 12 bis 18 % |
| verschiedene Halbtakt-Rhythmen des Leads | 4 | 2 | 3 |
| längste Strecke ohne Wechsel der Stimmen | 24 Takte | 16 | 16 |

Vier Takte mit vier verschiedenen Akkorden sind in den Stücken 7 % der Gruppen, zwei Akkorde zu je zwei Takten 17 %, ein
Akkord über alle vier 33 %. Die Schleife mit einem Akkord je Takt, die unser Uplifting vom ersten Takt an spielte, ist also
die Ausnahme und der Höhepunkt, nicht der Grundzustand.

## Was daraus geworden ist

- **Die Eröffnung steht auf dem Grundton** (`openingEnd`, Harmony.cpp): in den meisten Tracks bis zum ersten Break, höchstens
  80 Takte. Die Akkorde stehen mit, oder sie ziehen über dem liegenden Bass, wo keiner ihrer Töne einen Halbton daneben liegt.
- **Sieben Formen der Schleife** (`LoopShapeE`) und zwei Geschwindigkeiten (`m_slow`): Akkorde wechseln ungleich, und sechs
  von zehn Uplifting-Tracks halten sie zwei Takte.
- **Der Breakdown** hat öfter eine eigene Schleife.
- **Der Bass hat drei Formen**: die Eröffnung, die Figur, vom dritten Abschnitt an eine zweite (`secondFormBar`); jeder zweite
  Takt darf anders lehnen; der gehende Bass von Progressive und Deep hat eigene zwei Takte (`drawWalk`).
- **Pluck, Arp und Stab** ziehen ihre Rhythmen nach den Häufigkeiten aus 2500 Trance-Dateien (16, 11 und 12 Rhythmen).
- **Der Lead** hat eine Antwort in mehr Tracks, einen zweiten Halbtakt im Riff, einen gehaltenen Schlusston und im letzten Drop
  eine neue Antwort.
- **Die 303** hat einen zweiten Riff mit eigenem Rhythmus; im Drop kehrt der erste zurück.

- **Fünf Wege in den Drop** (`ApproachE`, Style.h; bis dahin war es immer derselbe): der Snare-Wirbel; der Wirbel, über den in
  den letzten zwei Takten die Kick in Achteln, dann in Sechzehnteln rollt; der Sweep, 32 Schläge Rauschen ohne Schlagzeug, nur
  ein Kickschlag acht Takte vor dem Drop; das kreisende Riff, dessen Einheit in vier Takten von zwei Schlägen auf einen halben
  schrumpft (`spinRiffs`); und die falsche Ankunft: ein Takt Wirbel, eine Kick und ein Crash, wo alle den Drop erwarten, dann
  Leere und erst am Ende der Aufbau. Wie oft welcher Weg kommt, sagt der Stil (`m_approaches`): Uplifting wirbelt und kreist,
  Acid rollt die Kick, Deep und Progressive nehmen meist den Sweep. Die Gewichte sind ein Urteil, keine Messung.

Fest geprüft: `testForm` und das ctest `formcheck` (Tools/formcheck.py), mit Grenzen um die gemessenen Werte.

## Quellen

- Raveform: https://transactions.ismir.net/articles/10.5334/tismir.288
- EDMFormer: https://arxiv.org/abs/2603.08759
- EDM-CUE: https://arxiv.org/html/2407.06823v1
- Dai, Yu, Dannenberg 2022: https://arxiv.org/abs/2209.00182
- TOMI 2025: https://arxiv.org/abs/2506.23094
- Whole-Song Hierarchical Generation 2024: https://proceedings.iclr.cc/paper_files/paper/2024/file/39d239a30bb40536a5e4e78b5780ba82-Paper-Conference.pdf
- Agres u. a. 2017: https://www.ncbi.nlm.nih.gov/pmc/articles/PMC5222838/
- Cheung u. a. 2019: https://pubmed.ncbi.nlm.nih.gov/31708393/
- Solberg 2014: https://dj.dancecult.net/index.php/dancecult/article/download/451/457
- Solberg und Dibben 2019: https://eprints.whiterose.ac.uk/145911/
- Iler 2011: https://digital.library.unt.edu/ark:/67531/metadc103332/
- Osborn 2023: https://theory.esm.rochester.edu/integral/36-2023/osborn/
- Smith 2021: https://mtosmt.org/issues/mto.21.27.2/mto.21.27.2.smith.html
- Jakubowski u. a. 2017: https://dro.dur.ac.uk/20274
- Witek u. a. 2014: https://doaj.org/article/743d9013fbde436999b78a244c718d37

Eine Korpusstudie zum Arrangement von Trance selbst war nicht zu finden; die Zahlen dafür sind die eigenen.
