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
std::string licencePart(std::string licence) {
    if (licence.empty()) return {};
    std::replace(licence.begin(), licence.end(), ';', ',');
    return "; licence=" + licence;
}
}  // namespace

std::string AiProvenanceMark::text() const {
    return "MidiGenesis AI provenance: AI-assisted; models=" + list(models, "unknown model") + "; roles=" + list(roles, "none recorded") +
           "; app=MidiGenesis " + appVersion + "; revision=" + revisionToken + licencePart(licence);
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

void addLicenceToSmf(const std::string& licence, midi::SmfFile& smf) {
    if (licence.empty()) return;
    if (smf.tracks.empty()) smf.tracks.emplace_back();
    midi::RawEvent e;
    e.tick = 0;
    e.status = 0xFF;
    e.metaType = 0x02;
    e.data.assign(licence.begin(), licence.end());
    auto& ev = smf.tracks.front().events;
    ev.insert(ev.begin(), std::move(e));
}

const std::vector<ExportNotice>& exportNotices() {
    static const std::vector<ExportNotice> n = {
        {"midi_no_timbre",
         "MIDI holds notes and controllers but no sound: how this song sounds depends on the synth or instrument you choose in "
         "your player or DAW."},
        {"polymeter",
         "One meter applies to all tracks at a time: MGL and the MIDI export cannot write tracks in different meters at once "
         "(polymeter)."},
    };
    return n;
}

}  // namespace mg::exporter
