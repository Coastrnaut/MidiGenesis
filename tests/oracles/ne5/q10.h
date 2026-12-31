// NE5' Q10 (MG-1149): note lineage, wire receipts, cause classes and the frozen version, on top of the MG-1148
// endpoint (same program, same identity hash). Standard C++20 only; independent of the product (PROTOCOL.md).
// Inputs: one case directory per initiated song (specs/1149-.../contracts/q10-input-records.md). Rule: q10-rule-v2.md.
#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "ne5.h"

namespace ne5::q10 {

namespace fs = std::filesystem;

// A typed refusal: exit 7, stderr "<code>: <detail>", nothing written (contracts/ne5-q10-cli.md).
struct Q10Refusal : std::runtime_error {
    Q10Refusal(std::string c, const std::string& detail) : std::runtime_error(detail), code(std::move(c)) {}
    std::string code;
};

// Bounds (FR-011).
constexpr int kMaxWindows = 64;
constexpr std::size_t kMaxNotes = 100000;
constexpr int kMaxDepth = 32;

// (role, channel, track, on, off, pitch, velocity): the MG-1148 canonical event.
using Tuple = std::tuple<std::string, int, std::string, std::int64_t, std::int64_t, int, int>;

// A note before export mapping: role, on, off, pitch, velocity (ticks of the song division).
struct Note {
    std::string role;
    std::int64_t on = 0;
    std::int64_t off = 0;
    int pitch = 0;
    int vel = 0;
};

struct Window {
    int index = 0;
    std::int64_t start = 0;
    std::int64_t end = 0;
    std::string route;  // provider | offline
    std::string role;   // the one track of the window, or "" = every track
};

struct RoleOut {
    std::string track;
    int channel = 0;
};

struct Song {
    std::string id;
    std::string arm;  // GEN | P+
    int division = 480;
    std::int64_t endTick = 0;
    std::int64_t tickRounding = 1;
    std::vector<Window> windows;
    std::map<std::string, RoleOut> roles;
};

struct Run {
    std::string label, identity, actualLabel, actualIdentity;
    std::vector<std::string> events;
};

struct Answer {
    int window = 0;
    std::string requestId, bytesFile, sha, source;
    int attempt = 0;
    bool accepted = false;
    int fromCheck = 0;  // source "check": order of the tool call that held the draft
};

struct Wire {
    std::string requestId, sha;
    int window = 0;
    bool success = false;
};

struct Receipt {
    std::string resultId, tool, songId, arm, draftState;
    bool deliveredBefore = false;
    std::vector<Note> notes;
    int window = 0;
};

struct Native {
    std::string kind;  // offline_window | native_fill | critique_revision | unselected_suggestion | fallback | skeleton
    bool announced = false;
    std::vector<Note> notes;
};

struct Supersede {
    std::string noteId, supersededBy;
    bool deleted = false;
};

struct Merged {
    Note note;
    std::vector<std::string> transforms;
};

struct SideRecord {
    std::string noteId, origin, causeRef, parent, state, identity, label;
    std::vector<std::string> chain;
    int mult = 0;
    Tuple tuple;
};

// A failure of one song (data-model.md "Failure").
struct Failure {
    std::string stage;  // record | rebuild | sidecar
    std::string kind;
    int window = -1;
    std::string note;
    std::string detail;
    std::string cls;    // model | instrument | ambiguous
    std::string flag;   // product flag of a rebuild failure, or ""
    bool operator<(const Failure& o) const {
        return std::tie(stage, kind, window, note, detail) < std::tie(o.stage, o.kind, o.window, o.note, o.detail);
    }
};

// Everything read from one case directory. Reading problems that are record defects become `readFailures`.
struct Case {
    fs::path dir;
    Song song;
    Run run;
    bool runPresent = false;
    bool answersPresent = false, wirePresent = false, sidecarPresent = false, smfPresent = false;
    int answersUnparseable = 0, wireUnparseable = 0, sidecarUnparseable = 0;
    std::vector<Answer> answers;
    std::vector<Wire> wires;
    std::vector<Receipt> receipts;
    std::vector<Native> natives;
    std::vector<Supersede> supersedes;
    std::vector<Merged> merged;
    std::vector<SideRecord> sidecar;
    std::map<std::string, std::string> inputs;  // path relative to the case dir -> sha256
    std::string smfBytes;
    std::map<std::string, std::pair<bool, std::string>> answerBytes;  // bytes_file -> (readable, bytes)
};

// q10_records.cpp
Case readCase(const fs::path& dir);
std::string readFileOrEmpty(const fs::path& p, bool& ok);
void checkForbidden(const std::string& path);
Tuple toTuple(const Song& s, const Note& n, bool& mapped);

// q10_answer_reader.cpp: NE5''s own reader of the declared answer subset.
struct Item {
    Note note;
    std::string origin;     // model_direct | model_selected_tool | deterministic_expansion
    std::string causeRef;   // request id or result id
    std::vector<std::string> chain;
    std::string noteId;
    bool clamp = false;
    std::string rejected;   // non-empty: unattributed reason, not part of the rebuild
};
struct ReadResult {
    std::vector<Item> items;
    int undeclared = 0;
};
ReadResult readAnswer(const std::string& text, const std::string& requestId, const Song& song,
                      const std::vector<Receipt>& receipts);

// q10_role_result.cpp: the same for an answer that is a role-result document; false when the text isn't one.
bool readRoleResult(const std::string& text, const Answer& answer, const Song& song, const std::vector<Receipt>& receipts,
                    ReadResult& out);

// q10_rebuild.cpp, q10_sidecar.cpp, q10_classify.cpp
struct Entry {
    Tuple t;
    std::string origin, causeRef, noteId;
    std::vector<std::string> chain;
    int window = 0;
};
struct SongResult {
    std::string songId, arm, cause;
    int q10 = 0;
    std::set<std::string> flags;
    std::vector<Failure> failures;
    std::map<std::string, int> originCounts;
    std::map<std::string, int> unattributedReasons;
    int unattributed = 0;
};
SongResult evaluate(const Case& c);
std::vector<Failure> recordCheck(const Case& c, std::set<int>& setAside);
std::vector<Failure> sidecarCheck(const Case& c, const std::vector<std::pair<Entry, int>>& exported,
                                  const std::set<int>& checkedWindows);
void classify(SongResult& r);
int windowOf(const Song& s, const std::string& role, std::int64_t tick);

// q10_version.cpp
struct Version {
    Identity id;
    std::string recordSha, ruleSha, casesSha;
};
Version checkVersion(const std::string& argv0, const std::string& frozen, const std::string& rule,
                     const std::string& cases);
int freeze(const std::string& argv0, const std::string& rule, const std::string& cases, const std::string& out);

// q10_set.cpp
std::string jsonStr(const std::string& s);
SongResult runQ10(const fs::path& caseDir, const fs::path& out, const Version& v);
int q10Command(const std::string& argv0, const std::vector<std::string>& args);
int setCommand(const std::string& argv0, const std::vector<std::string>& args);
int checkCommand(const std::vector<std::string>& args);
int freezeCommand(const std::string& argv0, const std::vector<std::string>& args);

}  // namespace ne5::q10
