#pragma once
// MG-4303: the private marks that hold for a song now (Qt-free). A song in a workspace has several branches, and a mark must
// protect the same music on each of them. So the marks of the newest versions of all branches count together, whatever version a
// request was made from. Contract: specs/4303-mg-4303-private-marks/contracts/private-marks.md.
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/private_marks.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

// Event of a person's removal: the numbers that no longer count in the drafts of roles and assistants. (subject: workspace id)
inline constexpr const char* kPrivateMarksRemovedEvent = "private.marks_removed";

// A restored copy may be older than a private mark of its song. So it is made with this field in its event, and nothing of it goes to an AI
// (its marks count as Unreadable) until kPrivateMarksFollowedEvent names that event: its original was compared, or a person opened it. Settling
// the marks ends it too. Each restore of a
// restored copy has its own.
inline constexpr const char* kWorkspaceRestoredEvent = "workspace.restored";
inline constexpr const char* kPrivateMarksOpenField = "privateMarksOpen";
inline constexpr const char* kPrivateMarksFollowedEvent = "private.marks_followed";  // subject: workspace id; payload: {"restored": [event ids]}

// A song with a history record that can't be read: whether marks or a closing are missing isn't known, so it is closed until the person opens it. The
// record stays as it is, and no event can hold the opening, because the events can't be read. So this view preference does (the time of the opening;
// empty: not opened). A restored copy never takes it over.
inline constexpr const char* kDamagedOpenScope = "private";
inline constexpr const char* kDamagedOpenKey = "damaged_history_opened";

// Owner wording (draft): a restored copy couldn't take over the marks of its song, or its song wasn't found. In both cases it stays closed;
// the window and the command line add kOpenCopyInWindow.
inline constexpr const char* kMarksNotTaken = "The private marks of the original song could not be taken over, so the whole copy counts as private.";
inline constexpr const char* kOriginalNotFound = "The song this copy was made from was not found here, so parts that you marked as private after the copy "
                                                 "was made are not known. The whole copy counts as private, and no AI gets it.";
inline constexpr const char* kOpenCopyInWindow = "If an AI may see it, open the copy and press \"Open to AI\" in \"Private parts\".";
// For every program that isn't the person: no command that it could run itself.
inline constexpr const char* kOnlyThePerson = "only the person removes or settles a private mark, or opens a copy to AI; the person does it in the studio's window, "
                                              "under Edit > Private parts";

// Every kind of event that this program writes about the song itself (subject: the workspace id). An event of any other kind comes from a newer
// program or is damaged, and may say that something is private. So the song counts as one with a damaged history record, until the person opens it.
// Whoever adds an event about the song adds its kind here; private.events.written finds a kind that is missing.
bool knownSongEvent(std::string_view kind);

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

// MG-4303 FR-012: a version from anywhere in the song's history (a new branch, a promoted candidate) with the present marks of all
// branches, each where this version has its music. Nothing when it holds them already. `song` may come from a copy of the song
// `present` is read from. Error: ws.store.io.
Result<std::optional<Composition>> withMarksThatFollow(StoreReader& present, const WorkspaceId& workspace, const Composition& song, const std::string& at);

// MG-5313 with MG-4303: a write that reads a damaged list of the song's events fails as a whole, whatever else it does (SQLite takes no more
// of it). While this lives, this thread's reads of the marks take what was read of that list before the write instead. Work without an AI goes
// on then. A song that the person hasn't opened stays closed to every AI, and a new branch of it holds a mark that closes it.
class DamagedEventsRead {
public:
    DamagedEventsRead(WorkspaceStore& store, const WorkspaceId& workspace);  // not inside a write
    ~DamagedEventsRead();
    DamagedEventsRead(const DamagedEventsRead&) = delete;
    DamagedEventsRead& operator=(const DamagedEventsRead&) = delete;
    bool damaged() const;  // false: the list can be read, or it can't be read for another reason; then nothing changes
    bool opened() const;   // damaged, and the person has opened the song all the same
};

// After a backup or an archive was restored to `restoredDatabase`: takes over the marks that the original song holds now, when it can be found:
// `openSong` (may be null), and the song folder that `source`, the backup, lies in. Only a song with the same identity counts. Only after that
// the copy is open to an AI again. On an error (kMarksNotTaken) and without an original (kOriginalNotFound) it stays closed until the person
// opens it (PrivateMarksChange::openCopy), and the person must be told.
enum class OriginalMarks { Taken, NotFound };
Result<OriginalMarks> takeMarksOfOriginal(const std::string& restoredDatabase, const std::string& source, WorkspaceStore* openSong,
                           const std::function<Result<std::unique_ptr<WorkspaceStore>>(const std::string& path, bool readOnly)>& open);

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
