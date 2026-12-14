#include "Engine/Grammar.h"

#include <array>
#include <utility>

namespace {

const std::array<std::pair<GrammarStage, const char*>, 4> kStageNames = {{
    {GrammarStage::Example, "example"},
    {GrammarStage::Recognize, "recognize"},
    {GrammarStage::Complete, "complete"},
    {GrammarStage::Apply, "apply"},
}};

} // namespace

std::optional<GrammarStage> parseGrammarStage(const std::string& text) {
    for (const auto& [stage, name] : kStageNames) {
        if (text == name) return stage;
    }
    return std::nullopt;
}

std::string grammarStageName(GrammarStage stage) {
    for (const auto& [known, name] : kStageNames) {
        if (known == stage) return name;
    }
    return "";
}
