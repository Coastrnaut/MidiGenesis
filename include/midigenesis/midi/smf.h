#pragma once
// Standard MIDI File reader/writer (MG-014, MG-015, MG-016) and score conversion (MG-017).
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::midi {

struct RawEvent {
    Tick tick = 0;            // absolute tick
    std::uint8_t status = 0;  // channel status (0x80..0xEF), 0xF0/0xF7 SysEx, 0xFF meta
    std::uint8_t metaType = 0;
    std::vector<std::uint8_t> data;  // channel data bytes, or meta/SysEx payload
    bool isMeta() const { return status == 0xFF; }
    bool isSysEx() const { return status == 0xF0 || status == 0xF7; }
    int channel() const { return status & 0x0F; }
    int kind() const { return status & 0xF0; }
};

struct RawTrack {
    std::vector<RawEvent> events;  // in file order; includes End Of Track
};

struct SmfFile {
    int format = 1;
    int division = 480;  // PPQ (SMPTE division unsupported -> error)
    std::vector<RawTrack> tracks;
};

struct ReadLimits {
    std::size_t maxFileBytes = 64u * 1024u * 1024u;
    std::size_t maxTracks = 256;
    std::size_t maxEventsTotal = 4'000'000;
    std::size_t maxMetaBytes = 1u * 1024u * 1024u;
    Tick maxTick = Tick(1) << 40;
};

Result<SmfFile> readSmf(const std::vector<std::uint8_t>& bytes, const ReadLimits& limits = {});
// Writes events sorted with deterministic same-tick ordering; appends End Of Track if missing.
std::vector<std::uint8_t> writeSmf(const SmfFile& file);

void writeVlq(std::vector<std::uint8_t>& out, std::uint32_t value);
Result<std::uint32_t> readVlq(const std::vector<std::uint8_t>& bytes, std::size_t& pos, std::size_t end);

// Deterministic same-tick ordering rank: meta (tempo/meter) < program < CC < bend/pressure < note-off < note-on.
int eventOrderRank(const RawEvent& e);

// ---- Score conversion ----
SmfFile compositionToSmf(const Composition& c);

struct ImportWarning {
    std::string code;
    std::string message;
    int track = -1;
    Tick tick = -1;
};
struct ImportReport {
    std::vector<ImportWarning> warnings;
    int unmatchedNoteOffs = 0;
    int danglingNoteOns = 0;
    int droppedSysEx = 0;
    int droppedMeta = 0;
    bool hasWarning(const std::string& code) const;
};
Result<Composition> smfToComposition(const SmfFile& smf, ImportReport& report);

Result<std::vector<std::uint8_t>> readFileBytes(const std::string& path, std::size_t maxBytes = 64u * 1024u * 1024u);
Status writeFileAtomic(const std::string& path, const std::vector<std::uint8_t>& bytes);

}  // namespace mg::midi
