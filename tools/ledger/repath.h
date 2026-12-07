// Chore C39 (lead, 2026-12-07): recorded path substitutions ("repins") for archive folder moves.
//
// The owner decided that research's paper archive folders move (for example docs/lab/paper/lit) and that references are
// updated everywhere, gated specs/ folders included. `mg_ledger repath --from OLD --to NEW --note TEXT` records the
// substitution at the ledger's top level (`path_repins`: {from, to, note, utc}). The frozen-spec checks (FROZEN-DRIFT in
// lint and `premerge frozen`, STALE in `premerge check`, stale evidence in `validate`) then accept a changed (status M)
// file in a passed feature's spec folder when reversing every recorded substitution (NEW -> OLD, substring
// replacement where the match is followed by a non-name character or the end, longest `to` first, recording order on
// ties) gives back the gated blob byte for byte. Anything else stays drift; added, removed and renamed files are not
// covered. `repath` refuses a NEW that already occurs (same boundary rule) in any gated spec file at its gated
// revision, so the reversal is unambiguous. Only these spec-folder checks read path_repins: no other check (plan
// generator, style-band sources, ledger lint transitions, goldens) accepts a change because of a recorded repath.
//
// Owner rule "dont touch the experiment regrestration": a substitution whose OLD or NEW is, contains or is part of a
// registration path is refused, and a registration file never matches through a repin. Registration paths: the fixed
// list below, every tracked file whose name ends in frozen.json, and every tracked path named by a string value inside
// one of those files (the files frozen.json pins or hashes, e.g. the claim-table rules and the multiplicity registry).
#pragma once

#include "json.h"
#include "ledger.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace mgledger {

struct PathRepin {
    std::string from, to;
};

// Fixed registration files (relative to the repository root), checked even when absent at a revision.
extern const std::vector<std::string> kRegistrationFixed;

// The well-formed repins of the ledger, in reversal order (longest `to` first, recording order on ties). Entries that
// are malformed or touch a registration path (per `registration`) are skipped; `validate` reports them.
std::vector<PathRepin> recordedRepins(const Value& led, const std::vector<std::string>& registration);
// True when the ledger has a non-empty path_repins list (cheap test before any git work).
bool hasRepins(const Value& led);

// [A-Za-z0-9_-]: a match of NEW must be followed by another character or the end of the text, so a substring pair
// such as paper/lit -> paper/evidence/literature covers docs/lab/paper/lit/... and paper/lit/... alike but never
// paper/literature.
bool isNameChar(char c);
// First position >= from where `needle` occurs followed by a non-name character or the end; npos when none.
size_t findBounded(const std::string& text, const std::string& needle, size_t from);
// NEW -> OLD for every repin, in the given order, each match bounded as in findBounded.
std::string reverseRepins(std::string text, const std::vector<PathRepin>& repins);

// Registration paths at `rev` (sorted, unique): kRegistrationFixed, tracked *frozen.json files and every tracked path a
// string value inside them names.
std::vector<std::string> registrationPaths(const std::filesystem::path& repo, const std::string& rev);

// Why a substitution string is refused ("" when it is allowed).
std::string repathRefusal(const std::string& s, const std::vector<std::string>& registration);
// A file the frozen checks never accept through a repin.
bool isRegistrationFile(const std::string& path, const std::vector<std::string>& registration);

// Raw bytes of each `<rev>:<path>` (nullopt when missing), from one `git cat-file --batch`.
std::vector<std::optional<std::string>> blobBytes(const std::filesystem::path& repo,
                                                  const std::vector<std::string>& specs);

// One candidate: gated spec `<rev>:<path>`, current spec `<rev>:<path>`, and the repository path.
struct RepathItem {
    std::string gatedSpec, currentSpec, path;
};
// For each item: true when the current blob, with every repin reversed, equals the gated blob byte for byte and the
// path is not a registration file. `regRev` names the revision whose registration paths apply.
std::vector<bool> repathAccepts(const std::filesystem::path& repo, const Value& led, const std::string& regRev,
                                const std::vector<RepathItem>& items);

// Problems of the ledger's path_repins list for `validate` (empty when fine).
std::vector<std::string> repinProblems(const Value& led, const std::vector<std::string>& registration);

struct RepathArgs {
    std::string from, to, note;
};
int cmdRepath(const Paths& P, const RepathArgs& a);

// `mg_ledger registration-unchanged --base REV [--head REV]`: every registration path at BASE (frozen.json, the files
// and hashes it pins, the deviation logs, the *frozen.json contracts) has the same blob at HEAD. Exit 0 with an OK line,
// 1 with one REGISTRATION-CHANGED line per path and a FAIL line, 2 for an unknown revision. The lead runs it after a
// folder move with BASE = the last commit before the move.
int cmdRegistrationUnchanged(const Paths& P, const std::string& base, const std::string& head);

}  // namespace mgledger
