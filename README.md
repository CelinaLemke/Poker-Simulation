# Poker.E V6 – Vergleich der Postflop-Methoden

P1: historische Pluribus-Policy und Open-Range-Matrizen unverändert. P2: bestehende Preflop-Ranges und Sizes, Postflop klassische Outs/Pot Odds plus konservative, editierbare Preisgrenzen für gemachte Hände in StrategyUtils.cpp. P3/P4: gleiche Outs/Pot-Odds-Methode mit unterschiedlichen Value-Bet-Frequenzen und Preisgrenzen, ohne reine Air-Bluffs. P5/P6: unverändert 72 Monte-Carlo-Samples je Equity-Abfrage, gegen zufällige gegnerische Karten. Keine echte GTO-Policy. Die bisherige valueThreshold-Einstellung wird nur noch bei P5/P6 ausgewertet. P3/P4 verwenden loose, aggression und betScale. Preflop-Ranges aller Spieler und main.cpp unverändert.

Outs: einzelne unbekannte Karten zählen nur einmal (Flush, Straight, Set, eigene Two Pair). Pot Odds berücksichtigen nur den erreichbaren Pot inklusive Call. Normale Calls: Trefferwahrscheinlichkeit für die nächste Karte; bei Flop-All-in ohne weitere Setzmöglichkeit für Hero: zwei Karten. Outs können dirty sein und sind keine echte Showdown-Equity. Gemachte Hände werden über heuristische Preisgrenzen und Value-Bets gespielt.

Mac: im Projektordner kompilieren und 20 Sessions mit unterschiedlichen Seeds ausführen:

```bash
g++ -std=c++17 -O2 main.cpp BettingRound.cpp HandEvaluation.cpp Pot.cpp Bots/*.cpp -o poker
bash run_sessions.sh 20 1 | tee sessions.txt
```

Jede Session startet mit sechs neuen Stacks à 170 Cent, endet beim letzten Spieler und zeigt Handanzahl, Hand-Winrate pro Spieler und Sessiongewinner. Split-Pot-Empfänger zählen als Handgewinner. Einzelne Handtabellen werden in der Batch-Ausgabe unterdrückt. Eine komplette Session mit allen Händen: `./poker 0 42 | tee session.txt`.

Die folgenden Hinweise stammen aus V5; Angaben zu MC für P2–P4 sind durch V6 ersetzt.

# PokerSimulation NL2 (C++17)

Fortlaufende 6-max-Session mit festen Blinds ohne Rebuys und ohne Rake.
Alle Beträge intern in Cent: 170 Buy-in (= 85 BB), SB 1, BB 2.
Gesamtsumme 1020 Cent. Spieler mit 0 Cent nach Auszahlung scheiden aus.
Der Button wandert zum nächsten besetzten Sitz; Heads-up: Button ist SB.
Es werden keine neuen Spieler gesetzt. Stacks bleiben zwischen Händen erhalten.

## Starten

```sh
g++ -std=c++17 -O2 -Wall -Wextra -pedantic main.cpp BettingRound.cpp HandEvaluation.cpp Pot.cpp Bots/*.cpp -o poker
./poker 0 42
./poker 100 42
./poker 0 42 --quiet
./poker --demo
```

`0` (auch Standard ohne Argumente) bedeutet bis nur noch ein Spieler Chips hat.
Eine positive Zahl begrenzt die Session auf so viele Hände; falls mehrere Spieler
übrig sind, wird kein Gewinner erklärt. Der zweite Parameter ist der Seed.
Standardmäßig erscheint pro Hand eine kompakte Einsatztabelle, keine Stack-Tabelle.
P1–P6 bleiben sichtbar, ausgeschiedene Spieler: keine Karten, alle Zahlen 0.
Die Zahl in Klammern hinter P1–P6 ist der Stack vor den Blinds.
Start = tatsächlich gezahlte Blinds (SB 1, BB 2, bei Shortstack ggf. weniger).
Preflop/Flop/Turn/River = zusätzlicher Nettoeinsatz auf dieser Street in Cent
(Blinds sind bereits in Start enthalten). Mehrere Aktionen werden in Reihenfolge
angezeigt: Ch = Check, C = Call, R = Bet/Raise, F = Fold, AI = All-in,
U gefolgt von Betrag = Rückerstattung eines ungecallten Einsatzes.
Beispiel: -1 U1 im Preflop bedeutet 1 Cent des zuvor gezahlten Blinds zurück.
0 ohne Kürzel bedeutet keine Aktion; 0 F bedeutet Fold ohne weiteren Einsatz.
Ein Raise auf 5 Cent vom SB aus trägt weitere 4 Cent in Preflop ein.
Pot = bisheriger Gesamtpot: vorherige Pot-Spalte plus Summe der neuen Einsätze.
Total = tatsächliche Pot-Auszahlung an den/die Gewinner, Pot danach 0.
Kein Netto-Profit; die eigenen Einsätze sind in der Auszahlung enthalten.
Jede Street prüft Pot-Summe und Chip-Erhaltung, jede Auszahlung ihre Summe.
Nicht aufgedeckte Boardkarten zeigen `-`. `--quiet` zeigt nur Tischbesetzung
und Schlussstatistik. Alle Stacks werden intern unverändert weitergeführt.
Winrate = Hände mit Pot-Auszahlung / gespielte Hände des jeweiligen Bots.
Split- oder Side-Pot-Gewinner zählen jeweils als ein Handgewinn. Das ist
keine finanzielle Winrate (BB/100).
`--demo` nutzt die alten synthetischen Teststacks, NICHT NL2-Stacks.
Ein festes Spielende ist für beliebige eigene Bot-Strategien nicht garantiert.

Windows/MinGW: `-o poker.exe`, dann `./poker.exe 0 42` (PowerShell).

## Dateien und Schnittstellen

- `main.cpp`: Session, unveränderliche Spieler-ID, persistente Stacks, Dealer,
  Austritt nach Bust, getrennte Zufallszahlen für Karten und Bot-Entscheidungen,
  Hände pro Spieler, gewonnene Hände, Winrate und Session-Gewinner.
- `BettingRound.h/.cpp`: bestehende legalisierte Aktionen plus `highestBet`
  und `raiseCount` in ActionContext. Blinds zählen nicht als Raise, auch kurze
  All-in-Erhöhungen zählen für die Strategie als Raise. Minimum-Raise und
  Wiedereröffnung bleiben getrennte Engine-Regeln.
- `Pot.h/.cpp`: bestehende Main-/Side-Pots, Split, Odd Chip, Fold-Beiträge.
- `HandEvaluation.h/.cpp`: vorhandene Handbewertung (Format `h14` statt `Ah`).
- `Bots/Bot.h/.cpp`: Kontext und Dispatcher. Gegner öffentlich und in
  Sitzreihenfolge ohne eigenen Sitz; `seatCount` passt sich pro Hand an.
  `dealer` und `action.playerIndex` beziehen sich auf die aktuelle kompakte
  Tischliste. `player.id` bleibt dauerhaft gleich. Keine gegnerischen Hole
  Cards und keine künftigen Boardkarten im Bot-Kontext.
- `Bots/StrategyUtils.h/.cpp`: wiederverwendbare Handcodes, Position,
  legalisierte Betgrößen, Treffer/Draw-Erkennung, Pot Odds und Equity.
- `Bots/P1.cpp`: empirische Pluribus-Policy mit skalierten Betgrößen.
- `Bots/P2.cpp`: Simulation, explizite Population-ABC-Ranges.
- `Bots/P3.cpp`: Tight-aggressive.
- `Bots/P4.cpp`: Loose-passive.
- `Bots/P5.cpp`: Loose-aggressive.
- `Bots/P6.cpp`: Balanced mixed.
- `Bots/MixedStrategy.cpp`: gemeinsam genutzte randomisierte Equity-Heuristik für P3–P6.

## Population: Preflop

Die Open-Range wird an allen Positionen verwendet. `K9sm` und `OJo` als
K9s und QJo gelesen; nur ausdrückliches `+` erweitert eine Handgruppe.
Die einzelnen Handcodes stehen in `Bots/P2.cpp`.

- Open: 66+, A4s–A5s, K9s, Q9s, J9s, 98s, ATo+, KJo+, QJo.
- Facing Open: Value-3-Bet TT+, AQs+, AQo+ wie bisher; weitere Hände aus
  der IP-Call-Range können IP callen.
- Facing 3-Bet: AA/KK 4-betten; sonst IP Call TT–QQ, AJs, AQo, KQs,
  A4s/A5s; OOP fold/check. IP = letzte Position postflop relativ zu allen
  noch nicht gefoldeten, nicht all-in befindlichen Gegnern.
- Facing 4-Bet oder höher: nur AA/KK callen.
- Open 2.5 BB = 5 Cent; 3-Bet 3x vorheriger Gesamteinsatz = 15 Cent nach
  einem 5-Cent-Open. 4-Bet weiterhin 2.3x. Minimum-Raise und Stackgrenzen
  haben Vorrang. P3–P6 nutzen 2.5 BB (P5: 3 BB) / 3x als Preflop-Zielgrößen.

## Population: Postflop

Kein absichtlicher Bluff. Ohne Treffer/echten Draw check/fold. Mit Draws nur
callen, wenn die geschätzte Equity die Pot Odds plus ggf. Sicherheitsmarge
übersteigt. Schwache Paare eher check/call; mit starken Händen Value-Bets,
Top Pair/Overpair mit hoher Equity kann anspielen. Kein Raise mit nacktem Draw.

Equity: 240 Monte-Carlo-Samples je relevanter Entscheidung; zufällige unbekannte
Gegnerkarten, zufällige Runouts; vorhandener HandEvaluator entscheidet inklusive
Split-Anteilen. Keine doppelten Outs, keine Einsicht in echte Gegnerkarten.
Erreichbare Pot-Schichten sind durch den eigenen Einsatz nach Call begrenzt,
Fold-Beiträge zählen, ungewinnbare Side Pots nicht. Gegner mit offenem Call,
die eine Schicht noch erreichen könnten, werden vorsichtshalber als Konkurrenten
gewertet. Pot Odds = effektiver Call / erreichbarer Pot inklusive Call.
Diese Rechnung ist eine Näherung: keine zukünftigen Bets, keine Fold Equity,
keine gewichteten Gegner-Ranges, keine Implied Odds, kein empirisches NL2-Modell.
Value-Raises sind Equity-Heuristik, nicht allein aus Pot Odds ableitbar.

Aus der Python-Vorlage übernommen: Handtyp-/Positionsidee, getrennte Streets,
Check/Fold, Top Pair/Draw-Erkennung, relative Größen und Pot Odds. Nicht
übernommen: doppelte Handbewertung, hartcodierte 50/100-Blinds, 5-BB-Open,
reine Outs-Addition und pauschale River-Bluffs. Kein Python-Laufzeitbedarf.

## Tests

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Ursprüngliche vier Testgruppen: Engine (Pots, Split, kurze Raises, kurze Blinds, Evaluator),
feste Demo, Session mit Handlimit, Population (Ranges, IP/OOP, 4-Bet,
Postflop Check/Fold, Draw, capped Side-Pot Odds). Assertions in Debug aktiv.
Zusätzlich 30 Sessions mit Seeds 1–30 bis zum Gewinner (100000 Handlimit
als Schutz): alle beendet, 4359 Hände, überall 10.20 EUR erhalten.
Das ist ein Funktionstest, keine belastbare Performance-Evaluation.

## Grenzen

Feste Blinds, keine Rebuys, kein Rake, keine Antes, kein Seat-Ersatz, vereinfachter
Moving Button statt sämtlicher Casino-Dead-Button-Regeln. Die letzten zwei
Spieler spielen Heads-up. Die Simulation ist ein Lernprojekt, keine Aussage
über profitables Echtgeldspiel. Die vereinfachten Gegnerstrategien und das fehlende Rake-Modell
verzerren jede Aussage über echtes NL2.

## Aktualisierung: P und Trash

P1 ist ein empirischer, gemischter Bot aus `data/pluribus_results.xlsx`.
Die Datei enthält 10.000 Rohlogs; 9.992 konnten mit dem unten dokumentierten
ACPC-Parser verarbeitet werden (8 verworfen), daraus 15.145 Entscheidungen.
Die Aktionen werden aus dem Log rekonstruiert, nicht aus nachträglichen
Gewinnen ausgewählt. `Matrix` enthält Gewinnsummen, keine Strategie.
Die neue Open-Raise-Matrix in P1.cpp ersetzt die bisherige unraised-Preflop-Policy. Die alten Rohlogs liefern weiterhin die Antworten auf Raises und Postflop-Policy sowie historischen Betgrößen.

- Preflop: Position, Starthand, Anzahl Raises, Pot-Odds-Preisklasse;
  bei kleinen Stichproben hierarchische Rückfallgruppen und Glättung.
- Postflop: Street, eigene Hand-/Draw-Kategorie aus bestehender Engine,
  Preisklasse, Raises, IP/OOP, Heads-up/Multiway; bei dünnen Daten breitere
  Gruppen. Keine fremden Hole Cards oder zukünftige Boards im Modell.
- Aktionen werden entsprechend der beobachteten Häufigkeiten gewürfelt.
  Raises nutzen historische Größenquantile: Open in BB, Preflop-Reraise
  als Multiplikator des vorherigen Einsatzes, Postflop als Anteil des Pots
  nach Call. Die vorhandene Engine legalisiert die Beträge.
- Originaldaten 6-max/100 BB; NL2/85 BB und später Short-handed sind
  Übertragungen. HU-Button wird als BTN angenähert, nicht neu trainiert.
  Keine vollständige Pluribus-Strategie, kein Solver, keine Garantie für GTO.
  Daten sind dünn bei seltenen Raises/Hands; die Pot-Odds-Klassen sind
  vereinfachte Zustandsmerkmale, keine vollständigen Betting Histories.

P3–P6 nutzen vier verschiedene, absichtlich unperfekte Mischungen aus Equity,
Pot Odds, Value Bets, Positionsvorteil und zufälligen Bluffs/Betgrößen.
Keine echte GTO-Berechnung. P2 ist die Population-Strategie mit den aktualisierten Ranges.

`Bots/PluribusData.h` enthält alle generierten Daten und wird mitkompiliert.
Kein Python und kein Excel zur Laufzeit nötig. Optional neu erzeugen:

```sh
python3 tools/extract_pluribus.py
 g++ -std=c++17 -O2 tools/train_policy.cpp Bots/StrategyUtils.cpp HandEvaluation.cpp -o train_policy
 ./train_policy data/observations.tsv data/fold_matrix.tsv Bots/PluribusData.h
```

Die Betgrößen wurden für NL2 neu aus den historischen Logs aufbereitet.
Stacks können im Laufe der Session über 170 Cent wachsen; entsprechend
können auch große Pots und All-ins entstehen. Kein künstliches Einsatzlimit.

## V5: Ranges bearbeiten

- In Bots/P1.cpp stehen die sechs gelieferten OR-Matrizen direkt als Hand/Prozent-Paare. Fehlende Hände = 0 Prozent. Die Handlabels wurden auch bei verschobenen LaTeX-Spalten übernommen. BB ist als Isolation gegen Limper interpretiert; Heads-up-Button als BTN. Historische Größen können je Position durch feste BB-Zahlen oder Multiplikatoren ersetzt werden (0 = historisch). Optional können mit useCustomResponses und customResponses auch Antworten auf Raises überschrieben werden; Standard bleibt historisch.
- In Bots/P2.cpp bis P6.cpp stehen jeweils sechs Zeilen für UTG, MP, CO, BTN, SB, BB. Die Spalten sind Open, Call vs Open, 3-Bet, Call 3-Bet IP, Call 3-Bet OOP, 4-Bet, Call 4-Bet, Open BB, 3-Bet-Faktor, 4-Bet-Faktor, 3-Bet-Frequenz bei Überschneidung mit Call-Range. `TT+` umfasst TT bis AA, `ATo+` umfasst ATo bis AKo. Leerer String = keine Hand. P2 benutzt die vorgegebenen Ranges zunächst für alle Positionen und callt gegen Opens nur IP.
- P3–P6 haben unterschiedliche modellierte Ranges und Frequenzen, keine Solver-Ranges. TT wird in allen Positionen bei ungeöffnetem Pot geraist; gegen ein Open ist TT in Call- und 3-Bet-Range. Postflop bleibt die Equity-Heuristik. Die vier Postflop-Größen pro Street werden zufällig ausgewählt und mit style.betScale multipliziert.
- Die Tabelle mit Startstacks in Klammern stammt unverändert aus V4.
- Nach Änderungen neu kompilieren.
