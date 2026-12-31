// MG-3655: the Claude API route for the AI verbs (Create first), beside the MG-3588 Claude Code CLI route.
//
// One route session wraps one model provider (the studio's Claude API chain) and one pinned key. Before each send, in
// this order: the stop state, the busy state, the person's consent for this song (model, cap, key label, text and account), a
// worst-case reservation in an MG-1079 budget journal, and an open (uncertain) call record. Then exactly one provider
// call with one user turn and no tools, the journal settlement and the closing line of the record. A spend refusal
// stops the session; nothing is ever resent, and nothing switches to another key, provider, the CLI or offline.
// Records hold hashes, counts and labels only (no key, no request or reply text). Qt-free, never throws.
#pragma once

#include <functional>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/private_gate.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"

namespace mg::ai::apiroute {

inline constexpr const char* kCallSchema = "mg.studio_api_call/1";
inline constexpr const char* kConsentSchema = "mg.studio_api_consent/1";
inline constexpr const char* kDefaultSheet = "create-v1";  // until MG-3654 builds the versioned prompt sheet
inline constexpr const char* kPot = "create";

// MG-4337: the only way by which a key reaches the provider of a route. A send puts in the key of the account whose consent it has
// just compared, and takes it out again; at every other time there is none.
class SendKey {
public:
    bool hold(const std::string& key);  // false: another send holds one
    void clear();
    std::optional<std::string> key() const;
    ~SendKey() { clear(); }

private:
    mutable std::mutex m_;
    std::string key_;
};

struct Options {
    std::string model;                  // sent and recorded
    std::string keyLabel;               // the pinned key's label, never the key
    std::int64_t capMicros = 0;         // USD micros; 0: route.api.no_cap
    int maxOutputTokens = 8192;         // the answer limit (part of the worst case)
    PriceTable prices;                  // worst case and charge
    std::filesystem::path folder;       // the `claude-api` data folder
    std::string sheet = kDefaultSheet;  // prompt sheet id
    std::vector<std::string> chainLayers;  // the provider chain's layer names; a `key_ring` layer is refused
    // MG-4716: how long a send waits for the studio-wide cost limit lock (another studio window may hold it); then
    // journal.lock_timeout, nothing sent.
    std::chrono::milliseconds limitLockWait{30000};
    // MG-4716 test seam: runs between the limit sum and the reservation, with the limit lock held. Empty in the product.
    std::function<void()> afterLimitSumForTest;
    // MG-4716 test seam: runs once the reservation is stored, with the limit lock still held. Empty in the product.
    std::function<void()> afterReservationForTest;
    // MG-4716 ruling 329 (T050): when set and true for a journal path, the cost limit sum treats that journal's existence check as
    // failed (a folder without access rights), as Windows tests cannot make one.
    std::function<bool(const std::filesystem::path&)> journalExistsErrorForTest;
    // MG-4833 test seam: how the next new cost record fails while it is written (a full disk). None in the product.
    platform::AppendFault failNewCostRecordForTest = platform::AppendFault::None;
    // MG-5240 test seam: the clock of the call and cost records, in milliseconds since 1970. Empty in the product: the computer's.
    std::function<std::int64_t()> nowForTest;
    // MG-4365: the shared consent file whose record of withdrawals this route obeys; empty: consent-store.json beside `folder`.
    std::filesystem::path consentStore;
    // MG-4337: the account that would pay now, asked anew for each send (from any thread; an empty key: there is none that can be
    // used). Empty function: a stand-in that needs no key. With an account, `sendKey` feeds the provider.
    std::function<PayingAccount()> account;
    std::shared_ptr<SendKey> sendKey;
    // MG-5231 test seam: runs once the answer's file and its `answer` line are written, before the settle and the closing line.
    // Empty in the product.
    std::function<void()> afterAnswerStoredForTest;
    // MG-5231 test seam: the next answer's file fails to be written after the answer came (a full disk). False in the product.
    bool failAnswerWriteForTest = false;
    // Join of gate 13 (MG-4803's window tests): every answer's file fails to be written, so that only the record can tell what
    // became of an answer. False in the product.
    bool failAnswerWritesForTest = false;
};

// MG-4337: the account of one send; nothing: a stand-in without a key.
using Payer = std::optional<PayingAccount>;

// MG-4716: the name of the studio-wide cost limit lock of a `claude-api` folder (a named process lock, no file in the folder).
std::string limitLockName(const std::filesystem::path& folder);

// `<route>/<sheet>/<model>`, e.g. api/create-v1/<model id>.
std::string armLabel(const std::string& route, const std::string& sheet, const std::string& model);
// gen.arms_mixed when the records carry more than one arm label (a record without `arm` takes its `route`; an
// `mg.studio_cli*` schema reads as `cli`). Empty or one label: ok.
Status checkArmsNotPooled(const std::vector<Json>& records);

// The 16-hex folder name of a project id (the id itself is not written as a path).
std::string projectKey(const std::string& projectId);

// MG-4776: keeps the song's title in `song.json` beside its call record, so that a message about this record can name the song.
// A title that looks like an access key isn't kept. The titles of other songs whose call record is gone are removed.
void noteSongTitle(const std::filesystem::path& folder, const std::string& projectId, const std::string& title);
// Removes it again: the person deleted the records of this song's AI exchanges.
void forgetSongTitle(const std::filesystem::path& folder, const std::string& projectId);

struct Preview {
    std::string model;
    std::string keyLabel;
    std::string armLabel;
    std::int64_t worstMicros = 0;
    std::int64_t capMicros = 0;
    std::string accountName;  // MG-4337: for the question only, never stored; empty: keyLabel stands in its place
    std::string currency = "USD";  // MG-4842: of the price that was entered for the model
};

// The question that asks for the consent of one song. The studio shows exactly this text, and a yes counts only for it (MG-4437).
std::string consentText(const Preview& p, const std::string& song);

// MG-4365: the songs' stored consents below `folder`, for one model or (empty) for all. count: those that count today, or nothing
// when the folder can't be read. remove: tidies them away after a withdrawal; the first failure's reason, which names no path.
std::optional<int> countConsents(const std::filesystem::path& folder, const std::filesystem::path& consentStore, const std::string& model = {});
Status removeConsents(const std::filesystem::path& folder, const std::string& model = {});
// MG-4440: the song `from` of the New song window was stored as the song `to`: its consent becomes that of `to`, unchanged, and `from` has
// none any more, so a second song of that window asks. A consent that was taken back, or that can't be moved, isn't kept for either.
Status moveConsent(const std::filesystem::path& folder, const std::filesystem::path& consentStore, const std::string& from, const std::string& to);

struct SendOutcome {
    bool ok = false;
    bool cancelled = false;
    // MG-4260: also text that came with a failure or before a cancel: shown, never applied. MG-5231: stored in `answerFile`
    // before it is returned.
    std::string reply;
    std::string outcome;      // ok | failed | cancelled | spend_refused | refused (nothing sent)
    std::string failureCode;  // the route's refusal code or the provider's failure code
    std::string failureText;
    std::string shownText;    // MG-1303: failureText for the window, with what to do about a billing refusal or an overload; empty = as failureText
    std::string callRecordId;  // api-call-<n>; empty when refused before a record was opened
    TokenUsage usage;
    std::optional<std::int64_t> costMicros;
    bool providerCalled = false;
    bool requestLeft = false;  // MG-4784: the request left this computer, so it may be charged however the call ended
    // MG-4207, MG-4260: the row of this call in the song's record, when the provider's chain stored one.
    std::optional<std::int64_t> recordedExchange;
    // MG-5231: the file beside the call record that holds all of `reply` (UTF-8 path); empty when nothing came back or the file
    // could not be written.
    std::string answerFile;
    bool answerStored = false;
    bool callRecordLost = false;  // MG-5228: a line about this call could not be saved; it is kept and saved before the next send
};

// MG-5284 (FR-004): what a request asked for, recorded on its opening line; codes and numbers only, never a word the person wrote.
struct RequestFacts {
    std::string verb;         // create | ask | section_edit | global_change | brief; empty: not recorded (nothing is written)
    std::string branch;       // the branch id the request was made on
    std::string baseRevision; // an edit's base revision id
    std::optional<std::int64_t> occurrence;  // a Section edit's section occurrence
    std::vector<std::string> lanes;          // a Section edit's fixed lane codes (never a track name the person typed)
    std::optional<std::pair<std::int64_t, std::int64_t>> ticks;  // a Section edit's first and last tick
    std::vector<std::string> fields;         // a Global change's permitted field names
    std::string dialect;      // Create's chart dialect
};

// MG-5231: an answer of an earlier call that is stored and not yet used (applied or kept as a candidate).
struct UnusedAnswer {
    std::string file;     // UTF-8 path
    std::string callId;   // api-call-<n>
    std::string text;     // empty when it can't be read
    std::string problem;  // empty, or why the file can't be read
    std::string state;    // whole | cut_off | refused from its answer line; empty when the line is missing (can't be told) or,
                          // MG-5284 V2, when the text's sha256 isn't the one on that line
    bool applicable = true;  // state whole only; can't-be-told, cut_off and refused texts are never used without the person
    std::string key;          // MG-5284: the record (project key) it lies in; every mark, rename and record line goes there
    std::string answer;       // MG-5284 (V2): its own name, `api-call-<n>[-k]`; every take, settle and give-back names it
    RequestFacts facts;       // MG-5284: read from its request's opening line, only when its text's sha256 equals the answer line's (V2)
    bool factsKnown = false;  // MG-5284: the opening line carries every fact its verb needs (FR-004); an older one carries none
    bool newSong = false;     // MG-5284: an answer of a new song that was never stored (newSongAnswers)
    std::string storingIn;    // MG-5284: the song id of its key's incomplete `song-stored` mark; empty when there is none
    bool markUnreadable = false;  // MG-5284: its key's `song-stored` mark is there but can't be read: shown, Apply off, the reason
    // MG-5284 (FR-003, N7): from its request's opening line, under the same sha256 rule as the facts; empty or 0 when not recorded.
    std::string model;          // the model the request named
    std::string requestSha256;  // the sha256 of the request as it was sent
    std::int64_t askedAtMs = 0; // when the request was made (ms since 1970, UTC)
    bool taken = false;       // MG-5284: taken for use and not yet used (`<call id>.<ms>.taken.txt`)
    std::int64_t takenAt = -1;  // MG-5284: the take time from the name, ms since 1970; -1 when it can't be read
};
// MG-5284 (FR-001, FR-009, N1, V4): what takeAnswer did. NotUnused: the file isn't unused (another window has it). NotMarked: the
// studio couldn't mark itself as running, so nothing was taken. NotRenamed: the file is unused but the rename was refused.
enum class TakeResult { Taken, NotUnused, NotMarked, NotRenamed };
// MG-5284 (V2): every function below names one answer by its key and its own name `api-call-<n>[-k]` (`answer`), never by the call
// alone: a call number can come again after a lost record.
// unused -> taken, after the studio marked itself as running; one rename to `<answer>.<ms>.taken.txt`, the take time the later of
// now and this studio's mark (N9), and later than any earlier take of this answer by this process. `takenAt` gets that time (M1).
TakeResult takeAnswer(const std::filesystem::path& folder, const std::string& key, const std::string& answer, std::int64_t* takenAt = nullptr);
// MG-5284 (M1): taken -> used, once the song holds the answer. Only the taken file of exactly that take time (the one this window
// made, or `takenAt` from the list for a file found taken; -1: a taken name without a readable time).
bool settleTaken(const std::filesystem::path& folder, const std::string& key, const std::string& answer, std::int64_t takenAt);
// MG-5284 (N2, M1): the taker's own give-back, at once (Apply failed, or the window closed without storing): taken -> unused. Only
// the taken file of exactly that take time, so a late give-back never undoes a later take of the same answer.
bool giveBackTaken(const std::filesystem::path& folder, const std::string& key, const std::string& answer, std::int64_t takenAt);
// MG-5284 (FR-009, ruling 508, V1): a file found taken: taken -> unused. Looks at the file (its take time), then at the running
// studios, this one included, then renames exactly that file. A new song's answer, or one whose record can't be read, only when every
// studio running at its take time has ended; otherwise, or when the take time can't be read, it stays taken.
bool giveBackFoundTaken(const std::filesystem::path& folder, const std::string& key, const std::string& answer);
// MG-5284 (V4, a test seam): the next rename in takeAnswer is refused as the system would refuse it.
void failNextTakeRenameForTest();
// MG-5284 (N9, a test seam): takeAnswer reads this clock (ms since 1970) instead of the system clock; 0 gives the system clock back.
void setTakeClockForTest(std::int64_t ms);
// MG-5284 (T030, test seams for a real stop in a child test program): afterTake is called once takeAnswer has renamed a file to
// taken; beforeMark first in markAnswerUsed, settleTaken and markSongStored, the marks that follow a stored song. Null (the
// default): nothing. The product never sets them.
void setAfterTakeForTest(void (*hook)());
void setBeforeMarkForTest(void (*hook)());
// MG-5284 (FR-009): unused and taken answers of new songs that were never stored, newest first. Reads only.
std::vector<UnusedAnswer> newSongAnswers(const std::filesystem::path& folder);
// MG-5284 (FR-009, core reading section 2): the answers that newSongAnswers leaves out because their key's call record is missing,
// can't be read, or has a damaged or newer line (it may be another song's): never offered, but named with their count and folder.
// Songs without a workspace and keys whose completed `song-stored` mark names a stored song are not counted. Reads only.
struct UnreadAnswers {
    std::size_t count = 0;
    std::string folder;  // UTF-8 path of the folder with the songs' records, for the status line
};
UnreadAnswers newSongAnswersUnread(const std::filesystem::path& folder);
// MG-5284 (FR-009, T013): the unused and taken answers of every key whose completed `song-stored` mark names `songId`, newest
// first: how a stored song finds the answers of the new song it was. Reads only.
std::vector<UnusedAnswer> storedSongAnswers(const std::filesystem::path& folder, const std::string& songId);
// MG-5284 (FR-009): the two steps of `projects/<key>/song-stored`: "being stored in <id>", then complete; only the id, no path.
// A mark that names another song is not replaced while the key has a taken answer; `ownTaken` names the answer (for example
// "api-call-3") that the caller holds taken itself for this store, which then doesn't count (outside reader's finding 5).
Status markSongStoring(const std::filesystem::path& folder, const std::string& key, const std::string& songId, const std::string& ownTaken = {});
Status markSongStored(const std::filesystem::path& folder, const std::string& key, const std::string& songId, const std::string& ownTaken = {});
// The key under which songs without a workspace keep their Claude API records; their answers are never put back (FR-014).
inline constexpr const char* kSharedSongKey = "studio-song";
// The song's stored answers that aren't used: whole ones first, then those that can't be told, then refused or cut-off texts;
// each group newest first. Reads only.
std::vector<UnusedAnswer> unusedAnswers(const std::filesystem::path& folder, const std::string& projectId);
// Marks a stored answer used by renaming `api-call-<n>[-k].txt` to `<same>.used.txt`. Only a file with such a name in a `replies`
// folder is renamed; false when it isn't one or the rename failed (it is then offered again).
bool markAnswerUsed(const std::string& file);
// The name a stored answer file has once markAnswerUsed renamed it.
std::string usedAnswerFile(const std::string& file);
// Takes a used mark back (`<same>.used.txt` to `api-call-<n>[-k].txt`) when applying or keeping failed after it was set (FR-017).
bool unmarkAnswerUsed(const std::string& usedFile);
// Deletes the song's stored answers: the person deleted the records of this song's AI exchanges.
void forgetAnswers(const std::filesystem::path& folder, const std::string& projectId);

// MG-4716: how an open line's reservation stands in its journal (journalRequestDetails): held (reserved, dispatched), no known
// outcome (settled uncertain: still held), not in the spending record (no entry, or the journal file known not to exist),
// spending record can't be read, booked (charged), no charge (rate limited, spend refused, not sent). The notice's order.
enum class OpenCallGroup { Held, NoKnownOutcome, NotInRecord, EntryDamaged, RecordUnreadable, Booked, NoCharge };  // EntryDamaged: RECHECK small 1
struct OpenCall {
    std::string id;
    std::int64_t call = 0;
    std::string project;
    std::string model;
    std::string keyLabel;
    std::int64_t at = 0;
    std::int64_t worstMicros = -1;  // MG-4716: the open line's `worst_micros`; -1 when missing (shown as unknown, never 0)
    bool mock = false;              // MG-4716: the open line's `mock`
    std::string journal;            // MG-4716: the open line's `journal`; empty = the shared journal of earlier versions
    OpenCallGroup group = OpenCallGroup::Held;  // MG-4716: from the state of its reservation in its journal
    std::int64_t resentAt = -1;     // MG-4716: `at` of a later resend line naming this call, only when the new call's open line exists; -1 otherwise
    std::string journalFile;        // MG-4716: its journal, relative to the claude-api folder (named when it can't be read)
    bool noStoredSong = false;      // ruling 450: sent for a song with no stored folder (its open line's `no_stored_song`)
};
// Open lines without a closing line under folder/projects/*/calls.jsonl, oldest first. These are uncertain calls; the
// route never resends them.
std::vector<OpenCall> openCalls(const std::filesystem::path& folder);

// MG-4803: a call that was answered (`answer: arrived` in its closing line, or booked without one) and has no `answer` line that
// says that the answer was kept (`way`), nor one of MG-5231 that says its file was written (`stored`). Paid, never sent again.
struct AnswerNotKept {
    std::string id;
    std::string project;  // the project key (the folder's name)
    std::string model;
    std::string keyLabel;
    std::int64_t at = 0;
    std::optional<std::int64_t> costMicros;  // nothing: unknown
    bool mock = false;
    bool noStoredSong = false;  // its open line's `no_stored_song` (ruling 450): told only by newSongAnswersNotKept
};

// MG-4803: how an answer was kept: in the song, in a file that the person saved, dropped by the person's choice, or told as not
// kept in the reopen notice. An encrypted transcript doesn't count: the studio can't show its text.
inline constexpr const char* kInSong = "in_song";
inline constexpr const char* kInFile = "file";
inline constexpr const char* kDropped = "dropped";
inline constexpr const char* kTold = "told";
inline constexpr std::size_t kAnswersListed = 20;  // the notice names so many answers at once; only those are told
// Appends one durable `answer` line (call, way and time; never a text or a path). Call it only after the answer was kept. Refused
// when the record is gone or holds no opening line of the call: it never makes a record (ruling 367).
Status recordAnswer(const std::filesystem::path& folder, const std::string& projectKey, const std::string& callId, const std::string& way);

// MG-4716: the open calls of one song's project, as read at reopen.
// MG-5277 (in MG-4803, FR-016, ruling 495): an amount held for a request of this route that never got its opening line, given
// back at a song's opening.
struct GivenBack {
    std::string call;         // api-call-<n>
    std::string reservation;  // the budget journal's reservation id
    std::int64_t worstMicros = 0;
    std::string reservedUtc;  // the reservation line's time (yyyy-MM-ddTHH:mm:ssZ)
};

struct OpenCallsRead {
    std::vector<OpenCall> calls;  // oldest first (`at`, then `call`)
    std::vector<AnswerNotKept> answersNotKept;  // MG-4803: oldest first
    bool newSongs = false;  // MG-4803: read by newSongAnswersNotKept, which fills only these three fields and answersNotKept
    std::size_t unreadableRecords = 0;  // records that can't be read in full and may hide a lost answer of a new song
    std::filesystem::path folder;       // where the records are, for the notice
    std::vector<std::size_t> damagedLines;  // MG-4776: numbers of the lines of calls.jsonl that are no record: never repaired
    std::vector<std::size_t> newerLines;    // MG-4776: numbers of the lines that a newer version of the studio wrote: no damage
    std::string missingRecord;              // MG-4776: the path of calls.jsonl when it is gone although the budget journal shows requests
    bool missingRecordCostUnreadable = false;  // RECHECK c 3: ... or the budget journal is damaged or can't be read
    bool missingRecordEmpty = false;  // ruling 451: calls.jsonl is there but empty, and the budget journal is damaged or can't be read
    bool folderUnreadable = false;  // the claude-api folder or the project folder exists but cannot be read
    // T065 (RECHECK c 6): requests the song's budget journal holds as reserved, dispatched or uncertain that no open line of
    // calls.jsonl names (an older copy of the record, a damaged open line, a stop between reservation and open line).
    std::size_t unlistedHeld = 0;
    std::vector<GivenBack> givenBack;  // MG-5277: filled by the window from giveBackNeverSent, for the notice
};
// MG-5277 (ruling 495): marks this process as a studio that could still send through this route in `folder` (once per process
// and folder, kept until the process ends): a file in <folder>/running named by its start, and a named lock held while the
// process lives. Every send calls it before its reservation. A failure only leaves the process unmarked. MG-5284 (N1): true when
// this process is marked there (now or before), false when it couldn't be.
bool markStudioRunning(const std::filesystem::path& folder);
// MG-5306 (F1) test seam: the next start of the thread that holds the marks' locks fails as if the system had refused it.
void failNextMarkThreadStartForTest();
// MG-5277 (ruling 495): the one write at a song's opening, in the song's budget journal only: a reservation of this route whose
// call has no opening line is settled once as not sent (0), when all of this holds: the window writes (never read-only), the
// cost limit lock is taken within `lockWait`, the call record is there, readable to the end and holds no newer line, no line of
// it names that call or that reservation, no answer file of that call is there, the journal is readable in full, and the
// reservation is older than the start of every studio still running in `folder` (when that can't be told, nothing is given
// back). In doubt it stays booked. Returns what was given back.
std::vector<GivenBack> giveBackNeverSent(const std::filesystem::path& folder, const std::string& projectId, bool windowWrites,
                                         std::chrono::milliseconds lockWait = std::chrono::milliseconds(2000));
// MG-4716 (reader 4): the name of a journal file for the notice, relative to the claude-api folder; read from the paths alone
// (never the disk, never throws); a path outside the folder is named in full.
std::string journalNameUnder(const std::filesystem::path& folder, const std::filesystem::path& path);
// Reads folder/projects/<projectKey(projectId)>/calls.jsonl, and (ruling 450) the open calls marked `no_stored_song` of every
// other project folder. Never writes or creates; a missing folder or file gives an empty result.
OpenCallsRead openCallsOf(const std::filesystem::path& folder, const std::string& projectId);
// MG-5354: notes that `songId` was stored from the requests of `key` (a New song window): one line in projects/<key>/stored-songs.jsonl
// with the song's number, beside the `song-stored` mark, which names one song only. Called before that mark is written, so that the song
// it names until then is noted too. Nothing is written when nothing was asked under `key`.
Status linkStoredSong(const std::filesystem::path& folder, const std::string& key, const std::string& songId);
// MG-5354: every recorded request of the song `projectId`: those of its own record, and those of a New song window that it was stored
// from (linkStoredSong, or a `song-stored` mark that names it, also while it is being stored). Stand-ins and requests that the cost record
// has as never sent are left out; without a closing line `ended` is false.
struct SongSend {
    std::int64_t at = 0;  // ms, UTC
    std::string model;
    bool ended = false;
};
struct SongSends {
    std::vector<SongSend> sends;
    std::size_t damagedLines = 0;  // lines that can't be read or that a newer version wrote: each may be one more request
    bool unreadable = false;       // a record is there that can't be read, or requests are gone from it (its costs or closing lines show them)
};
SongSends songSends(const std::filesystem::path& folder, const std::string& projectId);  // reads only
// Test seam (T076): runs after openCallsOf has read calls.jsonl and before it reads the journal; empty to clear.
void setOpenCallsAfterRecordReadForTest(std::function<void()> hook);
// MG-4803: the answers not kept of every song that never had a folder (the New song with AI window), whatever its project. Their
// calls without a closing line are named at every opening of any song (ruling 450), not here. Reads only.
OpenCallsRead newSongAnswersNotKept(const std::filesystem::path& folder);
// MG-4803: says how many of those records can't be read in full. Empty for none.
std::string unreadableNewSongRecordsText(const OpenCallsRead& read);
// MG-4776: names the damaged lines (the first five by number) and what to check. No number of requests: one line can hide several. Empty for none.
std::string damagedLinesText(const std::vector<std::size_t>& lines);
// MG-4776: names the lines that a newer version wrote, in the same way. Empty for none.
std::string newerLinesText(const std::vector<std::size_t>& lines);
// MG-4776: names the missing record and what the person can do. Empty for an empty path.
// RECHECK c 3: costUnreadable when the cost record is damaged or can't be read (earlier requests can't be checked).
// Ruling 451: recordEmpty when calls.jsonl is there but empty beside a damaged or unreadable cost record.
std::string missingRecordText(const std::string& file, bool costUnreadable = false, bool recordEmpty = false);
// MG-4716: the reopen notice (owner wording, OD-2): the first line is the box title, the rest the body. Empty when there is
// nothing to show. At most 20 calls are listed, the newest; each group lists newest first and ends "and N older ones".
std::string reopenNoticeText(const OpenCallsRead& read);
// MG-4716: the calls with no known outcome (held and no known outcome): the status count and MG-4666's number.
std::size_t unknownOutcomeCount(const OpenCallsRead& read);
// MG-4716: the journal that holds the reservation of an open line: `"journal": "project"` gives the project's journal,
// no field the shared journal of earlier versions, any other value none. For MG-4666's settling door; nothing here settles.
std::optional<std::filesystem::path> journalPathFor(const std::filesystem::path& folder, const Json& openLine);

// MG-4833 (ruling 294): a cost record that doesn't count. `file` is the one that a person may start anew; empty when that is no way out.
struct CostRecordProblem {
    Error error;
    std::filesystem::path file;
};

// MG-5228: saves the lines about earlier calls that could not be saved, in their order; they live in this program, for every route
// of `folder`. Gives the folder of the first record that still can't be written, or nothing. `wait`: for each lock.
std::optional<std::filesystem::path> saveKeptRecordLines(const std::filesystem::path& folder,
                                                         std::chrono::milliseconds wait = std::chrono::milliseconds(10000));

class ApiVerbRoute {
public:
    // route.api.key_ring (a multi-key ring can roll over), route.api.no_cap, route.api.no_model, route.api.no_provider.
    static Result<std::shared_ptr<ApiVerbRoute>> create(std::shared_ptr<ModelProvider> provider, Options options);

    const Options& options() const { return o_; }
    bool isMock() const { return provider_->isMock(); }
    std::int64_t waitBeforeSendMs() const { return provider_->waitBeforeSendMs(); }  // MG-4822
    std::string armLabel() const;

    // MG-4314: the refusal that send() would give for this text before anything else (a text that is too long), or nothing.
    std::optional<ProviderFailure> refusalBeforeSend(const std::string& text) const;

    // MG-5231 FR-005, ruling 488: why this song's answer could not be kept (send() refuses with it), or nothing. Makes the folder.
    std::optional<Error> answerPlaceProblem(const std::string& projectId) const;

    // MG-5228 FR-002: the refusal while the record of an earlier call can't be saved (route.api.record_unwritable), or nothing. Tries it first.
    std::optional<Error> keptRecordProblem() const;

    // route.api.unpriced when the model has no complete price; a text that is too long gives its refusal.
    Result<Preview> preview(const std::string& text) const;

    // Per-song consent: covers a send only when model, cap, key label and the text of the question all match. The amount of the
    // single request and the song's name differ from send to send and are not compared (MG-4437). MG-4365: and no later
    // withdrawal covers it; the record of withdrawals is read at every call.
    // MG-4337: and it was given for this account and key. Without `payer`: for the account that would pay now.
    bool consentCovers(const std::string& projectId) const;
    bool consentCovers(const std::string& projectId, const Payer& payer) const;
    // Errors: ws.consent.withdrawals_unreadable, ws.consent.withdrawal_not_stored (nothing is stored then), io.*.
    Status grantConsent(const std::string& projectId);
    Status grantConsent(const std::string& projectId, const Payer& payer);  // for the account that the question named
    // MG-4337: who would pay now. An error (claude.credential_missing): no key can be read.
    Result<Payer> payerNow() const;
    // route.api.account_changed when another account than `payer` would pay now, or the reason why none can.
    std::optional<ProviderFailure> payerProblem(const Payer& payer) const;

    // MG-4833 (ruling 294): the first cost record that doesn't count, or nothing: this song's (route.api.cost_record), another song's or
    // the shared one of earlier versions (route.api.limit_unreadable). It can't be read, an amount in it can't be read, or it is
    // missing although calls are booked in it. A song that never sent anything has none. send() and resend() refuse with it.
    std::optional<CostRecordProblem> costRecordProblem(const std::string& projectId) const;
    // The person's decision to go on without that one record: recorded beside the file; an unreadable record is kept under another
    // name; the new one starts with its calls that are still known, each at its cost or its worst case. The other records stay as
    // they are. Does nothing when the record counts again.
    Status startNewCostRecord(const std::filesystem::path& file);

    // One attempt; blocking; may run off the GUI thread. Every refusal sends nothing (providerCalled false).
    // MG-4338: `content` is what the text holds of a song; a private mark refuses it (private.*) before consent, cost and record.
    // Ruling 450: songStored false for a song that has no stored folder (the new-song window): its open line carries
    // `no_stored_song`, so that every opening of any song lists it while it stays open.
    // MG-4740: `lastCheck` is asked before the reservation and again by each layer that waits; its refusal sends and costs nothing.
    // MG-5284 (FR-004): `facts` go on the opening line (codes and numbers only); empty facts write nothing, as before.
    SendOutcome send(const std::string& projectId, const std::string& text, const SongContent& content, bool songStored = true,
                     std::function<Status()> lastCheck = {}, const RequestFacts& facts = {});
    // MG-4337: `asked`: the account that the person was asked about or that was checked; another one by now sends nothing.
    SendOutcome send(const std::string& projectId, const std::string& text, const SongContent& content, const Payer& asked, bool songStored = true,
                     std::function<Status()> lastCheck = {}, const RequestFacts& facts = {});
    // MG-1364: the person's resend of an uncertain call. Every open line carries a `resend_key` (32 lower-case hex) written
    // before its send. A resend is allowed only for a call of this song whose record is still open (uncertain), only with
    // that key and only once per key: route.api.resend_not_uncertain (no such open call, or it closed),
    // route.api.resend_no_key (no key given, a different key, or an old open line without one), route.api.resend_used (a
    // resend of that call was already recorded), route.api.resend_record_damaged (MG-4776: a damaged line could be about this
    // call, or the record can't be read). It passes the same checks, consent and reservation as send(), appends a
    // durable `resend` line before its own open line (which names `resend_of`) and is a new call. Every refusal sends nothing.
    SendOutcome resend(const std::string& projectId, const std::string& callId, const std::string& resendKey,
                       const std::string& text, const SongContent& content);
    void cancel();
    // MG-4105: the studio may not use this route session any more (Offline, for example). A running send is cancelled and every
    // later send is refused route.api.retired with nothing sent; final for this object.
    // MG-4260 (reader AA 8): `why` names the setting that stopped it (Offline, a network rule); then the running send ends
    // cancelled with code route.api.stopped_by_settings and `why` as its text, so that the panel doesn't call it the person's Cancel.
    void retire(std::string why = {});
    // MG-4260: every later send is refused as after retire(), but a running send goes on: its answer is paid and still wanted
    // (the settings changed, or another song was opened).
    void refuseNewSends();
    bool retired() const;
    bool stopping() const { return cancelled_; }  // cancel() or retire() was called since the last send began

    bool stopped() const;
    std::string stopReason() const;

    // Test switch only: no closing line, as if the program ended before it (FR-016); it is not kept either (MG-5228).
    void failNextCloseForTest() { failNextClose_ = true; }
    void failNextAnswerWriteForTest() { o_.failAnswerWriteForTest = true; }  // MG-5231

private:
    ApiVerbRoute(std::shared_ptr<ModelProvider> p, Options o) : provider_(std::move(p)), o_(std::move(o)) {}
    std::filesystem::path projectDir(const std::string& projectId) const;
    std::optional<CostRecordProblem> checkCostRecords(const std::string& projectId, std::int64_t* elsewhere) const;
    bool takeLimitLock(std::optional<platform::NamedProcessLock>& lock) const;
    // MG-5231: writes the answer to its file and the call's answer line (before the settle and the closing line).
    void storeAnswer(const std::string& projectId, std::int64_t call, const std::string& id, const StructuredResponse& r,
                     const std::string& openKey, SendOutcome& out);
    Result<std::int64_t> nextCallNumber(const std::string& projectId) const;  // refuses when a song's record can't be read
    struct Resend {
        std::string callId;
        std::string key;
    };
    SendOutcome sendImpl(const std::string& projectId, const std::string& text, const SongContent& content, const Resend* resend,
                         bool songStored, std::function<Status()> lastCheck, const RequestFacts* facts, const Payer* askedPayer = nullptr);

    std::shared_ptr<ModelProvider> provider_;
    Options o_;
    mutable std::mutex m_;
    bool busy_ = false;
    bool stopped_ = false;
    bool retired_ = false;  // MG-4105
    std::string retiredWhy_;  // MG-4260: guarded by m_
    bool retiredStop_ = false;  // retire() was called (not only refuseNewSends()); guarded by m_
    std::string stopReason_;
    std::atomic<bool> cancelled_{false};
    bool failNextClose_ = false;
};

}  // namespace mg::ai::apiroute
