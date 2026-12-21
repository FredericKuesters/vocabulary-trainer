# Vokabeltrainer – neue Anforderungen von Frédéric (10.12.2026)

> Für Claude: Diese Datei ergänzt README, CLAUDE.md und TESTPLAN.md. Nicht sofort umsetzen. Jeden Punkt als eigenen Meilenstein mit Phase 1/2 und Frédérics Go. Alle Regeln aus CLAUDE.md gelten weiter (Engine ohne Ein-/Ausgabe, Datenformat nur nach Absprache, keine offiziellen Listen als Vorlage, alles auf Englisch im Code).

## Reihenfolge (von Frédéric bestätigt)
1. Menüführung
2. A2-Inhalte (Startnachricht liegt in der Vokabeltrainer-Übersicht)
3. Lückentexte
4. Grammatikpakete
5. Vorlesen (Hören)
6. Diktat
7. Handy- und Web-Version
8. Nachsprechen (nur wenn der Aufwand vertretbar ist)
9. Mini-Zertifikatstest pro Niveau (neu, 14.12.2026, später)
10. Weitere Sprachen (neu, 14.12.2026, später)
11. Verteiltes Wiederholen (neu, 14.12.2026, später)
12. Kapitel-Fortschritt mit Grammatik und Lückentexten (neu, 14.12.2026, später)

## 1. Menüführung
- Aus jedem Menü direkt springen können, statt mehrfach 0 zu drücken: **Ende**, **zum Kapitel**, **zum Niveau**, **Hauptmenü**.
- **Beides:** feste Buchstaben-Kürzel, die überall gleich sind (Vorschlag: `q` Ende, `h` Hauptmenü, `n` Niveau, `k` Kapitel) **und** eine sichtbare Leiste mit diesen Sprüngen am Ende jedes Menüs.
- Fortschritt wird vor jedem Sprung gespeichert.

## 3. Lückentexte
- Grundlage: die vorhandene Spalte `example_sentence`. Das gesuchte Wort wird im Satz durch eine Lücke ersetzt.
- Zwei Formen: **Auswahl** (z. B. 4 Wörter, eins passt) und **frei eintippen**. Welche wann, wird in Phase 2 entschieden; Vorschlag: niedrige Lernfächer Auswahl, höhere Fächer frei eintippen.
- Bedeutungspaare (z. B. sein → ser/estar) eignen sich besonders: Der Satz entscheidet, welches Wort passt.
- Später möglich: mehrere gelernte Wörter in einem Satz.

## 4. Grammatikpakete
**Freischaltung (bestätigt):** Grammatik hängt an den Lernfächern des Kapitels. Sind alle Wörter eines Kapitels aus Fach 0 heraus, wird Grammatikpaket 1 frei; aus Fach 1 heraus → Paket 2 usw.

**Vorschlag für Aufbau und Abfrage** (Frédéric hat um einen Vorschlag gebeten, in Phase 2 abstimmen):

Jedes Paket hat vier Teile, kurz und in dieser Reihenfolge:
1. **Regel in 2–3 Sätzen auf Deutsch**, mit einem Vergleich zum Deutschen („Anders als im Deutschen …“).
2. **3–5 Beispielsätze**, möglichst mit Wörtern aus genau diesem Kapitel, damit Wortschatz und Grammatik zusammenpassen.
3. **Typischer Fehler**, den Deutschsprachige machen, mit Richtigstellung.
4. **Abfrage in drei Stufen:**
   - Erkennen: Welche Form ist richtig? (Auswahl)
   - Ergänzen: Lückentext mit der richtigen Form (z. B. Verb konjugieren)
   - Anwenden: kurzen Satz übersetzen

Die Grammatik-Abfragen bekommen ein eigenes Lernfach-System wie die Vokabeln.

**Vorschlag für die Themenfolge auf A1 (Spanisch)**, grob vom Häufigsten zum Selteneren: Artikel und Geschlecht → Plural → Präsens der regelmäßigen Verben (-ar, -er, -ir) → ser und estar → tener und hay → Fragewörter und Verneinung → Possessivbegleiter → wichtige unregelmäßige Verben (ir, hacer, querer, poder) → gustar → reflexive Verben → Zukunft mit „ir a“ + Infinitiv.
Welches Paket zu welchem Kapitel passt, wird in Phase 2 zugeordnet (z. B. Possessivbegleiter beim Kapitel Familie). Inhalte werden selbst geschrieben, keine offiziellen Listen als Vorlage.

## 5.–6. Hören und Diktat
- **Vorlesen (wichtigste Stufe):** Wort und Beispielsatz werden vorgesprochen, europäisches Spanisch zuerst. Abfrage „Hören → Bedeutung wählen“.
- **Diktat:** Satz hören und aufschreiben, Prüfung wie bei der normalen Antwortprüfung.
- Sprachausgabe (offline oder im Browser) wird in Phase 1 verglichen. Lizenzen der Stimmen prüfen.

## 7. Handy- und Web-Version (wichtig)
- Ursprünglicher Wunsch: Frédérics Freund soll den Trainer auf **Handy und Steam Deck** testen können; später Familie und Freunde.
- Ohne App Store: Web-App, die man auf dem Handy installieren kann (PWA), Lernstand pro Gerät.
- Offen: Wo läuft sie für Personen außerhalb von Tailscale? (z. B. GitHub Pages; Wortlisten sind CC BY-NC 4.0)
- Die Engine-Regeln bleiben gleich, damit Terminal- und Web-Version dieselbe Logik nutzen (Weg dafür in Phase 1 klären, der Kern ist C++).

## 8. Nachsprechen
- Letzte Stufe, nur wenn die Komplexität vertretbar ist: Spracheingabe (z. B. Whisper) und Vergleich mit dem erwarteten Wort.

## 9. Mini-Zertifikatstest pro Niveau (neu, 14.12.2026)
- Ein kurzer Abschlusstest pro Niveau (A1, A2, …).
- Freigeschaltet, wenn alle Kapitel des Niveaus in Fach 4 oder 5 sind.
- Noch nicht planen, nur festgehalten. Name und Inhalt eigenständig, nicht nach einer offiziellen Prüfung benannt (siehe CLAUDE.md).

## 10. Weitere Sprachen (neu, 14.12.2026)
- Neben Spanisch: Französisch, Portugiesisch, Italienisch, Polnisch, Kroatisch – je eine eigene Meilenstein-Reihe.
- Polnisch und Kroatisch haben Fälle (Deklination): Das muss in Formentabellen und Grammatikpaketen abbildbar sein.
- Noch nicht planen, nur festgehalten. Erste Prüfung des Datenformats und offene Punkte: siehe ROADMAP, Punkt 10.

## 11. Verteiltes Wiederholen (neu, 14.12.2026)
- Ein Wort bzw. eine Übung darf erst nach einer Wartezeit ins nächste Fach, z. B. Fach 0 → 1 nach 1 Stunde, 1 → 2 nach 1 Tag, 2 → 3 nach 2 Tagen, danach länger.
- Gilt für Vokabeln, Lückentexte und Grammatik.
- Noch nicht planen, nur festgehalten.

## 12. Kapitel-Fortschritt mit Grammatik und Lückentexten (neu, 14.12.2026)
- Die Fortschrittsanzeige eines Kapitels soll Grammatik und Lückentexte mit einbeziehen, nicht nur die Vokabeln.
- Noch nicht planen, nur festgehalten.
