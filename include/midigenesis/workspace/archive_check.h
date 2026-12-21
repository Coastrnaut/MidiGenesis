#pragma once
// MG-2645: is this archive the whole song, here? Compares every take's plain files with the kept music, restores the archive to a
// temporary copy, compares every version and makes the planned ones again. Contract:
// specs/2645-mg-2645-extends-mg-676-archive-data-only-renders-and-cross-version-f/contracts/check-archive.md. The archive is
// only read. Part of mg_core: no Qt, no network.
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/backup.h"

namespace mg::ws {

inline constexpr const char* kArchiveCheckSchema = "mg.archive.check/1";

// The operating system and the kind of processor of the running program, for example "windows-x64".
std::string systemName();
// {"system", "toolchain"}: what a new archive records as "writtenBy". No computer, user or folder name.
Json archiveOrigin();

// What a take's MIDI file and note list hold of the song: per kind of event the number in the song and in the file, and whether it is
// carried, changed or left_out. The numbers of the file are counted in its bytes. ws.archive.render: a file cannot be read.
Result<Json> takeFileEvents(const Composition& song, const std::string& midi, const std::string& notesJson, const std::string& midiName,
                            const std::string& notesName);

// Checks `archive` in the new folder `scratch`, which it creates and always removes. The report is mg.archive.check/1; its "ok" is
// false when something does not agree. An Error means that the archive was refused: ws.archive.*, ws.restore.*, ws.backup.*,
// ws.store.*, or that the folder cannot be used: ws.archive.scratch.
Result<Json> checkArchive(const std::string& archive, const std::string& scratch, const StoreOpener& open);

}  // namespace mg::ws
