// MG-670 (R6-009): replay of a recorded MGL plan (see include/midigenesis/mgl/replay.h). Qt-free, no I/O.
#include "midigenesis/mgl/replay.h"

#include <algorithm>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/midi/smf.h"

namespace mg::mgl {

namespace {

std::uint32_t be32(const std::vector<std::uint8_t>& b, std::size_t at) {
    return (std::uint32_t(b[at]) << 24) | (std::uint32_t(b[at + 1]) << 16) | (std::uint32_t(b[at + 2]) << 8) | std::uint32_t(b[at + 3]);
}

// The first track-name meta event (FF 03 len text) of an MTrk chunk body; empty when none or malformed.
std::string trackName(const std::vector<std::uint8_t>& b, std::size_t begin, std::size_t end) {
    std::size_t pos = begin;
    std::uint8_t running = 0;
    auto vlq = [&](std::uint32_t& v) {
        v = 0;
        for (int i = 0; i < 4; ++i) {
            if (pos >= end) return false;
            const std::uint8_t c = b[pos++];
            v = (v << 7) | (c & 0x7F);
            if (!(c & 0x80)) return true;
        }
        return false;
    };
    while (pos < end) {
        std::uint32_t delta = 0;
        if (!vlq(delta) || pos >= end) return {};
        std::uint8_t status = b[pos];
        if (status == 0xFF) {
            if (pos + 2 > end) return {};
            const std::uint8_t type = b[pos + 1];
            pos += 2;
            std::uint32_t len = 0;
            if (!vlq(len) || pos + len > end) return {};
            if (type == 0x03) return std::string(b.begin() + static_cast<std::ptrdiff_t>(pos), b.begin() + static_cast<std::ptrdiff_t>(pos + len));
            pos += len;
            continue;
        }
        if (status == 0xF0 || status == 0xF7) {
            ++pos;
            std::uint32_t len = 0;
            if (!vlq(len) || pos + len > end) return {};
            pos += len;
            continue;
        }
        if (status & 0x80) {
            running = status;
            ++pos;
        } else if (!running) {
            return {};
        }
        const int kind = running & 0xF0;
        pos += (kind == 0xC0 || kind == 0xD0) ? 1 : 2;
    }
    return {};
}

}  // namespace

Replay replayPlan(std::string_view source, std::uint64_t seed, gen::EngineMode engineMode, gen::EngineFamily engineFamily, bool followChords,
                  int drumFeelPercent, bool songTheme, int soundRules, const gen::PadBassGuard& guard) {
    Replay r;
    r.seed = seed;
    r.planSha256 = sha256Hex(std::string(source));
    auto loaded = loadPlanSource(source);
    r.diagnostics = loaded.diagnostics;
    if (!loaded.document) return r;
    CompileOptions o;
    o.seed = seed;
    o.engineMode = engineMode;  // MG-760
    o.engineFamily = engineFamily;  // MG-897
    o.followChords = followChords;  // MG-1539
    o.drumFeelPercent = drumFeelPercent;  // MG-2072
    o.songTheme = songTheme;  // MG-1474
    o.guardPadBass = guard.on;  // MG-1544
    o.oneNoteRiff = guard.oneNoteRiff;
    o.soundRules = soundRules;  // MG-3487
    auto c = compile(*loaded.document, o);
    r.familyCounts = c.familyCounts;
    r.diagnostics.insert(r.diagnostics.end(), c.diagnostics.begin(), c.diagnostics.end());
    if (!c.ok()) return r;
    r.soundRules2 = c.composition->metadata.count(kSoundRulesMetadata) > 0;
    r.voicingHeard = c.composition->metadata.count(kVoicingMetadataKey) > 0;
    r.smf = midi::writeSmf(midi::compositionToSmf(*c.composition, midi::SmfExportVersion::V3));
    r.smfSha256 = sha256Hex(r.smf);
    r.tracks = smfTrackHashes(r.smf);
    r.trace = transformTrace(c);  // MG-3832
    return r;
}

std::vector<ReplayTrack> smfTrackHashes(const std::vector<std::uint8_t>& smf) {
    std::vector<ReplayTrack> out;
    if (smf.size() < 14 || !std::equal(smf.begin(), smf.begin() + 4, "MThd")) return {};
    const std::uint32_t headerLen = be32(smf, 4);
    if (headerLen < 6 || 8u + headerLen > smf.size()) return {};
    std::size_t pos = 8u + headerLen;
    while (pos < smf.size()) {
        if (pos + 8 > smf.size()) return {};
        const std::uint32_t len = be32(smf, pos + 4);
        if (pos + 8 + len > smf.size()) return {};
        if (std::equal(smf.begin() + static_cast<std::ptrdiff_t>(pos), smf.begin() + static_cast<std::ptrdiff_t>(pos + 4), "MTrk")) {
            ReplayTrack t;
            t.index = out.size();
            t.bytes = 8 + len;
            t.name = trackName(smf, pos + 8, pos + 8 + len);
            t.sha256 = sha256Hex(std::vector<std::uint8_t>(smf.begin() + static_cast<std::ptrdiff_t>(pos),
                                                            smf.begin() + static_cast<std::ptrdiff_t>(pos + 8 + len)));
            out.push_back(std::move(t));
        }
        pos += 8 + len;
    }
    return out;
}

std::vector<TrackMismatch> compareTracks(const std::vector<ReplayTrack>& recorded, const std::vector<ReplayTrack>& replayed) {
    std::vector<TrackMismatch> out;
    const std::size_t n = std::max(recorded.size(), replayed.size());
    for (std::size_t i = 0; i < n; ++i) {
        TrackMismatch m;
        m.index = i;
        if (i < recorded.size()) {
            m.name = recorded[i].name;
            m.recorded = recorded[i].sha256;
        }
        if (i < replayed.size()) {
            if (m.name.empty()) m.name = replayed[i].name;
            m.replayed = replayed[i].sha256;
        }
        if (m.recorded == m.replayed) continue;
        m.kind = m.replayed.empty() ? "missing" : m.recorded.empty() ? "extra" : "differs";
        out.push_back(std::move(m));
    }
    return out;
}

std::string buildMatch(std::string_view compiler, std::string_view fpMode, std::string_view buildType, std::string_view engineVersion,
                       const BuildProvenance& now, bool otherSound) {
    for (std::string_view v : {compiler, fpMode, buildType, engineVersion})
        if (v.empty() || v == "unknown") return "unknown";
    const bool same = compiler == now.compiler && fpMode == now.fpMode && buildType == now.buildType && engineVersion == now.engineVersion;
    return same && !otherSound ? "same" : "different";
}

}  // namespace mg::mgl
