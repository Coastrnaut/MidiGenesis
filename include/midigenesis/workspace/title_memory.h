#pragma once
// MG-3609: persistent per-title controller memory and the 9A rotation rule (MGChart takeover 9A and 10A). Part of
// mg_core: Qt-free, network-free. Spec: specs/3609-mg-3609-title-memory/spec.md.
//
// One store per root folder: journal.jsonl (append-only, one canonical JSON event per line, the authority) and
// index.json (rebuilt from the journal, written atomically). Every write holds one process lock per root, replays the
// journal, validates the new event against the replayed state, appends it durably and then rewrites the index. A torn
// last journal line (a crash during an append) is skipped and counted, never repaired by deleting bytes.
//
// Identity is by content: a title is found by its name or by any digest pair (source and credited MIDI SHA-256) of its
// trusted original O or of one of its private steps. Attempt names never affect identity.
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::memory {

// A source and credited-MIDI digest pair (lower-case 64-hex SHA-256 each).
struct Pair {
    std::string source;
    std::string midi;
    std::string key() const { return source + ":" + midi; }
    bool operator==(const Pair& o) const { return source == o.source && midi == o.midi; }
};

// One verdict on a step under one rules version (decision 146). An empty stamp is an unstamped (/1 or unstamped /2)
// verdict: history only, never credit.
struct Verdict {
    std::string rules, status, utc;
};

struct Step {
    Pair digests;
    Pair parent;
    std::string attempt;  // free name (e.g. 004-s003); never identity
    std::string status;   // latest verdict: candidate, valid, strict_candidate, invalid
    std::string rules;    // the rules stamp of the verdict being recorded (input); "" = unstamped
    std::vector<Verdict> verdicts;  // every verdict in journal order (replayed state)
    std::string kind, note, utc;
    bool revoked = false;
    std::string revokeReason;
};

struct Route {
    std::string id;  // "R<seq>"
    std::string question, questionKey;
    Pair parent;
    bool followUp = false;
    std::string observation, evidence, attempt, utc;
    int epoch = 1;
    bool open = true;
    std::string outcome, reason, closedUtc;
    int completions = 0;  // completion work on the open route (proofs, repairs); never a new trial
};

struct Reopening {
    std::string evidence, questionKey, route;
    int epoch = 0;
};

struct Title {
    std::string id;
    std::optional<Pair> original;
    std::string originalLabel;
    std::vector<std::string> supersedes;  // reasons of explicit O changes
    std::vector<Step> steps;
    std::vector<Route> routes;
    std::vector<Reopening> reopenings;
    int epoch = 1;
};

struct State {
    std::map<std::string, Title> titles;
    std::size_t events = 0;
    std::size_t torn = 0;      // unreadable journal lines (skipped)
    std::size_t rejected = 0;  // events that did not apply on replay (hand edits)
    std::string journalSha256;
};

// Trim, lower-case ASCII and collapse inner whitespace: the comparison key of a question.
std::string questionKey(const std::string& question);
bool isDigest(const std::string& s);

// Owner title of a digest pair (O or a step), or "".
std::string ownerOf(const State& s, const Pair& p);

// ---- the 9A decision -------------------------------------------------------------------------------------------
struct CheckRequest {
    std::string title;  // may be empty or a new name: the parent digests decide
    std::string question;
    Pair parent;
    std::string evidence;  // a declared new input digest (optional)
    bool followUp = false;
    std::string observation;
    std::string attempt;
};
struct Decision {
    std::string decision;  // allowed, resume, refused
    std::string code;      // memory.* (refusals and notes)
    std::string message;
    std::string title;
    std::string resolvedBy;   // title or digest
    std::string renamedFrom;  // the given name when it was not the owner's
    std::string as;           // primary, follow_up, reopen (allowed); route id for resume
    std::string route;        // the open route (resume) or the prior route (refused repeat)
    int epoch = 0;
    Json prior;  // the prior route of a refusal, when one is named
};
Decision check(const State& s, const CheckRequest& r);
Json decisionJson(const Decision& d);

// ---- the store ---------------------------------------------------------------------------------------------------
struct Options {
    std::string utc;              // the event time; empty = now
    bool skipIndexWrite = false;  // test switch: append, then stop as if the process died before the index update
};

class Store {
public:
    explicit Store(std::filesystem::path root, Options options = {});
    const std::filesystem::path& root() const { return root_; }
    std::filesystem::path journalPath() const { return root_ / "journal.jsonl"; }
    std::filesystem::path indexPath() const { return root_ / "index.json"; }

    // Replays the journal (no lock, read only). A missing journal is an empty state.
    Result<State> load() const;
    // Writes index.json from the journal under the lock.
    Result<State> rebuild();

    Result<Json> setOriginal(const std::string& title, const Pair& o, const std::string& label, const std::string& supersede);
    Result<Json> addStep(const std::string& title, const Step& step);
    Result<Json> revokeStep(const std::string& title, const Pair& step, const std::string& reason);
    // check, then record the route (allowed) or return the open route (resume). Refusals are returned as the decision.
    Result<Decision> openRoute(const CheckRequest& r);
    Result<Json> complete(const std::string& title, const std::string& route, const std::string& note);
    Result<Json> close(const std::string& title, const std::string& route, const std::string& outcome, const std::string& reason);

    struct ImportCounts {
        std::size_t rows = 0, titles = 0, originals = 0, stepsAdded = 0, alreadyPresent = 0, baselineAliases = 0,
                    revoked = 0, revokedAlready = 0, stamped = 0, unstamped = 0, reverdicts = 0, storeVerified = 0, storeMismatched = 0, storeMissing = 0,
                    conflicts = 0;
        std::vector<std::string> conflictNotes;
        Json json() const;
    };
    // Reads <dir>/steps.tsv, <dir>/revoked.tsv and hashes <dir>/<store>/source.txt and song.mid. Never writes <dir>.
    Result<ImportCounts> importSteps(const std::filesystem::path& dir);

private:
    std::filesystem::path root_;
    Options options_;
    std::string now() const;
    Result<Json> commit(State& s, Json event);
};

// Credit of a step under the current rules (decisions 146, 147): only a verdict stamped with exactly `currentRules` can
// be credited. A verdict under another stamp is refused for credit and kept as history; an unstamped verdict (every /1
// record) is advisory only. An empty `currentRules` credits nothing.
struct Credit {
    bool creditable = false;
    std::string status;  // the matching verdict's status when creditable
    std::string reason;  // why not, otherwise
};
Credit creditFor(const Step& step, const std::string& currentRules);

// The memory root: `explicitRoot` when given, else the MG_ROOT environment variable; memory.no_root with neither (no
// default folder is ever chosen).
Result<std::filesystem::path> resolveRoot(const std::string& explicitRoot);

// Applies one event to the state (used by replay and by every write). Fails without changing the state.
Status apply(State& s, const Json& event);
// With `currentRules`, every step also carries its credit under those rules (shown, never stored in the index).
Json titleJson(const Title& t, const std::string& currentRules = {});
// index.json is always written without `currentRules`; `memory show --rules` passes them to add each step's credit.
Json indexJson(const State& s, const std::string& currentRules = {});

}  // namespace mg::memory
