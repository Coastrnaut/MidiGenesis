// G004 (MG-1511, MG-1512, MG-1515, MG-1516): what the musician commands of the experiment runner read from a factory
// song folder (MG-3659: record.json, events.jsonl and the song's files). Read-only; the record API stays the only writer.
#pragma once

#include "../cli.h"
#include "../files.h"

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/factory_record.h"

#include <string>
#include <vector>

namespace mgevidence::musician {

struct SongScan {
    fs::path dir;
    std::string name;                     // the song folder name
    mg::factory::RecordCheck check;       // state and problems (checkRecord), less unrecorded files under fragments/
    std::vector<mg::Json> events;         // events.jsonl lines that parse, in order
    bool sendOpen = false;                // the last send has no result after it
    std::string lastOutcome;              // outcome of the last result ("" when none)
    mg::Json lastFailure;                 // failure {code, message?, ...} of the last result (null when none)
    std::string midiPath, midiSha;        // the last `step` event named midi: its file and recorded sha256 ("" when none)
    std::vector<std::string> recordedFiles;  // every file path any event names
    bool unreadable() const { return check.state == "unreadable"; }
    // Problems other than on-disk mismatches (chain, schema, secret).
    bool brokenChain() const;
    // The event log itself cannot be trusted (record_chain or record_schema problems): its file list is unknown.
    bool logUntrusted() const;
    // A file mismatch on exactly this path is among the problems.
    bool mismatchOn(const std::string& path) const;
    std::string firstProblem() const;
};

SongScan scanSong(const fs::path& dir);

// --song DIR (repeatable, order kept) or --songs PARENT (sub-folders holding record.json, by name in byte order).
// Usage errors: neither or both given, a folder name given twice.
std::vector<fs::path> songFolders(const Args& a);

}  // namespace mgevidence::musician
