#ifndef VOCABULARY_TRAINER_ENGINE_UTF8TEXT_H
#define VOCABULARY_TRAINER_ENGINE_UTF8TEXT_H

#include <string>

// Small UTF-8 helpers for comparing answers. Only what the trainer needs:
// Latin letters incl. the Latin-1 supplement (ä, ö, ü, ß, á, é, í, ó, ú, ñ, ...).

// Decodes UTF-8 into code points. Invalid bytes become U+FFFD.
std::u32string decodeUtf8(const std::string& text);

// Encodes code points as UTF-8.
std::string encodeUtf8(const std::u32string& text);

// Lowercase for A-Z, U+00C0-U+00DE (except U+00D7 '×') and Latin Extended-A (U+0100-U+017F,
// e.g. Œ, Ł, Č, Ő). Other characters stay unchanged.
std::u32string toLowerLatin(const std::u32string& text);

// Removes leading/trailing whitespace and turns every inner whitespace run into one space.
std::u32string collapseSpaces(const std::u32string& text);

#endif // VOCABULARY_TRAINER_ENGINE_UTF8TEXT_H
