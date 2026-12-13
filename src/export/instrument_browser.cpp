// MG-515 instrument browser core.
#include "midigenesis/export/instrument_browser.h"

#include <algorithm>
#include <cctype>

#include "midigenesis/core/preview_sound.h"
#include "midigenesis/export/production_midi.h"

namespace mg::exporter {

namespace {
std::string lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return out;
}
std::vector<std::string> words(std::string_view s) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : s) {
        if (std::isspace(static_cast<unsigned char>(ch))) {
            if (!cur.empty()) out.push_back(lower(cur)), cur.clear();
        } else {
            cur += ch;
        }
    }
    if (!cur.empty()) out.push_back(lower(cur));
    return out;
}
}  // namespace

const char* gmFamilyName(int family) {
    static const char* const kFamilies[16] = {"Piano", "Chromatic percussion", "Organ", "Guitar", "Bass", "Strings", "Ensemble", "Brass",
                                              "Reed", "Pipe", "Synth lead", "Synth pad", "Synth effects", "Ethnic", "Percussive", "Sound effects"};
    return family >= 0 && family < 16 ? kFamilies[family] : "unknown";
}

const std::vector<GmProgram>& gmPrograms() {
    static const std::vector<GmProgram> all = [] {
        std::vector<GmProgram> v;
        for (int p = 0; p < 128; ++p) v.push_back({p, gmProgramName(p), p / 8, gmFamilyName(p / 8)});
        return v;
    }();
    return all;
}

std::vector<GmProgram> searchGmPrograms(std::string_view query, int family) {
    const auto terms = words(query);
    int number = -1;
    if (terms.size() == 1 && !terms[0].empty() && terms[0].size() <= 3 &&
        std::all_of(terms[0].begin(), terms[0].end(), [](unsigned char c) { return std::isdigit(c) != 0; }))
        number = std::stoi(terms[0]);
    std::vector<GmProgram> out;
    for (const auto& g : gmPrograms()) {
        if (family >= 0 && g.family != family) continue;
        if (number >= 0) {
            if (g.program + 1 == number) out.push_back(g);
            continue;
        }
        const std::string hay = lower(g.name + " " + g.familyName);
        if (std::all_of(terms.begin(), terms.end(), [&](const std::string& w) { return hay.find(w) != std::string::npos; })) out.push_back(g);
    }
    return out;
}

Result<Composition> makePitchPreview(const PitchPreviewRequest& r) {
    using R = Result<Composition>;
    if (r.pitch < 0 || r.pitch > 127) return R::fail("preview.bad_pitch", "pitch must be 0..127");
    if (r.program < 0 || r.program > 127) return R::fail("preview.bad_program", "program must be 0..127");
    if (r.channel < 0 || r.channel > 15) return R::fail("preview.bad_channel", "channel must be 0..15");
    if (r.lengthTicks <= 0 || r.lengthTicks > 480 * 8) return R::fail("preview.bad_length", "preview length must be 1..3840 ticks");
    Composition c;
    c.title = "Instrument browser preview";
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.name = "preview";
    t.channel = r.channel;
    t.program = r.program;
    t.role = r.channel == kPercussionChannel ? TrackRole::Drums : TrackRole::Lead;
    t.notes.push_back({c.allocateId(), 0, r.lengthTicks, r.pitch, std::clamp(r.velocity, 1, 127)});
    c.tracks.push_back(std::move(t));
    return c;
}

Status setTrackInstrument(Composition& c, StableId id, int program) {
    Track* t = c.findTrack(id);
    if (!t) return Status::fail("instrument.no_track", "the track no longer exists");
    if (t->locked) return Status::fail("instrument.locked", "the track is locked: unlock it to change its instrument");
    if (t->channel == kPercussionChannel)
        return Status::fail("instrument.drum_track", "the track is on the GM percussion channel 10, which has no melodic programs");
    if (program < 0 || program > 127) return Status::fail("instrument.bad_program", "program must be 1..128");
    chooseSound(c, *t, program);  // MG-3552
    return okStatus();
}

}  // namespace mg::exporter
