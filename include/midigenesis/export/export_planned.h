#pragma once
// MG-3591 planned MIDI export: the one entry the CLI, the studio and MCP use to write a song as Standard MIDI File(s). It runs
// the channel plan (export/channel_plan.h, MG-3582) on every export, so a song whose lanes already fit their document
// channels without a clash is written byte-identically to compositionToSmf; lanes that clash get their own channel, or a
// second port (file) when the person allows more than one. When the lanes need more ports than allowed the export is
// refused and nothing is made. Contract: specs/3591-mg-3591-lane-channel-wiring/contracts/export-planned.md.
// Pure C++20 (mg_core): no Qt, no network, no file access (front ends write PlannedFile::bytes).
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/channel_plan.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

struct PlannedExportOptions {
    int ports = 1;                          // ports (files) the export may use, >= 1 (CLI --ports, studio split, MCP ports)
    std::optional<bool> keepSourceRoutes;   // unset: on when at least one lane has a source route (FR-009)
};

struct PlannedFile {
    int port = 0;                           // 0-based
    std::string name;                       // the chosen name, or "<stem>-port<N>.mid" when more than one port is used
    Composition song;                       // that port's lanes with their planned channels (ids, names, locks unchanged)
    std::vector<std::uint8_t> bytes;        // compositionToSmf V3 of `song`
    std::string sha256;
    midi::SmfExportReport midiReport;       // MG-830 report of this file
};

struct PlannedExport {
    ChannelPlan plan;
    int portsAllowed = 1;
    bool sourceRoutesKept = false;
    std::vector<PlannedFile> files;         // one per used port, port order
};

// Whether any track has a source route (Track::sourcePort and sourceChannel both set; MIDI import records them).
bool hasSourceRoutes(const Composition& song);
// "song.mid" -> "song-port2.mid" for port 1 (0-based); a name without ".mid"/".midi" gets "-port<N>.mid" appended.
// Folders in `name` are kept ("out/song.mid" -> "out/song-port1.mid").
std::string portFileName(const std::string& name, int port);

// Errors: export.channels.invalid (ports < 1, a document channel outside 1..16),
//         export.channels.needs_ports (names every lane that did not fit in the allowed ports; no file is made).
Result<PlannedExport> exportMidiPlanned(const Composition& song, const std::string& name, const PlannedExportOptions& options = {});

// {"schema":"mg.planned_export","version":1,"ports_allowed","ports_used","source_routes_kept","files":[names],
//  "routes":[{"lane","index","port","channel","shared","replayed"}],"shares":[...]}; port and channel counted from 1.
Json plannedExportReportJson(const PlannedExport& e);
// The report as lines, the CLI prints and the studio shows: "channel_plan: ports_used=.. ports_allowed=.. source_routes=on|off",
// one "lane_route: id <n> track <i> port <P> channel <C>[ shared][ replayed]" per lane, one "channel_share: ..." per share,
// one "port_file: <P> <name>" per file.
std::vector<std::string> plannedExportReportLines(const PlannedExport& e);

}  // namespace mg::exporter
