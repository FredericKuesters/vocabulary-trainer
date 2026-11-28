# Projektregeln: Smart Flashcard Vocabulary Trainer

## Architektur (strikt einhalten)
> **Zielstruktur, noch umzusetzen:** Aktuell liegt der Code noch in `VokabelTrainer.cpp/.h` im Hauptordner. Neue Engine- und UI-Teile entstehen in den unten genannten Ordnern.

- **Engine (`src/Engine/`):** Nur reine Geschäftslogik (Leitner-System, Vokabelverwaltung, Dateiverwaltung, Kapitel-Logik). Keine UI- oder Konsolenausgaben.
- **Präsentation (`src/Presentation/`):** Nur die Benutzeroberfläche. Greift ausschließlich über definierte Schnittstellen auf die Engine zu.

## Daten
- Das 6-Felder-Format `Wort#Übersetzung#Tipp#Box#Satz#Kapitel` nicht ohne Absprache ändern.
