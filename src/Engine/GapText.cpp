#include "Engine/GapText.h"

namespace {

std::string trimmed(const std::string& text) {
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string::npos) return "";
    const auto last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

// Splits the inside of a gap at "|". Returns false if an answer is empty.
bool splitGapAnswers(const std::string& inside, std::vector<std::string>& answers) {
    std::size_t start = 0;
    while (true) {
        const std::size_t bar = inside.find('|', start);
        const std::string answer = trimmed(inside.substr(start, bar == std::string::npos ? std::string::npos : bar - start));
        if (answer.empty()) return false;
        answers.push_back(answer);
        if (bar == std::string::npos) return true;
        start = bar + 1;
    }
}

void addPlain(GapText& text, const std::string& plain) {
    if (!plain.empty()) text.segments.push_back({false, plain, {}});
}

GapParseResult failure(const std::string& error) {
    GapParseResult result;
    result.error = error;
    return result;
}

} // namespace

GapParseResult parseGapText(const std::string& raw) {
    GapParseResult result;
    std::size_t position = 0;  // start of the plain text not yet added
    while (position <= raw.size()) {
        const std::size_t open = raw.find_first_of("{}", position);
        if (open == std::string::npos) {
            addPlain(result.text, raw.substr(position));
            break;
        }
        if (raw[open] == '}') return failure("'}' at position " + std::to_string(open + 1) + " has no '{'");
        const std::size_t close = raw.find_first_of("{}", open + 1);
        if (close == std::string::npos) return failure("'{' at position " + std::to_string(open + 1) + " is never closed");
        if (raw[close] == '{') return failure("'{' at position " + std::to_string(close + 1) + " is inside another gap");

        GapSegment gap;
        gap.isGap = true;
        if (!splitGapAnswers(raw.substr(open + 1, close - open - 1), gap.answers)) {
            return failure("gap at position " + std::to_string(open + 1) + " is empty or has an empty answer");
        }
        gap.text = gap.answers.front();
        addPlain(result.text, raw.substr(position, open - position));
        result.text.segments.push_back(gap);
        position = close + 1;
    }
    result.ok = true;
    return result;
}

std::size_t gapCount(const GapText& text) {
    std::size_t count = 0;
    for (const GapSegment& segment : text.segments) count += segment.isGap ? 1 : 0;
    return count;
}

std::string filledText(const GapText& text) {
    std::string result;
    for (const GapSegment& segment : text.segments) result += segment.text;
    return result;
}

std::string blankedText(const GapText& text, const std::string& blank) {
    std::string result;
    for (const GapSegment& segment : text.segments) result += segment.isGap ? blank : segment.text;
    return result;
}

std::string displayText(const std::string& raw) {
    if (raw.find_first_of("{}") == std::string::npos) return raw;
    const GapParseResult parsed = parseGapText(raw);
    return parsed.ok ? filledText(parsed.text) : raw;
}
