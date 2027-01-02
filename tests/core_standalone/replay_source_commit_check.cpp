// MG-4748 backlog.mg_4748: `studio reproduce` compares the source commit before it says "this build wrote the record", and
// names the place of the first difference. The songs are synthetic and in memory; recordings go into a temporary folder.
// Usage: replay_source_commit_check <case>.
//   ac01_commit_rules      the rules of same, different and unknown, with a reason for each
//   ac01_report            a version of this commit, of another, of none and with damaged build data; a plan file
//   ac02_first_difference  part, bar, beat and note of the first difference; none when there is none
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "studio_core.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/pianoroll/gesture.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/revision_provenance.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace fs = std::filesystem;
namespace st = mg::studio;

const std::string kSameNotes = "The notes are the same; the song was saved by another build";
const std::string kClaim = "this build wrote the record";
const std::string kA(40, 'a'), kB(40, 'b');

// LEAD is written: C5 E5 G5 E5 in every bar. PLUCK is drawn from the seed.
const std::string kPlan = "MGL 1\nCOMPOSITION \"Replay\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                          "SECTION A 4 BARS\nHARMONY { C | Am | F | G }\nTHEME HOOK { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                          "TRACK LEAD { ROLE lead; REGISTER C4..C7; THEME HOOK }\n"
                          "TRACK PLUCK { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";

struct Song {
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();

    Song() {
        auto svc = ws::WorkspaceService::create(*store, "replay").take();
        auto bridge = ws::DocumentBridge::attach(svc).take();
        auto compiled = ws::compilePlan(bridge, ws::CompileRequest{kPlan, 5, bridge.token(), "compile"});
        if (!compiled.ok()) std::fprintf(stderr, "the test plan did not compile: %s\n", compiled.error().message.c_str());
    }

    ws::Snapshot head() { return ws::WorkspaceService::open(*store).value().snapshot("main").value(); }

    // The same music and plan as a new version whose commit record names `commit`. `damaged`: one value was changed afterwards.
    bool addVersionOfCommit(const std::string& commit, bool damaged = false) {
        ws::RevisionRecord next = head().revision;
        const ws::RevisionId parent = next.id;
        next.id = ws::processIdGenerator().next<ws::IdKind::Revision>().value();
        next.parents = {parent};
        next.sequence += 1;
        Toolchain tools = thisToolchain();
        tools.sourceCommit = commit;
        Json build = ws::recordedBuildJson(tools, next.id.str());
        if (damaged) build["check"] = std::string(16, '0');
        Json p = Json::object();
        p["actor"] = next.author;
        p["branch"] = next.branch.str();
        p["kind"] = "manual_edit";
        p["revision"] = next.id.str();
        p["sequence"] = Json(static_cast<std::int64_t>(next.sequence));
        p["build"] = build;
        const ws::EventRecord event{ws::processIdGenerator().next<ws::IdKind::Event>().value(), "revision.committed", next.id.str(), p.dump(), ws::utcNow()};
        auto tx = store->write();
        return tx.ok() && tx.value()->insertRevision(next).ok() && tx.value()->setBranchHead(next.branch, next.id).ok() &&
               tx.value()->appendEvent(event).ok() && tx.value()->commit().ok();
    }
};

struct Answer {
    int code = -1;
    std::string text, printed;  // printed: the lines before the report
    Json env;
    const Json& result() const { return env["result"]; }
    std::string build(const char* value) const {
        for (const auto& c : result()["identities"]["replay"]["checks"].asArray())
            if (c["check"].asString() == "build") return c[value].asString();
        return "missing";
    }
};

Answer reproduce(Song* song, std::vector<std::string> options, bool asText = false) {
    st::Host host;
    host.program = "replay_source_commit_check";
    if (song)
        host.openProject = [song](const std::string&, bool, bool) -> Result<st::ProjectAccess> {
            st::ProjectAccess access;
            access.store = song->store;
            return access;
        };
    std::vector<std::string> args = {"studio", "reproduce", "--seeds", "1"};
    if (!asText) args.push_back("--json");
    if (song) args.insert(args.end(), {"--project", "p"});
    args.insert(args.end(), options.begin(), options.end());
    std::ostringstream out, err;
    std::istringstream in;
    Answer a;
    a.code = st::run(args, host, out, err, in);
    a.printed = err.str();
    a.text = out.str() + a.printed;
    if (auto j = Json::parse(out.str()); j.ok()) a.env = j.value();
    if (a.code != 0) std::fprintf(stderr, "%s\n", a.text.substr(0, 1500).c_str());
    return a;
}

struct Folder {
    fs::path path = fs::temp_directory_path() / ("mg4748-" + ws::processIdGenerator().next<ws::IdKind::Revision>().value().str());
    Folder() { fs::create_directories(path); }
    ~Folder() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
    std::string file(const std::string& name, const std::string& bytes) const {
        std::ofstream(path / name, std::ios::binary) << bytes;
        return pathToUtf8(path / name);
    }
    std::string recording(const std::string& name, const Composition& song) const {
        const auto smf = midi::writeSmf(midi::compositionToSmf(song, midi::SmfExportVersion::V3));
        return file(name, std::string(smf.begin(), smf.end()));
    }
};

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

int commitRules() {
    const auto same = compareSourceCommit(kA, kA);
    CHECK(same.state == "same" && has(same.reason, kA));
    const auto other = compareSourceCommit(kA, kB);
    CHECK(other.state == "different" && has(other.reason, kA) && has(other.reason, kB));
    CHECK(compareSourceCommit(kA + "-dirty", kB).state == "different" && compareSourceCommit(kA, kB + "-dirty").state == "different");
    for (const std::string& none : {std::string(), std::string("unknown")}) {
        const auto version = compareSourceCommit(none, kA), program = compareSourceCommit(kA, none);
        CHECK(version.state == "unknown" && has(version.reason, "the version does not name"));
        CHECK(program.state == "unknown" && has(program.reason, "this program does not know"));
        CHECK(compareSourceCommit(none, none).state == "unknown");
    }
    for (const auto& [recorded, running] : {std::pair{kA + "-dirty", kA}, std::pair{kA, kA + "-dirty"}, std::pair{kA + "-dirty", kA + "-dirty"}}) {
        const auto dirty = compareSourceCommit(recorded, running);
        CHECK(dirty.state == "unknown" && has(dirty.reason, "changes that the commit does not hold"));
    }
    return 0;
}

int report() {
    const std::string running = thisBuild().sourceCommit;
    const bool named = !running.empty() && running != "unknown";
    // What this very build may claim: a build with uncommitted changes, or without a commit, claims nothing.
    const std::string own = named && !running.ends_with("-dirty") ? "same" : "unknown";
    std::printf("this build's source commit: %s\n", running.c_str());

    Song equal;
    CHECK(equal.addVersionOfCommit(running));
    const Answer a = reproduce(&equal, {});
    CHECK(a.code == 0 && a.result()["outcome"].asString() == "reproduced");
    CHECK(a.result()["build_match"].asString() == own && a.result()["source_commit"]["state"].asString() == own);
    CHECK(a.build("state") == (own == "same" ? "met" : "unknown") && has(a.text, kClaim) == (own == "same"));
    CHECK(a.result()["source_commit"]["recorded"].asString() == running && a.result()["source_commit"]["this_build"].asString() == running);
    CHECK(a.result()["build_differences"].size() == 0 && !has(a.text, kSameNotes));

    // The same compiler, settings and version number, built from other source code.
    Song other;
    CHECK(other.addVersionOfCommit(kA));
    const Answer b = reproduce(&other, {});
    CHECK(b.code == 0 && b.result()["outcome"].asString() == "reproduced");  // the notes are equal all the same
    CHECK(!has(b.text, kClaim) && b.result()["source_commit"]["recorded"].asString() == kA);
    if (named) {
        CHECK(b.result()["build_match"].asString() == "different" && b.result()["source_commit"]["state"].asString() == "different");
        CHECK(b.build("state") == "failed" && has(b.build("reason"), kA) && has(b.build("reason"), running));
        const Json differences = b.result()["build_differences"];
        CHECK(differences.size() == 1 && differences.asArray()[0]["value"].asString() == "sourceCommit");
        // The first line a person reads is about the notes, with and without --json; the values stay.
        CHECK(b.printed.rfind("warning: " + kSameNotes + "\n", 0) == 0 && b.result()["identities"]["replay"]["state"].asString() == "invalid");
        CHECK(reproduce(&other, {}, true).printed.rfind("warning: " + kSameNotes + "\n", 0) == 0);
        CHECK(!has(reproduce(&other, {"--seed", "6"}).text, kSameNotes));  // other notes, and another seed
        CHECK(differences.asArray()[0]["recorded"].asString() == kA && differences.asArray()[0]["this_build"].asString() == running);
    } else {
        CHECK(b.build("state") == "unknown" && has(b.build("reason"), "this program does not know"));
    }

    // A version that names no commit, and one whose build data was changed afterwards.
    for (const bool damaged : {false, true}) {
        Song none;
        CHECK(none.addVersionOfCommit(damaged ? running : std::string("unknown"), damaged));
        const Answer c = reproduce(&none, {});
        CHECK(c.code == 0 && c.result()["build_match"].asString() == "unknown" && c.result()["source_commit"]["state"].asString() == "unknown");
        CHECK(c.build("state") == "unknown" && has(c.build("reason"), "the version does not name the source commit") && !has(c.text, kClaim));
        CHECK(c.result()["build_differences"].size() == 0);
    }

    // The report of a plan file gains nothing.
    Folder folder;
    const Answer file = reproduce(nullptr, {"--mgl", folder.file("plan.mgl", kPlan), "--seed", "5"});
    CHECK(file.code == 0 && !file.result().contains("source_commit") && !file.result().contains("first_difference"));
    CHECK(file.build("reason") == "a plan file has no song that records it" && file.result()["build"].asObject().size() == 4);
    return 0;
}

int firstDifference() {
    Song song;
    Folder folder;
    const Composition kept = song.head().envelope.score;
    const Tick bar = 4 * kept.timeMap.ppq();
    const auto lead = [](Composition& c) -> Track* {
        for (auto& t : c.tracks)
            if (t.name == "LEAD") return &t;
        return nullptr;
    };
    const auto against = [&](const std::string& recording) { return reproduce(&song, {"--recorded", recording}); };

    // Equal: no place is named.
    const Answer equal = against(folder.recording("equal.mid", kept));
    CHECK(equal.code == 0 && equal.result()["outcome"].asString() == "reproduced" && !equal.result().contains("first_difference"));

    // The first LEAD note of bar 3 is a semitone higher in the recording.
    Composition moved = kept;
    CHECK(lead(moved) != nullptr);
    int pitch = -1;
    for (auto& n : lead(moved)->notes)
        if (pitch < 0 && n.start >= 2 * bar) pitch = n.pitch++;
    CHECK(pitch > 0);
    const std::string was = roll::pitchName(pitch + 1), is = roll::pitchName(pitch);
    const Answer note = against(folder.recording("moved.mid", moved));
    const Json d = note.result()["first_difference"];
    CHECK(note.code == 0 && note.result()["outcome"].asString() == "not_reproduced");
    CHECK(d["track_name"].asString() == "LEAD" && d["bar"].asInt() == 3 && d["beat"].asInt() == 1);
    CHECK(d["recorded"]["note"].asString() == was && d["replayed"]["note"].asString() == is);
    for (const char* part : {"LEAD, bar 3, beat 1", "the recording has note on", "the replay has note on"}) CHECK(has(d["text"].asString(), part));

    // The recording ends one note earlier.
    Composition shorter = kept;
    CHECK(lead(shorter)->notes.back().start > 3 * bar);
    const std::string last = roll::pitchName(lead(shorter)->notes.back().pitch);
    lead(shorter)->notes.pop_back();
    const Json end = against(folder.recording("shorter.mid", shorter)).result()["first_difference"];
    CHECK(end["track_name"].asString() == "LEAD" && end["bar"].asInt() == 4 && end["replayed"]["note"].asString() == last);

    // Another tempo is no note.
    Composition faster = kept;
    faster.timeMap.setTempo(0, 140);
    const Json tempo = against(folder.recording("faster.mid", faster)).result()["first_difference"];
    CHECK(tempo["bar"].asInt() == 1 && !tempo["text"].asString().empty());
    CHECK(!tempo["recorded"].contains("note") && !tempo["replayed"].contains("note"));

    // A recording that counts time in other units: both units are named, no bar.
    auto units = midi::compositionToSmf(kept, midi::SmfExportVersion::V3);
    const int own = units.division;
    units.division = 2 * own;
    const auto bytes = midi::writeSmf(units);
    const Json unit = against(folder.file("units.mid", std::string(bytes.begin(), bytes.end()))).result()["first_difference"];
    CHECK(!unit.contains("bar") && !unit.contains("track"));
    CHECK(has(unit["recorded"]["event"].asString(), std::to_string(2 * own)) && has(unit["replayed"]["event"].asString(), std::to_string(own)));

    // The stored music itself, replayed with another seed: the drawn part differs.
    const Json drawn = reproduce(&song, {"--seed", "6"}).result()["first_difference"];
    CHECK(drawn["track_name"].asString() == "PLUCK" && drawn["bar"].asInt() >= 1);

    // Only a hash: there is no music to compare.
    const Answer hash = reproduce(nullptr, {"--mgl", folder.file("plan.mgl", kPlan), "--seed", "5", "--expect-sha256", std::string(64, '0')});
    CHECK(hash.result()["outcome"].asString() == "not_reproduced" && !hash.result().contains("first_difference"));
    CHECK(!has(note.text, pathToUtf8(folder.path)));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(replay_source_commit_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (name == "ac01_commit_rules") failed = commitRules();
    else if (name == "ac01_report") failed = report();
    else if (name == "ac02_first_difference") failed = firstDifference();
    if (failed == 0) std::printf("replay_source_commit_check %s: OK\n", name.c_str());
    return failed;
}
