// Qt-free check of MG-5362 (specs/5362-mg-5362-keep-merged-results): finished parts are kept as candidates when a group ends
// without a stored joined draft. `batch`: the draft's write fails, a candidate's write fails too, the head can't be read, a
// held-back part can't be stored, the song is read-only, the draft moved meanwhile. `compose`: a short song whose draft a person
// edits during the run isn't called complete, also when the time limit is reached in the same group, and one without a fault stays
// as it was. Local work functions and a counting stand-in only; no provider and no network.
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;
constexpr const char* kMovedWords = "finished, but the draft was changed meanwhile; kept as a candidate";
constexpr const char* kMovedCode = "orch.parallel.base_moved";

bool endsWith(const std::string& s, std::string_view tail) { return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0; }

// ---------------- batch ----------------

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    ws::Snapshot base;
    TaskGraph plan;
};

int setup(World& w) {
    w.svc.emplace(ws::WorkspaceService::create(w.store, "kept").take());
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    for (const char* name : {"Chords", "Lead", "Bass", "Drums"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        if (std::string(name) == "Drums") t.channel = kPercussionChannel;
        c.tracks.push_back(t);
    }
    auto person = ws::DocumentBridge::attach(*w.svc).take();
    CHECK(person.edit(c, "seed").ok());
    w.base = w.svc->snapshot("main").take();
    for (const auto& [key, kind] : {std::pair{"harmony", TaskKind::Harmony}, std::pair{"melody", TaskKind::Motif}, std::pair{"bass", TaskKind::Bass},
                                    std::pair{"drums", TaskKind::Rhythm}}) {
        PlannedTask t;
        t.key = key;
        t.kind = kind;
        t.region = TaskRegion::wholeSong();
        t.role = std::string(roleForTaskKind(kind));
        CHECK(w.plan.addTask(t).ok());
    }
    return 0;
}

// One note on `track` in each bar from..to; `during` runs inside the work function.
RoleJob job(const std::string& key, const std::string& role, const std::string& track, int from, int to, int pitch, std::function<void()> during = {}) {
    RoleJob j;
    j.key = key;
    j.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    j.role = role;
    j.scope = IngestScope::bars(role, from, to, {track});
    j.mock = true;
    j.work = [track, from, to, pitch, during](const ws::Snapshot&, SharedBudget&) -> Result<Json> {
        if (during) during();
        NotePatch p;
        for (int b = from; b <= to; ++b) p.add.push_back(NoteAdd{track, pitch, (b - 1) * kBar, 960, 90});
        return roleResultDocument("adds notes", {}, p);
    };
    return j;
}

// Three parts that fit together; `during` runs in the last one.
std::vector<RoleJob> threeParts(std::function<void()> during = {}) {
    return {job("harmony", "harmony_specialist", "Chords", 1, 2, 57), job("melody", "melody_specialist", "Lead", 3, 4, 72),
            job("bass", "bass_specialist", "Bass", 5, 6, 40, std::move(during))};
}

Result<BatchReport> run(World& w, const std::vector<RoleJob>& jobs, bool storeEach = false) {
    SharedBudget budget;
    ParallelOptions o;
    o.workers = 1;
    o.storeJobCandidates = storeEach;
    o.allowDeclaredOverlap = true;  // MG-4768: one group below declares the same bars twice on purpose
    return runParallelBatch(*w.svc, ws::processIdGenerator(), w.plan, w.base, jobs, budget, o);
}

// How many candidates the job has in the song as it is stored, read by a service opened anew; -1 when one of them doesn't
// load or isn't the job's: role, track, pitch and number of notes.
int stored(World& w, const RoleJob& j, const std::string& track, int pitch) {
    auto again = ws::WorkspaceService::open(w.store);
    if (!again.ok()) return -1;
    auto found = listCandidates(again.value(), j.task);
    if (!found.ok()) return -1;
    for (const auto& c : found.value()) {
        auto full = loadCandidate(again.value(), c.recordHash);
        if (!full.ok() || full.value().record.provenance.role != j.role || full.value().patch.add.size() != 2) return -1;
        for (const auto& n : full.value().patch.add)
            if (n.track != track || n.pitch != pitch) return -1;
    }
    return static_cast<int>(found.value().size());
}
std::vector<int> storedThree(World& w, const std::vector<RoleJob>& jobs) {
    return {stored(w, jobs[0], "Chords", 57), stored(w, jobs[1], "Lead", 72), stored(w, jobs[2], "Bass", 40)};
}

std::size_t draftsNamed(ws::WorkspaceService& svc, const std::string& stem) {
    std::size_t n = 0;
    for (const auto& b : svc.branches().take()) n += b.name.rfind(stem, 0) == 0 ? 1 : 0;
    return n;
}

// In the cases with a failed write the stored parts are counted before the sentence is read: a red run then shows the loss itself.
int checkDraftWriteFails() {
    {
        World w;
        if (setup(w)) return 1;
        const auto jobs = threeParts();
        w.store.failNextCommitForTest();
        auto r = run(w, jobs);
        CHECK(!r.ok() && r.error().code == "ws.store.io");
        CHECK((storedThree(w, jobs) == std::vector<int>{1, 1, 1}));
        CHECK(endsWith(r.error().message, "; 3 of 3 finished parts were kept as candidates"));
        CHECK(draftsNamed(*w.svc, "parallel/") == 0);
    }
    // One more write fails: the version (even) or the record (odd) of each candidate in turn. The others are kept.
    for (int failing = 0; failing < 6; ++failing) {
        World w;
        if (setup(w)) return 1;
        const auto jobs = threeParts();
        w.store.failNextCommitForTest();
        w.store.failCommitAfterForTest(failing);
        auto r = run(w, jobs);
        CHECK(!r.ok() && r.error().code == "ws.store.io");
        std::vector<int> want{1, 1, 1};
        want[static_cast<std::size_t>(failing / 2)] = 0;
        CHECK(storedThree(w, jobs) == want);
        CHECK(endsWith(r.error().message, "; 2 of 3 finished parts were kept as candidates"));
    }
    // One part: the sentence is in the singular.
    {
        World w;
        if (setup(w)) return 1;
        const std::vector<RoleJob> jobs{job("bass", "bass_specialist", "Bass", 5, 6, 40)};
        w.store.failNextCommitForTest();
        auto r = run(w, jobs);
        CHECK(!r.ok() && stored(w, jobs[0], "Bass", 40) == 1);
        CHECK(endsWith(r.error().message, "; 1 of 1 finished part was kept as a candidate"));
    }
    // An uncertain write: the draft is there although the store reported a failure. The parts are kept too.
    {
        World w;
        if (setup(w)) return 1;
        const auto jobs = threeParts();
        w.store.reportNextCommitFailedForTest();
        auto r = run(w, jobs);
        CHECK(!r.ok() && r.error().code == "ws.store.io");
        CHECK(draftsNamed(*w.svc, "parallel/") == 1);
        CHECK((storedThree(w, jobs) == std::vector<int>{1, 1, 1}));
    }
    // Every part was stored before (two writes each), then the draft fails: none is stored twice.
    {
        World w;
        if (setup(w)) return 1;
        const auto jobs = threeParts();
        w.store.failCommitAfterForTest(6);
        auto r = run(w, jobs, true);
        CHECK(!r.ok() && r.error().code == "ws.store.io");
        CHECK((storedThree(w, jobs) == std::vector<int>{1, 1, 1}));
        CHECK(endsWith(r.error().message, "; 3 of 3 finished parts were kept as candidates"));
        CHECK(draftsNamed(*w.svc, "candidate/") == 3);
    }
    return 0;
}

int checkNothingFinished() {
    World w;
    if (setup(w)) return 1;
    // A failed part and one whose answer isn't accepted: there is nothing to keep and nothing is written.
    RoleJob failed = job("melody", "melody_specialist", "Lead", 3, 4, 72);
    failed.work = [](const ws::Snapshot&, SharedBudget&) -> Result<Json> { return Error{"made.up", "FAKE failure"}; };
    RoleJob outside = job("bass", "bass_specialist", "Drums", 5, 6, 40);
    outside.scope = IngestScope::bars("bass_specialist", 5, 6, {"Bass"});
    const std::size_t before = w.store.publishedCommitsForTest();
    auto r = run(w, {failed, outside});
    CHECK(r.ok() && r.value().jobs[0].outcome == JobOutcome::Failed && r.value().jobs[1].outcome == JobOutcome::Quarantined);
    CHECK(w.store.publishedCommitsForTest() == before);
    // A group refused before any work has no sentence about parts.
    auto twice = run(w, {failed, failed});
    CHECK(!twice.ok() && twice.error().code == "orch.parallel.duplicate" && twice.error().message.find("finished part") == std::string::npos);
    return 0;
}

int checkDraftUnreadable() {
    World w;
    if (setup(w)) return 1;
    const std::string wanted = w.svc->snapshot("gone").error().code;
    w.base.branch.name = "gone";
    const auto jobs = threeParts();
    auto r = run(w, jobs);
    CHECK(!r.ok() && r.error().code == wanted);
    CHECK((storedThree(w, jobs) == std::vector<int>{1, 1, 1}));
    CHECK(endsWith(r.error().message, "; 3 of 3 finished parts were kept as candidates"));
    return 0;
}

int checkHeldBackWriteFails() {
    // The third part overlaps the first, so its candidate is the group's first write. A fourth part stands behind it.
    for (const bool again : {false, true}) {
        World w;
        if (setup(w)) return 1;
        const std::vector<RoleJob> jobs{job("harmony", "harmony_specialist", "Chords", 1, 2, 57), job("bass", "bass_specialist", "Bass", 5, 6, 40),
                                        job("melody", "melody_specialist", "Chords", 1, 2, 72), job("drums", "rhythm_specialist", "Drums", 7, 8, 36)};
        w.store.failNextCommitForTest();
        if (again) w.store.failCommitAfterForTest(4);  // its second try fails as well
        auto r = run(w, jobs);
        CHECK(!r.ok() && r.error().code == "ws.store.io");
        CHECK(stored(w, jobs[0], "Chords", 57) == 1 && stored(w, jobs[1], "Bass", 40) == 1);
        CHECK(stored(w, jobs[2], "Chords", 72) == (again ? 0 : 1) && stored(w, jobs[3], "Drums", 36) == 1);
        CHECK(endsWith(r.error().message, again ? "; 3 of 4 finished parts were kept as candidates" : "; 4 of 4 finished parts were kept as candidates"));
    }
    return 0;
}

int checkEveryWriteRefused() {
    World w;
    if (setup(w)) return 1;
    const auto jobs = threeParts([&w] { w.store.setReadOnly(true); });
    auto r = run(w, jobs);
    CHECK(!r.ok() && r.error().code == "ws.service.read_only");
    w.store.setReadOnly(false);
    CHECK((storedThree(w, jobs) == std::vector<int>{0, 0, 0}));
    CHECK(endsWith(r.error().message, "; 0 of 3 finished parts were kept as candidates"));
    return 0;
}

// The person edits main in a window of their own while the last part is written.
std::function<void()> personMovesMain(World& w, std::string& movedTo, int failAfter = -1) {
    return [&w, &movedTo, failAfter] {
        auto window = ws::WorkspaceService::open(w.store).take();
        auto bridge = ws::DocumentBridge::attach(window).take();
        Composition c = bridge.score();
        c.tracks[3].notes.push_back(Note{});
        Note& n = c.tracks[3].notes.back();
        n.id = c.allocateId();
        n.pitch = 38;
        n.start = 0;
        n.duration = 240;
        n.velocity = 80;
        if (auto e = bridge.edit(c, "the person's edit during the group"); e.ok()) movedTo = window.snapshot("main").take().token.str();
        if (failAfter >= 0) w.store.failCommitAfterForTest(failAfter);
    };
}

int checkDraftMoved() {
    {
        World w;
        if (setup(w)) return 1;
        std::string movedTo;
        const auto jobs = threeParts(personMovesMain(w, movedTo));
        auto r = run(w, jobs);
        CHECK(!movedTo.empty());
        CHECK(r.ok() && r.value().baseMoved && !r.value().mergedBranch && !r.value().mergedHash);
        CHECK(w.svc->snapshot("main").take().token.str() == movedTo);
        CHECK(draftsNamed(*w.svc, "parallel/") == 0);
        CHECK(r.value().jobs.size() == 3);
        for (const auto& j : r.value().jobs) {
            CHECK(j.outcome == JobOutcome::Merged && j.candidateRecordHash);
            CHECK(loadCandidate(*w.svc, *j.candidateRecordHash).ok());
        }
        CHECK((storedThree(w, jobs) == std::vector<int>{1, 1, 1}));
        // The same group on the same old version with every part stored at once: the digest is the same.
        const auto stores = threeParts();
        auto each = run(w, stores, true);
        CHECK(each.ok() && each.value().baseMoved && each.value().digest() == r.value().digest());
        CHECK((storedThree(w, stores) == std::vector<int>{1, 1, 1}));
    }
    // One of the parts can't be stored after the move: the group ends with that error and says what was kept.
    {
        World w;
        if (setup(w)) return 1;
        std::string movedTo;
        const auto jobs = threeParts(personMovesMain(w, movedTo, 0));
        auto r = run(w, jobs);
        CHECK(!movedTo.empty() && !r.ok() && r.error().code == "ws.store.io");
        CHECK((storedThree(w, jobs) == std::vector<int>{0, 1, 1}));
        CHECK(endsWith(r.error().message, "; 2 of 3 finished parts were kept as candidates"));
    }
    return 0;
}

// The draft moved, and the time limit was reached before the last part started: the finished parts are kept, the last one keeps its
// own reason and isn't counted as finished. Then the same with a failed write.
int checkDraftMovedAndTimeUp() {
    for (const bool writeFails : {false, true}) {
        World w;
        if (setup(w)) return 1;
        std::string movedTo;
        std::vector<RoleJob> jobs{job("harmony", "harmony_specialist", "Chords", 1, 2, 57),
                                  job("melody", "melody_specialist", "Lead", 3, 4, 72, personMovesMain(w, movedTo, writeFails ? 0 : -1)),
                                  job("bass", "bass_specialist", "Bass", 5, 6, 40)};
        jobs[2].work = [](const ws::Snapshot&, SharedBudget&) -> Result<Json> { return Error{"orch.parallel.budget_time", "the time limit was reached"}; };
        auto r = run(w, jobs);
        CHECK(!movedTo.empty() && r.ok() == !writeFails);
        CHECK((storedThree(w, jobs) == std::vector<int>{writeFails ? 0 : 1, 1, 0}));
        CHECK(w.svc->snapshot("main").take().token.str() == movedTo && draftsNamed(*w.svc, "parallel/") == 0);
        if (writeFails) {
            CHECK(r.error().code == "ws.store.io");
            CHECK(endsWith(r.error().message, "; 1 of 2 finished parts were kept as candidates"));
            continue;
        }
        CHECK(r.value().baseMoved && r.value().jobs.size() == 3);
        CHECK(r.value().jobs[0].candidateRecordHash && r.value().jobs[1].candidateRecordHash && !r.value().jobs[2].candidateRecordHash);
        CHECK(r.value().jobs[2].outcome == JobOutcome::BudgetExhausted && r.value().jobs[2].errorCode == "orch.parallel.budget_time");
    }
    return 0;
}

// ---------------- compose ----------------

gen::ComposeRequest shortSong() {
    gen::ComposeRequest q;
    q.title = "Short study";
    q.preset = "progressive_trance";
    q.form = "A:8,B:8";
    q.seed = 11;
    return q;
}

struct Planned {
    std::vector<StudyWindow> windows;  // those with notes to write
    std::size_t groups = 0;            // groups of parts that are written together and hold notes
    bool ok = false;
};
bool inGroup(const StudyWindow& w, std::initializer_list<TaskKind> kinds, int parity) {
    return w.index % 2 == parity && std::find(kinds.begin(), kinds.end(), w.kind) != kinds.end();
}
Planned plannedParts() {
    Planned p;
    auto made = gen::composeSong(shortSong());
    if (!made.ok()) return p;
    const Composition reference = std::move(made).take();
    std::set<std::string> groups;
    for (const auto& w : studyWindows(reference)) {
        if (windowPatch(reference, w).add.empty()) continue;
        p.windows.push_back(w);
        const std::string half = std::to_string(w.index % 2);
        switch (w.kind) {
            case TaskKind::Harmony: groups.insert(half + "harmony " + w.track); break;
            case TaskKind::Motif: groups.insert(half + "lead"); break;
            case TaskKind::Bass:
            case TaskKind::Rhythm: groups.insert(half + "rhythm"); break;
            default: groups.insert(half + "rest"); break;
        }
    }
    p.groups = groups.size();
    p.ok = true;
    return p;
}

// The newest draft of a group: the one whose head is the newest version.
std::string newestDraft(ws::WorkspaceService& svc) {
    std::string name;
    std::uint64_t newest = 0;
    for (const auto& b : svc.branches().take()) {
        if (b.name.rfind("parallel/", 0) != 0 || !b.head) continue;
        const auto at = svc.snapshotAt(b.head->str());
        if (at.ok() && at.value().revision.sequence > newest) {
            newest = at.value().revision.sequence;
            name = b.name;
        }
    }
    return name;
}

// Counts requests; every one of them is a fault in this test.
class CountingStandIn final : public ai::ModelProvider {
public:
    explicit CountingStandIn(std::atomic<int>& sent) : sent_(sent) {}
    std::string name() const override { return "counting-stand-in"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        c.requiresConsent = false;
        c.requiresCredential = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sent_;
        return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::LimitExceeded, "made.up", "FAKE failure"));
    }

private:
    std::atomic<int>& sent_;
};

// The person edits the newest draft: one note's loudness. Empty when it didn't work.
struct DraftEdit {
    std::string branch, hash;
};
DraftEdit editNewestDraft(ws::WorkspaceService& svc) {
    DraftEdit done{newestDraft(svc), {}};
    auto bridge = ws::DocumentBridge::attach(svc, done.branch);
    if (!bridge.ok()) return done;
    Composition c = bridge.value().score();
    for (auto& t : c.tracks)
        if (!t.notes.empty()) {
            t.notes.front().velocity = t.notes.front().velocity == 33 ? 34 : 33;
            break;
        }
    if (bridge.value().edit(c, "the person's edit during the compose").ok()) done.hash = svc.snapshot(done.branch).take().revision.envelopeHash;
    return done;
}

int checkComposeMoved() {
    const Planned planned = plannedParts();
    CHECK(planned.ok);
    std::size_t movedWindows = 0, written = 0, later = 0;
    for (const auto& w : planned.windows) {
        if (inGroup(w, {TaskKind::Bass, TaskKind::Rhythm}, 0)) ++movedWindows;
        else if (w.kind == TaskKind::Harmony || w.kind == TaskKind::Motif) ++written;
        else ++later;
    }
    CHECK(movedWindows > 0 && written > 0 && later > 0);
    CHECK(std::any_of(planned.windows.begin(), planned.windows.end(), [](const StudyWindow& w) { return w.kind == TaskKind::Orchestration; }));

    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    std::atomic<int> sent{0};
    std::string edited, editedHash;
    std::vector<std::string> stagesSeen;
    FullSongOptions o;
    o.request = shortSong();
    o.critiqueRounds = 1;
    o.variant = WorkflowVariant::PlanOnly;
    o.providers = [&sent] { return std::make_unique<CountingStandIn>(sent); };
    o.providerWindows = [](const StudyWindow& w) { return w.kind == TaskKind::Orchestration; };
    o.onStage = [&](const StageProgress& p) {
        if (stagesSeen.empty() || stagesSeen.back() != p.name) stagesSeen.push_back(p.name);
        if (p.name != "rhythm" || !edited.empty()) return;
        const DraftEdit done = editNewestDraft(svc);
        edited = done.branch;
        editedHash = done.hash;
    };
    auto r = runFullSongWorkflow(svc, o);
    CHECK(!editedHash.empty());
    if (!r.ok()) std::fprintf(stderr, "the compose with a moved draft ended with %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok());
    const FullSongReport& rep = r.value();
    CHECK(sent == 0);
    CHECK(songOutcome(rep) == SongOutcome::Incomplete && !rep.stop);
    // The named draft is the newest version of the edited one, with the person's edit in it.
    CHECK(rep.finalBranch == edited && rep.finalHash == editedHash);
    CHECK(svc.snapshot(edited).take().revision.envelopeHash == editedHash);
    CHECK(rep.roundsRun == 0 && draftsNamed(svc, "candidate/") == movedWindows);
    for (const auto& s : rep.stages) {
        CHECK(s.name != "review" && s.name != "orchestration");
        if (s.name == "rhythm") CHECK(s.merged == 0 && s.conflicts == movedWindows);
    }
    CHECK(std::find(stagesSeen.begin(), stagesSeen.end(), "orchestration") == stagesSeen.end());

    std::size_t movedFound = 0, notAsked = 0, writtenFound = 0;
    for (const auto& m : rep.missing) {
        if (m.reason == "draft_moved") {
            ++movedFound;
            CHECK(m.code == kMovedCode);
            CHECK(std::any_of(planned.windows.begin(), planned.windows.end(),
                              [&m](const StudyWindow& w) { return w.key == m.key && inGroup(w, {TaskKind::Bass, TaskKind::Rhythm}, 0); }));
        } else {
            CHECK(m.reason == "not_asked");
            ++notAsked;
        }
    }
    for (const auto& s : rep.sections) writtenFound += s.written;
    CHECK(movedFound == movedWindows && notAsked == later && writtenFound == written);
    CHECK(writtenFound + rep.missing.size() == planned.windows.size() && rep.leftEmpty.empty());

    const auto lines = missingPartLines(rep);
    for (const auto& w : planned.windows)
        if (inGroup(w, {TaskKind::Bass, TaskKind::Rhythm}, 0)) {
            const std::string line = w.track + ", bars " + std::to_string(w.fromBar) + "-" + std::to_string(w.toBar) + ": " + kMovedWords + " (" + kMovedCode + ")";
            CHECK(std::find(lines.begin(), lines.end(), line) != lines.end());
        }
    const Json j = rep.toJson();
    CHECK(j["outcome"].asString() == "incomplete" && j.contains("complete") && !j["complete"].asBool(true));
    CHECK(j.contains("stopped_at") && j["stopped_at"].isNull());
    std::size_t movedJson = 0;
    for (const auto& m : j["missing_parts"].asArray())
        if (m["reason"].asString() == "draft_moved") {
            ++movedJson;
            CHECK(m["code"].asString() == kMovedCode && !m["paused"].asBool(true));
        }
    CHECK(movedJson == movedWindows);
    return 0;
}

// The person edits the draft when the stage "rhythm" starts, and the time limit is reached after the first part with notes of that
// stage's first group. That part is kept and named with its own reason, the rest of the group is named as out of time.
int checkComposeMovedAndTimeUp() {
    auto made = gen::composeSong(shortSong());
    CHECK(made.ok());
    const Composition reference = std::move(made).take();
    std::optional<StudyWindow> finished;     // the first part of the group that has notes
    std::vector<StudyWindow> outOfTime;      // every part behind it, also one without notes: it wasn't started
    int startedParts = 0;                    // of the group, up to and with `finished`
    std::size_t written = 0, later = 0;
    for (const auto& w : studyWindows(reference)) {
        const bool notes = !windowPatch(reference, w).add.empty();
        if (inGroup(w, {TaskKind::Bass, TaskKind::Rhythm}, 0)) {
            if (finished) {
                outOfTime.push_back(w);
                continue;
            }
            ++startedParts;
            if (notes) finished = w;
        } else if (notes) {
            ++(w.kind == TaskKind::Harmony || w.kind == TaskKind::Motif ? written : later);
        }
    }
    CHECK(finished && !outOfTime.empty() && written > 0 && later > 0);

    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    std::atomic<int> sent{0};
    DraftEdit edit;
    int readings = 0;  // of the clock since the edit: each part of the group reads it once before it starts
    FullSongOptions o;
    o.request = shortSong();
    o.critiqueRounds = 1;
    o.workers = 1;  // the parts run in order
    o.variant = WorkflowVariant::PlanOnly;
    o.providers = [&sent] { return std::make_unique<CountingStandIn>(sent); };
    o.providerWindows = [](const StudyWindow& w) { return w.kind == TaskKind::Orchestration; };
    o.budget.maxWallMs = 1000;
    o.clock = [&]() -> std::int64_t { return !edit.hash.empty() && ++readings > startedParts ? 5000 : 0; };
    o.onStage = [&](const StageProgress& p) {
        if (p.name == "rhythm" && edit.branch.empty()) edit = editNewestDraft(svc);
    };
    auto r = runFullSongWorkflow(svc, o);
    CHECK(!edit.hash.empty());
    if (!r.ok()) std::fprintf(stderr, "the compose with a moved draft and a time limit ended with %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok());
    const FullSongReport& rep = r.value();

    // Nothing is lost: the person's edit is in the named draft, and the finished part with all its notes is a candidate.
    CHECK(rep.finalBranch == edit.branch && rep.finalHash == edit.hash);
    std::size_t candidates = 0, notesKept = 0;
    for (const auto& b : svc.branches().take()) {
        if (b.name.rfind("candidate/", 0) != 0) continue;
        ++candidates;
        const Composition kept = svc.snapshot(b.name).take().envelope.score;
        for (const auto& t : kept.tracks)
            if (t.name == finished->track) notesKept += t.notes.size();
    }
    CHECK(candidates == 1 && notesKept == windowPatch(reference, *finished).add.size());

    // Both are said, each for its own bar ranges.
    CHECK(songOutcome(rep) == SongOutcome::Incomplete && !rep.stop);
    std::size_t moved = 0, timed = 0, notAsked = 0, writtenFound = 0;
    for (const auto& m : rep.missing) {
        if (m.reason == "draft_moved") {
            ++moved;
            CHECK(m.key == finished->key && m.code == kMovedCode);
        } else if (m.reason == missing::kBudget) {
            ++timed;
            CHECK(m.code == "orch.parallel.budget_time");
            CHECK(std::any_of(outOfTime.begin(), outOfTime.end(), [&m](const StudyWindow& w) { return w.key == m.key; }));
        } else {
            CHECK(m.reason == missing::kNotAsked);
            ++notAsked;
        }
    }
    for (const auto& s : rep.sections) writtenFound += s.written;
    CHECK(moved == 1 && timed == outOfTime.size() && notAsked == later && writtenFound == written);
    const auto lines = missingPartLines(rep);
    const std::string line = finished->track + ", bars " + std::to_string(finished->fromBar) + "-" + std::to_string(finished->toBar) + ": " + kMovedWords + " (" +
                             kMovedCode + ")";
    CHECK(std::find(lines.begin(), lines.end(), line) != lines.end());
    CHECK(std::any_of(lines.begin(), lines.end(), [](const std::string& l) { return endsWith(l, ": the budget is used up (orch.parallel.budget_time)"); }));
    CHECK(rep.timeStop && rep.timeStop->remaining.size() == outOfTime.size());
    CHECK(std::none_of(rep.timeStop->remaining.begin(), rep.timeStop->remaining.end(), [&](const RemainingWindow& x) { return x.key == finished->key; }));

    // No review and no further request.
    CHECK(rep.roundsRun == 0 && rep.critiqueStop == kTimeStopCritique && sent == 0);
    for (const auto& s : rep.stages) CHECK(s.name != "review" && s.name != "orchestration");
    return 0;
}

int checkComposeUnchanged() {
    const Planned planned = plannedParts();
    CHECK(planned.ok);
    std::string hash, report;
    for (int turn = 0; turn < 2; ++turn) {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "song").take();
        FullSongOptions o;
        o.request = shortSong();
        o.critiqueRounds = 0;  // a review writes drafts of its own
        auto r = runFullSongWorkflow(svc, o);
        CHECK(r.ok() && songOutcome(r.value()) == SongOutcome::Complete);
        std::size_t heldBack = 0;
        for (const auto& s : r.value().stages) heldBack += s.conflicts;
        CHECK(draftsNamed(svc, "candidate/") == heldBack);
        CHECK(draftsNamed(svc, "parallel/") == planned.groups && draftsNamed(svc, "song/plan") == 1);
        Json j = r.value().toJson();
        j["final"]["revision"] = "";  // a new id in every run
        if (turn == 0) {
            hash = r.value().finalHash;
            report = j.dump();
        }
        CHECK(r.value().finalHash == hash && j.dump() == report);
    }
    // For the comparison with another build of the program (SC-003). Not fixed here: the report holds computed numbers that may
    // differ on another platform. The report is hashed without its version id.
    std::printf("the compose without a fault: final hash %s, report sha256 %s\n", hash.c_str(), sha256Hex(report).c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(results_kept_check, int argc, char** argv) {
    const std::string_view part = argc > 1 ? argv[1] : "";
    if (part == "batch") {
        // Every case runs, so one red case doesn't hide another.
        const int red = checkDraftWriteFails() + checkNothingFinished() + checkDraftUnreadable() + checkHeldBackWriteFails() + checkEveryWriteRefused() +
                        checkDraftMoved() + checkDraftMovedAndTimeUp();
        if (red) return 1;
        std::printf("results_kept_check batch: OK\n");
        return 0;
    }
    if (part == "compose") {
        const int red = checkComposeMoved() + checkComposeMovedAndTimeUp() + checkComposeUnchanged();
        if (red) return 1;
        std::printf("results_kept_check compose: OK\n");
        return 0;
    }
    std::fprintf(stderr, "usage: results_kept_check batch|compose\n");
    return 2;
}
