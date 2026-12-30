# Parhelion: Plan für den Trance-Generator

Stand 29.09.2026, Entwurf nach den ersten Entscheidungen des Nutzers (Abschnitt 16). Name **Parhelion**
(Entscheidung 16.1), Repo `G:\Tools\VRAudio\TranceGenerator` (eigenes Projekt, nicht in Noctuary integriert),
Namensraum `parh::`, Präfix `PARH_`, Werkzeuge `parh_render`, `parh_selftest`, Set-Datei `.parhset`. Code-Kommentare im
Doxygen-Format wie bei den Geschwistern; GUI und Handbuch auf Englisch, Plan und Journal auf Deutsch.

Der Name: Eine Nebensonne (Parhelion) entsteht, wenn Sonnenlicht durch waagerecht schwebende Eisplättchen fällt: links und
rechts der Sonne stehen zwei helle, oft farbige Lichtflecken. Das ist fast wörtlich der Klang, auf dem Trance steht: der
Supersaw des JP-8000, ein Oszillator in der Mitte und sechs verstimmte daneben, die mit wachsendem Detune heller werden
(Dok. 5). Die Geschwister heißen Noctuary, Phosphene, Ephemeris und Totality; Parhelion gehört in dieselbe Familie der
Himmels- und Lichtwörter. Eine erste Suche fand kein Audio-Produkt dieses Namens; vor dem Release wird das gründlicher
geprüft (Risiko 8, die Lehre aus Umbra).

**Grundlagen dieses Entwurfs.** Das Recherchedokument des Nutzers (`docs/research/Trance-Analyse-2026-09-29.pdf`, im
Folgenden **Dok.** mit Kapitelnummer: 1 Kernaussagen, 2 Genre-Landschaft, 3 Rhythmus, Tempo und Groove, 4 Harmonik und
Melodik, 5 Sound Design, 6 Arrangement und Form, 7 Mixing und Mastering, 8 Drei Paradigmen, 9 SOTA-Literatur,
10 Blueprint; das Dokument verweist selbst so auf 5, 9 und 10), der Code und die Pläne von Noctuary
(`G:\Tools\VRAudio\AmbientSynth`, 7a48fdd), Phosphene (`PsytranceGenerator`, 76f7100), Ephemeris
(`BerlinSchoolGenerator`, d047d79) und Totality (`TechnoGenerator`, 4d3c0d2), eine Messung des lokalen Trance-MIDI-Korpus
(2.9) und ein Blick auf das lokale Referenzaudio (13.4). Zahlen tragen die Kennzeichnung der Geschwister: **[Q]** direkt
aus einer im Dokument zitierten Quelle, **[A]** daraus abgeleitet, **[I]** inferiert und zu kalibrieren, **[M]** hier
gemessen. Was dieser Plan neu vorschlägt, ist [I], bis es gemessen ist.


## Groove: Akzente, längere Figuren, ein Sub, der mitrollt (28.12.2026)

Auftrag des Nutzers: Trance soll deutlich mehr grooven. Erst gemessen (15 Stücke bei 138 BPM, drei Seeds je Profil, Mix,
Spuren und MIDI), dann geändert. Verglichen mit Trance-Loops aus gekauften Paketen (je 20 Hat-, Top- und Schlagzeug-Loops, 10
Bass-Loops, 25 gemischte Achttakter), 50 Trance-Drum-Kits als MIDI und dem Schlagzeug von 260 transkribierten Stücken,
alles nur als Statistik. Nicht gehört.

- **Swing: keiner, jetzt belegt.** Von 133 transkribierten Stücken ab 129 BPM mit Schlägen auf ungeraden Sechzehnteln
  spielen zwei sie später (beide von Scooter), von 27 langsameren vier, und die sind House. In den Hat-, Top- und
  Schlagzeug-Loops messen sie 2,5 ms später bei 109 ms je Sechzehntel; unsere eigenen, geraden Renders messen 0 bis
  7 ms. Die Regel aus 2.3 bleibt, auch für Progressive und Deep.
- **Hats.** Der Kit nahm die Velocity als Amplitude: Die Schläge der geschlossenen Hat lagen 2,3 dB auseinander, die der
  Conga 1,2. Jetzt sind es 36 dB je Zehnfachem (`KitDbPerDecade`, wie in Totality), und die Hat hat je Stück eigene
  Akzente auf den vier Sechzehnteln, gezogen aus den Quartilen der Loops: gegen den Offbeat 4,5 bis 10 dB leiser auf dem
  Schlag, 8 bis 15 auf dem zweiten, 3 bis 10 auf dem letzten Sechzehntel. Die Spanne ist 9,7 dB. Über die vier Schläge
  bleibt der Akzent gleich, wie in den Loops (Unterschied dort 0,2 bis 0,6 dB).
- **Percussion.** 57 von 100 Figuren der Kits sind zwei oder vier Takte lang, unsere waren meist einen lang. Die Conga hat jetzt
  Frage und Antwort über einen, zwei oder vier Takte, mit vollen und leisen Schlägen (11 dB); sie kann den Shaker
  begleiten (ein Kit hat zwei Loops zugleich). Ungerade Längen (3, 6, 12, 13) hat keiner der 223 Loops mit erkennbarer
  Periode: nicht eingebaut.
- **Leise Claps** kamen nur in jedem achten Takt; jetzt in jedem zweiten, vierten oder achten, auch um die Drei herum.
- **Sub.** Er spielte nur den Offbeat, auch wenn der Bass Sechzehntel rollte. Zwischen 40 und 150 Hz lag der Mix im letzten
  Sechzehntel vor der Kick 13 bis 17 dB unter ihr, in den gemischten Loops 7. Jetzt spielt er den Rhythmus der Bassfigur
  auf dem Grundton; je mehr Schläge, desto leiser. Unter der 303 (Acid) bleibt es beim Alten.
- **Bass.** Von drei Schlägen hintereinander sind die äußeren lauter als der mittlere (Loops 2,6 dB, jetzt 2,2; vorher
  war es umgekehrt).
- **Arp und Pluck.** Der Arp betonte jeden Schlag, unter der Kick und ihrem Duck. Seine Akzente liegen jetzt so, wie in 562
  schnellen Linien die hohen Töne liegen: zur Hälfte neben dem Schlag, zu einem Drittel in Dreiergruppen, zu einem
  Sechstel auf dem Schlag. Der Pluck betont den Ton nach einer Lücke.
- **Ergebnis** (Drops, dieselben zwei Seeds; 40 bis 150 Hz im letzten Sechzehntel gegen die lauteste Stelle des Schlags,
  Loops -7 dB): Uplifting -14,2 → -9,9, Progressive -13,6 → -9,3, Dream House -18,5 → -12,2, Deep -12,9 → -10,0, Acid
  unverändert -13,0. Der Anteil von 20 bis 60 Hz steigt in Progressive von 0,28 und 0,45 auf 0,34 und 0,52 (Platten 0,03
  bis 0,36); das zweite Stück lag schon vorher darüber.
- **Offen.** Die Mitten (300 bis 2000 Hz) stehen nach der Kick tiefer unter dem Ende des Schlags als auf den Platten:
  Progressive 6,5 dB (Platten 1,5), Uplifting 3,5 (keine Senke), Acid und Deep 3,2 (0,4 und keine). Das war vorher so; der
  lautere letzte Bassschlag macht es etwa 1 dB tiefer. Ob der Pump flacher werden soll, ist eine Frage fürs Ohr.
- Nebenbei gefunden und behoben: `parh_render` und `parh_selftest` aus dem MSVC-Build hatten `library.phoswt` nicht neben
  sich und spielten stillschweigend Ersatzwellen. In Dream House, Seed 23, war der Pluck im Intro dadurch 4 dB lauter (-5,0
  statt -8,9 LU); auch die Sollwerte von `soundcheck` waren so entstanden. Beide Programme bekommen die Datei jetzt beim
  Bauen, die Sollwerte sind neu aufgenommen. Am Compiler lag es nicht.
- Test: `testGroove`.

## Neue Klänge: jedes Preset ein eigener Entwurf (27.12.2026)

Auftrag des Nutzers: Presets reparieren statt überspringen, mehr Vielfalt vor allem bei den Pads, alle Synths prüfen,
Unbrauchbares verwerfen und passende neue erzeugen, die sich deutlich unterscheiden. Quellen, Messverfahren und Maßstab
stehen im Repository Ephemeris, `docs/research/Klaenge-und-Pads-2026-12-27.md`. Der Weg: freie Entwürfe je Gruppe,
gespielt und gemessen vom Selbsttest (`POOL_FILE`, `Tests/PresetPool.h`), ausgewählt von `Tools/preset_select.py`.

- **Gefunden:** Die 464 Wavetables der Bibliothek klangen wie sechs eingebaute, weil die Datei nie ausgeliefert und nie
  geladen wurde. `Core/data/library.phoswt` (23 MB) liegt jetzt im Repository; Plugin, Installer, `parh_render`,
  Parhelion Sets und die Quest-App laden sie. Die Quest-App ist damit noch nicht gebaut.
- **Poly** (alle sechs Stimmen): zweite Schicht (`PadLayer.*`), eigene Tabelle für Oszillator 2, Sub. **Bass, Acid:**
  stufenlose Welle oder Wavetable, zweiter Oszillator, Sub (`MonoWaves.h`).
- **Lead:** Sein Supersaw im zweiten Oszillator ist eine Vorgabe des Instruments und blieb deshalb in fast jedem Entwurf
  stehen; jetzt behält ihn einer von dreien. **Kick:** sechs Anschläge und ein Fell (`synth/KickLayer.h`, `widenKick`).
- **Streicher, ein Fehler im Modell:** Die Hälfte der Energie eines Akkords (C3 bis E4) lag über 2,3 kHz, in den alten
  Presets wie in den Entwürfen (7 von 72 waren brauchbar). Der Steghügel überragte die Bänder von 350 Hz bis 1 kHz um 6 bis
  14 dB; er ist jetzt eine Anhebung von wenigen Dezibel, dazu ein Tiefpass über der Gruppe (`tone`, vorgegeben 2,4 kHz) und
  ein Bogentremolo.
- **Blech:** Dämpfer (zwei Resonanzen im Becher), Entfernung, Flatterzunge, Posaunen eine Oktave unter den Hörnern
  (`Brass.*`, auch für Nacreous und Skybreak). **Pauken:** offene Trommel statt Kessel, nachgebendes Fell, Schnarrsaiten,
  Höhenschnitt (`Timpani.*`, auch für Nacreous). In der Stichprobe lagen beide im Mittel nur 0,40 und 0,55 auseinander.
- **Percussion:** Eine Gruppe nannte fünf bis acht Regler in engen Bereichen, und achtzig geschlossene Hi-Hats waren eine:
  Der nächste Nachbar lag 0,05 entfernt. Ein Entwurf setzt jetzt die ganze Stimme (Klangquelle, Rauschen, Filter, Schläge,
  Körper; `PresetDrums.h`, auch für Totality).
- **Klavier:** Tone, Drive und Tremolo wirkten nur auf die elektrischen Klaviere, und 64 Presets eines Flügels waren ein
  Flügel (zwei zufällige einer Gruppe lagen teils nur 0,27 auseinander). Hinter beiden steht jetzt `synth/KeysFinish.*`: Klangfarbe,
  Vorverstärker, Tremolo, Tiefpass, dazu die zweite Schicht der Pads und ihre Bewegung, auch für Skybreak und Nacreous. Es
  sind Knöpfe zum Selbstdrehen: Die Klavier-Presets bleiben die alten, ein Klavier soll wie ein Klavier klingen.
- **Effekte und Wolke:** Meine erste Stichprobe maß sie als stumm; der Test spielte sie falsch an.
- **Übersetzen:** `PresetBankData.inl` war ein einziger Ausdruck, für den der Compiler über 20 GB brauchte;
  `gen_bank.py` schreibt jetzt eine Anweisung je Gruppe, und es sind 0,3 GB.
- **Blockgröße:** Endete ein Ton mitten im Abschnitt, klang die zweite Schicht noch bis zu dessen Ende, je nachdem, wie der
  Host den Block schneidet; jetzt lässt sie ihn auf einem festen Raster los (`testSecondBody`, `testBlockSizes`).
- `setDry` nimmt eine Auswahl der Stimmen; die Messung eines Klangs rechnet nur noch das Instrument, das spielt.

Gemessen (1,0 = klar verschieden, der Abstand von Säge zu Rechteck durch dasselbe Filter). Die letzten beiden Spalten:
wie viele Klänge einer Stichprobe (jeder fünfte) voneinander klar verschieden sind; ein Strich, wo das alte Raster nicht
gemessen wurde.

| Bank | Entwürfe | brauchbar | gewählt | kleinster Abstand | bisher | jetzt |
| --- | --- | --- | --- | --- | --- | --- |
| Kick | 1920 | 1920 | 1536 | 0,32 | – | 60 von 308 |
| Sub | 1600 | 1600 | 1280 | 0,05 | – | 15 von 256 |
| Percussion | 2720 | 2720 | 2176 | 0,25 | – | 180 von 436 |
| Bass | 2560 | 2371 | 2048 | 0,50 | – | 206 von 410 |
| Acid | 5120 | 3954 | 2048 | 0,72 | – | 362 von 410 |
| Lead | 5680 | 3216 | 2048 | 0,55 | 34 von 410 | 322 von 410 |
| Gegenstimme | 5840 | 3161 | 2048 | 0,73 | – | 379 von 410 |
| Pluck | 4400 | 3419 | 2048 | 0,62 | – | 345 von 410 |
| Arpeggio | 4400 | 3568 | 2048 | 0,60 | – | 338 von 410 |
| Pads | 5120 | 4909 | 2048 | 0,86 | 98 von 410 | 367 von 410 |
| Stab | 4480 | 3736 | 2048 | 0,60 | – | 343 von 410 |
| Streicher | 3920 | 2769 | 1536 | 0,51 | – | 94 von 308 |
| Chor | 1920 | 1920 | 1536 | 0,24 | – | 24 von 308 |
| Blech | 2640 | 2242 | 1280 | 0,10 | – | 14 von 256 |
| Pauken | 1280 | 1280 | 1024 | 0,21 | – | 31 von 205 |
| Effekte | 2688 | 2688 | 1536 | 0,08 | – | 102 von 308 |
| Wolke | 1920 | 1917 | 1536 | 0,34 | – | 151 von 308 |

Der Sub ist absichtlich fast ein Sinus. Chor, Blech und Pauken bilden ein Instrument nach und bleiben ähnlich. Von den
Effekten spielt die Messung nur Riser, Einschlag, Formant und Rückwärtsschwung; über Gruppen wie `Zaps`, `Bubbling FX`,
`Quick Passes` und `Broken Circuits` sagt ihr Abstand deshalb wenig. Das Klavier behält seine alten Presets.

Angehört hat die Bänke noch niemand.

## Das Piano, Teilton für Teilton (24.12.2026)

Nutzer: „Schau dir bitte auch nochmal das Physically-based Piano an und versuche, es deutlich natürlicher klingen zu lassen,
so dass wir mindestens auf Pianoteq-Niveau sind!“ Bis hierher gab `compare.py` jedem Ton eine Zahl je Eigenschaft. Jetzt wird
jeder Teilton verfolgt (`Tools/pianoref/partials.py`: 48 Töne, je 24 Teiltöne, vier Fenster), dazu alles, was kein Teilton ist
(`touch.py`: Rauschen, Breite, Anfang, Ende), und eine chromatische Reihe C2 bis C7: gleichmäßig von Taste zu Taste. Der
Maßstab ist nicht null, sondern wie weit eines der Vorbilder von den anderen liegt. Die Vorbilder sind durchweg Pianoteqs
Modelle (Steinway D und B, Bechstein, dazu Klaviere und Filz), selbst gerendert; Aufnahmen echter Flügel lagen nicht vor.
„Flügel“ heißt in diesem Abschnitt deshalb immer: ein Flügel von Pianoteq.
- **Der Grundton fiel je nach Taste anders.** Die Kopplung an den Boden allein ließ ihn um 1 dB in der ersten Sekunde fallen,
  wo er kein Mode traf, und um 20, wo er einen traf; Flügel fallen dort gleichmäßig um 10 bis 17 dB. Neu ist ein gemessenes
  Gesetz (`m_lossModel` 2, `m_law`): zwei Abklingraten und der Anteil des Nachklangs über Taste und Frequenz; der Boden färbt es
  nur noch (`m_follow`).
- **Einzelne Töne hatten keinen Grundton.** Cis3 lag 32 dB unter seinen Nachbarn, E5 18, D4 11: Moden, die links und rechts
  gegeneinander schwingen, löschten sich aus, und der mittlere Hörpunkt (der Breitenregler mischt ihn bei) tat es noch einmal.
  Unter 200 Hz hören alle drei Punkte einen Mode jetzt mit demselben Vorzeichen und seiner ganzen Leistung (`m_narrow`). Was der
  Boden an der Frequenz eines Teiltons an Bergen und Löchern hat, wird gegen das Mittel der Oktave ausgeglichen (`m_even`).
- **Das Spektrum** kommt aus einer Tabelle (`m_voice`: zwölf Tasten mal zwölf Teiltöne), das, was die Nadeln des Intoneurs je
  Hammer tun. Das eine Spektrumprofil (`m_tilt…`) entfällt.
- **Was sonst fehlte**: das Geräusch des Hammers (`m_burst`) und der Taste, die zurückkommt (`m_keyUp`); die kleine Räumlichkeit,
  in der die Referenzen stehen (`m_air`, acht Laufzeiten, kein Hallgerät); schmalere Chöre (`m_course`: der Grundton schwebte um
  1 dB, ein Flügel um 0,3).
- **Ergebnis** [M, `partials.py compare`, Abweichung vom Mittel der Referenzen, vorher → nachher, in Klammern ein echtes gegen die
  anderen]: *Grand* gegen sieben Flügel 7,1 → 3,9 dB (5,6), Abklingen nach 1 s 8,9 → 4,2 dB; *Upright* gegen K2, U4 tall und small
  8,8 → 4,9 dB (7,0), 7,1 → 4,3; *Soft* gegen fünf Filzklaviere 6,9 → 3,4 dB (7,2), 39 → 3,4 (seine Teiltöne verklangen um 30 bis
  50 dB zu schnell: der Wurzelverlust 5,5). Von Taste zu Taste springt der Grundton um 1,1 bis 2,9 dB (drei Flügel 1,2 bis 2,8,
  vorher bis 7 und drei Töne ohne Grundton), er fällt je Oktave ab C2 um 11, 12, 16 und 24 dB in der ersten Sekunde (Flügel
  9 bis 14, 9 bis 14, 14 bis 19, 25 bis 26). Näher am Mittel als ein einzelnes Vorbild heißt nicht besser als eines: es heißt, dass die
  Messung keinen Unterschied der Art mehr findet, nur noch einen der Person. Gehört hat es noch niemand.
- **Taste für Taste** (`m_key`, `Tools/pianoref/evenkeys.py`): Die Tabelle hat zwölf Tasten; dazwischen stand eine Taste bis zu
  6,8 dB (Baby Grand 8,9) neben der nächsten, im Mittel 3,4 dB neben der Linie der Referenzen, im Diskant 4,8, wo ein
  Steinway 1 dB daneben liegt und höchstens 3,6 dB springt. Aufgefallen ist es erst in Nacreous, wo dieselbe Tabelle auf anderen
  Saiten um 8 dB sprang. Jetzt hat jede der 88 Tasten ihren Pegel; ein Fünftel ihrer Eigenheit bleibt. Größter Sprung über
  alle 88 Tasten: Grand 2,0, Baby Grand 2,2, Upright 1,5, Soft 2,6 dB.
- **Der Anschlag** (`m_touchTreble`, `m_colour`): Ab G5 klang laut wie leise. Der Hammer liegt dort länger an der Saite als eine
  Periode, und was seine Kraft über dem Grundton hat, hängt nur noch an der Form des Pulses; der zweite Teilton von C6 lag bei
  jedem Anschlag 22 bis 25 dB unter dem ersten (ganz leise 10), bei Flügeln von piano bis forte 28 bis 15. Und ein leiser
  Anschlag war dort 6 bis 16 dB zu schwach. Jetzt färbt der Anschlag die Teiltöne über dem Grundton, je Taste gemessen; das
  behebt auch die zu hellen leisen Töne der Mittellage in Upright und Soft (3 bis 7 dB). Danach wurden die Tabellen neu
  angepasst, weil sie den Fehler im Mittel ausgeglichen hatten: *Grand* 3,9 → 3,5 dB, *Upright* 4,9 → 4,8, *Soft* 3,4 → 3,2;
  Helligkeit und Lautheit stimmen über vier Anschlagstärken in fast allen Lagen auf 1 bis 2 dB (Ausnahmen bis 7 dB: C7, und
  C6 im Fortissimo).
- **Zu glatt** (`m_scatter`): Das Gesetz ließ alle Tasten gleich verklingen, nach 1,5 s auf 0,6 bis 0,9 dB ab C4; bei drei Flügeln
  liegt eine Taste dort 1,1 bis 3,8 dB neben ihren Nachbarn, jetzt auch bei uns (1,3 bis 2,4). Zu den Extremen von vorher (1 bis 50 dB/s) führt das nicht zurück: Jeder Teilton jeder Taste
  hat eine kleine, feste Abweichung in der Geschwindigkeit seines Nachklangs (Standardabweichung 0,35 des Logarithmus, der Anfang
  ein Drittel davon). Im Pegel des Nachklangs statt in der Geschwindigkeit verschob dieselbe Streuung auch den Anfang des Tons.
- **Der leise Diskant** (`Piano::strike`, `TrebleFrom`): Was als „C7 leise zu dunkel“ dastand, war zu leise, und nach oben
  immer mehr: C8 lag mit einem Drittel der Velocity 49 dB unter einem kräftigen Anschlag, bei Pianoteqs Flügeln 12. Der Filz
  wurde mit dem Anschlag so weich, dass der Hammer bis zu 3,5-mal so lange an der kurzen Saite lag, mehrere Perioden, und
  den eigenen Ton auslöschte. Ab F5 bleibt die Kontaktdauer jetzt gleich; Pegel und Farbe folgen einem Gesetz, das bei
  sieben Flügeln, drei Klavieren und drei Filzflügeln dasselbe ist. Abweichung C5 bis C8 vom Mittel der Flügel bei Velocity
  24, 40, 56: 23, 18, 9 → 2,4, 1,1, 0,5 dB. `m_touchTreble` ist damit weggefallen.
- **Die Helligkeit jeder Taste** (`m_keyOver`, `evenkeys.py --what over`): die Teiltöne 2 bis 5 gegen den Grundton ab C4,
  Grand 4,8 → 1,0 dB neben der Linie der Vorbilder; über C7 waren die Obertöne 12 bis 15 dB zu stark.
- **Das Pedal im Diskant** (`m_symHigh`, `evenDrive`): Die freien Saiten hörten nur die Moden des Bodens bis 1,2 kHz. Was sie
  dem Ton hinzufügen, lag ab C6 40 bis 50 dB unter ihm, bei vier Flügeln 23 bis 28; jetzt 22 bis 24. Jede hört, was der Ton
  abstrahlt, sonst schwang E6 um 10 dB stärker mit als seine Nachbarn.
- **Offen**: Nach zwei Sekunden klingt der Diskant mit Pedal noch 4 bis 5 dB schwächer nach, C7 um 10.
- **Prüfsteine**: `testPiano` spielt jetzt die Intonation des Grand (vorher den Entwurf ohne sie) und prüft neu, dass die
  Grundtöne der Mittellage gleich fallen, keiner anschwillt, jede Taste jedes Instruments so laut ist wie ihre Nachbarn der Diskant mit dem
  Anschlag heller wird und keine zwei Tasten gleich verklingen.

Die Lautheit der 1024 Klavier-Presets ist mit dem neuen Entwurf neu gemessen (`PresetTrims.inl`, `PARH_BANK_ONLY=11`).

## Das Piano mit Stulovs Hämmern (20.10.2026, aus Nacreous)

Nutzer (in Nacreous, dessen Filztasten jetzt Parhelions Piano spielen): „Update das Piano dann auch in anderen
Programmen, wo es verwendet wird, wenn es sich substantiell verbessern lässt.“ Gemessen wie am 30.09.2026
(Tools/pianoref: 48 Noten C1 bis C7 zu vier Anschlägen gegen Pianoteq 8, `fit.py`s Zahl, kleiner ist näher), aber
gegen mehrere Instrumente zugleich: `fit.py` nimmt jetzt mehrere Referenzen (das Ziel ist das Mittel ihrer Zahlen),
`--names` sucht nur die genannten Knöpfe, `--fixed` gibt dem Probe weitere Flags (Hammermodell, Instrument).
- **Die Hämmer** (`PianoSpec::m_hammerModel` 1, die Vorgabe): Stulovs gemessener Satz (Acta Acustica 91, 2005:
  F0 = 15500 e^(0,059 N) N/mm^p, p von 3 bis 4, 1 - eps von 0,01 bis 0,003, tau0 von 2,4 bis 1,4 µs, die Masse von 11
  bis 5,3 g); die Hysterese über jeden Unterschritt exakt integriert (die Haltestufe verlor den Ratenterm, wo tau0 unter
  dem Unterschritt liegt). 0 bleibt Chaigne und Askenfelt, wie am 30.09.2026 gestimmt.
- **Neu im Design**, aus Nacreous: das Spektrumprofil (`m_tiltBass`, `m_tiltMid`, `m_tiltTreble`: Teilton n treibt den
  Steg mal n^-tilt), ein mit der Wurzel des Teiltons wachsender Verlust (`m_partialLoss`, Valette und Cuesta), der
  Filz im Diskant (`m_feltTreble`), ein Filzstreifen (`m_strip`, nach Stulovs Intonation), eine konstante
  Dämpfungsrate der Saiten (`m_lossModel` 1, Miranda Valiente u. a. 2024; weiter von Pianoteq, aus) und una corda
  (`m_unaCorda`, Miranda Valiente u. a. 2024: der Hammer trifft eine Saite des Chors weniger; ohne Knopf in Parhelion).
  `parh_pianoprobe` nimmt sie alle (`--tilt-bass` .. `--una-corda`).
- **Eine Intonation je Instrument** (`voicedSpec`; Deck und Probe beginnen dort): Stulovs Hämmer mit der Intonation des
  30.09. allein waren gegen die Flügel im Mittel kaum besser (13,60 -> 13,39), Upright und Soft
  schlechter. Darum je Instrument gefittet:
  - *Grand und Baby Grand* (die Vorgaben von PianoSpec; zwölf Knöpfe, 200 Auswertungen) gegen acht Flügel -- NY
    Steinway D Classical, Steinway B, Bechstein, Blüthner, YC5, Steingraeber, Grotrian, Petrof --: im Mittel
    13,60 -> 11,33, jeder einzelne besser (Steinway D 11,55 -> 9,66, Steinway B 13,16 -> 10,42, Bechstein 12,54 -> 10,45, Blüthner 13,56 -> 10,70, YC5 14,66 -> 11,82, Steingraeber 14,31 -> 11,39, Grotrian 17,12 -> 15,72, Petrof 11,86 -> 10,47). Baby Grand mit derselben
    Intonation: Steinway B 13,73 -> 13,06, YC5 15,03 -> 14,55, Bechstein 12,63 -> 12,25.
  - *Upright* (zwölf Knöpfe, 62 Auswertungen) gegen K2, U4 tall und U4 small: im Mittel
    16,71 -> 13,21 (K2 17,59 -> 12,30, U4 tall 17,46 -> 14,26, U4 small 15,09 -> 13,08).
  - *Soft* (vierzehn Knöpfe, auch Filz im Diskant und Wurzelverlust; 100 Auswertungen) gegen Felt I und II
    des Steinway D und Felt I von Bechstein, Blüthner und U4: im Mittel 24,86 -> 14,36
    (Steinway D Felt I 22,71 -> 13,46, Steinway D Felt II 22,77 -> 12,05, Bechstein Felt I 29,25 -> 16,08, Blüthner Felt I 25,25 -> 15,43, U4 Felt I 24,31 -> 14,78).
- **Die Bank** des Pianos neu getrimmt (`PARH_BANK_TRIMS` mit dem neuen `PARH_BANK_ONLY=11`: nur die Piano-Bank
  gespielt, die anderen behalten ihre Trims): 964 der 1024 Trims geändert, im Mittel um 2,2 dB, jetzt -5,5 bis +1,4 dB (vorher -3,4 bis +2,6). Davor jede Intonation so laut wie die des 30.09. über die 48 Noten (`m_gainDb`: die Flügel +2,5 dB, Upright -0,9, Soft +17,3 -- ein Fit sieht nur die Pegel gegen C4; ohne das lag Soft 17 dB leiser und die Trims reichten bis +11 dB).
- **CPU**: `parh_pianoprobe --cost`: C4 mit Pedal 3,99 % eines Kerns, C2 mit mitklingenden Saiten 1,89 %, das Brett allein 0,36 %. Die Moden bleiben dieselben; die exakte Hysterese kostet eine Multiplikation mehr je Unterschritt des Kontakts.
- **Prüfsteine**: selftest 154/154, doccheck; `testPiano` 10/10; `testPresetBank` mit `PARH_BANK_ONLY=11` (1024 gespielt, größter Abstand 5,5 dB).

## Parhelion Sets, die Render-App der Familie (16.10.2026, 1.4.0)

Nutzer (in Empyrean, nach Empyrean Journeys): „Können wir solche ein Zusatz-Progrämmchen auch für die anderen
Synthesizer bauen? (Dort die Parameter eben angepasst, wenn diese keine Journeys haben).“
- **Tools/renderapp:** der Baukasten der Familie (RenderKit, RenderWindow, Mp3Writer; kanonisch in Empyrean, unverändert
  kopiert) und Parhelions `Source.cpp` (nach Totalitys): die fünf Stile und die gespeicherten `.parhset` aus
  Documents/Parhelion (rekursiv; exakt wiedergegeben). Wahl „What“ (ein Track, DJ-Set 30 min .. 3 h) und „Arc“
  (set.dramaturgy). Länge je Zeile = komponiert ohne Leveler + 2 s wie parh_render; die Aufnahme komponiert mit dem
  Leveler je Track (composeSet-Callback) bzw. levelScore, prepare 48 kHz/512 -- dieselben Samples wie parh_render.

## Die Wege durchs Panel (15.10.2026, aus Empyrean, Frame.h)

Nutzer: „Bitte baue alles ein, die Tests erst am Ende.“ -- die GUI-Verbesserungen und ASIO in allen fünf Instrumenten:
- **Frame.h** (Vorlage hier, in alle sechs kopiert): WindowKeeper (Fensterzustand in <App>.frame "window"), Settings::value,
  IconButton Search/Night/Compare, Keys::palette (Strg+K), CommandPalette, InfoLine (frameId-Eigenschaft für eigene
  Regler), Tour, PresetBrowser (Favoriten/zuletzt in den Settings), revealControl (Tabs, SubTabs, Abschnitte, Instanzen
  über Revealer), ModArc + LiveRings-Bögen, ModAccess/ModulationAtKnob, Vorlage slotMatrix (mx/mod-Slots).
- **ASIO**: JUCE_ASIO=1, das SDK aus _Sources/ASIO-SDK (sonst JUCEs Kopie), nur Windows.
- **Zoom** gab es schon: der Inhalt skaliert mit dem Fenster ("Window size" 75-200 %).
- Prozessor: applyKnobs (ein Undo-Schritt), previewKnobs/endPreview (Vorhören im Browser).
- Eigene Presets gab es schon (Menü); dazu Browser und Stern. Modulation am Knopf über slotMatrix.

## Stand der Umsetzung

Die Entscheidungen stehen (16.1, 16.2). **Phasen 0 bis 8 gebaut, Version 1.0.1 (01.10.2026; die Quest ohne Headset:
gebaut, auf dem Gerät noch nicht gelaufen). Offen: die Hörrunden des Nutzers, die Messung auf der Quest.**

**01.10.2026: Track oder Mix, der Zoom und der Anfang eines Mixes** (nach Totalitys Phase 21, b8099ec). Der Nutzer: "In
der GUI ist es etwas verwirrend, ob man jetzt einen Einzeltrack erzeugt oder einen Mix"; bei langen Mixes und Tracks
ein Zoom "etwa mit dem Mausrad"; sein Mix "begann ... wieder mit einer Solo-Kick".
- **Track oder DJ-Mix.** Statt "Track min" und "Set min" (0 hieß: ein Track) zwei Knöpfe "Track | DJ mix" neben der
  Tonart und ein Längenregler für das Gewählte (Track 2 bis 14 min, Mix 10 min bis 12 h, die ersten zwei Stunden über
  den größten Teil des Wegs); ein Klick komponiert, Compose heißt "Compose track" oder "Compose mix" und leuchtet,
  solange das Gespielte das andere ist; die Statuszeile beginnt mit "single track" oder "DJ mix of N tracks"; die
  Länge des Mixes bleibt gemerkt (`ParhelionProcessor::chooseMix`, im State `mixMinutes`). `set.minutes` bleibt der
  Parameter: Host, `.parhset`, Quest und `parh_render` unverändert.
- **Zoom** (`ArrangeView`, oben und auf der Arrange-Seite): das Mausrad um den Zeiger bis auf vier Takte, Ziehen,
  Shift + Rad oder ein seitliches Rad verschieben, Doppelklick zeigt alles; ein Lineal (die Takte eines Tracks, auf der
  Arrange-Seite mit der Zeit, die Minuten eines Mixes); ab zwei Pixeln je Schlag stehen die Noten selbst in den Zeilen
  der Layer-Matrix (die Kit-Spuren nach Composer.cpp: Closed Hat, Open Hat, Clap, Ride, Crash, der Rest Percussion; das
  Piano auf der Zeile des Leads), die Zellen treten darunter zurück; ein gezoomtes Bild blättert mit dem Abspielkopf;
  der Streifen oben markiert das Fenster der Arrange-Seite. `PARH_SHOT_ZOOM` für die Screenshots (docs/screenshots/
  zoom.png), im Handbuch mit dem Bild des Mixes.
- **Der Anfang, gemessen** (Tools/analyze_ref.py's Funktionen, die ersten acht Takte: die Kick im Tiefband innerhalb
  8 dB des Körpers, die Hats 6..16 kHz und der gehaltene Klang innerhalb 20 dB des Drops). Die 30 Referenzen: ohne Kick
  mit Atmosphäre 15, Kick + Hats + Atmosphäre 7, Kick + Atmosphäre 3, Kick + Hats 2, leise 1, **die Kick allein 1**
  (Progressive und Dream House je 5 von 6 ohne Kick, Deep 3 von 5, Acid 2 von 6, Uplifting 1 von 7 -- dort meist Kick,
  Hats und Atmosphäre). Wo die Kick spielt, spielen die Hats 2 bis 13 dB unter denen des Drops mit. Parhelion: der
  erste Intro-Block war die Kick mit dem dunkel gefilterten Pad und der Atmosphäre, die Hats ab Takt 9; im Mix hat
  jeder Track ein mischbares DJ-Intro, auch der erste -- über 200 Hz lag das Pad 12 bis 19 dB unter der Kick, als
  dumpfes Brummen, Hats keine: gehört die Kick allein.
- **Geändert**: die Closed Hat ab dem ersten Takt jedes Intros mit der Kick; der erste Track eines Mixes
  (TrackRequest::opener) eröffnet auf seiner Atmosphäre -- nach dem Ambient-Intro seines Stils oder, auf eigenem Strom
  ("OPEN"), mit mindestens 0,6 nach der Wahl der Kandidaten vorangestellt (die Suche bevorzugt kürzere Intros, sonst
  1 von 12) --, jeder spätere mit seinem DJ-Intro. [M, testOpening] 30 Tracks und 12 Mixe: die Kick tritt immer mit
  der Closed Hat ein; erste Tracks ohne Kick 6 von 12, spätere mit 17 von 17. Gerendert (12 Mixe zu 12 min, Seeds
  101-112, die ersten 75 s mit Stems): Takt 1-8 ohne Kick auf Pad, Atmosphäre und dem angedeuteten Arp 7, Kick mit Hats
  und Pad 5, die Kick allein 0 (vorher gehört in allen 12).
- `parh_render --seconds S`: nur der Anfang. ctest 37/37. Release 1.0.1 neu gebaut (icx): 37/37, pluginval Strenge 10,
  keine Laufzeit-DLL; Setup, Zip und Quest-APK in Deploy/out, Handbuch und Bilder aus diesem Build (neu: zoom.png).

- **Phase 0, das Gerüst.** Modulkopie mit Herkunftsnotiz im Dateikopf: aus Totality (4d3c0d2) Vec, Dsp, Adaa, Halfband,
  Oversample, Clock, WavWriter, Loudness, Midi, Cue, der Parameterspeicher, Score, Deck, Engine, Kick, SubBass, der
  Mono-Synth, das Kit mit PercKernel, die Schaltungsfilter, Ducker, Plate, Reverb, TapeEcho, Dynamics, GestureEngine,
  Test-Gerüst und Renderer; aus Phosphene (76f7100) Poly und PolyKernel (Supersaw nach Szabo, VA, FM, Wavetable,
  zweiter Oszillator, Modulationsmatrix), WaveTable und WaveTableFile, Modulation, Disperser, TempoDelay, TranceGate,
  Util. Alle Dateien LF. Neu: die Parametertabellen compose, pump, sends und die Poly-Instanzen mit Namen (lead,
  counter, pluck, arp, pad, stab), die Partitur mit Sektionen, Layer-Matrix je 8-Takt-Block und der Ghost-Kick als
  eigene Spur (MIDI-Kanal 16), die Cue-Marken aus Sektionen und Layer-Wechseln, `parh_render` mit Lautheit je Sektion.
- **Phase 1, ein Loop, der pumpt.** Das Deck: Kick (auf die Tonart gestimmt), Sinus-Sub und Mid-Bass auf den
  Offbeat-Achteln, 303 (noch ohne Einsatz), zwölf Kit-Rollen für Trance (CH, OH, Clap, Snare, Ride, Crash, Shaker,
  Tambourine, Conga, Tom, Rim, Noise), sechs Poly-Stimmen mit Trance-Gate (Phosphenes Muster plus drei 16tel-Masken,
  x.xx.x.xx.x.x.x. und Verwandte), der **Pump** (Ghost-Kick triggert je Stimme einen Ducker in dB nach
  pump.attack/hold/release, dazu Sub, Mid-Bass und die Returns), drei Räume (Room-FDN, Dattorro-Plate, Hall-FDN) mit
  Hochpass an den Send-Eingängen und geduckten Returns, ein Synth-Bus-Fader (mix.synth_level) für das
  Energie-Drehbuch, Track-Bus mit Glue und Trim, der Master aus Totality. Dazu die **Studie** (compose/Study.h):
  104 Takte in der Form von Dok. 6 mit Harmonik i–VI–III–VII, Pad-Voicing mit Terz oder Quinte unten, Pluck im
  3-3-3-3-2-2-Rhythmus, Arp im zweiten Drop-Teil, einer Lead-Attrappe (Motiv mit Sprung, Abstieg pentatonisch,
  A A' B A''), Snare-Roll im Build, leerem letzten Schlag vor dem Drop und Automation: Duck im Breakdown auf null, zwei
  Takte vor dem Drop zurück; Pad-Filter öffnet über den Breakdown; Gate im Drop; Hall lang im Breakdown, kurz im Drop.
- **Gemessen** (Seed 7, A-Moll, 138 BPM): Drop −9,3 LUFS Kurzzeit-Maximum, Breakdown −15,7: **6,4 LU Abstand** (Dok.
  6: 4 bis 8); Gesamt −11,6 LUFS integriert, True Peak −1,0 dBTP; Stimmen und Räume unter 150 Hz mindestens 30 dB unter
  sich selbst, Kick und Sub dort zu Hause; Pump-Tiefe auf 0,000 dB genau; Blockgrößen 1, 37, 512 bitgleich auch über
  das Gate im Drop; Vektorpfade AVX2, NEON-Shim und skalar bitgleich für Kit, Supersaw/Poly-Lanes und neun
  Filtermodelle mit Modulationsmatrix. ctest 15/15. Render 8- bis 11-mal Echtzeit (12,6 % eines Kerns).
- **Zwei Fehler auf dem Weg**, beide mit Test abgesichert: Totalitys Plate *addiert* in den Ausgang (ungeleert lief er
  über und riss den Master auf NaN), und das Gate rechnete seine Phase ab Spannenanfang statt ab absolutem Sample
  (nicht bitgleich bei anderen Blockgrößen, sobald eine Note mitten in einer Rasterzelle lag).
- **Offen aus Phase 1:** die Startpegel sind [I] (Pad −17, Lead −9, Mid-Bass −1, Sub −4 dB, Hall-Return 0 dB); sie
  gleicht seit Phase 2 der Leveler je Track aus. Hörfiles: `out/hoeren_p1`.

**Referenzmessung (29.09.2026).** 30 Aufnahmen über YouTube (`Tools/fetch_refs.py` sucht die Extended-/Original-
Fassung über Titel und Länge, `Tools/ref_lock.txt` hält die gewählten Uploads fest; Audio in `%TEMP%\parhelion_refs`),
gemessen mit `Tools/analyze_ref.py` (Statistiken in `Tools/ref_stats.json`). Befunde [M], die das Dokument korrigieren:

| Größe | Uplifting | Progressive | Dream House | Acid | Deep | Dok. |
|---|---|---|---|---|---|---|
| Tempo (Median) | 138,1 | 135,5 | 137,5 | 134,1 | 131,1 | Deep 90–120 |
| Länge (min) | 8,6 | 8,2 | 6,9 | 7,5 | 8,7 | – |
| Breakdown-Anteil (Takte ohne Tiefband) | 14 % | 13 % | 0 % | 10 % | 15 % | 20–100 % |
| Haupt-Breakdown (Takte) | 39 | 28 | – | 24 | 39 | 64–96 |
| Breakdown → Drop (lauteste 3 s) | 2,1 LU | 3,3 | – | 2,9 | 3,2 | 4–8 LU |
| Intro ohne Kick (Takte) | 0 | 25 | 38 | 1 | 7 | – |
| lauteste 20 s | −7,8 | −8,2 | −10,0 | −9,6 | −8,6 | −7 bis −11 |

Dream House behält den Bass durchgehend (Children, Fable: kein Takt ohne Tiefband außer dem Piano-Intro von 60 bis 70
Takten); Deep/Chill-Trance läuft mit Club-Tempo. Die Messung der Lücke zählt die ersten 3 s eines Breakdowns nicht mit,
weil ffmpegs Kurzzeitwert die 3 s *davor* mittelt (der erste Lauf hatte so den Drop als lauteste Stelle des Breakdowns
gelesen und die Lücke um 1 bis 3 LU unterschätzt). Die Profile (compose/Style.cpp) tragen diese Werte.

**Phase 2, Form und Energie (29.09.2026).**
- **Planer** (compose/Planner.h): fünf Formgrammatiken (Anthem, Dream, Acid mit Kick-Pausen, Plateau, Drift), acht
  Kandidaten je Track, der nächste an Länge und Breakdown-Anteil gewinnt; Gesamtlänge auf 32 Takte über Outro oder ersten
  Groove (nie das Intro); Breakdown mit Intro, Tease, Peak; Build mit Kick, Roll, Riser; Layer-Matrix je 8 Takte mit
  Regel 1 (jeder Block ändert etwas); Mini-Breaks; leerer letzter Schlag vor jedem Drop.
- **Harmonik** (compose/Harmony.h): Tonart nach Profil (Grundtöne D bis A bevorzugt), die Progressionen (fünf, seit 24.12.2026 zwölf), Dur über
  die parallelen Funktionen, harmonischer Rhythmus je Sektion, VII in den zwei Takten vor jedem Drop und Auflösung auf i,
  Acid statisch mit Quart-/Quintwechsel alle 16 Takte, Cinematic-Terzrückung nach dem zweiten Breakdown.
- **Komponist** (compose/Composer.h): alle Stimmen aus Plan und Harmonie (Bassfiguren Offbeat, Rolling, Gallop, Walking,
  Drone, 303-Sequenz mit Accent und Slide; Hats 16tel oder Achtel; Percussion als Shaker oder Conga mit Tambourine;
  Snare-Roll von Vierteln bis 32teln), Melodik-Regeln (compose/Melody.h: Lead-Motiv mit Sprung und Abstieg in A A' B A'',
  Pluck-Rhythmen, Arp, Stab, Counter), Effekte (Phosphenes Sfx: Riser, Reverse-Crash, Impact, Downlifter, Sub-Drop,
  Sweep), Automation (gefilterte Zellen, Pad-Filter im Breakdown, Hall je Sektion, Pump aus/an mit Rampe, Hochpass im
  Build, Delay-Throw vor dem Breakdown, Gate im Drop, 303-Filterwellen), Neuwürfeln je Einheit (`--reroll melody`),
  `.parhset`.
- **Leveler** (Leveler.h, nach Totality): Balance jeder Stimme gegen die Kick (Fenster [I]), Breakdown gegen Drop auf
  den gemessenen Abstand des Profils (Korrektur auf Synths, Räume, Effekte in allen Breakdowns), jeder Build mindestens
  1 LU unter dem Drop, der Drop auf das Lautheitsziel (bis ±6 dB).
- **Tests:** Planer über 5 Stile × 8 Seeds, Harmonik, Determinismus und Neuwürfeln, Leveler; ctest 19/19.
  Hörfiles: `out/hoeren_p2` (je Stil Seed 7, mit MIDI).

**Phase 3, die Melodie (29.09.2026).**
- **Korpus Stufe A** (compose/Corpus.h, `Tools/corpus/build_corpus.py`): aus den EMP-Packs (500 Melodien, 100 Pianos,
  108 Acid-Linien, 200 Basslines; 64742, 5566, 9604 und 18277 Töne der Oberstimme [M]) je Rolle Zählungen über diatonische
  Stufen relativ zur Molltonika (−7 bis +14; Dur zählt über die Parallele), Ordnung 0 bis 2, Einsätze je 16tel, Längen,
  Accent und Slide. Das Modell interpoliert Ordnung 2 → 1 → 0 nach Witten-Bell; der Sampler zieht exakt unter Constraints
  je Position (Pachet und Roy 2011: Rückwärtssummen, Vorwärtsziehen), der Selbsttest vergleicht acht Linien mit ihren
  enumerierten Wahrscheinlichkeiten (Abweichung 0.004).
- **Befund der Packs** [M]: die EMP-Melodien sind dichte 16tel-Riffs (90 % der 16tel mit Einsatz, Längen fast nur ein
  16tel), die Pianos Achtel, die Acid-Linien kreisen um Grundton und Oktave und tragen fast keine Velocity-Akzente (8 von
  516 Schlägen auf der Eins) und wenige Slides. Also: Rhythmus des Anthem-Motivs aus Regeln (Dok. 4), Rhythmus von Riff und
  Piano aus dem Korpus, Accent und Slide der 303 aus Regeln (Slides nur verteilt nach dem Korpus).
- **Lead** (compose/Melody.h): Hymne (lange Töne, Kontur als Gewicht: Sprung von Quarte bis Oktave nach dem ersten Ton,
  dann stufig abwärts, kein dritter gleicher Ton) oder Riff (halbtaktige Zelle, viermal, die zweite und vierte mit neuem
  Ende); harte Constraints Tonvorrat (Pentatonik als fünf der sieben Stufen), Lage E4 bis etwa D6, Akkordton auf jedem
  Schlag und am Ende; im harmonisch-Moll der Leitton nur mit der Dur-Dominante (die Tonleiter je Takt nimmt fehlende
  Akkordtöne auf). Acht Kandidaten für A, vier für B, bewertet nach Umfang, Tonvielfalt, Stufenanteil, Sprung am Anfang,
  Abstieg zum Ende. **Fassungen**: gefilterte Zellen spielen nur A alle vier Takte (Tease, Fragment in Break und Build),
  offene die Phrase A A' B A'' (A' behält die passenden Töne, A'' A's Kopf und endet auf der Tonika, wo der Akkord sie
  hat), die zweite Hälfte des Haupt-Drops eine Oktave höher, falls das Motiv dort unter A6 bleibt. Dream House: das Piano
  mit dem Piano-Korpus, legato, ohne Oktavsprung.
- **Counter** antwortet in den Haltetönen des Leads eine Oktave darüber (Akkordtöne abwärts in Achteln, der letzte
  gehalten), über einem Riff ein gehaltener Terz- oder Quintton. **303** (writeAcid): ein Takt aus dem Acid-Korpus (erster
  Ton auf dem Grundton), alle vier Takte zwei Töne neu gezogen und ein Akzent verschoben, die Linie folgt dem Akkordgrundton.
  Nebenbei behoben: Planer und Komponist zogen die Bassfigur getrennt, und Acid hatte in 30 % der Seeds keine 303; jetzt
  gibt der Plan die Figur vor, und das Acid-Profil besetzt die 303 immer.
- **Memorisierung** (compose/Memo.h, `Tools/corpus/memorisation.py`): Fenster aus zwei Takten (Einsätze und Intervalle,
  also transpositionsinvariant; mindestens fünf Töne, drei Tonhöhen) aus jeder Spur jeder der 5462 lesbaren
  Transkriptionen an jedem Schlag: 144250 Fenster [M], als Bloom-Filter ihrer Hashes im Code (256 KiB, 8 Hashes, im Test
  0.09 % falsche "vielleicht"). Der Lead wird nach dem Schreiben Takt für Takt geprüft und bei einem Treffer neu gezogen
  (bis 16 Versuche). Ergebnis über 100 Tracks (5 Stile × 20 Seeds): **Lead 0 Treffer in 5822 Fenstern**, 303, Pluck, Bass
  und Counter ebenfalls 0; das Arp 5.2 % (388 von 7459) -- gebrochene Dreiklänge auf und ab, wie sie jede Arp-Spur der
  Transkriptionen enthält; das Arp ist Regelwerk ohne Korpus und kann kein Motiv mitbringen, darum dort Bericht statt
  Sperre. Zum Vergleich die EMP-Packs selbst [M]: 2.5 % ihrer Melodie-Fenster und 1.9 % ihrer Piano-Fenster sind mit
  Transkriptionsfenstern identisch, überwiegend ganze 16tel-Riffs aus 30 bis 32 Tönen. Die Packs teilen also Riffs mit
  bekannten Tracks; umso wichtiger, dass aus ihnen nur Zählungen der Ordnung 2 übernommen werden und die Sperre auf dem
  Ergebnis sitzt.
- **Tests:** testCorpus (Normierung, Constraints, Exaktheit), testMemo (Hash wie das Werkzeug, auch transponiert;
  Falsch-Positiv-Rate), testMelody (6 Seeds × Uplifting und Dream House: Akkordton auf jedem Schlag, Tonvorrat, Lage E3
  bis C7, keine Transkriptions-Fenster); ctest 22/22. Hörfiles: `out/hoeren_p3`.

**Phase 4a, das Piano (29.09.2026).** Nach 5.8 gebaut (synth/PianoDesign.h, synth/Piano.h), Modul `piano`, Part und
Stem `piano`, MIDI-Kanal 11, im Leveler eine eigene Spur (Fenster −9 bis −3 dB gegen die Kick).
- **Datenblatt**: je Taste Länge (Blankdraht-Gesetz L ~ f^−0.9 ab 5.2 cm bei C8, gesättigt an der längsten Saite des
  Gehäuses: Flügel 1.95 m, Stutzflügel 1.50 m, Klavier 1.22 m), Blankdraht über F2, umsponnen darunter (Chor 1, 2, 3),
  Spannung aus f0, Kerndurchmesser, B nach Fletcher [M: A0 1.0e−4, C4 4.4e−4, C8 1.8e−2, wie Conklin und Young]; die
  Stimmung aus B gespreizt (über A4 Grundton auf den zweiten Partialton der Unteroktave, darunter vierter bzw. sechster
  auf den zweiten bzw. dritten der Oberoktave). Vier Instrumente: Grand, Baby Grand, Upright, Soft (das "leicht dumpfe"
  Piano von Dok. 5: Klavier, weicher Filz, tieferer Anschlag, früher Abfall des Bodens).
- **Resonanzboden**: Rayleigh-Ritz über 18 × 18 Sinusprodukte, Energie über den Grundriss des Gehäuses integriert
  (gerippte orthotrope Fichtenplatte, Rippen verschmiert), Stege als gekrümmte Balken, Zarge als steife Lagerung;
  Cholesky und QL (tred2/tql2). Selbsttest gegen die geschlossene Lösung der orthotropen Rechteckplatte: 0.000 %.
  Flügelboden [M]: erste Mode 44 Hz, 44 Moden bis 1.2 kHz; darüber die Punktmobilität der gerippten Platte
  (Y_inf = 1/(8 sqrt(D m'')) = 9e−4 s/kg) und eine Bank von 36 logarithmisch verteilten Resonatoren. Abstrahlung als
  Beschleunigung an drei Hörpunkten (Bass, Mitte, Diskant), die Breite mischt sie.
- **Saiten**: je Partialton der Chor als D + Rang-eins-Matrix, Eigenwerte nach Durand-Kerner, Eigenvektoren
  geschlossen; die horizontale Polarisation als zweiter Chor mit einem Viertel der Admittanz. Wo ein Partialton auf eine
  Bodenresonanz trifft, gilt die schwache Kopplung nicht mehr: der Anteil der Brückenverluste ist durch die halbe
  Abklingrate der Bodenmode begrenzt (der Teilton kann Energie nicht schneller abgeben, als der Boden sie abführt),
  ebenso die Verschiebung der Frequenz. Diskretisierung mit Halteglied nullter Ordnung; der Hammer (Stulov, Masse und
  Steifigkeit nach Chaigne und Askenfelt) auf 4 bzw. 8 Unterschritten während des Kontakts; Spannungsmodulation nach
  Kirchhoff-Carrier je 32 Samples; Längsmoden auf dem Quadrat der Brückenkraft (die lokale Dehnung am Steg; die
  räumliche Auswahl von Bank und Sujbert Gl. 22 weggelassen); Dämpfer mit Rampe und Halbpedal; Mitschwingen einseitig
  über die Beschleunigung des Bodens an 16 Stegpunkten, abgestrahlt über eine zweite Kopie des Bodens.
- **Befund zum Mitschwingen** [M]: die einseitige Kopplung (Bank 2010) erzeugt an exakten Koinzidenzen (Oktaven und
  Quinten der gespreizten Stimmung) Energie, weil die Rückwirkung der mitschwingenden Saiten auf den Steg fehlt: physikalisch
  gerechnet lagen sie 19 dB **über** dem Ton. Ein gekoppeltes System würde die Energie des Tons unter ihnen teilen; der
  Antrieb ist deshalb auf 0.03 skaliert (zusammen etwa 12 dB unter dem losgelassenen Ton mit Pedal), `piano.sympathetic`
  skaliert von dort. Eine gekoppelte Lösung (Saiten aller freien Tasten in der Chor-Matrix) bleibt als Verbesserung offen.
- **Messungen** (`parh_pianoprobe --measure`, Selbsttest) [M]: Partialtöne 4 bis 12 von C2 innerhalb 2.6 Cent des
  steifen Saitenmodells, der zwölfte 15.8 Cent über dem harmonischen; C4 zweistufig (−19.5 dB/s früh, −4.8 dB/s spät);
  Anschlag 0.2 → 1.0: 22 dB lauter, heller (Schwerpunkt C4 683 → 1192 Hz); Tonhöhenabfall nach Fortissimo A1 0.7 Cent;
  Dämpfer 67 dB in 0.5 s (mit Pedal 4 dB); Phantompartialtöne C2 −52 dB (0.35) bzw. −32 dB (1.0) des Tons, also
  quadratisch. Kosten: ein gehaltenes C4 0.5 %, C2 0.7 % eines Kerns, der Boden allein 0.3 %, Pedal unten (87
  mitschwingende Saiten) 3.4 %; sechs Töne 3.2 % (AVX2, FTZ). Der Vergleich mit Einzelton-Aufnahmen steht noch aus:
  bisher gegen Literaturwerte (Inharmonizität nach Fletcher/Conklin, Abklingraten nach Weinreich); dafür wären
  Aufnahmen zu laden.
- **Im Arrangement**: Dream House schreibt das Motiv für das Piano (Part::Piano, mezzoforte), meist das Soft-Instrument;
  das Pedal unten, bei jedem Akkordwechsel kurz gehoben (Legato-Pedal als Automation von `piano.pedal`).
- **Determinismus**: Entscheidungen (Spannung, Dämpfer, Kontaktende, Stimmende, Mitschwingen an/aus) auf einem
  absoluten 32-Sample-Raster; das Rauschen des Dämpfers je Stimme mit eigenem Strom (ein gemeinsamer verschränkte sich je
  nach Blockgrenzen — gefunden durch den neuen Blockgrößen-Test mit Piano). Skalar, AVX2 und NEON bitgleich.
- **Tests**: testPiano (10 Prüfungen), testPianoBlocks (Dream House bei Blockgröße 1, 37, 512), vectest testPiano;
  ctest 24/24. Hörfiles: `out/hoeren_p4a` (Einzeltöne je Instrument, Dream House Seed 7 und 3 mit Stems).

**Phase 4b, das Orchester (29.09.2026).** Nach 5.9 gebaut, Module `strings`, `choir`, `brass`, `timpani`, je Part,
Stem, Balance-Spur (Fenster [I]) und MIDI-Spur; Messwerkzeug `parh_orchprobe` (`--measure`, `--others`, `--demo`).
- **Streicher** (synth/Strings.h): je Spieler eine modale Saite (24 Partialtöne) unter einem Bogen mit hyperbolischer
  Reibungskennlinie (Smith 1986, Woodhouse); je Sample erst die freien Moden, dann die Kraft: Haften, wenn die
  Haftreibung die nötige Kraft (v_Bogen − v_h)/Y aufbringt, sonst Gleiten mit der einen positiven Wurzel einer
  quadratischen Gleichung — geschlossen, ohne Iteration, ohne Mehrdeutigkeit (Demoucron 2008: modale Saite unter dem
  Bogen in Echtzeit). Sechs Spieler je Note (Quest drei) mit eigener Intonation, eigenem Einsatz und Vibrato; Familie
  nach Lage (Kontrabass, Cello, Bratsche, Violine), höchste leere Saite unter dem Ton, gegriffen; Korpus je Familie
  mit den Signaturmoden A0, CBR, B1−, B1+ (Bissinger 2008) skaliert, 44 statistischen Moden mit Stegberg und einem
  Breitbandanteil. Befund [M]: mit einem Drittel der Schelleng-Obergrenze blieben die tiefen Cellotöne in einem
  Oberflächenklang mit fehlendem vierten Partialton; mit der Hälfte Helmholtz-Bewegung in allen Familien. Einzelspieler
  innerhalb weniger Cent (plus seiner Intonation); Kosten 2.7 % eines Kerns für vier Noten mit sechs Spielern (AVX2).
- **Chor** (synth/Choir.h): LF-Quelle nach Fant, Liljencrants und Lin mit Rd-Parametrisierung (Fant 1995), in
  normierter Zeit für 64 Rd-Werte gelöst (ε per Newton, α per Bisektion auf die geschlossene Periode; Selbsttest: die
  Fläche verschwindet auf 1e−6), in der Periode als rotierender Zeiger und abklingende Exponentielle gerechnet; Jitter,
  Shimmer, Vibrato, Wandern, Hauchgeräusch; fünf Formanten parallel nach den Sängertabellen der Formantsynthese (Bass,
  Tenor, Alt, Sopran auf a, o, u), zwei Trakte je Note (±3 %) für Streuung und Stereo. Tonhöhe ±6 Cent, 30 Sänger
  1.2 % eines Kerns.
- **Blech** (synth/Brass.h): Lippe als nach außen schlagendes Ein-Massen-Ventil (Adachi und Sato 1996, eindimensional)
  mit Bernoulli-Fluss in geschlossener Form, Bohrung als Wellenleiter mit Schalltrichter-Tiefpass, nicht invertierend
  (die ganze Obertonreihe wie beim Kegel). Befunde [M, Simulation]: Lippenfrequenz 1.02 über dem Ton und die
  Streuknoten-Reduktion des Synthesis ToolKit rasteten nicht ein; Lippe bei 0.8 des Tons, Q 7, zwei Unterschritte je
  Sample rasten über den Umfang 10 bis 45 Cent zu hoch ein; das "Ohr des Spielers" (Periode an den Nulldurchgängen,
  Verzögerung der Bohrung nachgeführt) bringt sie auf ±4 Cent. Mehr Atemdruck für höhere Töne (f^0.3); das Schmettern
  als Aufsteilung auf der abgestrahlten Welle (in der Schleife schaukelte es sich auf). Heller mit mehr Druck [M:
  Schwerpunkt B♭2 517 → 613 Hz].
- **Pauken** (synth/Timpani.h): 12 Moden nach Rossings Messungen (luftbelastet, 1 : 1.5 : 1.98 : 2.44 : 2.9), darüber
  20 Moden der idealen Membran (Nullstellen von J_m, ×1.12), Formen J_m(j r/a) am Schlagpunkt, Schlägel als
  Filzkontakt mit Potenzgesetz auf Unterschritten; vier Kessel. (1,1) auf 0.2 Cent, (2,1)/(1,1) = 1.500. Der
  Anschlag macht den Klang nur wenig heller (Schwerpunkt +4 bis +8 %) — Hörrunde.
- **Im Arrangement** (Cinematic): Uplifting mit Wahrscheinlichkeit 0.5, Dream House 0.25, Deep 0.15. Streicher-Akkorde
  ab dem Tease des Haupt-Breakdowns, am Peak die Violinen mit der Melodie, der Chor am Peak und in der zweiten Hälfte
  des Haupt-Drops; an jedem Drop ein Braam (Grundton tief, Quinte, Oktave) und die Pauke, in den letzten zwei Takten
  davor ein Wirbel (16tel, dann 32tel, anschwellend).
- **Tests**: testOrchestra (Tonhöhe aller Instrumente, LF-Fläche, Blech heller mit Druck, Paukenmoden),
  testOrchestraBlocks (Uplifting mit Orchester bei 1, 37, 512 bitgleich — fand eine Spitzenmessung, die nur das letzte
  Segment einer Zelle sah), vectest testStrings (Skalar/AVX2/NEON bitgleich); ctest 26/26. Im Mix [M, Uplifting Seed 1]:
  Streicher −8, Blech −6, Pauken −10 dB gegen die Kick, der Breakdown 1.8 LU unter dem Drop (zuerst lagen die
  Streicher 8 dB **über** der Kick und der Breakdown über dem Drop: die Pegel der Instrumente um 16, 6 und 6 dB
  gesenkt). Hörfiles: `out/hoeren_p4b` (Orchester-Demo, Uplifting Seed 1 mit Stems).

**Phase 4c, die Sub-Genres (29.09.2026).** Nach 5.3, 5.7, 6.4 und 13.4 gebaut.
- **Acid**: die 303 trägt Bass und Melodie; ihre vier Kurven (Cutoff, Resonanz, Hüllkurvenhub, Decay) steigen über
  Phrasen von 16, 32 oder 64 Takten und springen an deren Ende zurück, an jeder Sektionsgrenze geschnitten; wie hoch sie
  steigen, folgt der Energiekurve (die Höhepunkte sind die Filterpeaks, Dok. 6).
- **Deep**: das Pad ist das Instrument — Filter und Panorama driften in Wellen von 8 oder 16 Takten; die Granularwolke
  (fx/Cloud aus Totality, dort aus Noctuary) körnt Pad, Pluck und Piano in die Platte, −15 dB (bei −8 dB fiel die
  Korrelation auf 0.4 [M]); die Drift-Form mit längerem Groove, Plateau und Haupt-Drop (die Referenzen laufen neun
  Minuten).
- **Dream House**: das Motiv dem Piano (4a), ein Hauch der Wolke (−16 dB), die weiche Kick.
- **Progressive**: die Plateau-Form, rollender und gehender Bass, mehr Luft.
- **Cinematic**: das Orchester in Uplifting (4b).
- **Kalibrierung** (Tools/calibrate.py): rendert je Stil drei Seeds (parallel, `--jobs`), misst sie mit genau der
  Analyse der Referenzen (analyze_ref.measure) und legt 19 Maße neben Minimum, Median und Maximum der Referenzen des
  Stils (Tempo, Länge, Lautheit, LRA, lautestes 20-s-Fenster, Breakdown-Anteil und -Länge, Abstand, sechs Bänder,
  Schwerpunkt, Seitenanteil über 200 Hz, Korrelation, Pump, Offbeat-Anteil des Basses). Die Seite unter 120 Hz ist
  bewusst nicht dabei: Parhelions Tiefe ist mono (master.mono_below), die −14 bis −37 dB der Referenzen dort kommen
  zum Teil aus ihren verlustbehafteten Transcodes. Fünf Runden [M, alle Spuren eines Stils im Bereich]:
  Runde 1 (zwei Seeds, noch mit der Seite unter 120 Hz, 20 Maße): Uplifting 6, Progressive 12, Dream House 7,
  Acid 15, Deep 5; Runde 2: 8, 12, 7, 15, 10; Runde 3 (19 Maße): 10, 14, 8, 15, 11; Runde 4 (drei Seeds, nach dem
  Umbau der Ströme, 5): 14, 10, 7, 14, 13; Runde 5: 14, 15, 9, 14, 15. Der Prüfstein von 14 (ein Track je Stil im
  Korridor): der beste Track je Stil trifft 19 (Uplifting Seed 1), 18 (Progressive, Acid), 17 (Deep) und 16 (Dream
  House) der 19 Maße.
  Die Korrekturen, jede gemessen: der Leveler misst den lautesten 20-s-Ausschnitt des ganzen Haupt-Drops (vorher dessen
  Anfang) und den Breakdown-Abstand nach seiner letzten Korrektur noch einmal (er meldete den Stand davor); die Profile
  bekommen `hatsDb` und `tiltDb` (Luft: Progressive lag in allen Seeds unter dem hellsten Schwerpunkt der Referenzen) und
  neue Gewichte der Bassfiguren (reine Offbeat-Bässe messen 0.54 bis 0.74 Offbeat-Anteil, die Referenzen 0.2 bis 0.46);
  **die Fenster der Balance über einer weichen Kick** (LevelMark::windowDb, 6 dB mal kickSoft): Deeps Pad, Pluck und
  Arp lagen 3 bis 5 dB über ihren Fenstern und wurden gesenkt, weil eine weiche Kick weniger Spitze für ihr Gewicht hat;
  danach trug ihr Körper 60 % der Drop-Leistung zwischen 60 und 150 Hz (Referenzen 23 bis 43 %). Dazu mix.hats_level −1,
  master.tilt 1.5, das Pad-Voicing ab E3, Deep ab 128 BPM, die Längen der Breakdowns (Progressive 24 oder 32 statt 16,
  Deep höchstens 40).
  Offen nach Runde 5 [M]: die Tiefmitten (150 bis 400 Hz) in Dream House und Progressive zu dünn (0.06 bis 0.09 gegen
  0.10 bis 0.14 und mehr), Deep zwischen 60 und 150 Hz schwerer als jede Referenz (0.49 bis 0.53 gegen höchstens 0.43)
  und mit kleinerem Lautheitsumfang (LRA 4.5 bis 5.3 gegen 7.6 bis 12), Dream House über 200 Hz breiter; der
  Offbeat-Anteil des Basses streut mit seiner Figur (0.10 bis 0.74, die Referenzen 0.20 bis 0.49). Weiter an den
  Standardknöpfen zu drehen lohnt nicht: mit den Klangbänken (5b) wählt der Komponist je Track und Synth ein Preset, das
  jede Stimme verändert; die Kalibrierung wird danach wiederholt (5b, Nachkalibrierung in 8).
- **Tests**: testSubGenres (die 303 mit ihren Kurven, Deeps Wolke und Drift, Dream Houses Piano, das Orchester in
  einigen Uplifting-Tracks, der Morph zwischen zwei Profilen).

**Phase 5, Set und Ausgaben (29.09.2026).** Nach 6.8, 6.9, 8 und 13.5 gebaut.
- **Das Set** (compose/Set.h): eine Länge in Minuten, fünf Dramaturgien (Warm-up, Peak, Closing, Sunrise, Journey) als
  Energiebogen mit Tempoverlauf (höchstens 2 BPM je Track), ein Stil oder die Stil-Reise (Wander: die Leiter Deep,
  Dream House, Progressive, Uplifting, Acid dem Bogen nach), die Tonartenreise auf dem Camelot-Rad (dieselbe, eine
  Quinte, die Parallele — aus Dur öfter, Trance lebt in Moll —, der Energy-Boost um einen oder zwei Halbtöne). Die
  Tracks eines Sets sind mischbar: Intro und Outro 32 Takte und mehr, mit Beat, nie beatless, ohne Ambient-Teile.
- **Der Blend**: der nächste Track beginnt so, dass sein Intro über dem Outro des laufenden liegt; ein Bass-Swap (der
  Isolator des DJ-Mixers) 16 Takte vor dem Groove des kommenden, nie vor seinem Bass; Fader- und Filtergesten der Hand;
  die Hook des nächsten Tracks als Tease auf Deck C.
- **Ausgaben** (Export.h, parh_render): die Cues (Bass, Breakdowns, Drops, Haupt-Drop, Outro; im Set jeder Track und
  sein Bass-Swap) im Cue-Chunk des WAV, als JSON und als rekordbox-Sammlung (Beatgrid, Memory Cues, Hot Cues), die
  DJ-Loops (Intro, Haupt-Drop, Outro, je acht Takte nahtlos), MIDI, Stems, der Plan als JSON; die OSC-Cues (Cue.h)
  sendet das Plugin (Phase 6).
- **Sperren und Würfeln** (6.9): jede Einheit auf ihrem Strom — `form`, `matrix`, `energy`, `harmony`, `motif`, `lead`,
  `bass`, `acid`, `arp`, `pluck`, `piano`, `orchestra`, `drums`, `fx`, `sounds`, `section<n>` —, im Set `track<n>`,
  `track<n>.<unit>` und `set`; in der `.parhset` gespeichert. Der Streuung der Anschläge nimmt ein Hash je Note den
  Strom (sonst verschöbe eine neu gewürfelte Stimme die Anschläge aller späteren). Die Matrix bekam dabei ihre Streuung
  je Sektion (wann Arp, Stab, Percussion, Ride und Counter einsetzen, die Reihenfolge des Intros, der Mini-Break) und
  die Energie ihre (±0.5, der Haupt-Drop bleibt 10; Pads Öffnung und die 303 folgen ihr); keine Streuung berührt Kick
  oder Bass, so bleibt die Form beim Würfeln von Matrix und Sektion stehen. Dazu das **Vakuum vor dem Drop** in
  Phosphenes vier Fassungen (die letzte Zählzeit, die letzten zwei, der ganze Takt, die Kick allein auf 4): vorher war es
  immer die letzte Zählzeit, und der Haupt-Drop nach dem Build hob sich nur 2.9 dB [M, Uplifting Seed 7].
- **Evaluation** (Tools/eval_report.py, 13.5): je Track die Neuheitskurve (Foote 2000) gegen die geplanten Grenzen
  (Precision, Recall, F1 auf ±1 Takt), der Anteil der gefundenen Grenzen auf 8-Takt-Linien, die gehörten Drops (+3 dB),
  der Abstand Breakdown → Drop, die Tonart des Audios (Krumhansl-Kessler) gegen den Plan, der Korridor der Referenzen.
  Erster Lauf [M, Uplifting Seed 7, vor den vier Vakuen]: F1 0.60, 92 % der gefundenen Grenzen auf 8-Takt-Linien,
  Abstand 2.1 LU, Tonart eine Quinte daneben (≈), Korridor 17 von 19.
- **Der Prüfstein, das Zwei-Stunden-Set** [M, Seed 7, Sunrise, Stil-Reise; `docs/eval/set_seed7_sunrise.md`]: 22 Tracks,
  124 Minuten, Energie 0.45 → 0.98 und 134 → 138 BPM, Progressive → Dream House → Uplifting, sieben Tracks mit dem
  Orchester, sieben Teases auf Deck C, die Tonarten schrittweise um das Camelot-Rad (Parallele 11A → 11B, 9B → 9A, ein
  Energy Boost 4A → 11A); −10.6 LUFS integriert, LRA 7.4 LU, True Peak −1.0 dBTP, Korrelation 0.92; komponiert und
  gepegelt in 36 Minuten, gerendert in 21 (sechsfache Echtzeit). Sektionsgrenzen F1 0.53 und 63 % auf 8-Takt-Linien (im
  Set setzen Blends und Teases eigene Neuheitsspitzen), die Tonart 13 von 22 wie geplant oder parallel, 5 eine Quinte
  daneben. **Zwei Befunde, beide behoben:** (1) Kick, Kit und Effekte blieben in der Tonart des Knopfs (A): der Komponist
  schrieb die Tonart des Tracks nie auf die Knöpfe, nach denen das Deck stimmt — vier Dream-House-Tracks hörte die
  Auswertung deshalb in a-Moll; jetzt setzt jeder Track compose.key und compose.scale an seinem Anfang (Test). (2) Das
  Kriterium "Drop gehört: +3 dB über die zwei Takte davor" (13 von 32) war an keiner Referenz gemessen; an seine Stelle
  treten `drop_rise` und `drop_rise_low` in analyze_ref.py, auf Referenzen und eigenen Tracks auf dieselbe Weise: der
  größte Anstieg zweier Takte über die zwei davor in den 24 Takten nach dem längsten Breakdown. (Eine erste Messung an
  `drop_at` der Referenzen, dem Anfang ihrer lautesten 32 Takte, fand +1.2 dB im Median — falsch gemessen: das Fenster
  beginnt oft mitten im Drop.) Die Referenzen: breit +1.2 bis +12.6 dB (Uplifting im Median +2.7), tief +3 bis +40 dB
  (Uplifting +10). Runde 5 daneben: breit im Bereich (Uplifting +2.3 bis +3.5, Progressive +2.9 bis +3.9, Deep +4.1 bis
  +5.5), das Tiefband aber steigt in Progressive, Deep und einem Uplifting-Track um +36 bis +51 dB — unsere Breakdowns sind
  unter 150 Hz leer, die der Referenzen tragen dort Pad-Körper, Hall und Sub-Schwellungen; Dream House (der Bass bleibt im
  Breakdown) steigt tief zu wenig. Beides geht in die Nachkalibrierung.
- **Tests**: testSet (Tracks und Decks, Tempo, Camelot, Intro über Outro mit einem Bass-Swap, die Stil-Reise, der
  erste Bass-Swap bei Blockgrößen 37 und 512 bitgleich), testComposer (18 Würfelfälle bitgleich außerhalb der Einheit bis
  zur Anschlagstärke, Form beim Würfeln von Matrix und Sektion unverändert, die vier Vakuen, im Vakuum nichts außer der
  Kick auf 4), testLeveler; ctest 28/28.

**Phase 5b, Klangbänke und Modulation (29.09.2026).** Auf Wunsch des Nutzers vor die GUI gezogen (12, 14).
- **Modulation für jede Stimme** (synth/Modulation.h): der Block von Ephemeris und Phosphene — Mod-Hüllkurve, vier LFOs,
  Matrix mit acht Slots — jetzt auch für Bass und 303 (Totalitys Mono-Synth, alle 16 Samples seines eigenen Zählers),
  Piano (je Stimme: Tonhöhe als exakte Drehung der Pole mit der Spannung, Hammerhärte beim Anschlag, die Kraft auf den
  Steg, die Stegregion als Panorama — ohne Anschlagpunkt: die Hammerlinie ist fest, und der Entwurf kennt die Moden nur
  dort, an einem Knoten mit null Anregung), Streicher (Bogendruck, -geschwindigkeit und -position: die Kraft mit
  Schellengs Grenze über v/β mitgeführt, die Modenformen am Bogenpunkt neu; Vibrato-Tiefe und -Rate, Tonhöhe exakt
  gedreht, Moden nahe Nyquist stumm), Chor (Vokal, Formantverschiebung als Traktlänge, Spannung als Rd, Hauch, Vibrato),
  Blech (Atemdruck ¼ bis 2×, Schmettern, Lippe und Rohr gemeinsam gebogen, ±2 Halbtöne), Pauken (Härte und Schlagpunkt
  beim Schlag, Pedal ±5 Halbtöne und Abklingen als neu gestimmte Moden). Neue Quellen für alle: das Modrad und der
  Kanaldruck (perform.wheel, perform.pressure) und die Energie der Partitur. Poly bekommt Detune als Ziel. Alles auf dem
  absoluten Sampletakt jeder Engine; ohne belegten Slot rechnet jede Stimme bitgleich wie zuvor. Nebenbei: Poly setzte
  bei einem Sprung nur die Hüllkurven zurück, die freien LFOs liefen rückwärts weiter — jetzt vom Anfang.
- **Die Bänke** (Presets.h, PresetBank.cpp, `Tools/presets/bank_spec.py` → PresetBankData.inl): 18 Bänke zu 1024 —
  Kick, Sub, Kit-Lane (je Rolle), Bass, 303, Lead, Counter, Pluck, Arp, Pad, Stab, Piano, Streicher, Chor, Blech,
  Pauken, FX, Wolke —, je 16 Gruppen auf dem Raster aus acht Adjektiven und acht Nomen, jede Gruppe mit Bereichen und
  Achsen, Filtermodellen (Listen), Modulationsrezepten und Gewichten in den fünf Stilen; der Pegelausgleich je Preset
  gemessen (TRIMS). Die Wahl des Komponisten (Einheit `sounds`, compose.pick_sounds): die Gruppen nach ihrem Gewicht im
  Stilvektor des Profils, **hoch drei** (mit den einfachen Gewichten war das Lead eines Uplifting-Tracks nur jedes achte
  Mal ein Anthem-Supersaw), dann eines ihrer Presets; eine Kit-Lane nur aus Gruppen ihrer Rolle. Die Wahl als SoundPick
  und Knopfsätze am Trackanfang (vor den Stilregeln, die gewinnen), im Set mit jedem Track verschoben, im MIDI als
  Name und Programmwechsel (Bank = Preset / 128, Programm = Preset % 128; Kick und Kit nur der Name, der Drumkanal),
  im Plan-JSON und in `parh_render`s Bericht ("sounds: lead Euphoric Octaves / Brilliant Glory, ...").
- **Nachkalibrierung mit den Presets**: die Pegelausgleiche aller 18 432 Presets gemessen [M] (testPresetBank mit PARH_BANK_TRIMS, 24 Minuten
  auf 16 Kernen): alle endlich und hörbar, keiner weiter als 21 dB vom Standardklang; im Median brauchen die Sub-Presets
  −6.7 dB, die der 303 und des Counters +5 dB. Die Zeile (dunkel bis hell) wählt der Komponist um die Helligkeit des
  Stils (Uplifting 0.65 .. Deep 0.4 der acht Zeilen, eine Glocke von anderthalb Zeilen): gleichverteilt kam ein
  Progressive-Track auf einen Schwerpunkt von 220 Hz (Referenzen 420 bis 800). Dazu der Befund der Drop-Messung: im
  Breakdown ohne Sub senkt das Pad seinen Hochpass auf 70 Hz und spielt seinen Grundton eine Oktave tiefer (die
  Tiefmitten eines Progressive-Tracks 0.126, im Bereich; der Tiefband-Anstieg in den Drop +32 dB, noch über den +20 der
  Referenzen).
- **Runde 6 der Kalibrierung, mit den Presets** [M, drei Seeds je Stil, 21 Maße mit `drop_rise` und `drop_rise_low`]:
  Uplifting 14, Progressive 13, Dream House 8, Acid 14, Deep 11 von 21 auf allen Spuren im Bereich
  (`out/calib_run6.txt`). Besser: Uplifting steigt jetzt auch tief im Bereich in den Drop (+11.7 bis +14.1 dB, Referenzen
  +4.5 bis +16.1), breit +3.5 bis +3.7 (+1.3 bis +8.5). Offen für die Nachkalibrierung in 8: Progressive steigt tief in
  zwei von drei Seeds zu stark (+33 und +43 dB gegen höchstens +20: der Breakdown bleibt unter 150 Hz leer), Dream House
  hat zu dünne Tiefmitten (0.07 bis 0.13 gegen 0.14 bis 0.31) und steigt tief zu wenig (+9 gegen +11 bis +17), Deeps
  Lautheitsumfang bleibt klein (LRA 4.9 bis 5.7 gegen 7.6 bis 12), der Lautheitsumfang aller Stile liegt eher unten.
- **Tests**: testModulation (40 von 40 Zielen verändern den Klang; Uplifting mit Orchester und Dream House mit Piano,
  jede Matrix belegt, bei 1, 37 und 512 bitgleich), testPresetBank (18 × 1024, eindeutige Namen, jeder Knopf existiert,
  jede der 14 Rollen hat Gruppen, eine Stichprobe von 144 Presets endlich, hörbar, innerhalb von 24 dB des Standardklangs;
  mit PARH_BANK_TRIMS alle 18 432 gemessen, auf 16 Kernen), testComposer (die Tonart auf den Knöpfen); ctest 30/30.

**Phase 6, das Plugin (29.09.2026).** Nach 9 und 14 gebaut; die Oberfläche aus Totality (4d3c0d2, Herkunftsnotiz in
jedem Kopf; umbenannt Totality → Parhelion, TOT_ → PARH_, tot_ → parh_, der Plugin-Code Parh), jede Seite für
Parhelion neu belegt.
- **Zwölf Seiten**: Set (Compose, Set, DJ-Effekte), Arrange, Low End (Kick, Sub, Bass, 303, Pump), Drums (zwölf Lanes und
  die Busse), Synths (die sechs Poly-Stimmen mit Namen), Keys (Piano, Wolke), Orchestra (Streicher, Chor, Blech, Pauken),
  Effects (FX, Sends), Mixer (Meter, Busse, Glue, Master, Pump, drei Kanäle), Perform, Export, Style. Jede Stimme mit
  ihrem Modulationsblock als Gruppen (Mod-Hüllkurve, LFO 1 bis 4, Matrix je zwei Slots: vier Slots in einer Box brachen
  das Ziel eines Slots von seiner Quelle weg). Farben der Nacht (Palette in EditorTheme), das Logo als Nebensonne
  (`Deploy/make_icon.py`).
- **Das laufende Preset je Synth** (Wunsch des Nutzers): jede Stimme hat ihre Presetleiste (die 16 Gruppen als Untermenüs
  zu 64, Pfeile, "this track: Radiant Searchlight (Trance Gate Lead)"), die Arrange-Seite nennt in zwei Zeilen die
  Presets aller Synths des Tracks unter dem Abspielkopf; im Set die des Decks, dessen Knöpfe gelten, vor der ersten Note
  die des Tracks unter dem Kopf. **Nutzer-Presets** (nach Phosphene): "Save as user preset..." schreibt alle Knöpfe, die
  ein Preset setzt, als `knob=value` mit dem Schlüssel im Modul nach Documents/Parhelion/Presets/<synth> (die Kit-Lanes
  teilen "perc"), das Untermenü User lädt sie als ganzen Klang (`userPresetText`, `userPresetKnobs` in Core). Alle, nicht
  nur die vom Standard abweichenden: die Lanes haben eigene Standardwerte, und testUserPreset fand so 9 von 185 Knöpfen
  falsch, als ein Klang von Lane 3 nach Lane 8 ging.
- **Arrange**: die Layer-Matrix als Zeilen je Layer (offen hell, gefiltert matt), darüber die Energiekurve (im Set je
  Track und Deck-Farbe: eine durchgehende Linie kreuzte die Tracks des anderen Decks), die Zeile mit Stil, Form, Tempo,
  Tonart und Camelot, Progression, Bassfigur, Haupt-Drop, Orchester und Tonartwechsel; die fünfzehn Würfel-Knöpfe, im
  Set dazu der ganze Track und der Plan. Bewertung + und − mit Form und Preset-Gruppen (Preferences nach Core
  verschoben, `compose.use_ratings`).
- **Perform**: sieben Mutes (Kick, Bass, Hats, Perc, Lead, Synths, Pads; Tasten C3 bis F#3), Masterfilter (CC 74),
  Echo-Wurf (CC 11), das Modrad (CC 1, Quelle jeder Matrix), Kanaldruck; **Breakdown now** und **Drop now**: der
  Planer schreibt den laufenden Track ab der nächsten 8-Takt-Linie um (die übernächste, wo die nächste unter sechs
  Sekunden entfernt ist, damit der Komponist fertig wird): `planTrackRewritten` schneidet den Plan dort und setzt einen
  Breakdown (32 Takte, als zweiter nach dem Haupt-Drop 16) mit Build und Drop oder den Drop sofort (mit seinem Vakuum),
  das Ganze wieder ein Vielfaches von 32; geladen wird er, wo die Engine steht, mit den Pegelkorrekturen des alten.
  Selbsttest testRewrite: die Form ab der Linie und jede Note davor wie zuvor (2 Seeds × beide Arten). Ein Set wird
  nicht umgeschrieben (sein nächster Blend müsste mitwandern).
- **Style**: das Profil der Knöpfe auf sechs Achsen (Tempo, Drum-Dichte, Lead, Breakdown-Anteil, Hall im Breakdown,
  Palette nach `styleBrightness`) mit den fünf Profilen als Marken, daneben die Mediane der Referenzen je Stil.
- **Handbuch** (`Tools/manual`, nach Totality): `parh_render --dump-params` schreibt alle 1670 Parameter als JSON,
  `make_shots.py` fotografiert die zwölf Seiten im Standalone (Seed 4242 im Haupt-Drop, ganzes Fenster), die Prosa in
  `chapters.txt` (englisch, 16 Kapitel; jedes Modul muss einem Kapitel gehören, sonst druckt der Generator nicht),
  `make_manual.py` schreibt `docs/manual/Parhelion-Manual.html` und das PDF (Edge, kopflos). Dabei korrigiert: Texte aus
  Totality auf Export- und Mixer-Seite (Kick-outs, 4- und 8-Takt-Loops, Lautheitsziel), die Stilseite (Knöpfe in voller
  Höhe, Tabellenkopf).
- **Build**: `PARH_BUILD_PLUGIN` jetzt an (wie Totality), ein Baum `build` für Werkzeuge, Tests und Plugin.
- **Prüfsteine** [M]: pluginval Strenge 10 bestanden (alle Gruppen, auch Fuzz); `parh_vst3test` 32 von 32 (der Host lädt
  das VST3, Transport, Tempo, Sprung, Zustand byteweise zurück, zweite Instanz, Editor; CC 74 greift den Filter, das
  Modrad das Rad, Kanaldruck den Druck); testUserPreset (ein Klang von Lane 3 nach Lane 8, vom Lead zum Arp,
  185 von 185 Knöpfen genau); Selbsttest 125, ctest 34/34.

**Optimierung (29./30.09.2026, auf Wunsch des Nutzers: "Wir wollen keine Performance verschwenden").** Gemessen mit dem
Profil (`PARH_PROFILE`, jetzt jede Engine eine Zeile, dazu Zellen und Ereignisse), geprüft mit den WAVs von fünf Stilen und
einem 24-Minuten-Set, Desktop und Quest: jeder Schritt bitgleich zum Stand davor (12 von 12), der Vektortest (Skalar, AVX2,
NEON-Shim) bitgleich.
- **Zellen** (vorher 2,2 % eines Kerns, ein Achtel des Renders, im alten Profil unsichtbar): jede Zelle las alle 1670
  Parameter und gab jedes Modul seiner Engine. Jetzt ein Zwischenspeicher der gespielten Werte, neu gelesen nur nach einem
  Schreiben in den Speicher (`ParamStore::version`), einem Knopfsatz, Laden, Suchen, Qualität, sonst nur wo eine Kurve läuft;
  `update()` nur bei geänderten Werten. Zwei `update()` waren nicht rein: der Mono-Synth wendet die Matrix in jeder Zelle neu
  an, Poly kopiert die Hüllkurvenzeiten zurück -- beides läuft weiter jede Zelle. **Befund:** diese Kopie nimmt einer Stimme
  den Drift ihres Attacks spätestens nach 32 Samples (Poly::noteOn wollte ihn für die Note halten); unverändert gelassen.
  0,2 %.
- **Poly**: nur klingende Slots, je Segment dicht in die ersten Lanes gepackt (VA und FM klingen drei von sieben Slots, die
  Quest drei von sieben Unisono), Summen nur über Slots mit Pegel, stille Stimmen übersprungen; die Wavetable- und
  Supersaw-Lesen mit AVX2-Gathers (Index in double wie skalar). Slot-Kernel 1,2 → 0,24 %. Was bleibt, sind die Filter der
  Stimmen: die Schaltungsmodelle bei doppelter Rate, 2,7 % in einem Uplifting-Track -- an ihnen hängt der Klang.
- **Hall und Raum**: die acht Linien des FDN auf den acht Lanes, ein Puffer für alle Linien. 1,0 → 0,67 % (mit der Platte).
- **Streicher**: in Ruhe (kein Spieler, kein Korpus, Tiefschnitt auf null) kein Rechnen (0,3 % in jedem Track ohne
  Orchester); die Korpusse als (Familie, Kanal)-Lanes.
- **Bass und 303**: der Keytracking-Faktor nur bei neuer Tonhöhe.
- **Befund Quest**: `setQuest` setzte Spieler und Sänger direkt, der Knopf überschrieb sie in der nächsten Zelle -- die
  Quest spielte das ganze Orchester. Jetzt eine Grenze (`setPlayerLimit`), Test.
- **Verworfen**: ein eigenes tanh (Cephes, auf Lanes) für Clipper, Drum-Bus, Bass und Bandecho brachte 0,1 % (der Clipper
  kostet seine Halbband-Filter, nicht das tanh) und hätte die Renders um einige LSB verschoben, eine selbstoszillierende
  303-Linie sogar in eine andere Wellenform -- zurückgenommen.
- **Ergebnis** [M, % eines Kerns, vorher → nachher]: Uplifting mit Orchester 15,6 → 11,1, Progressive 10,6 → 7,9, Dream
  House 14,9 → 10,0, Acid 11,2 → 6,8, Deep 12,2 → 7,7, ein Set (zwei Decks im Blend) 16,4 → 10,4; bei Quest-Qualität 15,1 →
  9,5 für das Set. Offen, kleiner: Clipper und Limiter blockweise (die FIR-Ausgänge sind unabhängig, also über die Zeit
  vektorisierbar, 0,5 und 0,4 %), das Tempo-Delay einer Stimme ohne Send in Ruhe, die Kit-Lanes (ihr Rauschen muss jedes
  Sample laufen).

**Arrangement-Runde (30.09.2026, auf Hinweis des Nutzers: "Der Anfang ist noch ziemlich langweilig ... Fangen typische
Trance-Songs nicht eher mit einer Atmosphäre oder einem Pad an?").** Der Nutzer hielt die Streicher für die einzigen
Flächen: die sechs Stimmen (Lead, Counter, Pluck, Arp, Pad, Stab) lagen im Synths-Tab hinter einer Auswahl -- jetzt
sechs Knöpfe (die Kit-Lanes ebenso).
- **Gezählt** [M, 10 Tracks je Stil, Anteil der 8-Takt-Blöcke]: der Stab spielte in 0 bis 5 %, das Arp in Uplifting,
  Acid und Dream House in 9 bis 14 %, das Pad im Intro in 0 % (Uplifting) bis 22 % (Progressive); die Effekte nur in
  den Builds. Das Intro folgte wörtlich Dok. 6 (Kick allein, Hats, Bass, Open Hat, Percussion, gefilterter Pluck).
- **Gemessen** (analyze_ref.py, neu `intro_sus1`, `intro_sus2`): der gehaltene Anteil (Trennung nach Fitzgerald 2010,
  Medianfilter über Zeit und Frequenz) zwischen 200 Hz und 5 kHz in Takt 1 bis 16 und 17 bis 32, gegen den Drop. Die
  Referenzen [M, Median]: Uplifting −11,7 / −7,0 dB, Progressive −8,1 / −3,5, Dream House −6,7 / −2,8, Acid −7,7 / −2,3,
  Deep −10,8 / −6,5 -- auch die DJ-Intros mit Kick tragen Atmosphäre. Parhelion vorher: −17 bis −36 dB in den Intros mit
  Kick, +0,5 dB in den Beatless-Anfängen (das Pad offen).
- **Geändert**: im Intro das Pad gefiltert ab Takt 1, über das Intro sich öffnend (eine Rampe über Beatless-Anfang und
  DJ-Intro), die Atmosphere der Effekte über das ganze Intro (sie schwillt an, hält, geht im letzten Viertel), Reverse
  Swells in einige 16-Takt-Linien, in der zweiten Intro-Hälfte der gefilterte Arp; der Beatless-Anfang mit gefiltertem
  statt offenem Pad; Deeps Pad-Drift erst nach dem Intro. Der Stab in jedem zweiten Block des ersten Drops und ab dem
  zweiten des Haupt-Drops; Stab und Arp häufiger besetzt (Uplifting Arp 0,5 → 0,7, Stab 0,3 → 0,55; Acid Arp 0,1 → 0,3,
  Stab 0,3 → 0,5; Dream House Arp 0,45; Progressive Stab 0,4; Deep Stab 0,1); der Beatless-Anfang allein stehender
  Tracks in Uplifting 0,25, Acid 0,2 (im Set beginnt jeder Track mit der Kick).
- **Kalibrierung Runde 7 und 8** [M, 23 Maße]: Intros jetzt im Bereich der Referenzen, meist nahe ihrem Median (Uplifting
  −10,9 / −10,9 / −6,6 dB in Takt 1 bis 16), einzelne Tracks 0,2 bis 1 dB über der lautesten Referenz (Dream House, Deep
  in Takt 17 bis 32: dort öffnet sein driftendes Pad) -- Feinarbeit für 8. Die übrigen Maße wie zuvor: Uplifting 14,
  Progressive 14, Dream House 9, Acid 14, Deep 13 von 23. Stab jetzt 12 bis 13 % der Blöcke in Uplifting und Acid, Arp
  15 bis 16 %; Pad und Atmosphäre in jedem Intro.

**Das Piano gegen Pianoteq (30.09.2026, auf Wunsch des Nutzers: "Ich befürchte, das Piano klingt noch nicht so richtig
gut. Du kannst es gerne mit Pianoteq vergleichen und daran abstimmen").** Referenz: Pianoteq 8 (auf dem Rechner, per
Kommandozeile `--headless --preset "NY Steinway Model D" --midi --wav`), 48 Einzeltöne C1 bis C7 bei Velocity 32, 64, 96,
124, je 3 s gehalten, 2 s nach dem Loslassen (Tools/pianoref/notes_mid.py); Parhelion spielt dieselbe Liste mit
parh_pianoprobe. Die Aufnahmen bleiben außerhalb des Repositorys, eingecheckt sind nur die Werkzeuge.
- **Gemessen** (Tools/pianoref/compare.py, je Ton, beide gleich): Pegel über Tastatur und Velocity gegen C4, Schwerpunkt in
  vier Fenstern, zweistufiger Abfall (0,3 bis 1 s, 1,5 bis 2,9 s), Partialtöne 1 bis 12 und ihr Abklingen, B, der Knock
  der ersten 40 ms, der Abfall nach dem Loslassen, die Breite. Dazu (fit.py) die Oktavspektren je Register und der Korpus
  (45 bis 180 Hz) der ersten 400 ms.
- **Befund vorher**: der Dämpfer viel zu stark (28 dB mehr Abfall in 0,3 s als der Steinway), der Anschlag ohne Korpus
  (Knock −3,9 dB, 45 bis 180 Hz ~20 dB zu leise), der Klang ab C4 zu hell und zu kurz, Bass und Diskant zu leise, die
  Helligkeit wuchs mit der Velocity zu wenig.
- **Geändert** (PianoDesign.h, `PianoSpec`, keine Knöpfe der Seite, sondern die eigenen Zahlen des Entwurfs; die neutralen
  Werte dokumentiert): Filz-Faktor 0,7 und Filzhärte mit der Velocity (^0,646), Kopplung an den Steg ×0,296 (langsamerer
  Sofortklang), Abstrahlung als Kuhschwanz (Beschleunigung unter 373 Hz, Schnelle darüber, Ende 4,5 kHz), Voicing +3,6 dB
  am tiefsten und +7,5 dB am höchsten Ton (linear ab C4), Dämpfer 11/s bei 0,6 m und ^0,2 über die Saitenlänge (vorher
  25/s, ^0,5), Knock ×100, Korpus-Haltepunkt 51 statt 100 Hz, hohe Bank +8 dB, Bodenverlust ×0,54. Gefittet mit
  Nelder-Mead (12 Knöpfe, 320 Renderings, bestes Gesamtmaß 9,8; Tools/pianoref/fit.py), danach zwei von Hand: der Filz
  1,16 → 0,7 (der Schwerpunkt näher an der Referenz, 0,54 → 0,48 Oktaven, um den Preis der Oktavspektren 6,9 → 8,0 dB und
  der Velocity 0,23 → 0,31) und die Dämpferlänge ^0,5 → ^0,2 (der Steinway dämpft über die Tastatur fast gleich, 20 bis
  30 dB in 0,3 s; mit ^0,5 der Bass 15, der Diskant 34 dB -- im Mittel gleich, darum sah es das Gesamtmaß nicht). Die
  freien Saiten hören den länger klingenden Boden: kSymDrive 0,03 → 0,017 (sonst nur 4 dB unter dem Ton, der Test
  verlangt mehr Abstand).
- **Ergebnis** [M, Abweichung vom Steinway, vorher → nachher]: Gesamt 24,9 → 10,7; Pegelkurve 5,2 → 3,8 dB rms,
  Schwerpunkt 0,89 → 0,48 Oktaven (spät 1,06 → 0,67), Abfall früh 7,0 → 4,1 dB/s, spät 5,3 → 3,7, Knock −3,9 → +0,2 dB,
  Loslassen +28,3 → −0,9 dB, Oktavspektren 10,5 → 8,0 dB, Korpus 19,7 → 2,5 dB; die Velocity-Helligkeit 0,19 → 0,31
  (etwas schlechter, der Preis für den Filz). Im Mix (Dream House Seed 7) das Piano 1 dB leiser, die Summe unverändert.
  Die Pegelausgleiche aller Presets neu gemessen: nur die Piano-Bank ändert sich (957 von 1024, im Mittel 0,0 dB,
  höchstens 2,1 dB), die übrigen 17 Bänke bitgleich; Handbuch und Bilder neu (die sechs Stimmen-Knöpfe, das Intro).
  selftest 127/127, ctest 34/34.
- **Offen**: in der Mittellage sind die Partialtöne 2 bis 5 gegen den Grundton 10 bis 15 dB stärker als beim Steinway (ein
  Kuhschwanz erster Ordnung trifft das nicht; ob es der Boden oder Pianoteqs Mikrofonierung ist, lässt die Messung offen),
  E4 bis C5 3 bis 7 dB zu laut, der Diskant klingt früh zu langsam ab. Hörvergleich in `out/hoeren_piano` (ignoriert).

**Phase 7, die Quest (30.09.2026, auf Wunsch des Nutzers: "Dann bitte weiter mit den restlichen Phasen").** Nach 9, 10 und
14 gebaut; die App aus Totality (Quest/, c773d65: OpenXR, Hände, Punkt-Renderer, Schrift, Oboe), neu der Player mit zwei
Engines, das "Jetzt" der Performerin und der Himmel. Kein Headset angeschlossen: gebaut, gelinkt und signiert, der Lauf
auf dem Gerät und seine Messung bleiben offen (Quest/README.md, "On the headset").
- **Die App** (Quest/src/main.cpp): die Gesten Totalitys (links Pinch Play/Stop, rechts Kick raus/rein, beide zusammen der
  nächste Track, Handhöhen Master-Filter und Echo-Throw), dazu **rechts gehalten (0,6 s) "Breakdown now"**, in Breakdown,
  Break oder Build **"Drop now"**. Das Panel: Logo, Track oder Set, Stil und Form, Sektion und Takt, Tonart und Camelot,
  die Presets von Lead und Pad, Zeit, Pegel, Filter, Throw, das anstehende "Jetzt" mit seinem Takt. Im Raum **die
  Nebensonne** (das Logo in Raumgröße, 3 m voraus, 1,3 m über den Augen): die Sonne schwillt mit der Kick, der 22°-Halo
  ist der Takt mit den Noten der Stimmen als Perlen und dem Zeiger, die zwei Nebensonnen brennen mit der Energiekurve
  des Plans, der Horizontalkreis durch alle drei ist der Track mit seinen Sektionen, dem Abspielpunkt und dem Ziel eines
  "Jetzt" (Kaleidoscope-Regeln: jede Helligkeit stetig in der Position, keine Kamerabewegung mit dem Ton). `parh.cfg`
  wie Totalitys `tot.cfg`. APK 6,8 MB, 111 Dateien ohne eine Warnung (clang -Wall -Wextra).
- **"Jetzt" ohne Lücke** (Core/Handover.h, neu): Das Plugin lädt den umgeschriebenen Track in die spielende Engine und
  springt -- eine kurze Stille, gehaltene Noten brechen ab. Die App lädt ihn in die zweite Engine, die vier Takte zurück
  beginnt, bis zur ersten vorgerollt wird und auf dem nächsten Schlag übernimmt (21 ms Überblendung), vor der ersten
  Note, die beide Tracks verschieden spielen (`firstDifference`; gemessen an fünf Stilen, je drei Seeds und sechs
  Linien: erst ab der Linie, bei "Drop now" bis 8 Takte davor im Anlauf). Befund dabei: die zwei Engines spielen
  dieselben Noten, aber nicht dieselben Wellen -- freilaufende Oszillatoren (der Sub-Sinus, die Sägezähne) und das
  Rauschen hängen an allem vorher Gespielten, je Stem ist die Differenz so groß wie das Signal. Eine Blende an
  beliebiger Stelle kann sich daher für Millisekunden auslöschen; auf dem Schlag verdeckt es die Kick, und der Pump hat
  den Bass geduckt. [M, testHandover] kein Klick (größter Sprung wie der der ersten Engine allein), der Pegel in der
  Blende höchstens 0,06 dB unter der leiseren, danach +0,08 dB zur ersten, nach der Blende bitgleich zur zweiten allein.
  Zwei Threads, kein Lock: der Komponist lädt nur die Engine, die nicht spielt; welche spielt, entscheidet allein der
  Audio-Thread.
- **Ein zweites "Jetzt" behält das erste** (TrackRequest::earlier, planTrackRewritten mit einer Liste): vorher schrieb
  jedes "Jetzt" den ursprünglichen Track um, das erste ging verloren -- auch im Plugin, dort jetzt ebenso
  (Playing::rewrites). [M, testRewrite] Breakdown ab Takt 48, dann ab Takt 96 im Drop danach: der erste bleibt, jede
  Note vor der zweiten Linie ist die des ersten.
- **Die CPU.** Gemessen mit dem NEON-Pfad des Kerns auf SSEs vier Lanes (neu: `PARH_NEON_BENCH`, Tests/neonbench; die
  Lane-Breite der Quest und ihre skalaren Tabellenlesungen, nicht bitgleich, nur zum Messen), Quest-Qualität, % eines
  Desktop-Kerns [M]: AVX2 10,2 für das 24-Minuten-Set, skalar 41, NEON 14,3 -- davon die Poly-Stimmen 5,5 und in ihnen
  **die Schaltungsfilter zwei Drittel** (drei Newton-Schritte je Sample, zweifache Rate, je Stereokanal; auf AVX2 fiel
  das nicht auf). Neu in der Quest-Stufe: **die Filtermodelle der Poly-Stimmen mit einem Newton-Schritt** (vom
  letzten Sample aus). Geprüft an den Stems von fünf Tracks gegen drei Schritte: jede Stimme im Pegel innerhalb 0,3 dB,
  im Oktavspektrum innerhalb 0,35 dB. Verworfen: die einfache Rate (+1 bis +9 dB in den obersten Oktaven, Aliasing der
  nichtlinearen Stufen) und ein Schritt für die 303 (ihre Diodenleiter mit schneller Hüllkurve: +3 dB, dreimal so hell;
  mit zwei Schritten noch 0,7 dB im Spektrum -- sie behält drei, Acids Stimme). Ergebnis NEON: das Set 14,3 → 11,7, ein
  Uplifting-Track mit Orchester 17,1 → 12,0 (Poly 9,2 → 4,6). [M, testQuestSounds] jedes 32. Preset der sechs Stimmen,
  des Mid-Bass und der 303 in Quest-Qualität endlich und hörbar (256 von 256), im Pegel im Mittel 0,15 dB, höchstens
  1,3 dB neben dem Desktop. Der Desktop bitgleich (12 Renders, 6 Desktop gleich), seine Rechenzeit unverändert.
- **Was das auf der Quest 2 ist**, bleibt zu messen: ein A77-Kern der XR2 gegen einen Kern des i9-12900K mit vier Lanes
  etwa Faktor 2,5 bis 3,5 -- das Set läge bei 29 bis 41 % eines Kerns, am oder über dem Budget von 30 % (Abschnitt 10).
  Dafür baut `Quest/build_tools.ps1` parh_render, parh_selftest und parh_vectest für arm64 (per adb auf dem Headset:
  `parh_render --seed 5 --dj 24 --bench --quality quest`). Weitere Hebel, nicht gebaut: die Decks auf zwei Kernen
  (die Blends sind die teuren Stellen), das Tease-Deck und das auslaufende Deck eines Blends in niedrigerer Stufe, die
  303 mit zwei Schritten (0,4 %), der Master-Clipper zweifach statt vierfach (0,25 %), ein NEON-Pfad der Hall-FDN (1,3 %).
- **NEON auf echtem arm64** ohne Headset: im Android-Emulator (x86_64-Image von Android 14, das arm64-Programme über
  seine Übersetzung ausführt; das AVD des Nutzers schreibgeschützt gestartet) **parh_vectest 10 von 10** -- der vom NDK
  übersetzte NEON-Pfad bitgleich zum skalaren (Kit, Poly-Lanes, neun Filtermodelle mit Modulation, Piano, Streicher).
- selftest 135/135, ctest 36/36 (neu: testHandover, testQuestSounds), pluginval Strenge 10.

**Phase 8, Qualität und Release (30.09.2026).** Nachkalibrierung, Release-Gerüst, Version 1.0.0. Die Hörrunden sind die
des Nutzers.
- **Progressive, der Anstieg ins Tiefe** [M]: die Kick kam nach dem Breakdown 31 bis 44 dB über dem Tiefband (40 bis
  120 Hz) zurück, die Referenzen 4 bis 20. Nicht der Drop, der Build: der tiefe Grundton des Pads im Breakdown lag
  E2 .. D#3, Grundtöne über 120 Hz fielen aus dem Band, es schwankte 15 dB mit den Akkorden. Jetzt A1 .. G#2 und der
  Hochpass des Pads im Breakdown bei 40 statt 70 Hz: **14 dB** (Seeds 1 und 3; Runde 11 alle drei Stile mit Breakdown
  im Korridor). Verworfen: der Sub gehalten im Höhepunkt des Breakdowns (das gewählte Sub-Preset ist ein Pluck, gehalten
  klingt er nicht; und er verdrängte den Grundton des Pads).
- **Dream House, die Tiefmitten** [M]: 150 bis 400 Hz unter dem Korridor auf allen drei Tracks. Befunde: das Piano,
  Träger der Melodie, lag im Drop 20 dB unter dem Mix -- der Leveler misst es an seiner Spitze, und nach der Abstimmung
  gegen Pianoteq steht sein Hammer weit über seinem Körper; es spielte nur die Melodie, einstimmig, fast ganz über
  400 Hz; ein tieflastiges Kick-Preset trug allein 43 % der Energie zwischen 60 und 150 Hz. Geändert: **die linke Hand
  des Pianos** (Grundton und Quinte im Tenor, C3 .. H3, je Akkord gehalten, als Begleitung markiert:
  NoteEvent::voice, damit Counter und Geigen nur die Melodie lesen), das Fenster des Pianos gegen die Kick −9..−3 →
  −5..−1 dB, kickSoft 0,3 → 0,45 (die Kick kürzer, die Stimmen 0,9 dB weiter vorn), die Breite des Pianos 0,7 → 0,4
  (lauter machte es das Bild breiter als die Referenzen). b150_400 0,106/0,127/0,064 → 0,134/0,147/0,087, die Breite
  wieder im Korridor (zwei von drei). Offen: das Tiefband der Kick, die obersten Oktaven (Dream House dunkler als seine
  Referenzen).
- **Die Intros** [M]: die Synths im Intro unter denen des Drops, je Stil (StyleProfile::introSynthDb: Deep −6,
  Progressive −3, Uplifting und Dream House −1 dB), über die letzten acht Takte des Intros zurück. Deeps gehaltener
  Klang im Intro lag bis 8 dB über den Referenzen, jetzt in ihrem Bereich (bis auf einen Track in Takt 17 bis 32).
- **Kalibrierung Runde 11** (23 Maße, drei Seeds): Uplifting 16 (vorher 14), Progressive 16 (14), Dream House 9 (9),
  Acid 14 (14), Deep 14 (13). Offen: Deeps Lautheitsspanne (LRA 4,6 bis 5,7, die Referenzen 7,6 bis 12: die DJ-Intros
  mit Kick tragen die Lautheit, die Referenzen sind dynamischer), Dream House (siehe oben).
- **Das Release** (Deploy/build_release.ps1, Deploy/Parhelion.iss, nach Totality 459cc33): Build mit icx (oneAPI) oder
  MSVC, statische Laufzeit, Tests, pluginval Strenge 10, Screenshots, Vorschaubild und Handbuch aus diesem Build, Stage
  mit Prüfung (keine Laufzeit-DLL), SHA256SUMS, portables Zip, Setup (Inno Setup 7; neue AppId), mit `-Quest` das APK
  daneben. docs/RELEASE_NOTES.md. Version 1.0.0 (die project()-Zeile: Plugin, Renderer, Rekordbox-Export, Quest).
  **Gebaut** (30.09.2026, icx 2026.1): ctest 36/36, pluginval Strenge 10 bestanden, keine Laufzeit-DLL in den drei
  Programmen; Deploy/out: Setup 12,1 MB, portables Zip 14,5 MB, Quest-APK 6,8 MB (unsigniert bzw. Debug-Schlüssel;
  nicht veröffentlicht, das bleibt dem Nutzer).
- Nicht gebaut: das "Jetzt" des Plugins über die Übergabe der Quest (der Parameterspeicher des Plugins gehört der einen
  Engine; Host-Sprünge, Tempowechsel und das Laden eines Sets müssten eine laufende Übergabe abbrechen).

**Harmonie, Melodie, Stimmung und Filterläufe (23.12.2026).** Nutzer: "Es kommt immer wieder zu Reibungen, die Melodien
sind nicht wirklich catchy und einprägsam, auch die Sounds wiederholen sich teils [...] (auch Soundänderungen während der
Stücke, z.B. coole Filterläufe). Harmonisch passt immer noch nicht alles zusammen (kann das auch an Verstimmungen der
Presets liegen?)". Gemeinsame Runde mit Ephemeris und Phosphene.

*Reibungen*, gemessen an 60 Tracks (zwölf je Stil, nur die Noten; ein Halbton oder eine große Septime, auch über Oktaven,
länger als 0,06 Schläge). Median der Spielzeit:

| Stil | vorher | nachher |
|---|---|---|
| Dream House | 6,7 % | 0,3 % |
| Uplifting | 2,2 % | 0,2 % |
| Acid | 0,4 % | 0,0 % |
| Progressive | 0,4 % | 0,0 % |
| Deep | 0,3 % | 0,0 % |

- Lead und Piano (`fitsAt`, Melody.cpp): Auf Schlag 1 und 3 und wo eine Note einen Schlag hält, steht ein Akkordton. Auf
  den anderen Schlägen und ab einer Achtel steht nichts einen Halbton neben dem Akkord. Über den Taktstrich gehaltene Noten
  passen zu beiden Akkorden. Vorher galt die Regel nur für die Schläge; geraspelt haben die langen Noten dazwischen.
- Die Hook kommt über denselben Akkorden exakt wieder, die zweite Phrase übernimmt meist ihren Rhythmus, und Töne dürfen
  sich wiederholen. Spielt der Lead im Breakdown, läuft dort die Akkordfolge des Drops.
- Progressive und Deep haben jetzt eine Melodie im Pluck (`writePluckTune`): eine Figur von einem Takt, dreimal gespielt und
  im vierten beantwortet, das beste von 64 Motiven.
- Die 303 spielt ein Riff statt eines Irrwegs: Es steht, die dritte Vierergruppe jeder Sechzehn variiert es, ab dem
  Main-Drop gilt seine zweite Form. Mit dem Grundton verschoben bleibt es in der Tonart.

*Stimmung der Presets* (`Tools/tunebench`, `Tools/tuning_audit.py`, nach Phosphenes Prüfung vom 10.11.2026). Die Bank stammte
aus Phosphene, vor dessen Korrektur. Antwort auf die Frage des Nutzers: ja, auch die Presets waren verstimmt.
- FM-Verhältnisse auf halben Zahlen legten eine große Terz und eine None über jeden Ton. Jetzt gilt die nächste ganze Zahl.
- Zwei Oszillatoren im Gleichklang standen bis zu 16 Cent neben der Note, jetzt höchstens 2: Beide rücken so, dass ihre
  Mitte auf dem Ton liegt.
- Tonhöhenfahrten (Hoover, Chirp, Rave Stab) kürzer und kleiner, die Hüllkurve der Modulation klingt mit ihrem Decay aus.
- Über den Grenzen der Prüfung lagen 85 von 1024 Presets (jedes achte), nach diesen Korrekturen 44. Davon sind 29 Bass und
  303: dort ist es das Glissando im Anschlag oder der Oktavpartner, kein falscher Ton.
- Falle beim Messen: Ein schmaler Puls hat seinen Grundton 14 dB unter dem dritten Teilton, der Klick des Anschlags las sich
  dort als 50 bis 100 Cent (Hollow Pulse, Hollow Stab: sie stimmen). Kurze Noten misst die Prüfung deshalb am stärksten
  der ersten drei Teiltöne.

*Filterläufe* (`writeFilterRuns`, Composer.cpp). 73 % der Tonstimmen standen länger als 32 Takte still.
- Pluck, Lead und Arp öffnen aus dem Geschlossenen über die ganze Strecke in den Drop, die Resonanz steigt mit. Im Aufbau
  kommt manchmal stattdessen ein Wobble, der von Halben zu Sechzehnteln schneller wird.
- Offen bewegt sich jede Stimme in Bögen eigener Länge. In jeder zweiten 16-Takt-Phrase macht eine von ihnen am Ende einen
  Lauf: einen Sturz, der auf der Eins offen steht, oder zwei Takte Stufenfilter.
- Der Main-Drop färbt zwei oder drei Knöpfe je Stimme anders als der erste.
- Fehler: Die Cutoff-Kurve der 303 wurde alle acht Takte von einem Schritt der Filtertabelle abgeschnitten (hörbar waren im
  Median 6 von 16 bis 64 Takten). Die Drift in Deep schnitt ebenso das Öffnen des Pads im Breakdown ab. Auf einem Knopf gilt
  die zuletzt begonnene Geste.

*Filter:* Diodenleiter, Polivoks und Wasp liefen davon, wenn Hüllkurve und Tastatur die Grenzfrequenz über 30 kHz trugen
(am höchsten Cutoff bis zum 34-Fachen; die Diodenleiter nur bei hoher Resonanz). Das Knie hinter dem Filter fing die Spitzen
auf dem Doppelten ab, die Verzerrung blieb. Der Integrator geht jetzt nur bis 28 kHz (`MaxStageGain`, Filters.h, gefunden in
Ephemeris); `testFilterTop` misst alle neun Modelle. Die Preset-Prüfung misst auch die Lautheit: kein Preset (jedes achte)
liegt mehr als 15 dB unter dem Median seines Synths.

**Akkordwendung und feste Prüfungen (23.12.2026).** Nutzer, zu einer Liste von Vorschlägen: "3-7 Bitte einbauen".
- *Die Wendung* (`composeHarmony`, `Turns`): Bis zum Main-Drop läuft die Akkordfolge wie bisher, damit man sie lernt. Ab
  ihm wechselt in jedem zweiten Durchlauf ein Akkord in einen verwandten: i-VI-III-VII wird zu i-VI-iv-VII, i-iv-VI-VII zu
  i-III-VI-VII. Anfang und Rückweg der Folge bleiben. Gibt es nur einen Drop, beginnt es in seiner zweiten Hälfte. In etwa
  vier von fünf Tracks; Acid mit seiner stehenden Harmonie nie. Töne des Themas, die ihren Akkord verlieren, rücken mit
  (`fitsAt`), der Rest der Hook bleibt. `testHarmony` prüft: vor dem Main-Drop keine Wendung, nie mehr als ein Akkord.
- *Reibung* (`Tools/harmonycheck.py`, ctest `harmonycheck`): zwölf Seeds je Stil, nur die Noten, mit Grenzen für den Median
  (1,5 %), den schlimmsten Seed (4 %) und die Töne außerhalb der Leiter.
  Ihr erster Fund: In Uplifting, Seed 5 stand in jeder Zelle des Riffs eine durchgehende Sechzehntel einen Halbton neben dem
  Pad, 7,7 % des Tracks. Solche Töne wählt das Motiv jetzt selten, und wo sich mehr als zwei in zwei Takten häufen, werden
  sie neu gezogen (`rubs`, `thin`, Melody.cpp). Schlimmster Seed jetzt 1,1 % (Uplifting), über alle Stile 2,1 %.
- *Platz im Mix* (`Tools/soundcheck.py`, `PLACES`): Eine Stimme, die im Mix verschwindet oder über ihm schreit, lässt den
  Klangvergleich fehlschlagen; `--update` nimmt einen solchen Stand nicht auf. Stumme Presets findet `testPresetBank`.

  **Das Motiv behält seine Form (24.12.2026).** Gemessen an 471 Trance-Melodien (Transkriptionen, nur Statistik) kam in einer
  Phrase von Uplifting die Form eines halben Takts zu 25 % wieder, bei den Vorbildern zu 66 %; der Umfang war 17 statt 10
  Halbtöne, die Sprünge ab einer Quarte 34 statt 18 %. Ursache: `writeLeadOnce` zog bei jedem Akkordwechsel die Töne neu, die
  kein Akkordton mehr waren. Jetzt rückt `fitting` jeden Takt des Motivs als Ganzes um so wenige Stufen, dass die wenigsten
  Töne am Akkord reiben, und nur ein Ton, der dann noch reibt, weicht für sich aus. Auf Schlag 1 und 3 dürfen dafür Quarte und
  None stehen (drei von vier bleiben Akkordtöne), nie ein Halbton neben dem Akkord. Der zweite Takt des Motivs beginnt wie der
  erste (`echoed`), sechs von zehn Tracks sagen A A' A A'' statt A A' B A'', und der Track schließt auf Tonika, Quinte oder
  offen (`closing`). Danach: Form 53 %, Umfang 10, Sprünge 18 %, Reibung unverändert 0,4 %. Feste Prüfung: `melodycheck`.

  **Der Bass hat eine eigene Figur (24.12.2026, `drawBassLine`, Composer.cpp).** Alle Stücke teilten sich drei Rhythmen und
  spielten nur den Grundton. In 106 Basslinien aus Trance-Packs (nur Statistik) hat eine von sechzehn sieben Rhythmen, 57 %
  sind `.xxx`, jede sechste Bewegung ist eine Oktave. Jetzt zieht jeder Track aus Varianten von Rolling, Gallop und Offbeat,
  gibt einzelnen Tönen Oktave oder Quinte, schließt jeden vierten Takt mit einer Wendung und führt zum Grundton des nächsten
  Akkords. Danach: fünf bis sechs Rhythmen, `.xxx` 44 bis 50 %, Oktaven 16 bis 25 %. Acid behält den schlichten Offbeat, die
  303 ist dort die Linie.

  **Jeder Track hat sein eigenes Schlagzeug (24.12.2026, `drawDrumKit`, Composer.cpp).** Congas, Tamburin, Ride, Shaker und
  offene Hi-Hat spielten in jedem Stück dasselbe, die geschlossene Hi-Hat eines von zwei Mustern, die Tom-Spur nie. In 50
  Trance-Kits (MIDI, nur Statistik) sind Kick und Clap immer gleich, aber von sechzehn haben 14,6 eine eigene geschlossene
  Hi-Hat, 13,3 eine eigene Percussion und 8,5 eine eigene offene; in 30 bis 44 % weicht der letzte von vier Takten ab.
  Jetzt zieht der Track jede Spur als Zelle aus einem Viertel-, halben oder ganzen Takt, mit einer Wendung in jedem vierten
  Takt, die Congas in zwei bis drei Tonhöhen, dazu leise Claps vor jedem achten Taktwechsel und Tom-Läufe in die Grooves.
  Danach auf sechzehn: 12 bis 14 geschlossene Hi-Hats, jede Conga anders, 4 offene. Kick, Clap und der Offbeat bleiben. Feste
  Prüfung für Bass, Schlagzeug, Lead und Pluck: `varietycheck` (Tools/varietycheck.py) zählt je Stimme die Rhythmen, die
  zwölf Seeds untereinander haben.

  **Die Form (25.12.2026, `docs/research/Form-und-Literatur-2026-12-25.md`).** An 155 ganzen Trance-Stücken gemessen, spielte
  Parhelion zu wörtlich: ein Basstakt und eine Schleife vom ersten bis zum letzten Takt. Jetzt steht die Eröffnung meist auf
  dem Grundton (`openingEnd`), die Akkorde liegen in sieben Formen (`LoopShapeE`) und zwei Geschwindigkeiten (`m_slow`) über
  der Schleife, der Bass hat drei Formen (`secondFormBar`), der gehende Bass eigene Takte (`drawWalk`), der Lead einen zweiten
  Halbtakt, einen gehaltenen Schlusston und eine neue Antwort im letzten Drop, die 303 einen zweiten Riff. Pluck, Arp und Stab
  ziehen aus gewichteten Rhythmen (2500 Dateien, nur Häufigkeiten). Feste Prüfung: `testForm` und `formcheck`.

  **Die Wege in den Drop (25.12.2026, nach Iler 2011).** Bis dahin führte jeder Aufbau mit demselben Snare-Wirbel in den Drop.
  Jetzt zieht jeder Abschnitt vor einem Drop einen von fünf Wegen (`ApproachE`, Gewichte je Stil in `m_approaches`, eigener
  Strom "WAYS"): Wirbel, Wirbel mit rollender Kick, Sweep ohne Schlagzeug, kreisendes Riff, falsche Ankunft (nur nach einem
  Breakdown). Bei der rollenden Kick dauert die Stille vor dem Drop höchstens zwei Schläge, sonst fiele ihr letzter Takt weg.
  `parh_render --plan` nennt die Wege ("into the drops"), `testForm` prüft, dass jeder vorkommt und spielt, was er heißt.

  **Die Antwort der Schleife und das Stichwort (26.12.2026, nach Agres u. a. 2017 und Smith 2021).** Ab dem Hauptdrop bekam jeder
  zweite Durchgang der Schleife höchstens einen anderen Akkord. Jetzt hat in einem Teil der Tracks (`m_answer`, eigener Strom
  "ANSW") die zweite Hälfte eigene Akkorde: BCDB, EFAB oder EFGH (`AnswerE`). Und in der Hälfte der längeren Pausen vor einem
  Drop spielt der Lead allein zwei oder drei Stufen in seinen ersten Ton hinein (`writeCue`, `NoteEvent::m_voice` 2). Die
  Grundtöne sind gleichmäßiger verteilt (Faraldo u. a. 2016). Einzelheiten im Forschungsdokument, Prüfungen in `testComposer`
  und `testHarmony`.

  **Das E-Piano (26.12.2026).** Deep spielte das Piano nie. Jetzt sind Rhodes und Wurlitzer zwei weitere Instrumente des
  Piano-Moduls (`piano.instrument`, `EPiano.h` aus Skybreak, geteilte Datei), mit eigenem Regler für Bark, Glocke, Nachklang,
  Tremolo, Ton und Verzerrung; Streifen, Stem, Sends und Tasten sind die des Pianos. Acht Presetgruppen (512 Klänge), die der
  Komponist nur für das E-Piano zieht (`m_roles` der Bank: Bit 0 akustisch, Bit 1 elektrisch), das akustische Piano zieht wie
  bisher. `writeElectricPiano` schreibt es mit den Anteilen 0,5 in Deep und 0,2 in Progressive (gezählt: 9 und 4 von je 24 Tracks): gehalten oder
  gebrochen in Break und Breakdown, kurz und neben dem Schlag in jeder zweiten Gruppe von sechzehn Takten der Grooves und
  Drops, wo kein Stab spielt; nur Akkordtöne, als Begleitung markiert. Der Leveler stellt es zum Stab, nicht zum Lead.
  Prüfung: `testElectricPiano`.

*Mehr Klänge:* Die Gruppen werden nach dem Quadrat ihres Gewichts gezogen (vorher der dritten Potenz), die Helligkeit
breiter, und Acid hat für Lead, Pad und Pluck mehr Gruppen zur Wahl.

*Tests:* `testMelody` (Akkordtöne, gehaltene Noten, die Hook kehrt wieder), `testComposer` (Filterkurven, Riff),
`testVoiceTuning` (Mitte zweier Oszillatoren, FM-Teiltöne). Der Klangvergleich ist neu aufgenommen: die Mischung bleibt
in allen fünf Fällen innerhalb von 0,5 LU, einzelne Stimmen verschieben sich um bis zu 3,7 LU, weil andere Klänge gezogen
werden (in Progressive ein Crash statt des Wash Ride).

## 0. Kurzfassung

Ein Instrument, das aus einem Seed, einem Stilprofil und einer Set-Dramaturgie Trance komponiert und in Echtzeit
synthetisiert: fünf Stilprofile nach Dok. 2 (Dream House, Acid, Progressive, Cinematic/Uplifting, Deep/Ambient), zwischen
denen interpoliert wird, einzelne Tracks von 5 bis 10 Minuten und ganze DJ-Sets. Standalone und VST3 für Windows (JUCE),
nativ auf der Quest 2, MIDI-Export aller Stimmen und Automationen, Stems, DJ-Loops, Cue-Marken, Offline-Render als
Determinismus-Orakel.

Die drei Entscheidungen, die alles andere bestimmen:

1. **Trance ist ein Energie-Drehbuch, also kommt die Form zuerst** (Dok. 1: "Wer das automatisiert generieren will, muss
   dieses Drehbuch modellieren, nicht nur den Sound"). Phosphene schreibt Motive in Sektionen, Totality nimmt Loops weg;
   Parhelion **schichtet**. Ein Planer schreibt je Track drei Dinge in die Partitur, bevor eine Note entsteht: den
   **Sektionsplan** (Grammatik über Intro, Groove, Break, Breakdown, Build, Drop, Outro mit Längen aus {8, 16, 32, 64}),
   die **Layer-Matrix** (Element × 8-Takt-Block → aus, gefiltert, an) und die **Energiekurve** (0 bis 10 je 8-Takt-Block).
   Alle 8 Takte tritt ein Element hinzu oder verschwindet; der Breakdown ist kein Füllmaterial, sondern ein Mini-Song mit
   eigener Dramaturgie (Intro, Tease, volle Melodie, Rebuild); der letzte Takt vor dem Drop ist leer. Die Constraints
   von Dok. 6 sind harte Regeln des Planers, und was hörbar sein muss (Breakdown 4 bis 8 LU unter dem Drop), wird auf dem
   Audio gemessen, nicht nur geplant.
2. **Die Melodie ist die Identität eines Tracks** (anders als in Totality). Die Harmonik ist bewusst arm (drei
   Kernprogressionen, Dok. 4); was einen Track ausmacht, ist sein Motiv aus 2 bis 4 Takten, das im Breakdown angeteast,
   dann voll gespielt und im Drop in voller Oktavverdopplung wiederkommt, nie im Drop neu eingeführt. Regeln zuerst (die
   Leadregeln von Dok. 4, Phosphenes Phrasenbau A A' B A''), gelernte Statistik als zweite Stufe: Anders als Dok. 9 annimmt
   ("ein Trance-spezifisches MIDI-Korpus existiert nicht öffentlich"), liegt lokal eines vor (2.9): 1358 rollenbeschriftete
   Loops der EMP-Packs und 5452 Fan-Transkriptionen. Die Transkriptionen bekannter Tracks liefern nur Aggregate und sind
   die Referenz der Memorisierungsprüfung, damit kein bekanntes Motiv aus dem Generator kommt.
3. **Sidechain und Tiefband sind fest verdrahtet** (Dok. 7: "Trance-Mixing ist zu 80 % Low-End-Politik und Sidechain").
   Ein Ghost-Kick-Trigger auf allen Vierteln steuert je Bus eine parametrische Duck-Kurve (Tiefe, Attack, Hold, Release),
   auch im Breakdown ohne Kick, dort mit automatisierter Tiefe. Das ist genau Phosphenes und Totalitys ereignisgesteuerter
   `Ducker`. Die Frequenz-Pockets (Kick 45 bis 65 Hz, Sub 35 bis 100, Mid-Bass 80 bis 400, alles andere ab 150 bis 250 Hz,
   Hall-Returns ab 250 bis 300 Hz) sind die feste Kette jedes Kanalzugs; die Kick wird auf die Tonart gestimmt.

Reihenfolge der Arbeit: zuerst ein Loop, der **pumpt** (Kick, Offbeat-Bass mit Sub, Ghost-Kick-Duck, Hats, ein
Supersaw-Akkord mit Trance-Gate), dann der Planer mit Layer-Matrix und Energiekurve bis zu einem ganzen Track aus Kick,
Bass, Pad und Pluck, dann die Melodie, dann die Stimmen der Sub-Genres (303, Piano, Streicher und Chor), dann Set, GUI
und Quest (Abschnitt 14).

## 1. Ziel, Rahmen, Nicht-Ziele

**Ziel.** Auf Knopfdruck ein Track oder Set, das ein Kenner als stilistisch glaubwürdig hört: ein Breakdown, der
berührt, ein Drop, der auflöst, ein Motiv, das man nachsingen kann, ein Low-End, das auf einer Anlage trägt, und Intro
und Outro im 32-Takt-Raster, die ein DJ mischen kann. Jede Einheit (Form, Harmonie, Motiv, Sektion, Stimme, Klang) einzeln
sperrbar und neu würfelbar; alles reproduzierbar aus Seed, Profil und Sperren.

**Rahmen** (wie bei den Geschwistern).
- Plattformen: Windows x64 (AVX2), Quest 2 (arm64, NEON). Linux als Nebenprodukt des frameworkfreien Kerns.
- Sample-Rate 44,1/48/96 kHz, Blöcke 1 bis 2048; Quest 48 kHz, 256er Blöcke (Oboe).
- Kern ohne Framework, C++20, keine Allokation im Audio-Thread, kein Fast-Math; der Offline-Render ist das Orakel;
  Blockgrößen 1, 37 und 512 bitgleich; ein Takt allein gerendert gleich demselben Takt in der Folge.

**Nicht-Ziele** (Abschnitt 16).
- Kein Klon einzelner Künstler oder Tracks. Profile tragen beschreibende Namen; Künstler und Tracks stehen nur in der
  Dokumentation als Hörreferenz. Kein generiertes Motiv darf einem transkribierten bekannten Motiv gleichen (6.6).
- Kein Psytrance (das ist Phosphene), kein Hard Trance über 145 BPM, keine Vocals mit Text. Chor als Vokalfläche ("aah",
  "ooh") gehört zu Cinematic dazu.
- **Keine neuronale Audio-Erzeugung**, auch nicht als spätere Offline-Stufe (Dok. 8, Paradigma B; Entscheidung 16.1):
  über Stunden weder steuerbar noch deterministisch, auf der Quest nicht lauffähig. Dok. 10 empfiehlt sie für Pads,
  Orchester, Atmosphären und FX; Parhelion synthetisiert all das selbst.
- **Keine Samples**, wie bei Phosphene und Totality: auch das Piano von Dream House, Streicher, Chor, Brass und Pauke
  entstehen synthetisch (5.8, 5.9; Entscheidung 16.1).
- Kein Cloud-Modell in der Echtzeitschleife.

## 2. Was Trance ausmacht (die musikalische Spezifikation)

Das Recherchedokument ist die Spezifikation. Dieser Abschnitt fasst zusammen, was der Generator daraus macht; für Belege
verweist er auf Dok. Die Produktionszahlen des Dokuments (Sidechain-Tiefen, Hüllkurven, LUFS) stammen nach dessen eigener
Quellenangabe aus Produzenten-Tutorials, "Praxis-Konventionen, keine gemessenen Korpuswerte" (Dok., Quellen): sie sind
Startwerte und werden an Referenzen gemessen (13.4).

### 2.1 Fünf Sub-Genres (Dok. 2, 10)

| Profil | Tempo | Harmonischer Rhythmus | Lead | Bass | Breakdown-Anteil | Hall Break/Drop | SC-Tiefe Bass | Lautheit | Hörreferenz |
|---|---|---|---|---|---|---|---|---|---|
| **Dream House** | 128 bis 135 | 1 Akkord/Takt | Piano plus Pad-Oktave | Offbeat-Achtel | 30 bis 40 % | 3 s / 1,2 s | 8 dB | −8 LUFS | Robert Miles *Children*, *Fable*; Zhi-Vago; Dreamland |
| **Acid** | 135 bis 145 | statisch, Wechsel alle 16 Takte | TB-303, geschichtet | 303-Sequenz | 10 bis 20 % | 1,5 s / 0,8 s | 6 dB | −7 LUFS | Hardfloor *Acperience 1*, *Lost in the Silver Box*; Union Jack; Emmanuel Top; Jam & Spoon |
| **Progressive** | 124 bis 132 | 1 Akkord/2 bis 4 Takte | Pluck/Arp, dezenter Lead | synkopiert, Achtel | 20 bis 30 % | 2,5 s / 1,2 s | 8 dB | −8 LUFS | Sasha *Xpander*, BT, Markus Schulz, L.S.G. |
| **Cinematic/Uplifting** | 136 bis 142 | 1 Akkord/Takt, Kadenzen | Supersaw plus Streicher/Chor | Offbeat oder rolling 16tel | 40 bis 50 % | 6 s / 1,5 s | 10 dB | −8 LUFS | Andy Blueman *Time to Rest*, *Florescence*; Sasha *Xpander* (orchestral); Hybrid *Wide Angle* |
| **Deep/Ambient** | 90 bis 120 (auch ohne Beat) | 1 Akkord/2 bis 4 Takte, Drone | Pad, langsames Arpeggio | lang, Sub-Drone | 60 bis 100 % | 8 bis 12 s / – | 3 dB | −11 LUFS | Chicane *Offshore*, *Saltwater*; Delerium *Silence* (Chillout); Energy 52 *Café del Mar* (Ambient-Mix) |

Alle Zahlen [Q] aus Dok. 2, 3 und 10 (dort als Praxiswerte), zu kalibrieren. Dok. 2 hält fest, dass Dream House, Acid und
Progressive historisch belegte Stile sind, Cinematic und Deep/Ambient dagegen eher Playlist-Etiketten; die Grenzen sind
fließend. Der Generator bildet sie deshalb, wie Dok. 1 vorschlägt, als **Presets über einer gemeinsamen
Trance-Grammatik** ab: ein Profil ist ein Vektor von Gewichten und Bereichen (6.7), zwischen denen interpoliert wird.

### 2.2 Was sie verbindet und was sie trennt

**Verbindet** (Dok. 2): Moll-Tonalität, 4/4, 8-Takt-Phrasen, ein Arpeggio- oder Pluck-Layer als Motor, langsam modulierte
Pads, ein Spannungsbogen über Filteröffnung und Layerzahl statt über Harmoniewechsel.

**Trennt** (Dok. 2), fast vollständig in sechs Parametern: Tempo, Drum-Dichte, Lead-Archetyp, Breakdown-Anteil, Hall- und
Delay-Länge, Klangpalette (elektronisch, orchestral, organisch). Diese sechs sind die Hauptachsen der Profile und
erscheinen als Regler im Style-Tab.

**Abgrenzung zu Phosphene** (Psytrance, das nächste Geschwister): Psytrance rollt mit 16teln K-B-B-B bei 138 bis 150 BPM,
steht auf phrygischen und doppelt-harmonischen Farben und lebt von psychedelischen Effekten; Trance hat den Offbeat-Bass,
natürliches Moll, den emotionalen Breakdown mit Melodie und das Pumpen des Sidechains. Beide teilen den Supersaw und die
303, deshalb wandern viele Module aus Phosphene fast unverändert herüber (Abschnitt 4).

### 2.3 Tempo und Raster (Dok. 3)

- 16 Steps je Takt; bei 138 BPM Viertel 435 ms, 16tel 109 ms, Takt 1,739 s [A].
- Global 90 bis 145 BPM; Profilbereiche in 2.1. Deep/Ambient kennt eine Variante ohne Beat (dann ist das Tempo nur das
  Raster der Phrasen und der Delays).
- **Gerade quantisiert, kein Swing**: Humanisierung nur über Velocity und Akzent, nie über Timing (Dok. 3). Das ist eine
  harte Regel und der Unterschied zu Totality, dessen Rack Swing und Mikro-Timing hat. Am 28.12.2026 geprüft [M]: Von 133
  transkribierten Stücken ab 129 BPM swingen zwei, von 27 langsameren vier House-Stücke, von 50 Hat-Figuren aus
  Trance-Kits drei.
- Alle Sektionslängen Vielfache von 8, meist 16 oder 32 Takte; Sektionswechsel auf 16- oder 32-Takt-Linien (Dok. 6).

### 2.4 Der Groove (Dok. 3)

Ein festes Raster: Kick auf jeder Zählzeit, Bass dazwischen, Hats auf den Offbeats; die Variation liegt in Dichte und
Klang, nicht im Pattern. Deshalb braucht Parhelion kein Pattern-Rack wie Totality, sondern je Lane ein kleines Vokabular
von Mustern mit Wahrscheinlichkeiten und die Regeln, wann sie wechseln.

| Element | Muster (Dok. 3) | Anmerkung |
|---|---|---|
| Kick | Viertel | fehlt in Breakdown, Mini-Break (1 Takt) und im leeren Takt vor dem Drop |
| Bass | Offbeat-Achtel ("dun-dun-dun"), rolling 16tel-Offbeat (K-B-B-B), Gallop (Achtel plus zwei 16tel), sustained/walking mit Synkopen auf "und" von 2 und 4, 303-Sequenz | zwei bis drei Linien parallel: Sinus-Sub, Mid-Bass mit Charakter, gelegentlich eine Achtellinie eine Oktave höher |
| Closed Hat | 16tel oder Achtel mit Akzentmuster | Akzent einen Schlag lang, je Stück eigene Pegel [M, 28.12.2026] |
| Open Hat | Offbeat-Achtel (das "tsss") | |
| Clap/Snare | 2 und 4 | |
| Ride | Achtel oder Viertel im Drop | |
| Percussion | Shaker, Conga, Tambourine als Loops | alle 8 Takte hinzu oder weg; Figuren einen, zwei oder vier Takte lang, nie ungerade [M, 28.12.2026] |
| Übergänge | Snare-Roll, der sich von Vierteln über Achtel und 16tel zu 32teln verdichtet; Crash auf Takt 1 jeder 8er- oder 16er-Phrase; Reverse-Cymbal in den letzten ein bis zwei Takten vor einem Wechsel; ein bis zwei Zählzeiten Stille unmittelbar vor dem Drop | |

Je Profil (Dok. 3, Tabelle): Deep/Ambient weiche Kick, oft nur Sub, Shaker statt Hats; Progressive runde Kick, groovige
Synkopen, Percussion-Layer; Dream House trockene, kurze Kick, simpler Offbeat, Offbeat-Open-Hat; Cinematic/Uplifting
harte, gelayerte Kick, 16tel-Hats, Ride im Drop; Acid 909-Kick, 909-Hats, 303 als Bass.

### 2.5 Harmonik und Melodik (Dok. 4)

**Tonart.** Moll dominiert: 84,8 % von 604 Beatport-EDM-Tracks, häufigste Tonart F-Moll [Q] (Knees et al., ISMIR 2015).
Grundtöne zwischen D und A, damit Bass und Kick im gleichen Fenster liegen; A-Moll und F-Moll als Arbeitspferde (Dok. 4).
Harmonisch Moll punktuell: die übermäßige Sekunde zwischen b6 und 7 als "Trance-Intervall". Keine Modulation vor dem
zweiten Breakdown; in Cinematic danach häufig eine kleine Terz aufwärts ("Epic"-Effekt).

**Die Kernprogressionen** (in A-Moll, Dok. 4):

| Progression | Akkorde | Charakter | Einsatz |
|---|---|---|---|
| i–VI–III–VII | Am–F–C–G | Uplifting-Standard, offen, aufsteigend | Breakdown mit Melodie, Drop |
| i–VII–VI–VII | Am–G–F–G | kreisend, hypnotisch | Intro-Groove, Progressive, Acid |
| VI–VII–i (−i/−VII) | F–G–Am | kadenzartig, "lift" | letzte 8 Takte vor dem Drop, Dream House |
| i–iv–VI–VII | Am–Dm–F–G | melancholischer | Piano-Themen, Dream House, Deep |
| i–VI–VII–v | Am–F–G–Em | mehr Spannung durch Moll-Dominante | Cinematic |
| i–i–VI–VI | Am–Am–F–F | zwei Takte je Akkord, weit | Uplifting, Progressive, Deep |
| i–i–VI–VII | Am–Am–F–G | derselbe Gang, am Ende hinauf | Uplifting, Dream House |
| i–v–VI–iv | Am–Em–F–Dm | Moll-Dominante früh | Progressive, Deep |
| i–III–VII–VI | Am–C–G–F | offen, dann hinab | Uplifting, Dream House |
| VI–VII–i–III | F–G–Am–C | beginnt fern der Tonika | Uplifting, Cinematic |
| i–VII–iv–VI | Am–G–Dm–F | fällt | Deep, Progressive |
| iv–VI–i–VII | Dm–F–Am–G | die Tonika erst im dritten Takt | Dream House, Cinematic |

Die letzten sieben seit 24.12.2026: in 442 von 900 Trance-Stücken (MIDI, nur Statistik) ließ sich die Schleife lesen; am
häufigsten stehen Akkorde dort zwei Takte, die häufigsten Schritte sind i–VI, VI–i, III–i, i–III und i–v. Vorher spielten neun
von sechzehn Tracks in Uplifting und Dream House dieselbe Schleife i–VI–III–VII.

**Satz.** Die Progression liegt als Pad und/oder rhythmischer Pluck ("Chord Stab"); die Basslinie folgt den Grundtönen und
signalisiert den Wechsel, während das Pad fast statisch "schwebt". Voicing-Regeln: Pads ab etwa 200 Hz (A3 als tiefste
Padnote in A-Moll; seit 26.12.2026 überholt, siehe unten), tiefste Stimme Terz oder Quinte, nie der Grundton (der gehört dem Bass); die None eine Oktave höher;
sus2, sus4 und Power-Chords als Zwischenfarben; offene Lagen für Pads, enge für Plucks; im Build der bVII über die letzten
zwei Takte gehalten, Auflösung nach i auf Zählzeit 1 des Drops.

**Die Lage der Pads (26.12.2026).** Die 200 Hz sind eine Tutorial-Regel, kein Messwert (Dok., Hinweis zur Quellenlage). Dem
Nutzer kamen die Pads "sehr, sehr hoch" vor, und die Messung gab ihm recht: im Mittel E4 (nach Zeit gewichtet), dagegen 747
Pad-Dateien der Trance-MIDI-Pakete im Mittel B3 (Quartile G#3 bis D4) und 96 Akkordspuren mit GM-Padklang bei A#3 (G3 bis
C#4). Die Pads liegen seitdem eine Oktave tiefer (`PadFloor` E2, `pad.hp_floor` 100 statt 200 Hz), Streicher und Chor
bleiben ab E3. Nach den Noten ist das etwa so weit unter den Vorlagen, wie es vorher darüber war; der Klang spricht für die
ganze Oktave. Anteil der Tiefmitten (150 bis 400 Hz) und der Mitten (400 bis 2000 Hz), je zwei Stücke zu fünf Minuten:

| Stil | Tiefmitten vorher | nachher | Aufnahmen (Median) | Mitten vorher | nachher | Aufnahmen (Median) |
|---|---|---|---|---|---|---|
| Uplifting | 0,109 / 0,103 | 0,125 / 0,122 | 0,139 | 0,196 / 0,181 | 0,153 / 0,162 | 0,166 |
| Progressive | 0,120 / 0,154 | 0,156 / 0,204 | 0,122 | 0,158 / 0,188 | 0,130 / 0,135 | 0,104 |
| Dream House | 0,121 / 0,121 | 0,160 / 0,138 | 0,177 | 0,190 / 0,129 | 0,143 / 0,105 | 0,098 |
| Deep | 0,165 / 0,108 | 0,176 / 0,185 | 0,267 | 0,232 / 0,253 | 0,201 / 0,213 | 0,126 |

**Weite Griffe (29.12.2026).** Eine Oktave tiefer, aber weiter in enger Lage, standen die Pads in zwei Dritteln der Zeit mit
einer Terz zwischen C3 und E3 da: das schwebt nur noch. In 191 Trance-Arrangements (MIDI, nur Statistik) sind es 5 %
(unter C3 15 %), der Griff ist dort 20 Halbtöne weit statt 12. `voicePad` sucht seitdem unter allen offenen Lagen um G3 (`PadCentre`): unten Grundton oder
Quinte, die Terz als Sexte oder Dezime darüber, 15 bis 24 Halbtöne, kleinste Bewegung, und es kennt den Ton, der darunter
klingt (Bass oder eigener tiefer Grundton). Die Regel "nie der Grundton" oben gilt damit nicht mehr. Streicher und Chor
ebenso um D4 (`OrchestraCentre`); die linke Hand des Klaviers spielt die beiden Mittelstimmen des Pads. Je 4 Stücke:

| Stil | Terz unter C3 | Terz C3 bis E3 | Töne in C3 bis B3 | Weite |
|---|---|---|---|---|
| Uplifting | 29 → 0 % | 70 → 2 % | 2,8 → 1,5 | 12 → 19,8 |
| Progressive | 47 → 0 % | 78 → 1 % | 2,5 → 1,3 | 12 → 19,5 |
| Dream House | 38 → 0 % | 67 → 1 % | 2,7 → 1,4 | 12 → 19,8 |
| Acid | 80 → 0 % | 64 → 1 % | 2,5 → 1,5 | 12 → 20,5 |
| Deep | 43 → 0 % | 73 → 1 % | 2,6 → 1,3 | 12 → 19,8 |
| Vorlagen | 15 % | 5 % | 1,0 | 20,2 |

**Wieder tiefer (30.12.2026).** Die weiten Griffe hatten die Pads um zwei bis drei Halbtöne gehoben (Mittel F3 bis F#3, die
oberste Stimme E4), die Bögen den Pluck in Progressive und Deep um zwei bis drei und die Gegenstimme in Uplifting um drei. Und
zwei Stimmen waren am 27.12. oben geblieben: der Pluck (Grundton ab C4) und in Dream House die Antwort auf das Klavier (ab G5).
Jetzt `PadCentre` C#3 mit `PadLowest` E2 und mehr Gewicht auf der Lage, `PluckLowest` E3 wie der Arp, die Gegenstimme überall
ab G4, ihre eigene Phrase von D4 bis F#5. Geschriebene Mittel (Median über 8 Stücke, dahinter das höchste):

| Stimme | Stil | 1.5.0 | 29.12. | jetzt |
|---|---|---|---|---|
| Pad | Uplifting | D#3 (G3) | F#3 (G#3) | E3 (F3) |
| Pad | Progressive | E3 (F#3) | F3 (G3) | D#3 (F#3) |
| Pad | Dream House | D#3 (G3) | F#3 (G#3) | E3 (F3) |
| Pad | Acid | D3 (E3) | F3 (G3) | E3 (G3) |
| Pad | Deep | D#3 (F#3) | F#3 (G#3) | D#3 (F3) |
| Pluck | Uplifting | C#5 (F5) | D5 (F5) | G4 (A#4) |
| Pluck | Progressive | G4 (D5) | A#4 (D5) | C4 (F4) |
| Gegenstimme | Uplifting | B4 (D5) | D5 (E5) | C5 (C5) |
| Gegenstimme | Dream House | C#6 (D6) | C#6 (D6) | B4 (C5) |

Reibungen, tiefe Terzen und der Bass im Akkord bleiben, wie sie waren (harmonycheck, alle fünf Stile); in C3 bis B3 klingen
1,9 bis 2,0 Töne zugleich (1,4 bis 1,6; Grenze 2,4).

**Lead, Arp und Gegenstimme (27.12.2026).** Auf Wunsch des Nutzers eine Oktave tiefer (`LeadLowest`, `ArpLowest` in
`compose/Melody.h`): der Lead im Mittel C#4 statt C#5 bis D#5, der Arp E4 statt E5; die Gegenstimme folgt dem Lead eine
Oktave darüber, das Klavier bleibt. In 1491 Trance-Transkriptionen liegen 666 Lead-Spuren bei D#4 (F3 bis A4), schnelle
einstimmige Linien über dem Bass (Auszug von 400 Dateien) bei D#4 (G#3 bis A4). Hochpässe: Lead 125 statt 250 Hz, Arp 150
statt 300, Gegenstimme 200 statt 400.

**Rhythmisierte Akkorde.** Kurze Noten in einem 8- oder 16-Step-Muster, das sich wiederholt, vorhersehbare Intervalle mit
ein bis zwei Überraschungsnoten; der Pluck spielt oft nur Grundton und Quinte oder gebrochene Dreiklänge.

**Arpeggios.** 16tel (up, up-down, random) über den Akkordtönen plus Oktave, oft mit Gate-Muster; in Deep/Ambient
langsamer (Achtel, Triolen) und in Hall gebadet, eher Textur.

**Lead.** Zwei bis drei Oktaven gleichzeitig (Supersaw plus Oktave); Motiv von 2 bis 4 Takten, in 8-Takt-Phrasen mit
Variation der letzten zwei Takte wiederholt; Tonvorrat Moll-pentatonisch oder äolisch; große Intervalle (Sexte, Oktave) an
Phrasenanfängen, stufenweise Abwärtsbewegung zum Phrasenende. Dream-House-Piano-Themen folgen demselben Bauplan, legato,
mit Sustain-Pedal und weniger Oktavverdopplung.

**Je Profil** (Dok. 4): Dream House i–VI–VII oder i–iv–VI–VII, ein Akkord je Takt, das Piano trägt; Acid ein Akkord über
16 bis 32 Takte, die "Harmonik" ist die 303-Sequenz, chromatisch oder mit Slides durch Nicht-Skalentöne, Wechsel um Quarte
oder Quinte alle 16 Takte; Progressive zwei Akkorde über 8 Takte, Dorisch kommt vor; Cinematic klassische Kadenzen
(i–VI–III–VII plus V7 aus harmonisch Moll im Breakdown), Streicher-Kontrapunkt, Chor-Stimmführung, die Terz-Modulation;
Deep/Ambient add9- und maj7-Voicings, ein Akkord je 2 bis 4 Takte, oft ohne klare Kadenz, Drones auf i.

**Übernommen aus Phosphene** (Vorschlag 16.2): die Regel des Nutzers vom 25.09.2026 "keine kleine None in der Fläche" (kein
gehaltener Pad- oder Drone-Ton einen Halbton über dem Bassgrundton oder dem eigenen Akkordgrundton, kein gehaltener
Leitton unter der Tonika), der Bass als Orgelpunkt im Acid-Profil, die Registerwache zwischen Lead, Counter, Stab und Arp.

### 2.6 Klang: acht Archetypen (Dok. 5)

Jeder Archetyp ist eine bekannte Syntheserezeptur, die sich als Preset in einem eigenen Synth abbilden lässt; je Archetyp
tragen wenige Regler die Varianz (Dok. 5, letzter Absatz), alles andere ist fest. Diese Regler sind die "Klangknöpfe", die
der Komponist je Track zieht; die übrigen Parameter kommen aus den Presets (1024 je Synth in 16 Gruppen, wie die
Geschwister).

| Archetyp | Rezeptur (Dok. 5) | Freie Regler |
|---|---|---|
| **Kick** | gelayert: Sub-Sinus-Sweep 150 → 50 Hz in ~30 ms, Body 100 bis 180 Hz (909-artig), Click 2 bis 5 kHz; ~2:1 Kompression, langsamer Attack; auf die Tonart gestimmt, Kick- und Bassgrundton nie einen Halbton auseinander | Tuning, Body, Click, Decay |
| **Sub** | monophoner Sinus, Hochpass ~35 Hz, Tiefpass 100 bis 120 Hz | Pegel |
| **Mid-Bass** | Sägezahn (oder Säge plus Rechteck), 24-dB-Tiefpass mit kurzer Filterhüllkurve, kein Unison, mono, leichte Sättigung; 100 bis 400 Hz; Progressive und Deep: längere Decays, Reese-artige Detune-Bässe, gefilterte Rechtecke | Decay, Cutoff, Sättigung |
| **Supersaw-Lead** | Osc A: 7 Sägen, Detune ~0,25 bis 0,30 (Serum-Skala), Blend ~0,8; Osc B: 3 Stimmen, Detune ~0,15, eine Oktave tiefer; optional Sub-Saw −12 ohne Unison; Sättigung nach der Unison-Summe; 2 bis 4 dB Dip bei 200 bis 400 Hz; Hochpass, bis der Lead solo dünn klingt; Detune über 0,4 lässt das Fundament im Mix verschwinden | Stimmen, Detune, Oktav-Blend, Cutoff, Hallgröße |
| **Pluck** | Säge plus Rechteck oder Dreieck, Amp 0 ms Attack, 200 bis 300 ms Decay, kein Sustain, 150 bis 250 ms Release; Filterhüllkurve öffnet kurz; Body-Layer (mittig, leicht verstimmt) plus Top-Layer (hell, breit); Ping-Pong-Delay punktiertes 16tel oder Achtel, 20 bis 30 % Feedback, 15 bis 25 % Wet; kurzer Stereo-Hall 0,8 bis 1,2 s, Pre-Delay 20 bis 40 ms | Decay, Filter-Env-Menge, Delay-Teilung |
| **Pad, Streicher** | mehrere verstimmte Sägen oder Wavetables, Attack 0,5 bis 2 s, Tiefpass öffnet per Automation über den Breakdown, Chorus/Ensemble, langer Hall; Cinematic: Streicher; Deep: granular, langsame LFOs auf Filter und Pan; im Drop 3 bis 5 dB Sidechain, nie mehr | Attack, Cutoff-Start, Cutoff-Ziel, LFO-Rate |
| **Trance-Gate** | Step-Sequencer auf der Lautstärke eines gehaltenen Pads, 16 Steps, Achtel- oder 16tel-Muster wie x.xx.x.xx.x.x.x.; Attack und Release des Gates bestimmen die Härte | Muster, Härte |
| **TB-303** | monophon, Säge oder Rechteck, 18-dB-Diodenleiter mit Resonanz, eine Decay-Hüllkurve für Amp und Filter, 16-Step-Sequenzer mit Accent und Slide; Verzerrung (DS-1-artig); geschichtet (Sub-303 ohne Resonanz, Lead-303 mit Slides, FX-303 mit Selbstoszillation); vier Automationskurven (Cutoff, Resonanz, Env-Mod, Decay), die über 16 bis 64 Takte steigen und an Phrasengrenzen zurückspringen | Cutoff, Resonanz, Env-Mod, Decay, Accent, Verzerrung |
| **Dream-House-Piano** | leicht dumpfes Piano (kein moderner Konzertflügel, Kurzweil K2000), Achtel- oder punktiertes Delay mit 25 bis 35 % Feedback, Hall 2 bis 4 s, oft ein Oktav-Layer aus Synth-Pad; legato mit Sustain-Pedal; die Kick darunter trocken und kurz | Helligkeit, Delay, Hall |
| **FX** | White-Noise-Riser (Hochpass-Sweep über 8 bis 16 Takte), Downlifter nach dem Drop, Reverse-Crash, Impact auf Zählzeit 1, gefilterte Delay-Throws auf der letzten Note vor dem Breakdown, Sub-Drop vor dem Drop; Cinematic: Braams, Pauken, Chor-Swells; Deep: Field Recordings, Vinyl-Rauschen, granulare Texturen | Länge, Farbe |

### 2.7 Form (Dok. 6)

**Referenz-Arrangement Uplifting/Cinematic** (Dok. 6, konsolidiert aus Myloops), 138 BPM:

| Takte | Sektion | Länge | Was passiert | Energie |
|---|---|---|---|---|
| 1–64 | DJ-Intro | 64 | Kick allein, ab 9 Hats, ab 17 Bass, ab 25 Open Hat, ab 33 Percussion, ab 49 gefilterter Pluck/Stab (hochpassgefiltert); keine Melodie | 2 → 4 |
| 65–96 | Erster Groove | 32 | voller Bass, Pluck ungefiltert, Pad-Andeutung, Mini-Break bei Takt 80 (Kick raus für einen Takt) | 5 |
| 97–128 | Erster Breakdown (kurz) | 32 | Kick und Bass raus, Pad plus Melodie-Fragment, Filter öffnet; Snare-Roll 125–128 | 3 → 6 |
| 129–160 | Drop 1 | 32 | alles zurück, Lead in erster Version, Mini-Break um Takt 144 | 8 |
| 161–256 | Haupt-Breakdown | 64–96 | eigene Dramaturgie: Intro (nur Pad), Motiv-Tease, volle Melodie mit Streichern/Chor, Rebuild mit Kick-Einsatz, Snare-Roll, Riser; letzte 1 bis 2 Zählzeiten Stille | 1 → 7 |
| 257–288 (–320) | Haupt-Drop | 32–64 | Lead in voller Oktavverdopplung, Ride, Pumpen, Variation nach 16 Takten (Lead eine Oktave höher oder Gegenstimme) | 10 |
| 289–320 | Zweiter Breakdown (optional) | 16–32 | kürzer, greift das Thema auf oder bringt eine Variante | 5 |
| 321–352 | Finaler Drop | 32 | Wiederholung mit zusätzlichem Layer | 9 |
| 353–416 | Outro | 64 | Umkehrung des Intros; gefilterter Lead geistert 16 Takte nach, dann reines Rhythmusgerüst; kein Fade, kein harter Schnitt | 6 → 2 |

**Dramaturgie-Regeln als Constraints** (Dok. 6, wörtlich übernommen als harte Regeln des Planers):
1. Alle 8 Takte tritt ein Element hinzu oder verschwindet; alle 16 oder 32 Takte wechselt die Sektion.
2. Der emotionale Höhepunkt liegt im Breakdown, der physische im Drop; der Breakdown ist ein 32-Takt-Mini-Song mit Intro,
   Tease, Peak und Rebuild.
3. Lautheitsabstand Breakdown → Drop 4 bis 8 LU kurzzeitig; ist der Breakdown lauter als der Drop, ist die Energiekurve
   falsch.
4. Spannung auf drei Zeitskalen: Takt (Percussion, Rolls), Phrase (Akkordwechsel, Bass-Einsatz), Sektion (Filter-Cutoff,
   Hallgröße).
5. Der letzte Takt vor dem Drop ist leer oder fast leer, nicht laut: Kontrast schlägt Lautstärke.
6. Neue Melodien werden im Breakdown eingeführt, nie im Drop; der Drop bringt Gehörtes in voller Instrumentierung.
7. Intro und Outro enthalten keine melodische Verpflichtung; sie sind Werkzeug für den DJ.

**Varianten je Profil** (Dok. 6, Tabelle): Dream House Intro 16 bis 32 (Piano-Motiv oft schon angedeutet), Breakdown 30 bis
40 % als Piano-Solo über Pad, moderater Drop (Kick zurück, Piano bleibt Hauptstimme), 6 bis 7 min (Radio 3:30); Acid Intro
32 bis 64 Takte 909-Groove, Breakdown 10 bis 20 % als kurze Kick-Pausen statt Melodie-Break, Höhepunkte sind Filterpeaks
der 303, 6 bis 9 min; Progressive Intro 64, sehr allmählich, 20 bis 30 % in mehreren kleinen Breaks, mehrere Plateaus
statt eines Peaks, 8 bis 12 min; Cinematic Intro 32 bis 64, oft orchestraler Cold-Open ohne Beat, 40 bis 50 % Breakdown
als orchestrale Miniatur, maximaler Kontrast, 7 bis 9 min (Epic Mix 10+); Deep/Ambient fließend, oft ohne Kick-Einsatz,
60 bis 100 % Breakdown ("die Struktur ist der Breakdown"), weicher oder fehlender Drop, 5 bis 10 min.

### 2.8 Mix und Master (Dok. 7)

| Element | Bereich | Regel |
|---|---|---|
| Kick | Grundton 45 bis 65 Hz, Körper 100 bis 180, Click 2 bis 5 kHz | besitzt Downbeat und Sub-Thump; kleine Dips bei 55 und 110 Hz schaffen Platz für Bass-Obertöne |
| Sub-Bass | 35 bis 100 Hz, mono, Sinus | Hochpass ~35 Hz, Tiefpass 100 bis 120 Hz; 10 bis 12 dB Sidechain |
| Mid-Bass | 80/100 bis 250/400 Hz | Charakter und Hörbarkeit auf kleinen Lautsprechern; 6 bis 10 dB Sidechain |
| Pluck, Pad, Lead, FX | ab 150 bis 250 Hz | Hochpass auf allem, was nicht Kick oder Bass ist; Supersaw-Dip 200 bis 400 Hz; Pads ab ~200 Hz voicen |
| Hall- und Delay-Returns | ab 250 bis 300 Hz | Hochpass am Send-Eingang, sonst "nasse Decke" im Breakdown |

**Sidechain** (Dok. 7): Ghost-Kick-Trigger auf allen Vierteln, damit die Pump-Form auch im Breakdown steuerbar und für
alle Busse identisch ist; Bass 6 bis 12 dB, schnellster Attack, Release 80 bis 150 ms (bei rollenden 16teln absichtlich
"überschießend"); Pads 3 bis 5 dB, Lead-Bus 1 bis 2 dB, Hall- und Delay-Returns 3 bis 5 dB; im Breakdown die Tiefe per
Automation auf null, zwei Takte vor dem Drop wieder hoch. Die richtige Abstraktion ist eine parametrische Duck-Kurve
(Tiefe, Attack, Hold, Release-Form) je Bus: das ist der `Ducker` der Geschwister.

**Raum**: zwei parallele Hall-Sends, eine kurze Platte (1,2 bis 1,8 s, Pre-Delay ~20 ms) für Kleber, eine große Halle
(4 bis 8 s, Pre-Delay 50 bis 80 ms) für Emotion; Decay sektionsabhängig (Breakdown 2 bis 4 s, Drop 0,8 bis 1,5 s), die
Return-Pegel zwischen Sektionen automatisiert. Delays punktierte Achtel oder 16tel als Ping-Pong (Feedback 20 bis 55 %),
dazu Delay-Throws als Übergangseffekt.

**Kompression und Bus**: subtil, weil die Dynamik Breakdown/Drop Teil der Wirkung ist. Kick ~2:1, langsamer Attack; Bass
zweistufig (glätten, dann Sidechain); Drum-Bus leichter Glue; Master seriell mit ~0,5 dB GR, dann eine zweite sanfte
Stufe.

**Lautheit**: Release-Master −7 bis −9 LUFS integriert, −1,0 dBTP; Breakdown → Drop 4 bis 8 LU kurzzeitiger Abstand;
Deep/Ambient −10 bis −12 LUFS mit längeren Hallräumen (6 bis 12 s) und weniger Sidechain; Acid mehr Sättigung auf dem
Master und ein trockeneres Bild; Cinematic braucht Multiband-Kontrolle, weil Orchester und Supersaw dieselben 1 bis 4 kHz
besetzen; Dream House lässt das Piano dominieren und hält die Kick trockener und leiser als Uplifting.

### 2.9 Das lokale Korpus (gemessen 29.09.2026)

Unter `M:\Midi\VORTEX ULTIMATE TRANCE BUNDLE` liegt ein gekauftes Trance-MIDI-Bündel, das Phosphene erwähnt, aber nie
benutzt hat (Phosphenes `build_corpus.py` liest nur die drei Psy-Packs). Gelesen mit Phosphenes MIDI-Leser
(`Tools/corpus/build_corpus.py`, `read_midi_tracks`):

| Pack | Dateien | Takte (Median) | Inhalt |
|---|---|---|---|
| EMP Trance Melodies | 500 | 8 | einstimmige Leads |
| EMP Trance Chords | 200 | 8 | Akkordfolgen |
| EMP Trance Pads | 250 | 8 | Pad-Voicings |
| EMP Trance Pianos | 100 | 8 | Piano-Figuren |
| EMP Trance Basslines | 200 | 8 | Basslinien |
| EMP Trance Acid | 108 | 8 | 303-Linien |
| 5500 Trance Midi Famous Artist | 5488 (5452 lesbar) | 8 (p90 33) | Fan-Transkriptionen bekannter Tracks (nonstop2k-Stil); 28 % mit drei oder mehr Spuren, 14 % mit Drums, nur 6 % mit 64 Takten oder mehr |

Befunde [M]: Das Korpus besteht fast ganz aus 8-Takt-Loops und Hauptthemen, nicht aus ganzen Arrangements (etwa 330
Dateien mit 64 Takten oder mehr): **Patterns lernen, Form regeln**, wie bei Phosphene. Ein Krumhansl-Profil über die
Tonhöhenklassen trennt Moll nicht sauber von der parallelen Dur-Tonart (i–VI–III–VII in A-Moll hat dieselben Töne wie
vi–IV–I–V in C-Dur): es meldet 61 % Moll in den Transkriptionen und 40 bis 52 % in den EMP-Packs, häufigster Grundton
A-Moll (741 von 5452). Die richtige Messung liest die Tonart am Bassgrundton und am Schlussakkord (Phase 3). Die
5500 Transkriptionen sind Nachschriften fremder Kompositionen: sie dienen nur Aggregaten (harmonischer Rhythmus,
Akkordfolgen, Phrasenlängen, Intervallverteilungen) und als Referenz der Memorisierungsprüfung (6.6), nie als
Tonhöhenmodell (Vorschlag 16.2).

Das lokale Referenzaudio (Album-Tag "Trance Collection" unter `C:\Users\Rene\Desktop\Kandidaten\Pop - Kopie`, 35 Titel)
ist überwiegend Eurodance und Radio-Edits der Neunziger (Culture Beat, Snap!, La Bouche, Blank & Jones ...); für die fünf
Profile taugen daraus nur Robert Miles *Children* (Dream House), Kai Tracid (6 Titel, Hard Trance/Acid-Nähe) und
Resistance D. Die Referenzliste braucht deshalb Ergänzungen (13.4, Vorschlag 16.2).

### 2.10 Stand der Technik (Dok. 8, 9)

Dok. 9 ist die Übersicht und wird hier nicht wiederholt. Die Kurzfassung: Es gibt kein Paper, das Trance-Subgenres als
Zielraum eines Generators behandelt (Dok. 9, "Forschungslücke"); die Produktionsregeln stehen in Blogs und Tutorials.
Für Form und Patterns ist der regelbasierte Weg (Paradigma A) nach Dok. 8 der robusteste, weil das Genre so formelhaft
ist; Eigenfeldt und Pasquier (2013, Markov-Ketten und evolutionäre Algorithmen für EDM-Wiederholungsstruktur) sind die
direkte Vorlage des Planers. Neuronale Audio-Modelle (Stable Audio 3, ACE-Step 1.5, Magenta RealTime 2) liefern Klang
schnell, aber weder Bar-Genauigkeit noch Tonart noch Low-End sicher (Dok. 8, 10) und laufen nicht auf der Quest.

Eigener Stand, der hier zählt: Phosphene (Supersaw nach Szabo, 303 auf der Diodenleiter, Trance-Gate, Melodik mit
Constraint-Markov und Korpus, Form mit Breakdowns und Drops, Risers und Impacts, Korpus- und Trainingswerkzeuge, eigene
Transformer-Inferenz), Totality (neuestes Gerüst, Decks, DJ-Mixer und Set-Komponist, Leveler mit Balance gegen die Kick,
Rekordbox-Export, Bewertungen, Referenzmessung), Ephemeris (Schaltungsfilter, Gesten-Engine, Streichermaschine, Chor aus
Formanten, Platte, Bandecho) und Noctuary (Faltung, Granularwolke, Modenkörper, Mid/Side, spektrales Ducking).

### 2.11 Das Dokument, geprüft

| Punkt | Urteil | Was Parhelion daraus macht |
|---|---|---|
| Referenz-Arrangement "ca. 8 Minuten bei 138 BPM" (Dok. 6) | **Rechnung stimmt nicht**: 416 Takte zu 1,739 s sind 12:03 min; 8 Minuten sind 276 Takte | die Tabelle ist die Reihenfolge und das Verhältnis der Sektionen; die Längen wählt der Planer aus dem Zeitfenster des Profils (Uplifting 7 bis 9 min ≈ 240 bis 312 Takte) |
| Haupt-Breakdown 64 bis 96 Takte mit "8 Intro, 8 Tease, 8–16 Melodie, 8 Rebuild" (Dok. 6) | innere Dramaturgie summiert sich auf 32 bis 40 Takte | die vier Teile skalieren mit der Länge (je 8 oder 16); 32 bis 64 als Bereich, 96 nur im Epic-Mix |
| Dream House 128 bis 135 BPM (Dok. 2) | zu messen | *Children* liegt lokal vor und wird gemessen (13.4) |
| Supersaw-Detune "0,25 bis 0,30 (Serum-Skala)" | Skala nicht übertragbar | auf Szabos JP-8000-Kurve abbilden, die Phosphenes Supersaw schon spielt: an der Spreizung in Cent messen, nicht am Knopfwert [I] |
| "Ein Trance-spezifisches MIDI-Korpus existiert nicht öffentlich" (Dok. 10, offene Punkte) | stimmt öffentlich; lokal liegt eines vor | 2.9, 6.6 |
| Pipeline-Stufe 5: Downbeat-Tracking, Drop-Detektion, Struktur-Segmentierung (Dok. 10) | für eigene Synthese nicht nötig: die Partitur kennt jeden Downbeat | nur als Prüfung des Hörbaren: Neuheitskurve (Foote) auf dem Render gegen die geplanten Sektionsgrenzen, Kurzzeit-Lautheit Breakdown gegen Drop, Tonart auf dem Audio gegen die geplante (13.5) |
| Paradigma B/C für Pads, Orchester, FX (Dok. 8, 10) | nicht (Entscheidung 16.1) | eigene Synthese (5.7 bis 5.10) |
| Sidechain-, Hüllkurven- und LUFS-Werte | Praxiswerte aus Tutorials, laut Dok. selbst nicht gemessen | Startwerte, an Referenzen gemessen (13.4); Pump-Tiefe je Band als eigene Messgröße |

### 2.12 Stand der Technik je Baustein (Vorgabe des Nutzers, 29.09.2026)

"Wir wollen da gerne das SOTA-Modell haben, ebenso wie in allen anderen Bereichen." Jeder Klangerzeuger folgt dem besten
echtzeitfähigen Modell der Literatur, und wo ein Geschwister es schon gebaut und gemessen hat, wird es übernommen. Die
Tabelle nennt je Baustein das Modell und seine Quelle; wo Parhelion es neu baut, steht die Recherche im Abschnitt des
Erzeugers.

| Baustein | Modell | Quelle | Herkunft |
|---|---|---|---|
| Kick | geschlossene Phase, Resonator nach der 808-Schaltung, 909-Topologie | Werner, Abel und Smith, DAFx 2014; Reid 2002 | Totality |
| Supersaw | Detune-Polynom und Mix-Kurven des JP-8000, gemessen | Szabo 2010 | Phosphene |
| Oszillatoren | PolyBLEP, mipmap-Tafeln, ADAA an Nichtlinearitäten | Välimäki; Parker et al. 2016 | Phosphene, Ephemeris |
| Filter | Schaltungsmodelle (Moog, SEM, Prophet, Juno, Diode, Korg35 ...) mit Newton-Schritten | Huovilainen 2004; Zavalishin 2012; D'Angelo und Välimäki | Ephemeris |
| 303 | Diodenleiter, Accent-Sweep, Slide nach den Schaltungsanalysen | Open303-Analysen, Stinchcombe | Phosphene |
| Piano | gekoppelte modale Saiten, Stulov-Hammer, Kirchhoff-Carrier und Längsmoden, Resonanzboden aus der Plattenphysik als Parallelfilter | Pianoteq-Patent; Bank et al. 2010; Bank und Chabassier 2019; Ege et al. 2013; Russo, Ducceschi und Bilbao 2026 | neu (5.8) |
| Streicher | gestrichene Saite mit nichtlinearer Reibung, modaler Korpus | Desvages und Bilbao 2016; Smith; Serafin | neu (5.9) |
| Brass | Lippenventil plus Rohr mit Schallstück | Adachi und Sato 1996; Harrison, Bilbao et al. 2015 | neu (5.9) |
| Pauke | luftbelastete modale Membran | Rhaouti, Chaigne und Joly 1999; Papiotis und Papaioannou | neu (5.9) |
| Chor | LF-Glottisquelle, Klatt-Formanten, Ensemble | Fant et al. 1985; Klatt 1980 | Ephemeris, verbessert |
| Percussion | modale, Rausch-, Metall- und FM-Engines; 909-Metalltabelle | Werner et al. (808-Becken) | Totality |
| Hall | Platte nach Dattorro, FDN, Faltung mit erzeugten Antworten | Dattorro 1997; Jot; Välimäki et al. 2012 | Ephemeris, Noctuary |
| Kompressor, Limiter | Feed-forward nach Giannoulis, True-Peak nach BS.1770 | Giannoulis, Massberg und Reiss 2012 | Totality |
| Sidechain | ereignisgesteuert, sample-genau | eigene Arbeit (Phosphene) | Totality |
| Melodik | Constraint-Markov variabler Ordnung, später kleiner Transformer | Pachet und Roy 2011; Begleiter et al. 2004 | Phosphene |

Neuronale Klangerzeuger (DDSP, Diffusion) sind der Stand der Technik der Audio-Modelle, aber ausgeschlossen (16.1); wo sie
Parameter aus Aufnahmen schätzen helfen, dürfen sie Werkzeug der Kalibrierung sein.

## 3. Architektur

```
 Stilprofil(e) + Seed + Set-Dramaturgie + Sperren
            │
            ▼
   ┌───────────────────────────────┐  Partitur: Sektionen, Layer-Matrix,         ┌────────────────────────────────────┐
   │ Composer-Thread               │  Energiekurve, Noten je Stimme,             │ Audio-Thread                       │
   │ Set → Track → Sektion →       │  Automationskurven, Ghost-Kick, Marken,     │ Deck A │ Deck B │ (Deck C)          │
   │ 8-Takt-Block → Takt → Step    │  Cues; 16+ Takte voraus                     │  je Deck: Kick, Sub, Mid-Bass, 303,│
   │ Planer (Grammatik, Matrix,    │ ────────── lock-free Queue ──────────────▶ │  Pluck, Lead, Arp, Pad/Streicher,  │
   │ Energie), Harmonie, Melodik,  │                                             │  Piano, Chor/Orchester, Kit, FX    │
   │ Kandidaten + Prüfung          │ ◀── Position, Live-Eingriffe (Breakdown     │  → Kanalzüge (HP, Pockets, Duck,   │
   └───────────────────────────────┘     jetzt, Drop jetzt, Filter, Throw) ───── │    Gate) → Sends (Platte, Halle,   │
            │                                                                    │    Ping-Pong) → Track-Bus          │
            ▼                                                                    │ DJ-Mixer → Master (Glue, Clip, TP) │
   MIDI (SMF 1), Stems, DJ-Loops, Cue-Marken, .parhset, OSC, Rekordbox-XML      └────────────────────────────────────┘
                                                                                 Offline-Render (Orakel), Leveler
```

**Der Unterschied zu den Geschwistern.** Phosphene schreibt Motive in Sektionen einer Psy-Grammatik, Ephemeris lässt ein
Sequenzer-Rack voraus laufen, Totality ein Pattern-Rack mit Block-Operationen. Parhelion lässt einen **Planer** voraus
laufen, der für jeden Track Sektionsplan, Layer-Matrix und Energiekurve festlegt; die Stimmen schreiben ihre Noten in
diesen Rahmen, und alle Automation (Filter, Hallgröße, Sidechain-Tiefe, Return-Pegel, Register) ist eine Funktion der
Energiekurve und der Sektion. Die Partitur enthält die Layer-Matrix selbst, damit Sperren und Neuwürfeln auf der Ebene
von Sektion, Block und Stimme arbeiten und die GUI sie zeigen kann.

**Decks** wie in Totality: ein Deck ist ein vollständiges Instrument für einen Track (alle Stimmen, Kanalzüge, Sends,
Track-Bus); ein Set braucht zwei, während eines Blends beide aktiv; ein drittes für Borgen (Tease der nächsten Hookline,
6.8). Außerhalb von Blends rechnet nur ein Deck.

**Schichten im Kern (`Core/`):**
- `parh/Vec.h`, `parh/Dsp.h`, `parh/Adaa.h`, `parh/Halfband.h`, `parh/Oversample.h`: SIMD, Grundbausteine, Oversampling.
- `parh/Clock.h`, `parh/Score.h`, `parh/Params.h`, `parh/Presets.h`, `parh/Midi.h`, `parh/SetFile.h`, `parh/Cue.h`,
  `parh/Loudness.h`, `parh/Leveler.h`, `parh/Deck.h`, `parh/Engine.h`, `parh/Export.h`.
- `parh/compose/*`: Planer (Form, Layer-Matrix, Energie), Harmonie, Melodik (Lead, Counter, Arp, Pluck, Piano, Bass,
  Acid), Stilprofile, Set, Korpus, Kandidaten und Prüfung, Gesten-Engine.
- `parh/synth/*`: Kick, SubBass, Synth (Mid-Bass, 303), Poly (Supersaw, VA, FM, Wavetable), Kit, Piano, Strings, Choir,
  Brass, Sfx, Filter, Oszillatoren, Modulation.
- `parh/fx/*`: Platte, Halle (FDN, auf dem Desktop optional Faltung), Tempo-Delay (Ping-Pong), Chorus/Ensemble, Phaser,
  Granularwolke, Sättigung, Dynamik.
- `parh/mix/*`: Kanalzug, Ducker, Multiband-Ducker, Trance-Gate, Bus, Deck, Isolator, Master.

**Threads und Determinismus** wie bei den Geschwistern: Audio allokiert nie; der Komponist arbeitet in Häppchen mit der
Frist "Queue nie unter 16 Takten"; ein RNG je Modul mit `fork()` aus dem Seed; der Ghost-Kick ist ein Ereignis der
Partitur, kein Pegeldetektor.

## 4. Wiederverwendung

**Modulkopie, kein Link**, wie bisher; jede kopierte Datei nennt im Kopf Herkunft und Stand (Commit). Das **Gerüst kommt
aus Totality**, weil es die neueste Fassung der gemeinsamen Architektur ist (Unterordner, Decks, Set, Leveler mit Balance,
Export, Bewertungen, Presets als Programmwechsel, Test-Gerüst, Release-Pipeline); die **melodischen Stimmen und alles
Trance-Nahe aus Phosphene**; Streicher, Chor und Gesten aus Ephemeris; Räume und Texturen aus Noctuary.

| Modul | Herkunft | Einsatz hier | Anpassung |
|---|---|---|---|
| `Vec.h`, `Dsp.h`, `Adaa.h`, `Halfband.h`, `Oversample.h`, `Clock.h`, `WavWriter.h`, `Loudness.h` | Totality 4d3c0d2 | überall | Namensraum |
| `Params.h`, `Presets.h` (1024 je Synth, 16 Gruppen, Programmwechsel), `Score.h`, `Midi.h`, `SetFile.h`, `Cue.h`, `Export.h` (Rekordbox-XML), `Preferences.h` | Totality | Parameter, Partitur, Export | Module `kick`, `bass`, `acid`, `lead`, `pluck`, `arp`, `pad`, `piano`, `strings`, `choir`, `kit`, `fx`, `sends`, `deck`, `djmix`, `master`; Sektionen, Layer-Matrix und Energiekurve in der Partitur; `.parhset`; OSC `/parh/...` |
| `Deck`, `Engine`, `Leveler` (Lautheit und Balance jeder Stimme gegen die Kick), `compose/Set` (Dramaturgien, Blends, Bass-Swap, Decks, Isolator, Hand des DJs) | Totality | Decks, Set, Pegel | Stimmen neu; Balance-Fenster nach Dok. 7; Prüfung Breakdown → Drop 4 bis 8 LU; Blends über Intro/Outro der Trance-Form (6.8) |
| `compose/Style` (Profile mit Morph), `compose/GestureEngine` (Minimum Jerk, zwei Hände), `compose/Corridor` (Kandidaten gegen einen Korridor) | Totality | Profile, Automationskurven, Kandidaten | fünf Profile nach 2.1; Korridor misst die Constraints von Dok. 6 statt Hypnose |
| `synth/Kick` (Sweep, Resonator, 909, 909-Topschicht, geschlossene Phase), `synth/SubBass` (phasenstarr zur Kick), `synth/Synth` (Mono-Synth mit Schaltungsfiltern, Accent, Slide) | Totality | Kick (5.1), Sub, Mid-Bass und 303-Rolle (5.2, 5.3) | Kick-Schichten Sub/Body/Click nach Dok. 5, Stimmung auf den Grundton; Offbeat-, Rolling-, Gallop- und Walking-Muster |
| `synth/Kit`, `PercKernel` (12 Lanes, fünf Engines, 909-Metalltabelle) | Totality (aus Phosphene) | das Kit (5.4) | Rollen: CH, OH, Ride, Clap, Snare, Crash, Shaker, Tambourine, Conga, Tom, Rim, Reverse-Crash; Snare-Roll-Generator aus Phosphenes `Rhythm` |
| `synth/Filters.h` (Moog, SEM, Prophet, Juno, Diode, Xpander, Korg35, Polivoks, Wasp) | Totality/Phosphene (aus Ephemeris) | alle Stimmen | keine |
| `mix/Ducker` (Tiefe, Attack, Hold, Release-Form, ereignisgesteuert) und Multiband-Ducker | Totality (aus Phosphene) | Ghost-Kick-Sidechain je Bus (7.3) | Tiefe als Automation der Energiekurve |
| `fx/Plate`, `fx/Reverb`, `fx/Dynamics`, `fx/Cloud` | Totality (aus Ephemeris, Noctuary) | Platte, Halle, Bus, Master, Granularwolke (Deep) | Decay sektionsabhängig; Returns hochpassgefiltert und geduckt |
| `Poly`, `PolyKernel` (Supersaw nach Szabo, VA, FM, Wavetable mit 464 Tafeln; acht Stimmen zu sieben Unison-Oszillatoren; dynamisches Detune; thermische Drift), `WaveTable`, `WaveTableFile` | Phosphene 76f7100 | Lead, Counter, Pluck, Arp, Stab, Pad (5.5 bis 5.7) | Osc B eine Oktave tiefer mit drei Stimmen, Sub-Saw, Sättigung nach der Unison-Summe, Dip 200 bis 400 Hz; Schaltungsfilter wie in Phosphene 1.2 |
| `Acid`, `DiodeLadder`, `Disperser` | Phosphene | die 303 (5.3) | drei Rollen (Sub, Lead, FX mit Selbstoszillation); vier Automationskurven mit Rücksprung an Phrasengrenzen; Squelch aus |
| `TranceGate` | Phosphene | Gate auf Pad, Streichern, Akkorden (5.7) | freie 16-Step-Masken statt sechs fester Muster |
| `TempoDelay` (Ping-Pong), `PsyFx` (Phaser, Flanger) | Phosphene | Pluck- und Lead-Delays, Delay-Throws | Throw als Ereignis der Form |
| `Sfx`, `FormSfx` (Riser, Downlifter, Impact, Sweep, Reverse Swell, Reverse Crash, Sub Drop) | Phosphene | FX (5.10) | Rausch-Riser als Hochpass-Sweep über 8 bis 16 Takte; Braam, Pauke, Chor-Swell neu |
| `Melody`, `MelodyLead`, `MelodyHarmony`, `MelodyParts`, `Harmony` (Constraint-Markov nach Pachet und Roy, Phrase A A' B A'', Counter, Stab, Voicing mit kleinster Bewegung, Registerwache) | Phosphene | Melodik (6.5, 6.6) | Tonvorrat äolisch/pentatonisch statt phrygisch; Tease-, Voll- und Oktavfassung des Motivs; Kernprogressionen statt Pendel |
| `Form`, `Rhythm` (Sektionen, Pre-Drop-Vakuum, Energiebogen, Instrumentierungsmatrix, Snare-Roll, Fills) | Phosphene | Planer (6.2 bis 6.4) | Trance-Grammatik, Layer-Matrix je 8-Takt-Block, Breakdown-Dramaturgie |
| `Corpus`, `Tools/corpus/*` (Rollen, Tonart, Top-Line, Memorisierung), `Tools/train/*`, `Model`, `ModelKernel` (int8-Transformer in C++) | Phosphene | Korpus Stufe A, später B (6.6) | VORTEX statt Psy-Packs; Tonart über den Bass; Memorisierung gegen die 5452 Transkriptionen |
| `Audibility`, `ComposerLevels`, `Rating`, `Quality`, `Probe` | Phosphene | Hörbarkeit, Qualitätsstufen, Bewertungen | mit Totalitys Leveler abgleichen, nicht doppelt |
| `Vocal` (Formant-Stimme) | Phosphene | "aah"-Flächen, Formant-Schuss im Pre-Drop | nur ohne Text |
| `synth/StringMachine` (Divide-down, Registrierung, Ensemble, Phaser) | Ephemeris d047d79 | Streicherflächen der Neunziger und Zweitausender (5.9) | Sektionsstreicher als neue Registrierung (5.9) |
| `synth/TapeKeys` (Chor aus Glottisquelle und Klatt-Formanten, Streicher, Flöte) | Ephemeris | Chor (5.9) | ohne Bandmaschine (Wow, Bandende) als eigene Stimme |
| `fx/Bbd`, `fx/TapeEcho`, `fx/Rooms` | Ephemeris | Chorus/Ensemble der Pads, Dub-Delay im Progressive | keine |
| `Convolution.h` (partitioniert, bis eine Minute IR) | Noctuary 7a48fdd | lange Hallen 6 bis 12 s (Cinematic, Deep) auf dem Desktop | auf dem Quest FDN |
| `Body.h` (zwölf Moden, gestimmt) | Noctuary | Resonanzboden des Pianos, Pauken-Körper | keine |
| `Effects.h`: `MidSide`, `Unmask`, `EarlyRoom`, `Diffuser` | Noctuary | Mono-Bass, spektrales Ducking der Hallfahnen gegen den Lead, Raumeindruck | `Unmask` mit dem Lead-Bus als Seitenkette |
| `Plugin/`, `Quest/`, `Deploy/`, `Tests/` (TestSupport, vectest, vst3test, hosttest, bench), `Tools/manual`, `Tools/presets`, `UpdateCheck` | Totality | Gerüste | Projektname, Pfade, Tabs |
| `Tools/analyze_ref.py`, `fetch_refs.py`, `eval_report.py` | Totality | Referenzmessung (13.4), Evaluation (13.5) | Trance-Größen (13.4) |
| `Tools/ref_kick.py`, `ref_bass.py`, `ref_width.py`, `ref_band_balance.py`, `ref_arrange.py`, `ref_style.py`, `mix_audit.py`, `metrics.py` | Phosphene | Referenzmessung | Tempobereich 90 bis 145; Offbeat-Bass statt K-B-B-B |

**Neu zu bauen**: der Planer mit Layer-Matrix, Energiekurve und Breakdown-Dramaturgie; das Piano (5.8); Sektionsstreicher,
Brass/Braam und Pauke (5.9); die Ghost-Kick-Automation der Duck-Tiefe; die Prüfung der Form auf dem Audio (13.5); die
Trance-Größen der Referenzmessung (Pump-Tiefe je Band, Breakdown-Drop-Abstand).

**Nicht übernommen**: aus Totality das Pattern-Rack mit Anker/Motion, Slipping, Polymeter und Ghost-Ketten (Trance ist
gerade und fest gerastert), Rumble, Ping, Dub-Chord-Kette, Hypnose-Korridor; aus Phosphene der Psy-Korpus und die
Psy-Gewichte, die phrygische Modalmischung, Zaps und Blips, der Stutter, die Field-Spur (`FieldPlayer`: Field Recordings
wären Samples, 16.1; Deep/Ambient bekommt synthetische Texturen); aus Ephemeris das Sequenzer-Rack; aus Noctuary
`ClusterBrain`, `Cosmos`, `Memory`, die Preset-Bibliothek.

## 5. Die Klangerzeuger

Jeder Erzeuger hat einen skalaren Referenzpfad und, wo es sich lohnt, einen Lane-Pfad (Stimmen in Registern, AVX2 acht,
NEON vier). Velocity steuert bei jeder Stimme auch die Klangfarbe. Unter 150 Hz spielen nur Kick, Sub und Mid-Bass.

### 5.1 Kick (Dok. 5, 7)

Totalitys Kick mit drei Engines (Sweep, Resonator nach Werner, 909) und 909-Topschicht, als drei Schichten nach Dok. 5:
Sub (Sinus-Sweep 150 → 50 Hz in ~30 ms), Body (100 bis 180 Hz, 909-artig), Click (2 bis 5 kHz). Der Grundton wird auf
Grundton oder Quinte der Tonart gestimmt und liegt höchstens einen Halbton neben dem Bassgrundton; kleine Dips bei 55 und
110 Hz (auf die Stimmung skaliert) machen Platz für die Bass-Obertöne. Kompression ~2:1 mit langsamem Attack. Je Profil:
Dream House trocken und kurz, Uplifting hart und gelayert, Acid 909 punchig, Progressive rund, Deep weich oder nur Sub.
Geschlossene Phase und Phasenkopplung an den Sub wie in Phosphene und Totality.

### 5.2 Sub und Mid-Bass (Dok. 3, 5)

Zwei bis drei Linien parallel (Dok. 3): der **Sinus-Sub** (Totalitys `SubBass`, phasenstarr zur Kick, Hochpass 35 Hz,
Tiefpass 100 bis 120 Hz, 10 bis 12 dB Duck), der **Mid-Bass** (Totalitys Mono-Synth: Säge oder Säge plus Rechteck, 24-dB-
Tiefpass, kurze Filterhüllkurve, mono, Sättigung, Hochpass so, dass sein Grundton über dem Sub liegt, 6 bis 10 dB Duck)
und optional eine **Achtellinie eine Oktave höher**. Muster: Offbeat-Achtel (0 ms Attack, ~40 ms Decay, kein Sustain, die
Note klingt vor der nächsten Kick aus), rolling 16tel-Offbeat (Release des Ducks unter 109 ms bei 138 BPM, absichtlich
überschießend), Gallop, sustained/walking mit Synkopen (Progressive, Deep: längere Decays, Reese-Detune, gefilterte
Rechtecke), Sub-Drone (Deep). Die Basslinie folgt den Grundtönen der Progression und signalisiert den Wechsel (2.5).

### 5.3 TB-303 (Dok. 5)

Phosphenes `Acid` (Säge/Rechteck in die Diodenleiter bei doppelter Rate, Accent mit Sweep-Kondensator, Slide ohne
Hüllkurven-Neustart) oder Totalitys Mono-Synth mit Diode; welches, entscheidet ein Hörvergleich in Phase 4. Dazu: die
Sequenz als 16 Steps aus Tonhöhe (eine Oktave plus Oktavschalter), Gate, Accent-Bit und Slide-Bit; Verzerrung (DS-1-artig,
ADAA); bis zu drei geschichtete 303 in Acid (Sub ohne Resonanz, Lead mit Slides, FX mit Selbstoszillation); vier
Automationskurven (Cutoff, Resonanz, Env-Mod, Decay), die über 16 bis 64 Takte steigen und an Phrasengrenzen zurückspringen
(Dok. 5). Die Höhepunkte eines Acid-Tracks sind die Filterpeaks (Dok. 6), deshalb gehört die Cutoff-Kurve der 303 zur
Energiekurve des Planers.

### 5.4 Das Kit (Dok. 3)

Totalitys zwölf Lanes (fünf Engines, 909-Metalltabelle, Lane-Ausgänge, Stimmung auf die Tonart) mit Trance-Rollen:
Closed Hat, Open Hat, Ride, Clap, Snare, Crash, Reverse-Crash, Shaker, Tambourine, Conga, Tom, Rim. Der Snare-Roll ist ein
eigener Generator (Phosphenes `Rhythm`, `FillType::SnareRoll`): Verdichtung Viertel → Achtel → 16tel → 32tel über 4, 8 oder
16 Takte, Tonhöhe steigend (Phosphene: eine Oktave), Lautstärke steigend, endet auf Zählzeit 3 oder 4 des letzten Takts.
Crash auf Takt 1 jeder 8er- oder 16er-Phrase. Kein Swing (2.3).

### 5.5 Supersaw-Lead (Dok. 5)

Phosphenes Supersaw nach Szabo (Detune-Polynom und Mix-Kurven des JP-8000, zufällige Phase je Note, Hochpass mit
Tonhöhenfolge, dynamisches Detune nach Notenlänge, thermische Drift). Neu nach Dok. 5: Osc B mit drei Stimmen eine Oktave
tiefer, optional Sub-Saw −12 ohne Unison; Sättigung nach der Unison-Summe, nicht je Stimme; ein Dip 2 bis 4 dB bei 200 bis
400 Hz; Hochpass, bis der Lead solo dünn klingt. Der Detune-Bereich wird in Cent Spreizung gemessen und so begrenzt, dass
das Fundament im Mix bleibt (Dok. 5: über 0,4 verschwindet es). Im Drop spielt der Lead zwei bis drei Oktaven (Supersaw
plus Oktave), im Haupt-Drop nach 16 Takten eine Oktave höher oder mit Gegenstimme (Counter aus Phosphene).

### 5.6 Pluck, Keys, Arp (Dok. 4, 5)

Phosphenes Poly im VA-Modus, zwei Schichten (Body mittig und leicht verstimmt, Top hell und breit), Amp 0/200–300/0/
150–250 ms, Filterhüllkurve kurz. Ping-Pong-Delay (`TempoDelay`) punktiertes 16tel oder Achtel mit 20 bis 30 % Feedback;
kurzer Stereo-Hall 0,8 bis 1,2 s mit 20 bis 40 ms Pre-Delay. Der Pluck ist in Uplifting und Progressive der eigentliche
Groove-Träger (Dok. 5); im Intro hochpassgefiltert, im ersten Groove offen. Der Arp (16tel up, up-down, random über
Akkordtöne plus Oktave, Gate-Muster; Deep: Achtel oder Triolen) ist in Progressive der Motor.

### 5.7 Pad, Streicherfläche, Trance-Gate (Dok. 5)

Phosphenes Wavetable-Pad (sieben Oszillatoren mit Szabos Detune) oder Supersaw-Pad, Attack 0,5 bis 2 s, Chorus/Ensemble
(Ephemeris `Bbd`), Tiefpass, dessen Öffnung über den Breakdown eine Kurve der Energie ist; im Drop 3 bis 5 dB Duck. Das
Trance-Gate (Phosphene) auf Pad, Streichern oder gehaltenen Akkorden mit freien 16-Step-Masken (x.xx.x.xx.x.x.x. und
Verwandte), Attack und Release als Härte; der Ton-Duck (Tiefpass im geschlossenen Teil) bleibt. Deep/Ambient: das Pad als
Hauptinstrument, langsame LFOs auf Filter und Pan, dazu Noctuarys Granularwolke aus dem eigenen Pad-Bus.

### 5.8 Das Piano (Dream House, Deep; neu): physikalisches Modell nach dem Stand der Technik

Kein Geschwister hat ein Piano. Dok. 5 will ein "leicht dumpfes" Piano im Stil des Kurzweil K2000, kein moderner
Konzertflügel. Parhelion synthetisiert es (Entscheidung 16.1) als **physikalisches Modell, am Vorbild Pianoteq
ausgerichtet** (Wunsch des Nutzers, 29.09.2026) und in jedem Teil auf dem Stand der Literatur. Recherche vom 29.09.2026:

**Was Pianoteq tut** (Patent US 7,915,515 B2, Philippe Guillaume, Modartt/INSA Toulouse). Ein gekoppeltes mechanisches
Modell aus Saiten (Balken mit Biegesteifigkeit, also inharmonisch), Resonanzboden (orthotrope Platte, Finite Elemente)
und ihrer Kopplung am Steg, einschließlich der Verstimmung zwischen den Saiten eines Chors, wird **offline** in seine
komplexen Eigenwerte zerlegt: je Partialton n und Note p eine Frequenz f_np und eine Dämpfung d_np, abhängig von der
Steg-Impedanz Z_np und der Chor-Verstimmung Δ_p. Diese Werte werden über den Parameterraum interpoliert (Polynome, RBF,
Padé); **in Echtzeit** läuft eine Summe gedämpfter Sinusschwingungen s(p,t) = Σ a_n e^(−d_n t) sin(2π f_n t + θ_n) plus
ein Restsignal, die Anregung aus einem nichtlinearen Modell der Hammer-Saite-Wechselwirkung. Die Regler, die Pianoteq
zeigt, sind genau die physikalischen Größen dieses Modells: Hammerhärte, Anschlagpunkt, Chorbreite (Unison Width),
Saitenlänge, Inharmonizität, Resonanzboden-Impedanz, Mitschwingen (Sympathetic Resonance), Dämpferposition, Halbpedal,
Hammer- und Mechanikgeräusche, Zustand (Verstimmung über die Zeit), Mikrofonposition.

**Was die Forschung als Echtzeit-Stand beschreibt.** Bank und Chabassier ("Model-Based Digital Pianos: From Physics to
Sound Synthesis", IEEE Signal Processing Magazine 36(1), 2019) fassen zusammen: vollständige Modelle (Chabassier, Chaigne
und Joly, JASA 2013: nichtlineare Saite mit Längs- und Scherwellen, Hammer mit Hysterese, Resonanzboden als
Reissner-Mindlin-Platte mit Rippen, Abstrahlung in die Luft, energieerhaltende Zeitschemata) sind genau, aber weit von
Echtzeit; Echtzeit-Modelle lassen das Unhörbare weg und rechnen **modal**. Das Referenzsystem ist Bank, Zambon und Fontana
("A Modal-Based Real-Time Piano Synthesizer", IEEE TASLP 18(4), 2010): Saite als Bank von Resonatoren zweiter Ordnung
(impulsinvariant diskretisiert, dadurch keine verzögerungsfreie Schleife mit dem Hammer), physikalischer Hammer
(Masse und nichtlineare Feder F = K Δy^p), Längsschwingungen und Phantompartialtöne aus der Spannungsmodulation (Bank und
Sujbert, JASA 2005), Chorkopplung und Mitschwingen über sekundäre Resonatoren, Resonanzboden als lange Faltung oder als
parallele Filter zweiter Ordnung mit fester, logarithmischer Polverteilung; volle Polyphonie mit 10000 Resonatoren auf einem
Laptop von 2010. Neuere Arbeiten zur nichtlinearen Saite (Ducceschi und Bilbao, JSV 2022, Energie-Quadratisierung; Russo,
Ducceschi und Bilbao, Nonlinear Dynamics 2026) kommen zu dem Schluss, dass die geometrisch exakte Saite mit
Hilfsvariablen-Verfahren (SAV) in Echtzeit wenig bringt, weil sie ein viel feineres Gitter braucht, und empfehlen das
**Kirchhoff-Carrier-Modell** (räumlich gleichförmige Spannung), das explizit und bedingungslos stabil integrierbar ist:
dieselbe Näherung, die Banks "statische" Längsbewegung ist. Differenzierbare Pianomodelle (Renault, Mignot und Roebel,
DAFx 2022; Simionato, Fasciani und Holm, Frontiers in Signal Processing 2024) schätzen Parameter aus Aufnahmen; sie sind
ein Werkzeug der Kalibrierung, kein Klangerzeuger für uns (keine Samples, keine lernenden Klangerzeuger).

**Das Modell von Parhelion** verbindet beides: die Parameter physikalisch berechnet wie bei Pianoteq, die Synthese
physikalisch angeregt wie bei Bank, die Nichtlinearität nach Kirchhoff-Carrier.

1. **Ein virtuelles Instrument als Datenblatt.** Je Note Saitenlänge, Durchmesser (umsponnen im Bass: Kern und Umspinnung),
   Spannung aus f0, Material (E, ρ), Zahl der Saiten im Chor (1 bis 3), Anschlagpunkt (etwa ein Achtel bis ein Neuntel der
   Länge), Hammermasse, Filzparameter; eine Mensur nach den Tabellen der Literatur (Conklin, JASA 1996, "Piano strings and
   scale design"). Daraus B = π³ E d⁴ / (64 T L²) (Fletcher 1964) und die Längsgrundfrequenz. "Dumpf wie ein K2000" ist dann
   ein Instrument: kleiner Flügel, weicher Filz, etwas tieferer Anschlagpunkt, früher Abfall des Resonanzbodens.
2. **Saiten modal**, je Partialton ein Resonator zweiter Ordnung (Bank 2010, Gl. 11), Frequenzen f_k = k f0 √(1 + B k²),
   Verluste R_k = b1 + b3 f_k² (Chaigne und Askenfelt 1994) plus der Anteil, den die Steg-Admittanz abführt. Zahl der
   Partialtöne bis f_s/2 und höchstens etwa 140 im Bass (Bank 2010, Abb. 7). In Lanes zu acht (AVX2) oder vier (NEON).
3. **Chor und Polarisation gekoppelt**, wie bei Pianoteq aus dem gekoppelten System statt aus Tricks: je Partialton die zwei
   oder drei Saiten eines Chors (und ihre zwei Polarisationen) über die komplexe Steg-Admittanz Y(f_k) gekoppelt
   (Weinreich, JASA 1977); die Eigenwerte der kleinen Matrix (höchstens 6 × 6) geben Frequenzen und Dämpfungen der
   gekoppelten Moden, der Hammer regt vor allem die symmetrische an. Schwebung und doppelter Abklingverlauf (Sofortklang,
   Nachklang) entstehen so aus der Physik; "Unison Width" ist die Verstimmung Δ. Berechnet beim Laden und bei Änderung
   eines Reglers auf einem Nebenfaden ("Kalibrierrate", Bank 2010), nie im Audio-Thread.
4. **Hammer mit Hysterese**: Masse und Filz nach Stulov ("Hysteretic model of the grand piano hammer felt", JASA 97(4),
   1995), F(t) = Q0 [u^p(t) − (ε/τ0) ∫ u^p(ξ) e^((ξ−t)/τ0) dξ]; das Integral ist ein einpoliger Filter über u^p, also
   billig. Härte und Exponent je Register (Stulov misst Q0 und p über die Tastatur), die Velocity ist die
   Anfangsgeschwindigkeit des Hammers; die Helligkeit über die Dynamik folgt daraus, nicht aus einem Filter. Kontakt mit
   allen Saiten des Chors, impulsinvariant diskretisiert wie Bank 2010 (Abb. 3), ohne verzögerungsfreie Schleife.
5. **Nichtlinearität nach Kirchhoff-Carrier**: die mittlere Spannung T̄(t) = T0 + (π² E S / 4L²) Σ k² y_k² (Bank 2010,
   Gl. 26) moduliert die Frequenzen (das leichte Absinken der Tonhöhe nach einem Fortissimo-Anschlag) und treibt die
   **Längsmoden** mit der dynamischen Korrektur für die untersten K (Bank 2010, Gl. 27 f.; K 2 bis 10); die Anregung der
   Längsmoden aus Paarprodukten transversaler Amplituden (Gl. 22b), getrennt für gerade und ungerade Längsmoden, nur bis
   f_s/4, gibt die **Phantompartialtöne** und den metallischen Bass. Das ist der Teil, den die Literatur bis 2026 als
   hörbar und echtzeitfähig bestätigt.
6. **Resonanzboden aus seiner Physik**, nicht aus einer Messung (keine Samples): bis etwa 1 kHz verhält er sich wie eine
   homogene orthotrope Platte, darüber sperren die Rippen die Wellen in Wellenleiter zwischen sich ein (Ege, Boutillon und
   Rébillat, JSV 332, 2013; Reduktionsmodelle in Ege et al. 2013, arXiv 1305.3057; Nichtlinearität des Bodens −40 dB,
   vernachlässigt). Parhelion berechnet beim Laden die Moden einer gerippten orthotropen Fichtenplatte in der Form eines
   Flügelbodens (offline wie Pianoteqs Finite Elemente, hier als Rayleigh-Ritz oder kleines FE-Modell) bis etwa 1 kHz und
   darüber die Punktmobilität des Rippen-Wellenleiter-Modells; die Modaldämpfung ist die des Holzes (dort gemessen: nahe am
   Verlustfaktor von Fichte). Das Ergebnis wird als **parallele Filter zweiter Ordnung** realisiert (Bank 2010, Abschnitt
   VII-B; Bank, ICMC 2007): die Pole bis 1 kHz auf den berechneten Moden, darüber logarithmisch, die Gewichte aus
   Mobilität und Abstrahlung, je Mikrofonposition ein Gewichtssatz (Stereo ohne zweites Filter). Die Admittanz am Steg geht
   in Punkt 3 und in die Verluste der Saiten ein: Boden und Saiten sind ein System wie bei Pianoteq.
7. **Mitschwingen und Dämpfer**: die Stegkraft aller klingenden Saiten, nach Registern zusammengefasst (Bank 2010: R = 8
   Regionen, Kopplungsmatrix B), treibt die Saiten, deren Dämpfer oben sind (gehaltene Tasten, Pedal), einseitig und damit
   strukturell stabil. Der Dämpfer ist ein Verlust, der beim Absenken über einige zehn Millisekunden auf die Saite wirkt,
   frequenzabhängig (hohe Partialtöne länger), mit Halbpedal als Zwischenstellung (Lehtonen, Penttinen, Rauhala und
   Välimäki, "Analysis and modeling of piano sustain-pedal effects", JASA 122(3), 2007; Lehtonen et al., Part-Pedaling,
   JASA 126(2), 2009); das kurze Geräusch des Dämpferfilzes beim Aufsetzen.
8. **Mechanik**: das "Klopfen" der Taste auf dem Tastenboden und der Hammerstoß als kurzer Impuls in den Resonanzboden
   (Askenfelt und Jansson 1990, "From touch to string vibrations"), die Auslösung der Taste; leise, aber das, was ein Piano
   von einer Orgel aus Sinustönen unterscheidet.

**Aufwand und Quest.** Wie Bank 2010 rechnet der Audio-Thread nur Resonatoren (drei Multiplikationen je Resonator und
Sample), den Hammer während des Kontakts (wenige Millisekunden) und die Längsanregung; alles Teure (Eigenwerte, Platte)
läuft auf dem Nebenfaden. Eine Stimmenverwaltung nach Kosten statt nach Zahl (Bank 2010), leise Partialtöne werden
abgeschaltet. Auf der Quest weniger Partialtöne, Kopplung nur für die ersten, weniger Bodenpole.

**Messung statt Samples.** Das Modell wird an Aufnahmen **gemessen**, nicht aus ihnen gespielt: Inharmonizität,
Abklingzeiten je Partialton, zweistufiger Abfall, Spektralschwerpunkt über der Velocity, Phantompartialtöne im Bass, aus
Piano-Stellen der Referenzen und frei verfügbaren Einzelton-Aufnahmen (nur Statistiken, wie bei allen Referenzen). Die
Parameterschätzung darf differenzierbar sein (Simionato et al. 2024), der Klangerzeuger bleibt physikalisch. Umgesetzt
am 30.09.2026 gegen Pianoteqs Steinway D, Ton für Ton (Tools/pianoref; "Das Piano gegen Pianoteq" im Stand der Umsetzung).

Dazu, im Arrangement: Achtel- oder punktiertes Delay mit 25 bis 35 % Feedback, Hall 2 bis 4 s, ein Oktav-Layer aus dem Pad
(Dok. 5).

### 5.9 Orchester und Chor (Cinematic; teils neu)

Die orchestrale Farbe von Cinematic ist der schwierigste Teil ohne Samples und ohne neuronales Modell (Dok. 8: "orchestrale
Layer sind prozedural schwer"). Der Vorschlag ist, zuerst den Klang zu treffen, den das Genre historisch hatte: bis etwa
2007 waren "Streicher" in Trance JP-8000-, Virus- und Streichermaschinen-Flächen, und genau die liefern Phosphenes Poly und
Ephemeris' `StringMachine`. Für das "echte" Orchester danach, wie beim Piano physikalisch und auf dem Stand der Literatur
(Wunsch des Nutzers, 29.09.2026; Übersicht in 2.12):

- **Sektionsstreicher**: je Spieler eine gestrichene Saite mit nichtlinearer Reibung am Bogen (Desvages und Bilbao,
  "Two-Polarisation Physical Model of Bowed Strings with Nonlinear Contact and Friction Forces", Applied Sciences 6(5),
  2016; für Echtzeit modal oder als Wellenleiter mit Reibungskennlinie, Smith 1986, Serafin 2004), dahinter ein modaler
  Korpus mit den Moden einer Violine, Viola, eines Cellos oder Kontrabasses aus der Literatur (A0, CBR, B1−, B1+ und
  darüber statistisch); eine Sektion aus mehreren Spielern mit eigenem Bogendruck, Vibrato, Einsatz und Intonation.
  Staccato-Ostinati speist der lokale MIDI-Pack "EMP Cinematic Strings Staccato" statistisch. Der Aufwand (viele Spieler
  mal Akkordtöne) entscheidet, wie viele Spieler eine Sektion hat; eine Hörrunde entscheidet, ob Physik oder die
  Divide-down-Streicher dem Genre besser stehen.
- **Chor**: Ephemeris' `TapeKeys`-Chor (Glottisquelle, Sänger mit eigenem Jitter und Shimmer, Klatt-Formanten "aah"/"ooh")
  ohne Bandmaschine, die Quelle als LF-Modell (Fant, Liljencrants und Lin 1985) statt des Tiefpass-Ersatzes; ein
  artikulatorisches Modell (VocalTractLab, Birkholz) ist der Stand der Technik für Einzelstimmen, für eine Vokalfläche
  ohne Text aber mehr, als hörbar wird.
- **Brass und Braam**: Lippenventil als Oszillator mit einer Masse, gekoppelt an ein Rohr als Wellenleiter mit
  Schallstück und viskothermischen Verlusten (Adachi und Sato 1996; Harrison, Bilbao et al., "An Environment for
  Physical Modeling of Articulated Brass Instruments", Computer Music Journal 2015); die Blechbläser-"Schmetterung" im
  Fortissimo aus der nichtlinearen Wellenausbreitung (Aufsteilen) als einfacher Verzerrer entlang des Rohrs; Braam als
  tiefer Cluster dieser Stimmen mit Verzerrung.
- **Pauke**: modale Kreismembran mit Luftlast des Kessels (die Luft verschiebt die Moden in die fast harmonische Reihe
  1 : 1,5 : 2 : 2,44 ..., Rossing), Schlägel als Kontakt wie der Pianohammer, Tonhöhenfahrt über die Spannung (Papiotis
  und Papaioannou, "Kettle: A Real-time Model for Orchestral Timpani"; Rhaouti, Chaigne und Joly, JASA 1999, für die
  Physik); Impacts aus Phosphenes `Sfx`.

Cinematic-Orchester, Streicher-Kontrapunkt und Chor-Stimmführung schreibt die Melodik (6.6); klingen sie nach der
Hörrunde von Phase 4 zu synthetisch, wird die Synthese nachgebessert (mehr Spieler je Sektion, Korpusresonanzen,
Einsatzgeräusche), denn Samples und neuronale Modelle sind ausgeschlossen (16.1).

### 5.10 FX (Dok. 5, 6)

Phosphenes `Sfx` (Riser, Downlifter, Impact, Sweep, Reverse Swell, Reverse Crash, Sub Drop; alles synthetisch, tonale
Anteile auf die Tonart gestimmt) und `FormSfx` (Platzierung an Punkten der Form). Neu: der White-Noise-Riser als
Hochpass-Sweep über 8 bis 16 Takte (Phosphenes Riser ist ein Bandpass mit gleitenden Sägen), die Delay-Throws auf der
letzten Note vor einem Breakdown (Feedback hoch, Filter zu), der Sub-Drop vor dem Drop, Braam, Pauke und Chor-Swell für
Cinematic, Vinyl-Rauschen, gefärbtes Rauschen (Wind, Wasser) und Granulartexturen aus dem eigenen Pad-Bus für Deep;
Field Recordings nicht (Samples, 16.1).

### 5.11 Räume (Dok. 7)

Zwei Hall-Sends je Deck: Platte (Ephemeris/Totality `Plate`, 1,2 bis 1,8 s, Pre-Delay ~20 ms) und Halle (4 bis 8 s,
Pre-Delay 50 bis 80 ms; Deep 8 bis 12 s): auf dem Desktop wahlweise Noctuarys Faltung mit einer erzeugten Impulsantwort,
auf dem Quest ein FDN. Decay und Return-Pegel sind Kurven der Sektion (Breakdown 2 bis 4 s, Drop 0,8 bis 1,5 s). Ein
Ping-Pong-Delay-Send (punktierte Achtel oder 16tel, Feedback 20 bis 55 %). Alle Send-Eingänge hochpassgefiltert (250 bis
300 Hz), alle Returns geduckt (3 bis 5 dB); Noctuarys `Unmask` optional gegen die "nasse Decke" im Breakdown.

## 6. Der Komponist

### 6.1 Ebenen

1. **Set**: Länge, Dramaturgie (6.8), Profil oder Profil-Reise, Tonartenreise, Tempoverlauf.
2. **Track**: Profil (gemorpht), Tonart, Tempo, Länge; der **Plan** (Sektionen, Layer-Matrix, Energiekurve); Progression
   und harmonischer Rhythmus; das **Motiv** und seine Fassungen; Klänge (ein Preset je Synth und Kit-Lane).
3. **Sektion**: Typ, Länge, Energie am Anfang und Ende, Automationsrampen (Filter, Hall, Sidechain-Tiefe, Register).
4. **8-Takt-Block**: eine Zeile der Layer-Matrix; das eine Element, das hinzukommt oder geht; Fill oder Crash am Ende.
5. **Takt und Step**: Noten der Stimmen im 16-Step-Raster.

### 6.2 Der Planer: Sektionen (Dok. 6, 10)

Eine gewichtete Grammatik je Profil mit einer Markov-Kette erster Ordnung über die Sektionsübergänge (Eigenfeldt und
Pasquier 2013):
```
Track     → Intro Body Outro
Body      → Groove Break Drop Breakdown Drop [Break2 Drop]           (Uplifting, Cinematic: Dok. 6, Referenz)
          | Groove Breakdown Drop [Breakdown2 Drop]                  (Dream House)
          | Groove (KickPause Groove)+ Peak                          (Acid: Höhepunkte als Filterpeaks)
          | Groove (Break Groove)+ Plateau                           (Progressive: mehrere kleine Breaks)
          | Drift (Swell Drift)+                                     (Deep/Ambient: fließend, oft ohne Kick)
Breakdown → BdIntro BdTease BdPeak BdRebuild                         (je 8 oder 16 Takte)
Drop      → DropA DropB                                              (Variation nach 16 Takten)
```
Längen aus {8, 16, 32, 64}; harte Constraints (Dok. 6, 10): Sektionsgrenzen auf Vielfachen von 8, Wechsel auf 16- oder
32-Takt-Linien, Breakdown-Anteil im Fenster des Profils, genau ein Haupt-Drop, Intro und Outro ohne Lead, Gesamtlänge im
Zeitfenster des Profils (2.1, 2.11), Gesamtzahl der Takte ein Vielfaches von 32 (damit der Bass-Swap im Set auf einer
32-Takt-Linie liegt; Phosphenes Regel). Die Mini-Breaks (Kick raus für einen Takt, Dok. 6) und das Pre-Drop-Vakuum
(Phosphenes vier Varianten: ganzer Takt leer, halber Takt, nur Zählzeit 4, Kick allein auf 4; Dok. 3: ein bis zwei
Zählzeiten Stille) sind Ereignisse im Plan.

### 6.3 Die Layer-Matrix (Dok. 6, 10)

Elemente × 8-Takt-Blöcke, jede Zelle **aus**, **gefiltert** (Hochpass im Intro, Tiefpass im Breakdown und Outro) oder
**an**. Elemente: Kick, Sub, Mid-Bass, Oktavbass, 303, Closed Hat, Open Hat, Clap, Ride, Percussion, Crash, Pluck, Arp,
Pad, Streicher, Lead, Counter, Piano, Chor, Orchester, FX. Regeln:
- je Block mindestens eine und höchstens zwei Änderungen (Dok. 6: "alle 8 Takte tritt ein Element hinzu oder
  verschwindet"); die Reihenfolge des Aufbaus im Intro nach Dok. 6 als Vorlage mit Streuung je Profil (Kick, Hats, Bass,
  Open Hat, Percussion, gefilterter Pluck);
- Lead und Motiv erst nach ihrer Einführung im ersten Breakdown (Regel 6); im Outro nur gefiltert und höchstens 16 Takte;
- im Breakdown kein Kick und kein Bass (außer den Varianten von Acid und Progressive), der Rebuild bringt die Kick in
  seinem letzten Teil zurück;
- die Energiekurve steigt monoton durch Build und Rebuild; im letzten Takt vor dem Drop fast leer.

**Bögen der Melodiestimmen (29.12.2026, `arrangeVoices`).** Bis dahin spielte eine Stimme ihre Sektion durch: der Lead 63
Takte am Stück (Median; Vorlagen 16), der Pluck 72. Jetzt hat jede Sektion je Stimme einen Bogen aus 8-Takt-Blöcken: 16 bis
32 Takte Thema, 8 Takte Pause, in der Gegenstimme, Arp und Pluck weiterspielen; im Breakdown Fläche, Andeutung, Thema, die
anderen nacheinander dazu; im Build schweigt der Lead meist. Kick, Bass, Hats und Percussion bleiben, wie die Matrix sie
setzt. Ein Block hängt nie von späteren ab (sonst änderte ein "Jetzt" schon Gespieltes).

Die Matrix ist Teil der Partitur und der `.parhset`; die GUI zeigt sie als Arrange-Ansicht, jede Zeile und jeder Block
einzeln sperr- und würfelbar.

### 6.4 Die Energiekurve und die Automation (Dok. 6, 7)

Energie 0 bis 10 je 8-Takt-Block, aus der Sektion (Tabelle 2.7) und dem Set-Bogen. Sie treibt auf drei Zeitskalen (Dok. 6):
im Takt Percussion-Dichte und Rolls; in der Phrase Akkordwechsel und Bass-Einsatz; in der Sektion Filter-Cutoff (Pluck-
Hochpass im Intro, Pad-Tiefpass im Breakdown), Hallgröße und Return-Pegel, Sidechain-Tiefe (im Breakdown null, zwei Takte vor
dem Drop hoch), Register des Leads, Cutoff-Kurve der 303. Automationskurven sind parametrische Gesten (Totalitys
`GestureEngine`, Minimum Jerk), verankert an 8-, 16- und 32-Takt-Linien.

### 6.5 Harmonie (Dok. 4)

Tonart gewichtet (Moll ≫ Dur; Grundton D bis A bevorzugt; F-Moll und A-Moll schwer), Progression aus der Tabelle 2.5 mit
Gewichten je Profil und Sektion (i–VII–VI–VII im Intro-Groove, i–VI–III–VII im Breakdown und Drop, VI–VII–i in den letzten
8 Takten vor dem Drop), harmonischer Rhythmus je Profil, Voicing nach 2.5 mit kleinster Stimmbewegung (Phosphenes
Voicing), bVII gehalten über die letzten zwei Takte des Builds, Auflösung auf i auf Zählzeit 1 des Drops; V7 aus harmonisch
Moll im Cinematic-Breakdown; Modulation eine kleine Terz aufwärts nach dem zweiten Breakdown (Cinematic, p [I]); Acid
statisch mit Quart-/Quintwechsel alle 16 Takte. Kick-Stimmung und Bassgrundton folgen der Tonart.

### 6.6 Melodik (Dok. 4, 5)

**Das Motiv** (2 bis 4 Takte) wird einmal je Track gezogen und ist seine Identität. Phrasenbau nach Phosphene: acht Takte
A A' B A'', A' behält den Rhythmus und passt Töne an die Akkorde an, A'' variiert die letzten zwei Takte zur Kadenz hin
(Dok. 4). Tonvorrat Moll-pentatonisch oder äolisch; große Intervalle (Sexte, Oktave) am Phrasenanfang, stufenweise abwärts
zum Phrasenende; starke 16tel auf Akkordtönen. **Fassungen**: Tease (die ersten zwei Takte, gefiltert, im ersten
Breakdown), Voll (die ganze Phrase mit Streichern/Chor im Haupt-Breakdown), Drop 1 (erste Fassung), Haupt-Drop (volle
Oktavverdopplung, nach 16 Takten eine Oktave höher oder mit Gegenstimme), Outro (gefiltert, 16 Takte). Neue Melodien nur im
Breakdown (Regel 6). Dream House: das Motiv gehört dem Piano, legato mit Pedal, weniger Oktaven.

**Atem, Auftakt, Durchgangstöne (29.12.2026).** Die Periode atmet nach zwei oder vier Takten, schließt auf einem langen
Akkordton, und in etwa der Hälfte der Tracks führt ein Auftakt in sie hinein; das Schema zieht der Strom `lead`, neu
gewürfelt behält er also das Motiv und phrasiert es anders. Akkordfremde Töne gehen in einem Schritt weiter (`LineFrame`),
und ein Motiv über neuen Akkorden ist die nächste Linie, die seine Kontur hält (`fitMotif`), statt Ton für Ton verschoben.
Progressive und Deep haben keinen Lead: dort singt der Pluck seine Figur im Breakdown in halbem Tempo.

**Die anderen Stimmen**: Pluck als rhythmisierte Akkorde (8/16-Step-Muster, wiederholt, ein bis zwei Überraschungsnoten,
oft nur Grundton und Quinte), Arp (2.5), Counter (Phosphene: antwortet in den Haltetönen des Leads eine Oktave darüber),
303 (5.3), Bass (5.2), Streicher-Kontrapunkt und Chor-Stimmführung in Cinematic (Gegenbewegung zum Lead, Haltetöne auf
Terz und Quinte).

**Regeln zuerst, Statistik zweitens.** Stufe A wie Phosphene: je Rolle ein Modell variabler Ordnung über Stufen, Dauer und
Akzent mit Constraint-Dekodierung (Pachet und Roy 2011), gelernt aus den EMP-Packs (Melodies, Chords, Pads, Pianos,
Basslines, Acid; 2.9) nach Transposition auf A-Moll-Bezug; aus den 5452 Transkriptionen nur Aggregate (Akkordfolgen je
Takt, harmonischer Rhythmus, Phrasenlängen, Intervall- und Konturverteilungen). Stufe B (Phosphenes kleiner Transformer mit
eigener Inferenz) erst, wenn Stufe A in der Hörrunde generisch klingt (Risiko 1). **Memorisierung**: jeder generierte
Takt von Lead und Piano wird gegen alle Takte der Transkriptionen verglichen (Phosphenes `memorisation.py`, erweitert
um transpositionsinvariante Intervall-n-Gramme über zwei Takte); ein Treffer verwirft den Kandidaten. So kommt kein
bekanntes Motiv aus dem Generator, auch nicht zufällig aus den Regeln. Arp, Pluck, Counter und 303 werden gemessen und
berichtet (Stand der Umsetzung, Phase 3): gebrochene Dreiklänge gleichen Transkriptionen zwangsläufig.

### 6.7 Stilprofile

Fünf Profile nach 2.1, jedes ein Vektor aus: Tempo, Grammatikgewichten, Längenfenster, Breakdown-Anteil, Kick-Rezept,
Bassmustern, Hat-Dichte, Lead-Archetyp und Palette (elektronisch, orchestral, organisch), Progressionsgewichten,
harmonischem Rhythmus, Hall- und Delay-Längen je Sektion, Sidechain-Tiefen je Bus, Lautheitsziel, Klangrezepten (welche
Preset-Gruppen je Synth). Morph zwischen zwei Profilen wie in Totality (`morphProfile`); die sechs trennenden Parameter von
2.2 sind zusätzlich direkt als Regler zugänglich. **Standard ist Uplifting/Cinematic** und wird zuerst kalibriert
(Entscheidung 16.1): das Referenz-Arrangement von Dok. 6 beruht darauf, und es braucht alle Bausteine außer Piano und 303.

### 6.8 Das Set (Totality, angepasst)

Totalitys Set-Komponist mit Decks, DJ-Mixer und Isolator, aber mit Trance-Praxis [I, zu belegen]: längere Tracks (6 bis 9
Minuten Extended Mix statt drei Minuten Techno-Tool), Blends über die DJ-Intros und -Outros (32 bis 64 Takte), Bass-Swap auf
einer 32-Takt-Linie, nie ein Breakdown des eingehenden Tracks im Blend, harmonisches Mischen nach Camelot (gleiche Tonart,
Quinte, Parallele; der "Energy Boost" einen Halb- oder Ganzton aufwärts als seltene Geste), Tempo innerhalb eines Sets nah
beieinander. Dramaturgien: Warm-up (Deep → Progressive), Peak (Uplifting, Acid), Closing, **Sunrise** (die Trance-Geste:
der euphorischste Track am Ende) und Journey (die Profile wandern mit der Energie: Deep, Progressive, Dream House,
Uplifting, Cinematic, Acid, gemorpht zwischen Nachbarn). Der dritte Deck borgt wie in Totality (Tease der nächsten Hookline
gefiltert, nur bei verträglichen Tonarten).

### 6.9 Sperren und Neuwürfeln

Wie Totality: jede Einheit auf eigenem Seed-Strom, einzeln neu würfelbar, der Rest bitgleich. Einheiten: `form`,
`matrix`, `energy`, `harmony`, `motif`, `lead`, `bass`, `acid`, `arp`, `pluck`, `piano`, `orchestra`, `drums`, `fx`,
`sounds`, `section<n>`; im Set `track<n>` und `track<n>.<unit>`.

### 6.10 Kandidaten und Prüfung

Je Track mehrere Pläne und je Motiv mehrere Kandidaten, geprüft gegen die Constraints (2.7) und ein Fenster je Profil:
Breakdown-Anteil, Länge, Glätte der Energiekurve, Ähnlichkeit der Motiv-Fassungen (erkennbar, aber nicht identisch,
Editierdistanz nach Phosphene), Ambitus und Registerabstand, Memorisierung (6.6). Später ein Ranker über die Bewertungen
des Nutzers (Phosphenes `Rating`, Totalitys "Favor Ratings").

## 7. Mix und Master (Dok. 7)

### 7.1 Kanalzüge

Je Stimme: Hochpass (alles außer Kick und Sub ab 150 bis 250 Hz, Mid-Bass so, dass sein Grundton über dem Sub liegt),
Pocket-EQ (Kick-Dips 55/110 Hz, Supersaw-Dip 200 bis 400 Hz), Duck vom Ghost-Kick, optional Trance-Gate, Pegel, Pan,
Sends. Mono unter 120 bis 150 Hz im Master (Totalitys "Mono Below").

### 7.2 Stereo

Kick, Sub und Mid-Bass mono; Pluck-Top, Pad, Supersaw breit; die Breite je Profil an den Referenzen gemessen
(Phosphenes `ref_width.py`).

### 7.3 Sidechain

Der Ghost-Kick ist eine Spur der Partitur: Viertel überall, wo das Profil pumpen will, auch in Breakdown und Intro ohne
hörbare Kick. Je Bus eine Duck-Kurve (Totalitys `Ducker`: Tiefe, Attack, Hold, Release mit Raised-Cosine-Form) nach 2.8:
Sub 10 bis 12 dB, Mid-Bass 6 bis 10 dB, Pad 3 bis 5 dB, Lead-Bus 1 bis 2 dB, Returns 3 bis 5 dB; Tiefe als Automation der
Energie (Breakdown null, zwei Takte vor dem Drop hoch). Die Pump-Tiefe je Band wird an den Referenzen gemessen (13.4).

### 7.4 Bus und Master

Drum-Bus mit leichtem Glue, Bass zweistufig, Master: serielle Kompression (~0,5 dB GR, dann sanft), Clipper bei 4×
Oversampling, True-Peak-Limiter auf −1 dBTP, Lautheit je Profil (2.1). Das kommt aus Totality, das als einziges Geschwister
schon echte Club-Lautheit fährt.

### 7.5 Leveler

Totalitys Leveler: die lauteste Stelle jedes Tracks (der Haupt-Drop) auf das Ziel des Profils; davor die Balance jeder
Stimme gegen die Kick in Fenstern je Rolle (Startwerte aus Dok. 7 und den Referenzen, Totality Phase 18). Zusätzlich misst
er die **Kurzzeit-Lautheit des Breakdown-Peaks gegen den Drop** und korrigiert, wenn der Abstand aus 4 bis 8 LU fällt
(Regel 3 von 2.7). Die Lehre aus Totality gilt hier von Anfang an: geprüft wird, was hörbar ist (Spitzen jeder Stimme gegen
die Kick je 8-Takt-Fenster, tonale Stimme in jedem Drop), nicht nur, was in der Partitur steht.

## 8. Ausgaben

Wie Totality: WAV mit Cue-Marken (Intro-Ende, Breakdown, Build, Drop, Outro; im Set jeder Track und Swap) und dieselben
Cues als JSON; MIDI (SMF 1, PPQ 960, Tempo-Karte, Marker, ein Track je Stimme, Drums mit GM-Zuordnung, Automationen als CC);
Stems, deren Summe exakt die Mischung vor dem Master ist; DJ-Loops (Intro- und Outro-Loops, Drop-Loop); Rekordbox-XML mit
Memory-Cues auf Breakdown und Drop; `.parhset`; OSC-Cues `/parh/...` für Kaleidoscope (Breakdown und Drop sind für ein
Visual die dankbarsten Ereignisse).

## 9. GUI und Quest

**Desktop** (JUCE, Layout aus den Parametertabellen, `PARH_SHOT`-Screenshot-Modus, Englisch): Tabs je Synth mit dem
gespielten Preset und dem Live-Ring (Phosphene), Style-Tab mit den sechs Achsen, **Arrange** mit Layer-Matrix und
Energiekurve (Sperren und Würfeln je Zelle, Zeile und Sektion), **Perform** mit "Breakdown now" und "Drop now" (der Planer
schreibt ab der nächsten 8-Takt-Linie um), Filter-Makro, Sidechain-Tiefe, Delay-Throw, Mutes; Set-Seite; Handbuch-Generator
(`Tools/manual`).

**Quest 2** (wie Totality): nativ, Qualitätsstufen (weniger Unison-Stimmen im Supersaw, weniger Piano-Partialtöne, FDN statt
Faltung), Performer-Oberfläche. Gebaut in Phase 7 (Stand der Umsetzung): die Stufe mit drei Unison-Oszillatoren und vier
Stimmen (das Pad fünf und sechs), zehn Piano-Stimmen, dem halben Orchester und Filtermodellen mit einem Newton-Schritt;
Breakdown/Drop now als gehaltener Pinch, über eine zweite Engine ohne Lücke; die Nebensonne im Raum.

## 10. Vektorisierung und CPU

Wie die Geschwister: Stimmen in Registern (Poly acht Stimmen zu sieben Oszillatoren, Kit zwölf Lanes, Piano-Partialtöne in
Lanes), `Vec.h` für AVX2, NEON und skalar bitgleich. Budget [I]: ein Deck unter 25 % eines Desktop-Kerns, im Blend zwei; auf
der Quest ein Set unter 30 % eines Kerns in der niedrigen Stufe. Die teuerste Stimme ist der Supersaw-Akkord (bis zu acht
Stimmen × sieben plus drei Oszillatoren) in einem Blend zweier Drops.

## 11. Plattformen und Build

Wie Totality: CMake, Visual Studio 2026, AVX2, kein Fast-Math, JUCE aus `ThirdParty/JUCE` oder dem Checkout eines
Geschwisters, `PARH_BUILD_PLUGIN=OFF` für Kern, Renderer und Tests allein; Release über `Deploy\build_release.ps1` (Tests,
pluginval Strenge 10, Handbuch, Installer, Zip); Quest über `Quest/`.

## 12. Parameter, Presets und Modulation

**Presets** (Vorgabe des Nutzers, 29.09.2026: "möglichst 1024 pro Modul", "beim Abspielen natürlich auch entsprechend
angezeigt"). Eine Bank je Klangmodul, anfangs 16 Gruppen zu 64 Presets auf einem Raster von acht Adjektiven (dunkel bis hell) und
acht Nomen der Gruppe (Ephemeris, Totality, Phosphene), erzeugt aus `Tools/presets/bank_spec.py` (Phosphene) nach
`PresetBank.cpp`: Kick, Sub, Kit-Lanes (je Rolle), Bass, 303, Lead, Counter, Pluck, Arp, Pad, Stab, Piano, Streicher,
Chor, Blech, Pauken, FX, Wolke — 18 Bänke, zuerst 18 432 Presets, aus den Rezepturen von 2.6 und durch die Fenster von Dok. 7
geprüft. Eine Gruppe gibt jedem Knopf, den sie kennt, einen Bereich und eine Achse (das Adjektiv: meist die Helligkeit,
das Nomen: meist die Form, oder ein Zufallszug), dazu Filtermodell und Modulation aus ihren Rezepten (Vibrato,
Filterfahrt, PWM, Wavetable-Scan, Tremolo, Schwellung des Bogendrucks, Vokalwandern ...) und ihr Gewicht je Stil. Ein
Preset ist der Klang, nicht die Mischung: Pegel, Panorama, Sends, Duck, Gate, Hochpass und die Knöpfe des Komponisten
bleiben stehen (presetLeaves). Je Preset ein gemessener Pegelausgleich gegen die Standardknöpfe (PresetTrims.inl), damit
ein Wechsel nicht springt; jedes Preset endlich, ohne Denormale, im Pegelfenster, jeder Name in seiner Bank eindeutig.
Beim Piano gehören die Entwurfsknöpfe (Instrument bis Condition) zum Preset; den Entwurf rechnet der Nebenfaden, wenn
der Track lädt.

**Zwei Drittel mehr Klänge (25.12.2026,** Auftrag: "noch deutlich mehr, jeweils den an die Genres angepasste Presets"**).**
202 weitere Gruppen in siebzehn der achtzehn Bänke, zusammen 490 Gruppen und 31 360 Presets. Sie stehen in
`Tools/presets/bank_more.py` und hängen hinter den alten: Ein Index bleibt derselbe Klang, die Bänke sind seither
verschieden groß (`PresetsPerGroup`, `Trims`). Neu ist vor allem, was der Komponist in Dutzenden Tracks vorher nicht
hatte: zwölf gezeichnete Wavetables hinter der Bibliothek (`WaveTableDrawn.cpp`: Orgel, Glocke, Stufen, Rohrblatt, Sopran,
Knurren, Faltung, FM, Treppe, zwei Sägen, Saite, Obertöne), das tiefpassgesteuerte Tor als Pluck, Gleiten, Radio, Phaser
und Flanger, Filz- und Tremolobässe, die 303 mit Hand am Filter, gedämpfte Klaviere, Vinyl- und Gate-Schlagzeug.
Ob eine Gruppe wirklich anders klingt, misst `Tools/presets/variety.py` am Klang selbst (84 Halbtonbänder und 24 Maße der
Bewegung aus `testPresetBank`, PARH_BANK_FEATURES); Gruppen, die einer alten zu nahe standen, wurden nachgeschärft. Zwei
Tracks eines Stils teilen sich eine Klanggruppe jetzt halb so oft (Lead 10 → 5 %, Stab in Acid 33 → 8 %).

*Was ein Schlagzeugpreset nicht nennt, gehört der Spur* (25.12.2026, ein Fehler seit der ersten Bank). `build()` rechnet
alle Presets auf den Knöpfen der ersten Spur aus, der geschlossenen Hi-Hat, und schrieb in jedes auch deren
Grundeinstellung hinein: Tiefensperre bei 3 kHz, volles Metallrauschen. Toms, Congas, Snares, Rides und Becken klangen
deshalb wie dünne Hi-Hats, und ihr Pegelausgleich hob sie dafür um bis zu 24 dB. Jetzt trägt ein Preset nur, was seine Gruppe
nennt; den Rest gibt `presetKnobs` aus den Grundwerten der Spur, auf der es spielt. Gemessen wird jedes auf seiner eigenen
Spur, gegen deren Standardklang und so oft angeschlagen, wie ihre Rolle spielt.

*Der Pegelausgleich gehört zum Klang, nicht auf den Regler* (25.12.2026). Der Komponist schrieb ihn auf den Pegelknopf der
Stimme: Knopfstand plus Ausgleich. Im Plugin stehen auf den Knöpfen aber die Werte des letzten Tracks, und so wuchs er von
Track zu Track, nach elf Tracks standen der Bass 54 und der Chor 29 dB daneben; die Lautheitsregelung fängt höchstens 10
davon. Jetzt steht der Ausgleich nur im Preset. Das Deck schlägt ihn aus dem `SoundPick` nach und rechnet ihn beim Spielen
dazu (`Deck::played`), der Regler bleibt, wo Mischung oder Hand ihn hinstellen. Ein von Hand gewähltes Preset bringt seinen
eigenen mit (`Engine::setPresetTrim`), bis der nächste Track beginnt; Vorhören, Rückgängig und gespeicherte Klänge führen ihn
mit. `testComposeAgain` komponiert zehn Tracks einmal von frischen Knöpfen und einmal von denen des Vorgängers: gleiche Sätze.

**Die Wahl des Komponisten**: je Track und Synth eine Gruppe nach den Stilgewichten des (gemorphten) Profils, dann eines
ihrer Presets (Einheit `sounds`, compose.pick_sounds; mit compose.use_ratings wiegen die Bewertungen des Spielers mit),
als `SoundPick` und Knopfsätze am Anfang des Tracks in der Partitur (Programmwechsel, Totality).

**Die Anzeige beim Abspielen**: die Engine meldet, welcher Track die Knöpfe stellt (soundsVersion, leadDeck); das Plugin
zeigt über den Knöpfen jedes Synths sein laufendes Preset (Gruppe und Name) und eine Zeile "Sounds: ..." für den Track,
der spielt; im Set wechselt die Anzeige mit dem Track, der die Knöpfe hat. `parh_render` druckt die Wahl, der Plan-JSON
enthält sie, die MIDI-Datei trägt je Synth und Track einen Programmwechsel (Bank aus der Gruppe, Programm aus dem Index).

**Modulation** (Vorgabe des Nutzers: "genügend Modulationsmöglichkeiten in hinreichender Komplexität"). Jede melodische
Stimme bekommt den Block von Ephemeris und Phosphene (Modulation.h): eine Mod-Hüllkurve (ADSR), vier LFOs (sieben
Formen, frei oder taktsynchron, Neustart je Note, Einblenden) und eine Matrix mit acht Slots. Quellen: LFO 1 bis 4, die
Mod-Hüllkurve, die Filterhüllkurve, Velocity, Tonhöhe, ein Zufallswert je Note, dazu neu das **Modrad** (perform.wheel,
MIDI CC 1) und der **Kanaldruck** als Hand des Spielers und die **Energie** der Partitur (0 bis 10 als 0 bis 1), damit
ein Preset mit dem Track atmet. Ziele je Stimme, was ihr Modell hergibt:
- Poly (sechs Stimmen): wie Phosphene (Tonhöhe, zweiter Oszillator, Pulsbreite, Wavetable-Position, FM-Index, Cutoff,
  Resonanz, Filtermodus, Pegel, Panorama), dazu Detune und die Tiefe des Trance-Gates;
- Bass und 303 (Totalitys Mono-Synth, bisher ohne Block): Tonhöhe, Pulsbreite, Cutoff, Resonanz, Hüllkurvenhub, Drive,
  Pegel, Panorama;
- Piano: Hammerhärte und Anschlagpunkt je Note, Pegel, Panorama, Tonhöhe (Drift als Drehung der modalen Zeiger);
- Streicher: Bogendruck, Bogengeschwindigkeit, Bogenposition, Tiefe und Rate des Vibratos, Tonhöhe, Pegel, Panorama;
- Chor: Vokal, Spannung (Rd), Hauch, Vibrato, Formantverschiebung, Tonhöhe, Pegel, Panorama;
- Blech: Atemdruck, Schmettern, Lippenspannung (Tonhöhe), Vibrato, Pegel, Panorama;
- Pauken: Tonhöhe (das Pedal), Härte, Anschlagpunkt, Abklingen, Pegel, Panorama;
- Kick und Kit behalten ihre Hüllkurven und Musterknöpfe (Dichte, Pan-Wanderung), die FX ihre Familienpresets.
Alles auf dem absoluten Sampletakt und dem Beat (bitgleich über Blockgrößen), die LFOs auf dem Steuerraster der Stimme;
die Kosten je Stimme im Budget (Test).

## 13. Tests und Messungen

### 13.1 Selbsttest (`parh_selftest`, Muster Totality)

Determinismus (Blockgrößen 1, 37, 512; Takt allein gleich Takt in Folge; Vektorpfade bitgleich), die Constraints der Form
auf der Partitur (Sektionsgrenzen mod 8, Wechsel auf 16/32, genau ein Haupt-Drop, Lead nicht vor dem ersten Breakdown, kein
Lead in Intro/Outro, letzter Takt vor dem Drop fast leer, Gesamttakte mod 32), Pockets (Energie unter 150 Hz nur von Kick,
Sub, Mid-Bass), Duck-Kurven (Tiefe und Release gegen den Sollwert), Kick-Stimmung gegen den Bassgrundton, Motiv-Fassungen im
Ähnlichkeitsfenster, Memorisierung, Balance und Hörbarkeit gegen die Kick (Totalitys `testBalance`), Breakdown-Drop-Abstand.

### 13.2 Vektor-, Host- und Build-Tests

vectest (AVX2, NEON-Shim, skalar), hosttest, vst3test (ohne die MIDI-CC-Parameter des Wrappers, Totality e1531e9), pluginval
Strenge 10, Golden-Files je Profil.

### 13.3 Hörprüfung

Hörrunden des Nutzers je Phase (Abschnitt 14), mit Dateien je Profil und Seed; Bewertungen fließen in den Ranker.

### 13.4 Referenzmessung

Referenzen über YouTube wie bei Totality (`Tools/fetch_refs.py`), nur Statistiken im Repo, Audio außerhalb (Liste vorher
bestätigen, Vorschlag 16.2). Die Titel aus Dok. 2 je Profil, von mir ergänzt (markiert mit +) auf etwa fünf je Profil;
die Ergänzungen sind Vorschläge und brauchen die Freigabe:
- Dream House: Robert Miles *Children* (liegt lokal vor), *Fable*; Zhi-Vago *Celebrate the Love*; Dreamland.
- Acid: Hardfloor *Acperience 1*, *Lost in the Silver Box*; + Union Jack *Two Full Moons and a Trout*; + Emmanuel Top
  *Acid Phase*; + Jam & Spoon *Stella*.
- Progressive: Sasha *Xpander*; + BT *Flaming June*; + L.S.G. *Netherworld*; Northern Exposure (Mix-Auszüge); Markus Schulz.
- Cinematic/Uplifting: Andy Blueman *Time to Rest*, *Florescence*; Sasha *Xpander: Refracted* (Orchester); Hybrid
  *Wide Angle*; + Aly & Fila, Arctic Moon, SoundLift (je ein Titel).
- Deep/Ambient: Chicane *Offshore*, *Saltwater*; Delerium *Silence* (Chillout-Mix); Energy 52 *Café del Mar* (Ambient-Mix).

Gemessen mit Totalitys `analyze_ref.py` und Phosphenes `ref_*.py`: Tempo, Sektionsgrenzen (Foote-Neuheit) und ihre Längen
in Takten, Kick-Grundton gegen Tonart, Bass-Onsets relativ zum Kick-Raster (Offbeat, Rolling, Gallop), Hat-Dichte,
Bandbalance, Breite, Lautheit und Crest; neu: **Pump-Tiefe je Band** (Hüllkurvenmodulation bei Viertelrate in Sub, Mid-Bass,
Mitten, Höhen), **Breakdown-Drop-Abstand** (Kurzzeit-LU), Halllänge im Breakdown gegen Drop (Abklingen nach Stopps),
Supersaw-Breite.

### 13.5 Evaluation (Dok. 9, 10)

Die strukturellen Metriken von Dok. 10 auf dem Render statt auf der Partitur: Neuheitskurve gegen die geplanten
Sektionsgrenzen (hört man die Sektionen?), Anteil der Grenzen auf Vielfachen von 8 (der "DJ-Tauglichkeits"-Proxy aus Dok.
10), Drop an der geplanten Stelle, Breakdown-Drop-Abstand 4 bis 8 LU, Tonart auf dem Audio gegen die geplante, Pump-Tiefe
und Bandbalance im Korridor des Profils; ein Evaluationsbericht wie Totalitys `eval_report.py`. FAD/CLAP gegen die Referenzen
höchstens als Nebenzahl (Dok. 9: sie sagen nichts über Drop-Timing oder DJ-Tauglichkeit).

## 14. Phasen und Meilensteine

Die Reihenfolge ist verbindlicher als der Umfang. Nach Phase 1 gibt es den ersten hörbaren Prüfstein, nach Phase 4 ist das
Produkt inhaltlich komplett.

| Phase | Inhalt | Prüfstein |
|---|---|---|
| **0 Gerüst** | Repo, CMake, Modulkopie (Totality-Gerüst, Phosphene-Stimmen), Parametersystem, Clock, Partitur mit Sektionen, Layer-Matrix, Energiekurve und Ghost-Kick, `parh_render`, Selbsttest-Skelett | `parh_render` gibt Stille mit Tempo-Karte und Sektionsmarken aus; Vektortests grün |
| **1 Ein Loop, der pumpt** | Kick (drei Schichten, gestimmt), Sinus-Sub und Offbeat-Mid-Bass, Ghost-Kick-Duck je Bus, CH/OH/Clap, Supersaw-Akkord mit Trance-Gate, Platte und Halle, Master; erste Referenzmessung (nach Freigabe der Liste) | zwei Minuten Uplifting-Groove, der pumpt wie die Referenzen; Pocket- und Duck-Tests grün; Pump-Tiefe und Kick gegen die Referenzen |
| **2 Form und Energie** | Planer (Grammatik, Layer-Matrix, Energiekurve, Breakdown-Dramaturgie, Mini-Breaks, Pre-Drop-Vakuum), Snare-Roll, Riser, Crash, Filter- und Hallkurven, Harmonie mit den Kernprogressionen, Pad und Pluck, Leveler mit Breakdown-Drop-Abstand | ein ganzer Uplifting-Track aus Kick, Bass, Pad, Pluck, Drums und FX; Form-Constraints grün; Breakdown-Drop 4 bis 8 LU gemessen; Neuheitskurve trifft die Sektionen |
| **3 Die Melodie** | Motiv und Fassungen, Lead-Regeln, Counter, Arp, rhythmisierte Akkorde; Korpus Stufe A aus VORTEX mit Memorisierung; Kandidaten | Hörrunde: nachsingbares Motiv, Breakdown, der berührt; Memorisierungstest grün |
| **4a Das Piano** | physikalisches Modell nach 5.8: Mensur, gekoppelte modale Saiten, Stulov-Hammer, Kirchhoff-Carrier und Längsmoden, Resonanzboden aus der Plattenphysik, Mitschwingen, Dämpfer und Halbpedal, Mechanik; Kalibrierrate auf dem Nebenfaden | Inharmonizität, zweistufiger Abfall, Phantompartialtöne und Spektralschwerpunkt über der Velocity gegen Einzelton-Aufnahmen (nur Statistiken); Hörrunde |
| **4b Das Orchester** | Sektionsstreicher (Bogenreibung, Korpus), Chor mit LF-Quelle, Brass (Lippenventil, Rohr), Pauke (luftbelastete Membran) nach 5.9 | Hörrunde gegen die Divide-down- und Supersaw-Flächen; CPU im Budget |
| **4c Die Sub-Genres** | 303 mit Kurven (Acid), Drift und Granular (Deep), Progressive-Groove, Dream House mit dem Piano, Cinematic mit dem Orchester; fünf Profile mit Morph; Kalibrierung gegen die Referenzen | je Profil ein Track im Korridor seiner Referenzen; Hörrunde je Profil |
| **5 Set und Ausgaben** | Decks, DJ-Mixer, Blends, Tonartenreise, Dramaturgien, Profil-Reise; MIDI, Stems, Loops, Cues, Rekordbox, OSC, `.parhset`, Sperren und Würfeln | ein Zwei-Stunden-Set aus einem Seed; Determinismus; Blend-Test; Evaluationsbericht |
| **5b Klangbänke und Modulation** | Modulationsblock für Bass, 303, Piano, Streicher, Chor, Blech und Pauken, Poly erweitert (Modrad, Druck, Energie); 18 Bänke zu 1024 aus `bank_spec.py` mit Pegelausgleich (12); die Wahl je Track und Synth (`sounds`), SoundPick und Programmwechsel in Partitur und MIDI, die Anzeige des laufenden Presets | jede Bank 1024, jedes Preset endlich und im Pegelfenster; Modulation bei Blockgrößen 1, 37 und 512 bitgleich; `parh_render` nennt je Track die Presets; Kalibrierung mit gewählten Presets |
| **6 GUI** | Tabs, Arrange mit Matrix und Energie, Perform mit Breakdown/Drop jetzt, Preset-Menüs (16 Gruppen zu 64, Nutzer-Presets) und das laufende Preset je Synth, Modulationsseiten, Handbuch | Standalone und VST3 bedienbar; pluginval Strenge 10 |
| **7 Quest** | NDK-Build, Qualitätsstufen, Performer-Oberfläche | Set läuft auf der Quest 2, auch im Blend |
| **8 Qualität und Release** | Hörrunden, Nachkalibrierung, Installer, Handbuch, Social Preview | v1.0 |
| **(9) Stufe B** | kleiner Transformer für Lead und Piano (Phosphene), nur wenn Stufe A generisch klingt | Hörrunde, Memorisierung |

## 15. Risiken

1. **Generische Melodien** (größtes Risiko; Dok. 8: "Melodien aus einfachen Regeln klingen schnell generisch"). Trance lebt
   vom Motiv. Gegenmittel: Korpus Stufe A früh (Phase 3), Kandidaten und Ranker, Motiv einzeln würfelbar, Stufe B als Reserve.
2. **Kitsch gegen Kanon**: zu viel Euphorie wird Eurodance (das lokale "Trance Collection" zeigt die Nachbarschaft). Gegenmittel:
   Profile an echten Referenzen kalibriert, Moll und die Voicing-Regeln hart.
3. **Synthetisches Orchester und Piano** klingen billig (Cinematic, Dream House); Samples und neuronale Modelle sind
   ausgeschlossen (16.1). Gegenmittel: der historische Synth-Klang zuerst (JP-8000- und Streichermaschinen-Flächen sind
   für Trance bis etwa 2007 authentisch), das Piano "leicht dumpf" wie Dok. 5 es will, Messung an den Referenzen,
   Hörrunde in Phase 4 und Nachbessern der Modelle.
4. **Club-Lautheit ohne Plattmachen**: −8 LUFS bei 4 bis 8 LU Abstand Breakdown → Drop. Gegenmittel: Totalitys Master,
   Leveler mit gemessenem Abstand, Oversampling an allen Nichtlinearitäten.
5. **Memorisierung bekannter Tracks** über die Fan-Transkriptionen. Gegenmittel: keine Tonhöhenmodelle aus ihnen, Test gegen
   jeden Takt, Kandidat verworfen bei Treffer.
6. **Überlappung mit Phosphene**: Supersaw und 303 teilen sich beide; ohne die klare Grenze aus 2.2 werden die Profile Acid
   und Uplifting zu langsamem Psytrance. Gegenmittel: Offbeat-Bass, natürliches Moll, kein Psy-FX als harte Regel.
7. **Referenzen aus YouTube**: verlustbehaftet, teils Radio-Edits (die Form ist dann gekürzt). Gegenmittel: Extended Mixes
   suchen, nur Statistiken, Liste vorher bestätigen.
8. **Name**: "Parhelion" vor dem Release gründlich prüfen (Umbra war vergeben).
9. **Quest-Budget** mit Supersaw-Akkorden auf zwei Decks. Gegenmittel: Qualitätsstufen ab Phase 1.

## 16. Entscheidungen des Nutzers

### 16.1 Getroffen (29.09.2026)

1. **Eigenes Projekt** in `G:\Tools\VRAudio\TranceGenerator`, nicht in Noctuary integriert (stehende Regel).
2. **Name: Parhelion**, Präfix `parh` (Kandidaten waren Parhelion, Heliacal, Anthelion; vor dem Release gründlich prüfen,
   Risiko 8).
3. **Piano und Orchester synthetisch**: modales Piano, Sektionsstreicher, Chor, Brass, Pauke; keine Samples, auch keine
   Field Recordings (5.8 bis 5.10).
4. **Keine neuronale Audio-Ebene**, auch nicht als spätere Offline-Stufe (Dok. 8 und 10 empfehlen sie; 1, Nicht-Ziele).
5. **Standardprofil Uplifting/Cinematic**, zuerst kalibriert (6.7).
6. **Keine Agenten** bei der Arbeit an diesem Projekt (stehende Regel).
7. **Jeder Baustein nach dem Stand der Technik** (2.12), das Piano physikalisch am Vorbild Pianoteq (5.8); Streicher, Brass
   und Pauke ebenfalls physikalisch (5.9).

### 16.2 Vorschläge, bestätigt am 29.09.2026 ("Ansonsten fange gerne an mit der Implementierung")

1. **Korpus**: die EMP-Packs (1358 Loops) für die Tonhöhen- und Rhythmusmodelle, die 5452 Fan-Transkriptionen nur für
   Aggregate und die Memorisierungsprüfung (2.9, 6.6).
2. **Referenzliste** (13.4) über YouTube wie bei Totality, nur Statistiken im Repo, Audio außerhalb; das Laden frage ich mit
   der konkreten Liste an, bevor es losgeht.
3. **Quest**: ja, der komplette Generator auf dem Gerät, wie bei allen Geschwistern.
4. **Bausteine** aller vier Geschwister, Gerüst aus Totality (Abschnitt 4).
5. **GUI und Handbuch Englisch**, Plan und Journal Deutsch.
6. **Im Host gilt das Host-Tempo**; Tempoverläufe eines Sets kommen über den MIDI-Export (wie Totality).
7. Die Phosphene-Regel **"keine kleine None in der Fläche"** gilt auch hier (2.5).

## 17. Literatur (Auswahl, je Baustein)

Die vollständige Quellenliste steht in Dok. (Quellen); hier nur, was Parhelion über das Dokument hinaus oder an zentraler
Stelle benutzt.

- Szabo, A. (2010). How to Emulate the Super Saw. Abschlussarbeit, Stockholm. (Supersaw, über Phosphene)
- Eigenfeldt, A.; Pasquier, P. (2013). Evolving Structures for Electronic Dance Music. GECCO. (Planer)
- Pachet, F.; Roy, P. (2011). Markov Constraints: Steerable Generation of Markov Sequences. Constraints 16(2). (Melodik)
- Begleiter, R.; El-Yaniv, R.; Yona, G. (2004). On Prediction Using Variable Order Markov Models. JAIR 22. (Korpus Stufe A)
- Knees, P. et al. (2015). Two Data Sets for Tempo Estimation and Key Detection in Electronic Dance Music Annotated from User
  Corrections. ISMIR. (Tonartverteilung)
- Grosz, P. et al. (2025). An Outline of the Narrative Grammar of Electronic Dance Music. Musicae Scientiae. (Sektionen,
  über Phosphene)
- Butler, M. J. (2006). Unlocking the Groove. Indiana UP. (Hypermetrum)
- Farbood, M. (2012). A Parametric, Temporal Model of Musical Tension. Music Perception 29(4). (Energiekurve)
- Foote, J. (2000). Automatic Audio Segmentation Using a Measure of Novelty. ICME. (Evaluation)
- Yadati, K. et al. (2014). Detecting Drops in Electronic Dance Music. ISMIR. (Evaluation, falls nötig)
- Fletcher, H. (1964). Normal Vibration Frequencies of a Stiff Piano String. JASA 36(1). (Piano)
- Weinreich, G. (1977). Coupled Piano Strings. JASA 62(6). (Piano)
- Bank, B.; Zambon, S.; Fontana, F. (2010). A Modal-Based Real-Time Piano Synthesizer. IEEE TASLP 18(4). (Piano)
- Smith, J. O.; Van Duyne, S. A. (1995). Commuted Piano Synthesis. ICMC. (Piano)
- Klatt, D. H. (1980). Software for a Cascade/Parallel Formant Synthesizer. JASA 67(3). (Chor, über Ephemeris)
- Werner, K. J.; Abel, J. S.; Smith, J. O. (2014). A Physically-Informed, Circuit-Bendable, Digital Model of the Roland
  TR-808 Bass Drum Circuit. DAFx. (Kick, über Totality)
- Dattorro, J. (1997). Effect Design, Part 1. JAES 45(9). (Platte, Halle)
- Giannoulis, D.; Massberg, M.; Reiss, J. D. (2012). Digital Dynamic Range Compressor Design. JAES. (Bus, Master)
- Flash, T.; Hogan, N. (1985). The Coordination of Arm Movements. J. Neuroscience 5(7). (Automationskurven)
- ITU-R BS.1770-4, EBU R 128 (Lautheit).
