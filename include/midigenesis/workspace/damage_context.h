// MG-4114: a damage message names the version and its date. Turns a damaged stored object's hash into fixed words: the
// newest version that uses it (commit sequence number, id, commit date in UTC, its names), the damaged part, and how many
// versions use it. Read only: one reader snapshot, nothing is written. Qt-free (mg_core).
// See specs/4114-mg-4114-damage-names-version-and-date/data-model.md for the exact words.
#pragma once

#include "midigenesis/workspace/store.h"

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mg::ws {

struct DamageContext {
    std::string hash;
    std::string part;           // "whole version record", "music", "plan", "intent constraints", "locks"; empty if unused
    std::size_t versions = 0;   // versions using the object
    std::optional<RevisionRecord> newest;
    std::vector<std::string> names;  // the newest version's names, in the order given
    bool listed = true;         // false when the versions could not be listed
    std::optional<CheckpointRecord> draft;  // MG-4743: in no version, but a saved draft: the first record that holds it
    std::string draftBranch;                // the name of that record's branch
};

// "YYYY-MM-DD HH:MM:SS UTC"
std::string utcWords(UtcTime t);

// Codes of stored-object damage: starting "ws.blob." or "ws.envelope.".
bool isDamageCode(std::string_view code);
// True when `text` (a whole error reply) carries a code that only the reading of a damaged stored object gives. Codes that
// a caller's own change can give (ws.blob.too_large, ws.envelope.ids, .score, .locked, ...) are not among them.
bool tellsStoredDamage(std::string_view text);
// What a connected client reads instead: that the song is damaged, what `written` says, that the same call fails again, and
// what the person can do. Names no object, version or name.
std::string damagedSongAdvice(std::string_view written = "Nothing was written.");
// The first 64-hex-digit word of the text, if any.
std::optional<std::string> firstContentHash(std::string_view text);

// Every version of the song (each branch head through all parents, once) and its names, and the records of its drafts, read in one snapshot.
class DamageIndex {
public:
    static DamageIndex build(WorkspaceStore& store);
    DamageContext context(std::string_view hash) const;

private:
    struct Entry {
        RevisionRecord record;
        std::vector<std::string> names;
    };
    std::vector<Entry> entries_;
    std::map<std::string, std::pair<CheckpointRecord, std::string>> drafts_;  // by content: the first record and its branch's name
    bool listed_ = false;
};

DamageContext damageContext(WorkspaceStore& store, std::string_view hash);
// The words appended after "; " (data-model.md).
std::string damageWords(const DamageContext& c);
// message + "; " + words when the code is a damage code and the message names a hash; otherwise the message unchanged.
std::string withDamageContext(const DamageIndex& index, std::string_view code, std::string message);
std::string withDamageContext(WorkspaceStore& store, std::string_view code, std::string message);
// The same words on report lines ("ws.blob.corrupt <hash>", "version R: ws.blob.corrupt: blob <hash> ..."); one index per
// report, built only when a line names damage.
void nameDamageLines(WorkspaceStore& store, std::vector<std::string>& lines);

class WorkspaceService;
// MG-4050: findings of the full history check (the version graph, each version's content and commit record) as problem
// lines "history: CODE SUBJECT: DETAIL". Codes the survey found on songs that open and save today are remarks, not
// damage, and are left out (specs/4050-mg-4050-validate-checks-history-graph/research.md R1; none so far). Shared by
// `midigenesis_ws validate`, `health`, the write guard of every writing command and `midigenesis_ws studio`.
std::vector<std::string> historyProblems(WorkspaceService& svc);
// The problem line of a history that cannot be read at all: "history: CODE: the history cannot be read (...)".
std::string unreadableHistory(const Error& e);

}  // namespace mg::ws
