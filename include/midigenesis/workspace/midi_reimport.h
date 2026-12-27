#pragma once
// MG-1392: brings a MIDI file that was edited in another program (a DAW) back into an existing song as a new version.
// Contract: specs/1392-mg-1392-daw-round-trip-musician-create/contracts/reimport.md. The first import of a file into a
// new song stays with legacy_import.h. Part of mg_core: no Qt, no network; the file is only read.
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct MidiReimport {
    CommitResult commit;           // the new version
    RevisionId previous;           // the version it follows; it stays in the history
    std::uint64_t previousSequence = 0;
    BranchRecord branch;
    LegacyRead source;             // file name, SHA-256, dropped content and warnings
    std::vector<std::string> leftOutTracks;  // tracks of the version before that a file with fewer tracks does not hold
    std::string kind = "midi";     // MG-2319: "midi", or "musicxml" for an edited score
};

// Reads `path` as MIDI and stores it as the next version of `branch` (name or id), recorded with the author "import",
// the reason "import midi <file name>" and the scope text of importScope (file name, SHA-256, dropped items). The song's
// title and constraints stay; an attached plan becomes detached. Markers become sections
// (label and place only). What a MIDI file cannot hold (track roles, articulations, chord names, mute and solo) is not
// carried over from the version before.
// Errors, with nothing stored: ws.import.read (no readable MIDI file), ws.service.branch, ws.reimport.locked (the song
// has a lock: a MIDI file holds no locks, so an import would clear it), ws.reimport.unchanged (the file holds the same
// music as this version or as its own MIDI export), private.import (the song has private parts, which a file can't name; `markPrivate`
// makes the whole result private instead), ws.service.*, ws.envelope.*, ws.store.*.
// MG-2319: a score file (exporter::isScorePath: .musicxml, .xml; .mxl is refused with ws.import.read) is read as an edited
// score with the reason "import musicxml <file name>"; "unchanged" then compares with this version's own score read back.
Result<MidiReimport> reimportMidi(WorkspaceService& svc, const std::string& path, std::string_view branch, const Actor& person, bool markPrivate = false);

// True when both songs hold the same music as far as a MIDI file can tell: the ids, the title and the order of notes
// and controller events at one tick do not count.
bool sameMidiMusic(const Composition& a, const Composition& b);

}  // namespace mg::ws
