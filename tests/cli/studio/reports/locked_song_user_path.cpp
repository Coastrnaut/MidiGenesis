// The user path of build group 2 (MG-3014, MG-3017): a person accepts a proposal in a song with a locked track, the program is
// killed right after the change was stored, and the person asks the real command what happened. Usage:
//   locked_song_user_path path <midigenesis_ws> <work folder>
// The child of this program makes the song in a folder: 8 bars, a bass and a lead, version 1; a proposal that changes one bass
// note, made while nothing was locked; then the bass is locked; then a proposal that raises the lead's 16 notes of bars 5-8, and
// `studio proposals accept` takes it. Then the child ends itself without closing anything, the song's lock file still held.
// The real command, started again each time, must then print: `studio branch diff` says that the locked bass is identical and
// that the request "lead, bars 5-8" took effect with nothing outside; `studio proposals show` says accepted, 16 notes, no other
// change; a second accept of the same proposal and an accept of the one that changes the locked bass are refused by name, and
// neither stores a version. MG-5376: the refused proposal is turned down and `studio proposals reject` names the one note it
// would have changed; in a second song, whose program was killed after an undo, `studio revision show` names the notes of the undo. Offline, no provider, an invented song.
#include "mg_test_main.h"
#include <QCoreApplication>

#include "midigenesis/core/platform.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "reports_common.h"
#include "studio_proposal_records.h"

using namespace reports;
using namespace mg;

namespace {

constexpr int kKilledExit = 9;

int childFails(const std::string& what) {
    std::printf("CHILD %s\n", what.c_str());
    return 1;
}

std::string head(ws::WorkspaceService& svc) { return svc.snapshot("main").value().revision.id.str(); }

// A candidate on its own draft branch and its record, as `studio role run` leaves them.
std::string propose(ws::WorkspaceService& svc, const std::string& name, const std::function<void(Composition&)>& change) {
    const std::string branch = "proposal-" + name;
    if (!svc.createBranch(branch, ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) return {};
    const auto at = svc.snapshot(branch).value();
    Composition c = at.envelope.score;
    change(c);
    const auto done = svc.commit({branch, at.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::AgentPatch, name, "song", {}}, ws::Actor::agent("lead_specialist"));
    if (!done.ok()) return {};
    st::ProposalRecord r;
    r.id = done->revision.str();
    r.role = "lead_specialist";
    r.task = name;
    r.baseRevision = head(svc);
    r.candidateBranch = branch;
    r.candidateHash = svc.snapshot(branch).value().revision.envelopeHash;
    r.tool = "song_propose";
    const Json none = Json::object();
    st::Invocation inv(svc, none);
    return st::appendProposalEvent(inv, st::kProposalStagedEvent, r).ok() ? r.id : std::string();
}

int child(const std::string& folder) {
    auto opened = ws::openWorkspaceDirectory(folder, "locked_song_user_path");
    if (!opened.ok() || opened->readOnly) return childFails("the song folder does not open");
    auto svc = ws::WorkspaceService::create(*opened->store, "Locked song");
    if (!svc.ok()) return childFails(svc.error().message);
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    addTrack(c, "Lead", TrackRole::Lead);
    play(c, 0, 1, 8, 4, 36);
    play(c, 1, 1, 8, 4, 72);
    const auto store = [&](ws::ChangeKind kind, const char* reason) {
        return svc->commit({"main", svc->snapshot("main").value().token.str(), ws::envelopeFromScore(c).value(), kind, reason, "song", {}}, ws::Actor::user());
    };
    if (auto r = store(ws::ChangeKind::ManualEdit, "first notes"); !r.ok()) return childFails(r.error().message);
    const std::string onBass = propose(svc.value(), "bass", [](Composition& s) { s.tracks[0].notes[0].pitch += 2; });
    c.tracks[0].locked = true;
    if (auto r = store(ws::ChangeKind::LockChange, "keep the bass"); !r.ok()) return childFails(r.error().message);
    const std::string before = head(svc.value());
    const std::string onLead = propose(svc.value(), "lead", [](Composition& s) {
        for (auto& n : s.tracks[1].notes)
            if (n.start >= s.timeMap.barToTick(4)) n.pitch += 2;
    });
    if (onBass.empty() || onLead.empty()) return childFails("a proposal is not stored");
    st::Host host;
    host.program = "locked_song_user_path";
    host.openProject = [&](const std::string&, bool, bool) -> Result<st::ProjectAccess> {
        st::ProjectAccess a;
        a.store = opened->store;
        return a;
    };
    std::ostringstream out, err;
    std::istringstream in;
    if (st::run({"studio", "proposals", "accept", onLead, "--base", before, "--project", folder}, host, out, err, in) != 0) return childFails(out.str() + err.str());
    std::printf("BEFORE %s\nAFTER %s\nLEAD %s\nBASS %s\n", before.c_str(), head(svc.value()).c_str(), onLead.c_str(), onBass.c_str());
    std::fflush(stdout);
    platform::terminateNow(kKilledExit);  // no destructor, no close, no release of the song's lock
}

// A second song: the person moves a note, adds one, takes both back, and the program is killed.
int undoChild(const std::string& folder) {
    auto opened = ws::openWorkspaceDirectory(folder, "locked_song_user_path");
    if (!opened.ok() || opened->readOnly) return childFails("the song folder does not open");
    auto svc = ws::WorkspaceService::create(*opened->store, "Undone song");
    if (!svc.ok()) return childFails(svc.error().message);
    auto person = ws::DocumentBridge::attach(svc.value());
    if (!person.ok()) return childFails(person.error().message);
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    play(c, 0, 1, 4, 4, 36);
    if (auto r = person->edit(c, "first notes"); !r.ok()) return childFails(r.error().message);
    c = person->score();
    const StableId moved = c.tracks[0].notes[3].id;
    c.tracks[0].notes[3].pitch += 2;
    Note n = c.tracks[0].notes[0];
    n.id = c.allocateId();
    n.pitch += 12;
    c.tracks[0].notes.push_back(n);
    c.tracks[0].sortEvents();
    if (auto r = person->edit(c, "a step"); !r.ok()) return childFails(r.error().message);
    if (auto r = person->undo(); !r.ok()) return childFails(r.error().message);
    std::printf("UNDONE %s\nMOVED %llu\nADDED %llu\n", person->head().revision.id.str().c_str(), static_cast<unsigned long long>(moved), static_cast<unsigned long long>(n.id));
    std::fflush(stdout);
    platform::terminateNow(kKilledExit);
}

struct Shown {
    int exit = -1;
    std::string out, err, first;  // first: the line above the details
    Json details;
};

Shown ask(const std::string& program, std::vector<std::string> args, const std::string& folder) {
    args.insert(args.begin(), "studio");
    args.push_back("--project");
    args.push_back(folder);
    const auto r = platform::runBounded(program, args);
    Shown s;
    s.exit = r.kind == platform::RunKind::Exited ? r.exitCode.value_or(-1) : -1;
    s.out = r.out;
    s.err = r.err + r.message;
    const auto line = s.out.find('\n');
    s.first = s.out.substr(0, line);
    if (line != std::string::npos)
        if (auto j = Json::parse(s.out.substr(line + 1)); j.ok()) s.details = j.value();
    return s;
}

std::string word(const std::string& text, const std::string& name) {
    const auto at = text.find(name + " ");
    if (at == std::string::npos) return {};
    const auto from = at + name.size() + 1;
    return text.substr(from, text.find_first_of("\r\n", from) - from);
}

void path(const std::string& program, const fs::path& work) {
    const std::string folder = freshFolder(work / "song").string();
    const auto made = platform::runBounded(QCoreApplication::applicationFilePath().toStdString(), {"locked_song_user_path", "child", folder});
    EXPECT(made.kind == platform::RunKind::Exited && made.exitCode.value_or(-1) == kKilledExit, "the program was killed after the change: " + made.out + made.err);
    const std::string before = word(made.out, "BEFORE"), after = word(made.out, "AFTER"), lead = word(made.out, "LEAD"), bass = word(made.out, "BASS");
    EXPECT(!before.empty() && !after.empty() && before != after && !lead.empty() && !bass.empty(), "the killed program had stored the change: " + made.out);
    if (failures) return;

    const std::vector<std::string> diffArgs = {"branch", "diff", "--from", before, "--to", "main", "--request-tracks", "2", "--request-bars", "5-8"};
    const Shown diff = ask(program, diffArgs, folder);
    std::printf("%s%s\n", diff.out.c_str(), diff.err.c_str());
    EXPECT(diff.exit == 0 && diff.first.rfind("ok branch diff", 0) == 0, "the difference is shown: " + diff.first + diff.err);
    const Json& locks = diff.details["locks"];
    EXPECT(locks.size() == 1 && locks.asArray()[0]["subject"].asString() == "track" && locks.asArray()[0]["identity"].asString() == "1" &&
               locks.asArray()[0]["state"].asString() == "identical" && locks.asArray()[0]["notes_changed"].asInt(-1) == 0,
           "the locked bass is identical: " + locks.dump());
    const Json& request = diff.details["request"];
    EXPECT(request["took_effect"].asBool(false) && request["changed_inside"].asInt(-1) == 16 && request["changed_outside"].asInt(-1) == 0,
           "bars 5-8 of the lead changed and nothing else: " + request.dump());

    const Shown show = ask(program, {"proposals", "show", lead}, folder);
    std::printf("%s%s\n", show.out.c_str(), show.err.c_str());
    EXPECT(show.exit == 0 && show.first.rfind("ok proposals show", 0) == 0, "the proposal is shown: " + show.first + show.err);
    EXPECT(show.details["state"].asString() == "accepted" && show.details["accepted_revision"].asString() == after, "it says accepted, and as which version: " + show.details.dump());
    const Json& change = show.details["change"];
    EXPECT(change["kind"].asString() == "notes" && change["notes"].asInt(-1) == 16 && change["sound_tracks"].size() == 0 && change["other"].size() == 0,
           "it says that 16 notes changed and nothing else: " + change.dump());

    const Shown again = ask(program, {"proposals", "accept", lead, "--base", after}, folder);
    EXPECT(again.exit == 7 && again.err.find("studio.proposals.not_staged") != std::string::npos, "the same proposal is not taken twice: " + again.out + again.err);
    const Shown locked = ask(program, {"proposals", "accept", bass, "--base", after}, folder);
    EXPECT(locked.exit == 7 && locked.err.find("ws.merge.locked") != std::string::npos, "the change to the locked bass is refused: " + locked.out + locked.err);
    const Shown waiting = ask(program, {"proposals", "show", bass}, folder);
    EXPECT(waiting.exit == 0 && waiting.details["state"].asString() == "staged" && waiting.details["change"]["notes"].asInt(-1) == 1, "it still waits: " + waiting.out + waiting.err);
    EXPECT(ask(program, diffArgs, folder).out == diff.out, "the song is as it was after the kill");

    // MG-5376: turned down, in a song whose main has moved on since the proposal was made.
    const Shown rejected = ask(program, {"proposals", "reject", bass}, folder);
    std::printf("%s%s\n", rejected.out.c_str(), rejected.err.c_str());
    const Json& down = rejected.details["note_difference"];
    EXPECT(rejected.exit == 0 && down["action"].asString() == "reject" && !down["applied"].asBool(true) && down["changed"].size() == 1 && down["added"].isArray() &&
               down["added"].size() == 0 && down["removed"].isArray() && down["removed"].size() == 0 && down["after"].asString() == bass,
           "the rejection names the one note that stays as it is: " + down.dump());
    EXPECT(ask(program, diffArgs, folder).out == diff.out, "a rejection changes nothing in the song");

    const std::string second = freshFolder(work / "undone").string();
    const auto undone = platform::runBounded(QCoreApplication::applicationFilePath().toStdString(), {"locked_song_user_path", "undo_child", second});
    EXPECT(undone.kind == platform::RunKind::Exited && undone.exitCode.value_or(-1) == kKilledExit, "the program was killed after the undo: " + undone.out + undone.err);
    const Shown facts = ask(program, {"revision", "show", "--revision", word(undone.out, "UNDONE")}, second);
    std::printf("%s%s\n", facts.out.c_str(), facts.err.c_str());
    const Json& back = facts.details["note_difference"];
    EXPECT(facts.exit == 0 && back["action"].asString() == "undo" && back["applied"].asBool(false) && back["added"].size() == 0 && back["changed"].size() == 1 &&
               back["removed"].size() == 1,
           "the undo is shown: " + back.dump());
    if (failures) return;
    EXPECT(std::to_string(back["changed"].asArray()[0].asInt()) == word(undone.out, "MOVED") && std::to_string(back["removed"].asArray()[0].asInt()) == word(undone.out, "ADDED"),
           "it names the notes the person had touched: " + back.dump());
}

}  // namespace

MG_TEST_MAIN_ARGS(locked_song_user_path, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "child" && argc == 3) return child(argv[2]);
        if (mode == "undo_child" && argc == 3) return undoChild(argv[2]);
        if (mode != "path" || argc != 4) {
            std::printf("usage: locked_song_user_path path <midigenesis_ws> <work folder>\n");
            return 2;
        }
        path(argv[2], argv[3]);
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("locked_song_user_path", mode);
}
