// MG-1225: opt-in AI provenance mark (see include/midigenesis/export/ai_provenance.h).
#include "midigenesis/export/ai_provenance.h"

#include <algorithm>

namespace mg::exporter {
namespace {
std::string list(std::vector<std::string> items, const std::string& empty) {
    for (auto& s : items) std::replace(s.begin(), s.end(), ',', ' ');
    std::sort(items.begin(), items.end());
    items.erase(std::unique(items.begin(), items.end()), items.end());
    if (items.empty()) return empty;
    std::string out;
    for (const auto& s : items) out += (out.empty() ? "" : ",") + s;
    return out;
}
}  // namespace

std::string AiProvenanceMark::text() const {
    return "MidiGenesis AI provenance: AI-assisted; models=" + list(models, "unknown model") + "; roles=" + list(roles, "none recorded") +
           "; app=MidiGenesis " + appVersion + "; revision=" + revisionToken;
}

void addToSmf(const AiProvenanceMark& mark, midi::SmfFile& smf) {
    if (smf.tracks.empty()) smf.tracks.emplace_back();
    const std::string t = mark.text();
    midi::RawEvent e;
    e.tick = 0;
    e.status = 0xFF;
    e.metaType = 0x01;
    e.data.assign(t.begin(), t.end());
    auto& ev = smf.tracks.front().events;
    ev.insert(ev.begin(), std::move(e));
}

}  // namespace mg::exporter
