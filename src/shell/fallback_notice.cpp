// MG-1696 AC-1: per-section engine fallback lines (see the header).
#include "midigenesis/shell/fallback_notice.h"

namespace mg::shell {

std::string fallbackNoticeLine(const gen::ComposeReport::Fallback& f) {
    const std::string head = "Section " + f.section + ", track " + f.track + ": " + f.detail.requested + " was asked for";
    if (f.detail.used.empty()) return head + "; no engine could write it, so it is left silent.";
    return head + ", " + f.detail.used + " played instead.";
}

std::vector<std::string> fallbackNoticeLines(const gen::ComposeReport& report) {
    std::vector<std::string> out;
    out.reserve(report.fallbacks.size());
    for (const auto& f : report.fallbacks) out.push_back(fallbackNoticeLine(f));
    return out;
}

}  // namespace mg::shell
