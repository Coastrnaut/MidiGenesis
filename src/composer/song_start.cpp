#include "midigenesis/composer/song_start.h"

#include <cmath>

#include "midigenesis/core/project.h"

namespace mg::composer {

Composition songStartState(const SongBrief& brief) {
    Composition c;
    const std::string title = briefTitle(brief.prompt);
    c.title = title.empty() ? "Untitled" : title;
    const double qpm = brief.tempo.value_or(120.0);
    const Meter meter = brief.meter.value_or(Meter{});
    c.timeMap.setTempo(0, qpm);
    c.timeMap.setMeter(0, meter.numerator, meter.denominator);
    c.tempoDeclared = brief.tempo.has_value();
    c.keyDeclared = false;  // the brief has no key field
    if (brief.durationSeconds && meter.numerator > 0 && meter.denominator > 0) {
        const double quarters = *brief.durationSeconds * qpm / 60.0;
        const double perBar = meter.numerator * 4.0 / meter.denominator;
        int bars = static_cast<int>(std::ceil(quarters / perBar - 1e-9));
        if (bars < 1) bars = 1;
        Section s;
        s.label = "song";
        s.type = "custom";
        s.startBar = 0;
        s.bars = bars;
        c.sections.push_back(s);
    }
    return c;
}

std::string songStateHash(const Composition& song) { return sha256Hex(toJson(song).dump()); }

Status checkSongStart(const Composition& start, const SongBrief& brief) {
    std::size_t notes = 0;
    for (const auto& t : start.tracks) notes += t.notes.size();
    if (notes > 0)
        return Status::fail("composer.start.carried_notes",
                            "the start state holds " + std::to_string(notes) + " notes from a prior song");
    if (!start.chords.empty() || !start.motifs.empty())
        return Status::fail("composer.start.carried_material", "the start state holds chords or motifs from a prior song");
    if (songStateHash(start) != songStateHash(songStartState(brief)))
        return Status::fail("composer.start.structure", "the start state is not the brief's structure alone");
    return okStatus();
}

}  // namespace mg::composer
