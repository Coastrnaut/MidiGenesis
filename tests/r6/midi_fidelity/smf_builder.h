#pragma once
// MG-830 (R6-254) test helper: hand-built Standard MIDI Files (RP-178 edge fixtures) without committed binaries.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"

namespace mgtest_smf {

inline mg::midi::RawEvent meta(mg::Tick t, std::uint8_t type, std::vector<std::uint8_t> data) {
    mg::midi::RawEvent e;
    e.tick = t;
    e.status = 0xFF;
    e.metaType = type;
    e.data = std::move(data);
    return e;
}
inline mg::midi::RawEvent text(mg::Tick t, std::uint8_t type, const std::string& s) { return meta(t, type, {s.begin(), s.end()}); }
inline mg::midi::RawEvent marker(mg::Tick t, const std::string& s) { return text(t, 0x06, s); }
inline mg::midi::RawEvent keySig(mg::Tick t, int sf, int mi) {
    return meta(t, 0x59, {static_cast<std::uint8_t>(static_cast<std::int8_t>(sf)), static_cast<std::uint8_t>(mi)});
}
inline mg::midi::RawEvent noteOn(mg::Tick t, int pitch, int vel = 90, int ch = 0) {
    mg::midi::RawEvent e;
    e.tick = t;
    e.status = static_cast<std::uint8_t>(0x90 | ch);
    e.data = {static_cast<std::uint8_t>(pitch), static_cast<std::uint8_t>(vel)};
    return e;
}
inline mg::midi::RawEvent noteOff(mg::Tick t, int pitch, int ch = 0) {
    mg::midi::RawEvent e;
    e.tick = t;
    e.status = static_cast<std::uint8_t>(0x80 | ch);
    e.data = {static_cast<std::uint8_t>(pitch), 64};
    return e;
}
// A format-1 file (division 480, 4/4 at tick 0 on track 0) from per-track event lists; every track ends at `end`.
inline std::vector<std::uint8_t> file(std::vector<std::vector<mg::midi::RawEvent>> tracks, mg::Tick end) {
    mg::midi::SmfFile f;
    f.format = 1;
    f.division = 480;
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        mg::midi::RawTrack t;
        if (i == 0) t.events.push_back(meta(0, 0x58, {4, 2, 24, 8}));
        for (auto& e : tracks[i]) t.events.push_back(e);
        t.events.push_back(meta(end, 0x2F, {}));
        f.tracks.push_back(std::move(t));
    }
    return mg::midi::writeSmf(f);
}

}  // namespace mgtest_smf
