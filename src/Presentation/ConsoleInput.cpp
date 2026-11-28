#include "Presentation/ConsoleInput.h"

#include "Engine/Leitner.h"

#include <limits>

int readMenuNumber(std::istream& in) {
    int number = 0;
    in >> number;
    discardRestOfLine(in);  // the menu line is used up completely (KI-1)
    return number;
}

std::string readToken(std::istream& in) {
    std::string token;
    in >> token;
    return token;
}

std::string readLine(std::istream& in) {
    std::string line;
    std::getline(in, line);
    return line;
}

void discardRestOfLine(std::istream& in) {
    in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

Card readNewCard(std::istream& in, std::ostream& out) {
    Card card;
    out << "Foreign word: ";
    card.foreignWord = readLine(in);
    out << "German translation: ";
    card.translation = readLine(in);
    out << "Grammar hint: ";
    card.hint = readLine(in);
    out << "Example sentence: ";
    card.exampleSentence = readLine(in);
    card.box = kStartBox;
    return card;
}
