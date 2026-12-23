#pragma once
// MG-4263: what each limited merge settled, remembered in the song itself, and the common version of a single item that follows
// from it. Contract: specs/4263-mg-4263-limited-merge-keeps-the-rest/contracts/merge-rest.md.
//
// A merge limited to tracks or bars has one parent, so the history does not say that the other version was looked at. The song
// says it: one record for each such merge, with the version of both sides at that merge and the items it settled (taken, answered
// with any choice, or already the same on both sides). For a settled item the other version at that merge is the newest one that
// both sides know, so it is the common version of that item in every later merge, in both directions. The record is part of the
// song: undo and restore take it away or bring it back together with the notes. Part of mg_core: no Qt, no network.
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/revision_graph.h"

namespace mg::ws {

struct MergeRecord {
    std::string into, from;        // the version merged into, and the other version, both as they were before that merge
    std::set<std::string> items;   // "<kind>:<identity>", tracks and notes with their numbers in `from`
    std::set<std::string> gone;    // settled items that `from` does not have; their numbers are those of the song with this record
    std::set<std::string> answered;  // questions answered with something else than the value of `from`; numbers as in `gone`
    bool complete = false;           // written by a merge with two parents that left no question open: nothing of `from` is left
    bool sameMerge(const MergeRecord& other) const { return into == other.into && from == other.from; }
    bool operator==(const MergeRecord&) const = default;
};

// The records in the metadata of the song (kMergeDecidedKey). A record that cannot be read is left out.
std::vector<MergeRecord> mergeRecords(const Composition& song);
// Replaces everything under that key, also what a program before these records wrote there. No records: no entry.
void setMergeRecords(Composition& song, const std::vector<MergeRecord>& records);
// What a program before these records wrote there: other version -> items the person kept (numbers of the song).
std::map<std::string, std::set<std::string>> keptWithoutRecord(const Composition& song);

// A record together with the names its items have in the merge that is prepared.
struct KnownRecord {
    MergeRecord record;
    std::map<std::string, std::string> items;  // name in this merge -> name in `record.items` or `record.gone`
    bool has(const std::string& item) const { return items.count(item) > 0; }
};

// Items with the same common version.
struct CommonOfItems {
    std::set<std::string> items;
    RevisionId version;             // the newest version that both sides know for these items
    std::vector<RevisionId> others;  // more versions that both sides know and `version` does not: where they disagree, nobody can tell
};

// The common versions of all items whose common version may differ from the one of the history. `here` and `there`: the records of
// the current and the other song; `recordsOf`: those of any version.
std::vector<CommonOfItems> commonOfItems(const RevisionGraph& graph, const RevisionId& current, const RevisionId& other,
                                         const std::vector<KnownRecord>& here, const std::vector<KnownRecord>& there,
                                         const std::function<std::vector<KnownRecord>(const RevisionId&)>& recordsOf);

}  // namespace mg::ws
