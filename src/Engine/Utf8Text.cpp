#include "Engine/Utf8Text.h"

namespace {

constexpr char32_t kReplacement = U'�';

bool isContinuation(unsigned char byte) {
    return (byte & 0xC0) == 0x80;
}

// Number of bytes of the sequence that starts with `lead` (0 = invalid lead byte).
int sequenceLength(unsigned char lead) {
    if (lead < 0x80) return 1;
    if ((lead & 0xE0) == 0xC0) return 2;
    if ((lead & 0xF0) == 0xE0) return 3;
    if ((lead & 0xF8) == 0xF0) return 4;
    return 0;
}

char32_t leadBits(unsigned char lead, int length) {
    switch (length) {
        case 1: return lead;
        case 2: return lead & 0x1F;
        case 3: return lead & 0x0F;
        default: return lead & 0x07;
    }
}

bool isSpace(char32_t c) {
    return c == U' ' || c == U'\t' || c == U'\n' || c == U'\r' || c == U'\f' || c == U'\v' || c == U' ';
}

} // namespace

std::u32string decodeUtf8(const std::string& text) {
    std::u32string result;
    std::size_t i = 0;
    while (i < text.size()) {
        const auto lead = static_cast<unsigned char>(text[i]);
        const int length = sequenceLength(lead);
        if (length == 0 || i + length > text.size()) {
            result.push_back(kReplacement);
            ++i;
            continue;
        }
        char32_t codePoint = leadBits(lead, length);
        bool valid = true;
        for (int k = 1; k < length; ++k) {
            const auto byte = static_cast<unsigned char>(text[i + k]);
            if (!isContinuation(byte)) {
                valid = false;
                break;
            }
            codePoint = (codePoint << 6) | (byte & 0x3F);
        }
        result.push_back(valid ? codePoint : kReplacement);
        i += valid ? length : 1;
    }
    return result;
}

std::string encodeUtf8(const std::u32string& text) {
    std::string result;
    for (char32_t c : text) {
        if (c < 0x80) {
            result.push_back(static_cast<char>(c));
        } else if (c < 0x800) {
            result.push_back(static_cast<char>(0xC0 | (c >> 6)));
            result.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        } else if (c < 0x10000) {
            result.push_back(static_cast<char>(0xE0 | (c >> 12)));
            result.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        } else {
            result.push_back(static_cast<char>(0xF0 | (c >> 18)));
            result.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
    }
    return result;
}

std::u32string toLowerLatin(const std::u32string& text) {
    std::u32string result = text;
    for (char32_t& c : result) {
        const bool asciiUpper = c >= U'A' && c <= U'Z';
        const bool latin1Upper = c >= 0xC0 && c <= 0xDE && c != 0xD7;
        if (asciiUpper || latin1Upper) {
            c += 0x20;
        }
    }
    return result;
}

std::u32string collapseSpaces(const std::u32string& text) {
    std::u32string result;
    bool pendingSpace = false;
    for (char32_t c : text) {
        if (isSpace(c)) {
            pendingSpace = !result.empty();
            continue;
        }
        if (pendingSpace) {
            result.push_back(U' ');
            pendingSpace = false;
        }
        result.push_back(c);
    }
    return result;
}
