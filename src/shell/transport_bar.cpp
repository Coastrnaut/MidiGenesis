#include "midigenesis/shell/transport_bar.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "midigenesis/theory/theory.h"

namespace mg::shell {

namespace {
std::string tempoText(double bpm) {
    char buf[32];
    const double r = std::round(bpm);
    if (std::fabs(bpm - r) < 0.005) std::snprintf(buf, sizeof buf, "%.0f BPM", r);
    else std::snprintf(buf, sizeof buf, "%.2f BPM", bpm);
    return buf;
}
std::string pos(const TimeMap& tm, Tick t) { return formatPosition(tm.positionAt(std::max<Tick>(0, t))); }
}  // namespace

KeySignature keyAtBar(const Composition& song, int bar) {
    KeySignature k = song.key;
    int best = -1;
    for (const auto& kc : song.keyChanges)
        if (kc.bar <= bar && kc.bar >= best) {  // a later entry for the same bar wins
            best = kc.bar;
            k = kc.key;
        }
    return k;
}

std::string keyName(const KeySignature& k) {
    const int pc = ((k.tonic % 12) + 12) % 12;
    // flat spelling for the flat-side tonics of major/minor keys (F, Bb, Eb, Ab, Db; minor: D, G, C, F, Bb, Eb)
    const bool minorish = k.scale == "minor" || k.scale == "harmonic_minor" || k.scale == "dorian" || k.scale == "phrygian";
    const bool flats = minorish ? (pc == 2 || pc == 7 || pc == 0 || pc == 5 || pc == 10 || pc == 3 || pc == 8)
                                : (pc == 5 || pc == 10 || pc == 3 || pc == 8 || pc == 1);
    std::string scale = k.scale;
    std::replace(scale.begin(), scale.end(), '_', ' ');
    return theory::spellPitchClass(pc, flats) + " " + scale;
}

std::string TransportReadout::text() const {
    std::string s = state + " (" + owner + ") at " + position + "; " + tempo + ", " + key + ", " + meter + "; " + loop;
    if (stale) s += "; the song changed since it was loaded, press Play to hear the current version";
    return s;
}

TransportReadout transportReadout(const Composition& song, const transport::TransportSnapshot& snap) {
    TransportReadout r;
    r.state = snap.state == transport::PlayState::Playing ? "Playing" : snap.state == transport::PlayState::Paused ? "Paused" : "Stopped";
    switch (snap.owner) {
        case transport::TransportOwner::Song: r.owner = "song"; break;
        case transport::TransportOwner::InstrumentPreview: r.owner = "instrument preview"; break;
        case transport::TransportOwner::CandidateAudition: r.owner = "candidate audition"; break;
        default: r.owner = "nothing loaded"; break;
    }
    const TimeMap& tm = song.timeMap;
    // Positions of other owners' material are not song positions: the song playhead shows the start then.
    const bool songOwned = snap.owner == transport::TransportOwner::Song;
    r.tick = songOwned ? tm.secondsToTick(std::max(0.0, snap.position)) : 0;
    r.position = pos(tm, r.tick);
    const int bar = tm.tickToBar(r.tick).bar;
    r.tempo = tempoText(tm.bpmAt(r.tick));
    r.key = keyName(keyAtBar(song, bar));
    const auto m = tm.meterAtBar(bar);
    r.meter = std::to_string(m.numerator) + "/" + std::to_string(m.denominator);
    if (songOwned && snap.loopEnd > snap.loopStart)
        r.loop = "Loop " + pos(tm, tm.secondsToTick(snap.loopStart)) + " - " + pos(tm, tm.secondsToTick(snap.loopEnd));
    else
        r.loop = "Loop off";
    r.stale = songOwned && snap.stale;
    return r;
}

Result<LoopSeconds> loopRange(const Composition& song, std::optional<std::pair<Tick, Tick>> selection) {
    const TimeMap& tm = song.timeMap;
    Tick a = 0, b = 0;
    if (selection && selection->first >= 0 && selection->second > selection->first) {
        a = selection->first;
        b = selection->second;
    } else {
        const Tick end = song.endTick();
        if (end <= 0) return Result<LoopSeconds>::fail("shell.transport.empty_song", "the song has no notes to loop");
        const auto p = tm.tickToBar(end);
        b = tm.barToTick(p.bar + (p.tickInBar > 0 ? 1 : 0));
    }
    return LoopSeconds{tm.tickToSeconds(a), tm.tickToSeconds(b)};
}

}  // namespace mg::shell
