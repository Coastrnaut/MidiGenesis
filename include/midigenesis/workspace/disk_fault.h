#pragma once
// Disk failure handling (MG-350). Contract: specs/350-mg-350-disk-failure-handling/contracts/disk-fault.md; decision:
// autocreator.md section 5 items 4-5 ("Save failures are sticky and actionable"; "handle busy, disk full, permissions,
// corruption"). classifyStoreFailure turns a typed store error into one of six user-facing kinds with a plain message
// and an action (no paths). writeRecoveryCopy keeps the music shown in the editor in a new project file in another
// folder while saving fails: it never overwrites (a numbered name is used when taken) and refuses the song's own
// workspace folder. Part of mg_core: no Qt, no network.
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

enum class DiskFaultKind { DiskFull, PermissionDenied, Locked, Io, Corrupt, Other };
std::string_view diskFaultKindName(DiskFaultKind k);  // disk_full | permission_denied | locked | io | corrupt | other

struct DiskFault {
    DiskFaultKind kind = DiskFaultKind::Other;
    std::string code;     // the store error code
    std::string message;  // what happened, plain
    std::string action;   // what to do, plain
};
DiskFault classifyStoreFailure(const Error& e);

// MG-2459: person-facing fault text never shows a path. containsRawPath is true when `text` holds a drive letter with
// ":\" or ":/", starts with "~/", or has a word with two or more "/" or "\" separators, a word with one separator and
// at least two characters on each side ("I/O" is not a path), or a word ending in ".sqlite", ".mgproj", ".db", "-wal"
// or "-shm". Pure; never touches the disk. personFaultText returns e.message when
// it is not empty and holds no path, else classifyStoreFailure(e).message. Contract:
// specs/2459-mg-2459-extends-mg-350-disk-failure-handling/contracts/fault-text.md.
bool containsRawPath(std::string_view text);
std::string personFaultText(const Error& e);

// <folder>/<safe title>-recovery-<yyyymmddThhmmssZ>.mgproj, then "-2" .. "-99" when taken. Errors: ws.recovery.folder
// (missing, not a folder, or inside `workspaceFolder`), ws.recovery.write (no free name or the write failed).
Result<std::string> writeRecoveryCopy(const std::string& folder, const Composition& music, UtcTime now,
                                      const std::string& workspaceFolder = {});
// <documents>/MidiGenesis Recovery, unless that lies inside the workspace folder (then <documents> itself).
std::string suggestRecoveryFolder(const std::string& documentsFolder, const std::string& workspaceFolder);

}  // namespace mg::ws
