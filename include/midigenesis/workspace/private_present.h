#pragma once
// MG-4303: the private marks that hold for a song now (Qt-free). A song in a workspace has several branches, and a mark must
// protect the same music on each of them. So the marks of the newest versions of all branches count together, whatever version a
// request was made from. Contract: specs/4303-mg-4303-private-marks/contracts/private-marks.md.
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/private_marks.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

// Event of a person's removal: the numbers that no longer count in the drafts of roles and assistants. (subject: workspace id)
inline constexpr const char* kPrivateMarksRemovedEvent = "private.marks_removed";

struct PresentPrivateMarks {
    PrivateMarks marks;                 // all branches together; what can't be read counts as Unreadable
    std::vector<std::string> removed;   // numbers that a person has removed and that no version of a person still holds
    int highestNumber = 0;              // the highest number ever used in this song
    std::optional<Error> fault;         // the database failed while reading: the change ends with this error, not with a word on marks
};

// From one snapshot of the store. Never fails: a store that can't be read gives Unreadable.
PresentPrivateMarks presentPrivateMarks(StoreReader& reader, const WorkspaceId& workspace);

// The song as it goes into a file or a song of its own: with its own marks and the present ones, which an older version or a draft
// may not have. Without marks nothing changes.
Composition withPresentPrivateMarks(Composition song, const PrivateMarks& present);

// Requests to an AI that this song has a record of, oldest first (MG-5354: from every place that records one). Stand-ins and requests
// that never left are left out.
struct EarlierSend {
    std::string at;  // UTC, as recorded
    std::string to;  // the AI and its model
    bool cutOff = false;  // no end is recorded: it may have been sent
};
struct EarlierSends {
    std::vector<EarlierSend> sends;
    std::size_t damagedLines = 0;  // MG-4774: lines of the records that can't be read, each perhaps one more send
    std::vector<std::string> unread;  // the places that can't be read, by the names of the notice
    bool noFolder = false;            // a song without a song folder: its sends aren't recorded under its name
    std::optional<EarlierSend> lastLocal;  // MG-4878, with noFolder: the last request to a model on this computer from any such song
    bool otherStudios = false;        // the reader doesn't know whether a studio with --profile sent this song too (the command line)
};
// `folder`: the song's folder (may be empty). `dataFolder`: the studio's data folder, which holds claude-cli and claude-api; empty: not
// known, which counts as unreadable. A place that can't be read is named and hides no other. Reads only.
EarlierSends earlierSends(WorkspaceStore& store, const std::string& folder, const std::string& dataFolder);
// What a person reads when they mark something: what the mark does, what it doesn't, and the earlier sends (at most 5, the newest first).
std::string privateMarkNotice(const EarlierSends& sends);

// The present marks through a store opened just for this question. Never fails: see above.
PrivateMarks presentPrivateMarksFrom(const WorkspaceStore::ReadingOpener& open);

// The same step on a song without a folder: the new song, or the refusal. `highest`: the highest number used so far.
Result<Composition> changedPrivateMarks(const Composition& song, const PrivateMarksChange& change, int& highest, const std::string& at);

}  // namespace mg::ws
