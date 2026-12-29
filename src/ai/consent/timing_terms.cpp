#include "midigenesis/ai/timing_terms.h"

namespace mg::ai {

namespace {
bool wordChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}
char lower(char c) { return (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c; }
}  // namespace

std::vector<TimingMatch> findTimingTerms(std::string_view text, std::string_view place) {
    static const char* const kWords[] = {"elapsed", "remaining", "allowance"};
    std::vector<TimingMatch> out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (i > 0 && wordChar(text[i - 1])) continue;
        for (const char* w : kWords) {
            const std::string_view word(w);
            if (i + word.size() > text.size()) continue;
            bool same = true;
            for (std::size_t k = 0; k < word.size() && same; ++k) same = lower(text[i + k]) == word[k];
            if (!same) continue;
            if (i + word.size() < text.size() && wordChar(text[i + word.size()])) continue;
            out.push_back({std::string(word), std::string(place), i});
        }
    }
    return out;
}

std::vector<TimingMatch> findTimingTerms(const StructuredRequest& request) {
    std::vector<TimingMatch> out = findTimingTerms(request.system, "system");
    std::size_t result = 0;
    for (std::size_t t = 0; t < request.turns.size(); ++t) {
        const auto& turn = request.turns[t];
        for (auto& m : findTimingTerms(turn.text, "turn " + std::to_string(t + 1))) out.push_back(std::move(m));
        for (const auto& r : turn.toolResults)
            for (auto& m : findTimingTerms(r.content, "tool result " + std::to_string(++result))) out.push_back(std::move(m));
    }
    for (const auto& tool : request.tools) {
        for (auto& m : findTimingTerms(tool.description, "tool " + tool.name)) out.push_back(std::move(m));
        for (auto& m : findTimingTerms(tool.inputSchema.dump(), "tool " + tool.name)) out.push_back(std::move(m));
    }
    return out;
}

}  // namespace mg::ai
