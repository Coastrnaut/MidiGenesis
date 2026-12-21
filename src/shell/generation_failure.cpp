// MG-3780: closed-list failure classes for studio song generation (see the header).
#include "midigenesis/shell/generation_failure.h"

namespace mg::shell {

namespace {
bool starts(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
bool ends(std::string_view s, std::string_view p) { return s.size() >= p.size() && s.substr(s.size() - p.size()) == p; }
bool has(std::string_view s, std::string_view p) { return s.find(p) != std::string_view::npos; }
}  // namespace

const std::vector<GenerationFailure>& generationFailureClasses() {
    static const std::vector<GenerationFailure> k{
        {"too_long", "Request too long", "shorten", "Shorten the description or the requested part, then try again."},
        {"provider", "AI service did not answer", "retry", "Try again; nothing was changed in the song."},
        {"brief", "Brief cannot be used", "fix", "Fix the brief (the field the message names), then try again."},
        {"generation", "Generation failed", "retry", "Try again, or change the seed or style if it fails again."},
    };
    return k;
}

GenerationFailure classifyGenerationFailure(std::string_view c) {
    const auto& k = generationFailureClasses();
    if (has(c, "too_long") || has(c, "too_large") || has(c, "overflow") || has(c, "too_many")) return k[0];
    if (starts(c, "provider.") || starts(c, "claude.") || starts(c, "ai.provider.") || starts(c, "ai.local.") ||
        starts(c, "http.") || starts(c, "net.") || c == "plan.no_json" || c == "plan.bad_json" || c == "plan.not_object" ||
        c == "plan.retries_exhausted")
        return k[1];
    if (starts(c, "plan.") || starts(c, "brief") || starts(c, "adherence.brief.") || starts(c, "gen.bad_") ||
        ends(c, ".invalid") || ends(c, ".infeasible"))
        return k[2];
    return k[3];
}

std::string generationFailureText(const GenerationFailure& f) { return f.label + ": " + f.adviceText; }

}  // namespace mg::shell
