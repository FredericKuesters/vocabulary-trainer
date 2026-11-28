# Projektregeln: Smart Flashcard Vocabulary Trainer

## Architektur (strikt einhalten)
- **Engine (`src/Engine/`):** Nur reine Geschäftslogik (Leitner-System, Vokabelverwaltung, Dateiverwaltung, Kapitel-Logik). Keine UI- oder Konsolenausgaben.
- **Präsentation (`src/Presentation/`):** Nur die Benutzeroberfläche. Greift ausschließlich über definierte Schnittstellen auf die Engine zu.

## Daten
- Das 6-Felder-Format `Wort#Übersetzung#Tipp#Box#Satz#Kapitel` nicht ohne Absprache ändern.
