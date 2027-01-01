// MG-4378: in a song whose notes an AI wrote, the answer of an AI step that the person started is stored as a proposal on a
// draft line of its own; the song itself stays as it is until the person approves. Everything else that changes AI notes is
// refused as before (MG-3573), and an answer that the song refuses is kept and counts as answered (MG-4131).
// Contract: specs/4378-mg-4378-paid-new-song-has-a-place-to-be-stored/contracts/proposal-line.md. Offline: scripted MOCK answers.
#include "mg_test_main.h"

#include <cstdio>

#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "tuned_answer_fixture.h"

using namespace tuned;
namespace cp = mg::ws::chartproj;

namespace {

constexpr const char* kWriter = "claude-test-writer";
const std::string kProtected = cp::kProtectedCode;
constexpr const char* kPlan =
    "MGL 1\nCOMPOSITION \"Another\"\nKEY D_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 8 BARS { TYPE VERSE; HARMONY loop }\n"
    "HARMONY loop { Dm | Bb | F | C }\nTRACK LOW { ENGINE bass_walking; ROLE BASS; REGISTER D1..A2; PROGRAM 33 }\n";

// The fixture's song as an imported MG Chart leaves it: a writer, a text, and notes that name their chart line.
Composition aiSong() {
    Composition c = songWithGuitar();
    c.metadata[cp::kWriterKey] = kWriter;
    c.metadata[cp::kSourceKey] = "SONG \"Modes\"\n";
    c.metadata[cp::kSourceShaKey] = sha256Hex(c.metadata[cp::kSourceKey]);
    for (auto& t : c.tracks)
        for (auto& n : t.notes) n.motifId = "chart:7@" + std::to_string(n.id);
    return c;
}

template <class R>
std::string codeOf(const R& r) { return r.ok() ? std::string("ok") : r.error().code; }

std::string mainHash(World& w) { return w.song->snapshot("main").value().token.contentHash; }
std::size_t lines(World& w) { return w.song->branches().value().size(); }
std::size_t records(World& w) { return w.store.read().value()->events(1'000'000).value().size(); }

// The song with one AI note of the guitar in bar 5 played lower.
ws::RevisionEnvelope lower(const ws::Snapshot& at, int pitch) {
    Composition c = at.envelope.score;
    c.tracks[1].notes[4].pitch = pitch;
    return ws::envelopeWithScore(at.envelope, c, "lower").take();
}
ws::PersonsStep stepOf(const std::string& id) { return ws::PersonsStep{ws::Actor::user(), id}; }

Result<ws::SavedCandidate> propose(World& w, int pitch, const std::optional<ws::PersonsStep>& step) {
    const ws::Snapshot head = w.song->snapshot("main").take();
    return ws::saveCandidate(*w.song, head, "session/p1", lower(head, pitch), "bass_specialist", "lower", {}, std::nullopt, step);
}

// The answer as the model sends it: the AI's note of bar 5 goes, a lower one comes.
Json lowerAnswer(const World& w, int pitch) {
    NotePatch p = guitarNote(pitch, 4 * kModeBar);
    p.remove = {w.base.tracks[1].notes[4].id};
    return answer(p);
}

std::string proposalOfAStep() {
    World w(aiSong());
    const std::string before = mainHash(w);
    auto saved = propose(w, 45, stepOf("session-1"));
    T_CHECK(saved.ok());
    const auto line = w.song->snapshot(saved.value().branch).take();
    T_CHECK(line.branch.kind == ws::BranchKind::Draft && line.envelope.score.tracks[1].notes[4].pitch == 45);
    T_CHECK(line.revision.author == "agent:bass_specialist");
    T_CHECK(mainHash(w) == before);
    // A second proposal of the same step has a line of its own.
    auto second = propose(w, 43, stepOf("session-1"));
    T_CHECK(second.ok() && second.value().branch != saved.value().branch);
    T_CHECK(w.song->snapshot(saved.value().branch).value().token.contentHash == saved.value().hash);
    // Approve and Undo by the person.
    auto person = ws::DocumentBridge::attach(*w.song).take();
    T_CHECK(ws::acceptStoredCandidate(person, saved.value().revision, saved.value().hash, person.token(), "approve").ok());
    T_CHECK(mainHash(w) == saved.value().hash);
    T_CHECK(person.undo().ok() && mainHash(w) == before);
    return {};
}

std::string refusedStepLeavesNothing() {
    Composition locked = aiSong();
    locked.tracks[1].notes[4].locked = true;
    World w(locked);
    const std::string before = mainHash(w);
    const std::size_t lineCount = lines(w), recordCount = records(w);
    T_CHECK(codeOf(propose(w, 45, stepOf("session-1"))) == "ws.service.locked");
    // Only the person in an interactive program has a step; a mark needs an id.
    World o(aiSong());
    const std::size_t oLines = lines(o), oRecords = records(o);
    ws::Actor script = ws::Actor::user(), import = ws::Actor::user();
    script.nonInteractive = true;
    import.fileImport = true;
    for (const ws::Actor& who : {script, import, ws::Actor::cli(), ws::Actor::agent("bass_specialist"), ws::Actor::system()})
        T_CHECK(codeOf(propose(o, 45, ws::PersonsStep{who, "session-1"})) == "ws.service.not_permitted");
    T_CHECK(codeOf(propose(o, 45, stepOf(""))) == "ws.service.own_run");
    T_CHECK(codeOf(propose(o, 45, stepOf(std::string(65, 's')))) == "ws.service.own_run");
    T_CHECK(codeOf(propose(o, 45, stepOf("a\nb"))) == "ws.service.own_run");
    // A store that fails keeps neither the line nor the version.
    o.store.failNextCommitForTest();
    T_CHECK(codeOf(propose(o, 45, stepOf("session-1"))).rfind("ws.store.", 0) == 0);
    T_CHECK(lines(o) == oLines && records(o) == oRecords);
    T_CHECK(lines(w) == lineCount && records(w) == recordCount && mainHash(w) == before);
    return {};
}

ws::ChangeRequest patchOn(World& w, const std::string& line, int pitch, std::optional<std::string> run) {
    const auto at = w.song->snapshot(line).take();
    ws::ChangeRequest r;
    r.branch = line;
    r.baseToken = at.token.str();
    r.proposed = lower(at, pitch);
    r.kind = ws::ChangeKind::AgentPatch;
    r.reason = "again";
    r.ownRun = std::move(run);
    return r;
}

std::string ruleHoldsElsewhere() {
    World w(aiSong());
    const std::string before = mainHash(w);
    const ws::Actor agent = ws::Actor::agent("bass_specialist");
    const std::size_t none = lines(w);
    // Without a step (the MCP server, a command, an agent of its own): refused, and no line is left behind.
    T_CHECK(codeOf(propose(w, 45, std::nullopt)) == kProtected);
    T_CHECK(lines(w) == none);
    // The proposal's own line gives way once.
    const auto saved = propose(w, 45, stepOf("session-1")).take();
    T_CHECK(codeOf(w.song->commit(patchOn(w, saved.branch, 43, "session-1"), agent)) == kProtected);
    T_CHECK(codeOf(w.song->commit(patchOn(w, saved.branch, 43, std::nullopt), agent)) == kProtected);
    // Lines made in another way: the claim of a step is worth nothing on them, also under the name of a proposal.
    T_CHECK(w.song->createBranch("session/p1-9", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    T_CHECK(w.song->createBranch("by-agent", ws::BranchKind::Draft, "main", agent).ok());
    T_CHECK(w.song->createBranch("by-command", ws::BranchKind::Draft, "main", ws::Actor::cli()).ok());
    for (const char* line : {"session/p1-9", "by-agent", "by-command"})
        for (const char* run : {"session-1", "session/p1", "session/p1-9"})
            T_CHECK(codeOf(w.song->commit(patchOn(w, line, 43, std::string(run)), agent)) == kProtected);
    // The main line: never by an agent, never by a command.
    T_CHECK(codeOf(w.song->commit(patchOn(w, "main", 43, "session-1"), agent)) == "ws.service.not_permitted");
    auto script = patchOn(w, "main", 43, std::nullopt);
    script.kind = ws::ChangeKind::ManualEdit;
    T_CHECK(codeOf(w.song->commit(script, ws::Actor::cli())) == kProtected);
    T_CHECK(mainHash(w) == before);
    return {};
}

std::string leftoverLineStays() {
    // An empty line that an older program left behind has the name of the proposal: a new line is made and the old one stays.
    World w(aiSong());
    const auto head = w.song->snapshot("main").take();
    const std::string old = "session/p1-" + std::to_string(head.revision.sequence);
    T_CHECK(w.song->createBranch(old, ws::BranchKind::Draft, "main", ws::Actor::agent("bass_specialist")).ok());
    auto saved = propose(w, 45, stepOf("session-1"));
    T_CHECK(saved.ok() && saved.value().branch != old);
    T_CHECK(w.song->snapshot(old).value().revision.id == head.revision.id);
    return {};
}

std::string actionsOfThePerson() {
    for (const auto kind : {ContextActionKind::Regenerate, ContextActionKind::Revise, ContextActionKind::Vary}) {
        World w(aiSong());
        const std::string before = mainHash(w);
        const int count = kind == ContextActionKind::Vary ? 3 : 1;
        auto r = w.request(kind, count);
        r.person = ws::Actor::user();
        std::vector<Json> answers;
        for (int i = 0; i < count; ++i) answers.push_back(lowerAnswer(w, 45 + i));
        int sent = 0;
        auto v = w.act(r, scripted(sent, answers));
        T_CHECK(v.ok() && sent == count);
        T_CHECK(v.value().state == ContextActionState::Stored && static_cast<int>(v.value().candidates.size()) == count);
        T_CHECK(v.value().refused == 0 && w.patchesWaiting() == static_cast<std::size_t>(count));
        T_CHECK(mainHash(w) == before);
        // The record of the request stays as it was: the person isn't written into it.
        for (const auto& e : w.store.read().value()->events(1'000'000).value())
            if (e.kind == kContextActionEvent) T_CHECK(!Json::parse(e.payload).value()["request"].contains("person"));
    }
    // The offline engine in place of a model.
    for (const auto kind : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) {
        World w(aiSong());
        const std::string before = mainHash(w);
        auto r = w.request(kind, kind == ContextActionKind::Vary ? 3 : 1);
        r.route = ContextRoute::Offline;
        r.providerProfile = "offline";
        r.model.clear();
        r.mock = false;
        if (kind == ContextActionKind::Revise) r.edit = NativeCorrection{NativeCorrectionKind::Transpose, 2};
        auto program = w.act(r, {});  // no person: refused in words, nothing kept as an AI's answer
        T_CHECK(program.ok() && program.value().state == ContextActionState::Refused && program.value().code == kProtected);
        T_CHECK(has(program.value().stateText(), "AI-written") && refusedAnswers(w.store).value().answers.empty());
        r.person = ws::Actor::user();
        auto v = w.act(r, {});
        T_CHECK(v.ok() && v.value().state == ContextActionState::Stored && !v.value().candidates.empty());
        T_CHECK(mainHash(w) == before);
    }
    return {};
}

std::string refusedActionIsKept() {
    // A program started the action: the song refuses each answer. It was paid for, so it is kept and said, and the next goes on.
    World w(aiSong());
    int sent = 0;
    auto v = w.act(w.request(ContextActionKind::Vary, 2), scripted(sent, {lowerAnswer(w, 45), lowerAnswer(w, 46)}));
    T_CHECK(v.ok() && sent == 1);  // the second alternative would meet the same refusal, so it isn't paid for
    T_CHECK(v.value().state == ContextActionState::Refused && v.value().code == kProtected && v.value().requests == 1);
    T_CHECK(v.value().refused == 1 && v.value().refusedWithNotes == 1 && v.value().unstored == 0 && v.value().notRequested == 1);
    T_CHECK(has(v.value().stateText(), "AI-written") && has(v.value().stateText(), "The answer is kept"));
    T_CHECK(has(v.value().stateText(), "1 more alternative was not requested, because the song refused an answer."));
    const auto kept = refusedAnswers(w.store).take();
    T_CHECK(kept.answers.size() == 1 && kept.answers[0].code == kProtected && kept.answers[0].notes);
    T_CHECK(kept.answers[0].model == "mock-model-served" && has(kept.answers[0].title, "Vary"));
    T_CHECK(w.patchesWaiting() == 0 && lines(w) == 1);
    return {};
}

// The song takes the first answer, which only adds a note, and refuses the second: the last two are not requested, both answers stay.
std::string refusedAtTheSecond() {
    World w(aiSong());
    const std::string before = mainHash(w);
    int sent = 0;
    const Json adds = answer(guitarNote(45, 4 * kModeBar + kModeBar / 2));
    auto v = w.act(w.request(ContextActionKind::Vary, 4), scripted(sent, {adds, lowerAnswer(w, 45), lowerAnswer(w, 46), lowerAnswer(w, 47)}));
    T_CHECK(v.ok() && sent == 2);
    T_CHECK(v.value().state == ContextActionState::Stored && v.value().candidates.size() == 1 && w.patchesWaiting() == 1);
    T_CHECK(v.value().requests == 2 && v.value().refused == 1 && v.value().notRequested == 2 && v.value().unstored == 0);
    T_CHECK(has(v.value().stateText(), "AI-written") && has(v.value().stateText(), "2 more alternatives were not requested, because the song refused an answer."));
    T_CHECK(refusedAnswers(w.store).value().answers.size() == 1 && mainHash(w) == before);
    // An answer that breaks a rule of the request is that answer's own fault: the next alternative is still asked for.
    World o(aiSong());
    int all = 0;
    Json bad = Json::object();
    bad["schema"] = Json("nothing");
    auto r = o.request(ContextActionKind::Vary, 2);
    r.person = ws::Actor::user();
    auto u = o.act(r, scripted(all, {bad, lowerAnswer(o, 45)}));
    T_CHECK(u.ok() && all == 2 && u.value().candidates.size() == 1 && u.value().refused == 1 && u.value().notRequested == 0);
    T_CHECK(!has(u.value().stateText(), "not requested"));
    return {};
}

// The song can't be written when two answers arrive; they are stored later, without a new request: the person's as proposals, a
// program's as refused answers.
std::string lateAnswers() {
    for (const bool byPerson : {true, false}) {
        World w(aiSong());
        const std::string before = mainHash(w);
        auto r = w.request(ContextActionKind::Vary, 2);
        if (byPerson) r.person = ws::Actor::user();
        auto p = w.actions->preview("main", r, true);
        T_CHECK(p.ok());
        int sent = 0;
        std::optional<UnfinishedAction> late;
        const auto seam = [&](const ContextProviderCall& call) -> Result<ContextProviderReply> {
            w.store.failNextCommitForTest();
            ContextProviderReply reply;
            for (const int pitch : {45, 46}) {  // both are there already, so the second is handed over as well
                ++sent;
                if (auto st = call.onAnswer(lowerAnswer(w, pitch), "mock-model-served"); !st.ok())
                    reply.failure = ContextProviderFailure{st.error().code, st.error().message};
            }
            reply.requests = 2;
            return reply;
        };
        T_CHECK(codeOf(w.actions->create("main", r, p.value().digest, TaskActor::user(), seam, &late)) == "ctx.answer_unstored");
        T_CHECK(late && late->unstored.size() == 2 && w.patchesWaiting() == 0);
        T_CHECK(w.actions->storeUnstored(*late).ok() && late->unstored.empty() && sent == 2);
        const auto view = w.actions->load(late->id);
        T_CHECK(view.ok() && view.value().state == (byPerson ? ContextActionState::Stored : ContextActionState::Refused));
        T_CHECK(w.patchesWaiting() == (byPerson ? 2u : 0u) && refusedAnswers(w.store).value().answers.size() == (byPerson ? 0u : 2u));
        for (const auto& a : refusedAnswers(w.store).value().answers) T_CHECK(a.code == kProtected && a.notes && has(a.title, "Vary"));
        T_CHECK(mainHash(w) == before);
    }
    return {};
}

VariantGenerator modelFor(int& calls, const World& w, int lowest = 38) {
    return [&calls, &w, lowest](const VariantWork& work) -> Result<VariantProduct> {
        ++calls;
        NotePatch p;
        p.modify = {NoteModify{w.base.tracks[0].notes[4].id, lowest + work.index, {}, {}, {}}};
        VariantProduct out;
        out.roleResult = roleResultDocument("scripted mock reply", {}, p);
        out.requests = 1;
        out.tokens = 10;
        out.servedModel = "mock-model-served";
        return out;
    };
}

std::string variantJob() {
    World w(aiSong());
    const auto sid = mgtest::createModeSession(*w.sessions, ws::SessionMode::Guided, "main").take();
    VariantJobService jobs(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    VariantJobSpec spec;
    spec.task = mgtest::taskId(*w.sessions, sid, "bass@s02");
    spec.count = 3;
    spec.baseSeed = 11;
    spec.tracks = {"Bass"};
    spec.engine = "mock:claude";
    spec.providerProfile = "pp_0011223344556677";
    spec.model = "mock-model";
    spec.mock = true;
    spec.tokensPerVariant = 100;
    spec.limits.maxRequests = 10;
    // Started by a program: every variant is refused, kept and counted; no row is left interrupted.
    int sent = 0;
    auto job = jobs.request(spec, TaskActor::user());
    T_CHECK(job.ok());
    auto refused = jobs.run(job.value().id, modelFor(sent, w), TaskActor::user());
    T_CHECK(refused.ok() && sent == 3);
    for (const auto& row : refused.value().rows) {
        T_CHECK(row.state == VariantRowState::Refused && row.result && row.result->code == kProtected);
        T_CHECK(has(row.result->message, "AI-written") && row.result->requests == 1);
    }
    T_CHECK(refused.value().usage.requests == 3);
    const auto kept = refusedAnswers(w.store).take();
    T_CHECK(kept.answers.size() == 3 && kept.answers[0].notes && kept.answers[0].of == job.value().id.str());
    T_CHECK(kept.answers[0].title == "Vary: Bass, bars 5-12" && kept.answers[0].model == "mock-model-served" && kept.answers[0].mock);
    // Continue, with the acknowledgement that it may have been charged: nothing is asked for again.
    VariantRunOptions again;
    again.acknowledgeCharged = true;
    T_CHECK(jobs.run(job.value().id, modelFor(sent, w), TaskActor::user(), again).ok() && sent == 3);
    // Started by the person: three proposals.
    const std::string before = mainHash(w);
    auto own = jobs.request(spec, TaskActor::user());
    T_CHECK(own.ok());
    VariantRunOptions person;
    person.person = ws::Actor::user();
    auto done = jobs.run(own.value().id, modelFor(sent, w), TaskActor::user(), person);
    T_CHECK(done.ok() && sent == 6);
    for (const auto& row : done.value().rows) T_CHECK(row.state == VariantRowState::Stored);
    T_CHECK(mainHash(w) == before && refusedAnswers(w.store).value().answers.size() == 3);
    // A song that can't be written is no refusal: the row stays open, as before.
    auto stuck = jobs.request(spec, TaskActor::user());
    T_CHECK(stuck.ok());
    auto work = jobs.next(stuck.value().id, TaskActor::user(), person);
    T_CHECK(work.ok() && work.value());
    const auto product = modelFor(sent, w, 33)(*work.value());
    w.store.setReadOnly(true);
    T_CHECK(codeOf(jobs.finish(*work.value(), product, 5)) == "ws.service.read_only");
    w.store.setReadOnly(false);
    T_CHECK(jobs.load(stuck.value().id).value().rows[0].state == VariantRowState::Interrupted);
    return {};
}

std::string applyByThePerson() {
    World w(aiSong());
    const std::string before = mainHash(w);
    auto person = ws::DocumentBridge::attach(*w.song).take();
    ws::CompileRequest plan;
    plan.source = kPlan;
    plan.baseToken = person.token();
    // A command compiles as the person too; only the editor's Apply is their acceptance.
    T_CHECK(codeOf(ws::compilePlan(person, plan)) == kProtected && mainHash(w) == before);
    plan.personAccepts = true;
    T_CHECK(ws::compilePlan(person, plan).ok());
    const auto applied = w.song->snapshot("main").take();
    const auto how = w.song->revisionMetadata(applied.revision.id.str());
    T_CHECK(applied.revision.author == "user" && how.ok() && how.value().operation == "mgl_compile");
    const Composition& song = applied.envelope.score;
    T_CHECK(song.metadata.count(cp::kWriterKey) && song.metadata.at(cp::kWriterKey) == kWriter);
    T_CHECK(!song.metadata.count(cp::kSourceKey) && !song.metadata.count(cp::kSourceShaKey));
    T_CHECK(cp::holdsAiNotes(song) && !song.tracks.empty() && !song.tracks[0].notes.empty());
    // The notes are protected again: from an agent's proposal without a step, a command and a later plan of a command.
    Composition changed = song;
    changed.tracks[0].notes[0].velocity = changed.tracks[0].notes[0].velocity > 60 ? 40 : 90;
    const auto env = ws::envelopeWithScore(applied.envelope, changed, "again").take();
    T_CHECK(codeOf(ws::saveCandidate(*w.song, applied, "session/p2", env, "bass_specialist", "again")) == kProtected);
    ws::ChangeRequest script;
    script.branch = "main";
    script.baseToken = applied.token.str();
    script.proposed = env;
    script.kind = ws::ChangeKind::ManualEdit;
    script.reason = "script";
    T_CHECK(codeOf(w.song->commit(script, ws::Actor::cli())) == kProtected);
    ws::CompileRequest later;
    later.source = kPlan;
    later.seed = 2;
    later.baseToken = person.token();
    T_CHECK(codeOf(ws::compilePlan(person, later)) == kProtected);
    // The acceptance is the person's only, and only for a plan that keeps the writer's name.
    ws::ChangeRequest claim;
    claim.branch = "main";
    claim.baseToken = applied.token.str();
    claim.proposed = env;
    claim.kind = ws::ChangeKind::MglCompile;
    claim.reason = "claimed";
    claim.personAccepts = true;
    T_CHECK(codeOf(w.song->commit(claim, ws::Actor::cli())) == kProtected);
    Composition unnamed = changed;
    unnamed.metadata.erase(cp::kWriterKey);
    T_CHECK(codeOf(cp::checkAiChartNotes(song, unnamed, ws::ChangeKind::MglCompile, ws::Actor::user(), false, true)) == kProtected);
    T_CHECK(cp::checkAiChartNotes(song, changed, ws::ChangeKind::MglCompile, ws::Actor::user(), false, true).ok());
    // Undo gives the AI's notes back.
    T_CHECK(person.undo().ok() && mainHash(w) == before);
    return {};
}

}  // namespace

MG_TEST_MAIN(mg4378_proposal_in_ai_song_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    const Case cases[] = {{"proposal of a step", proposalOfAStep},     {"refused step leaves nothing", refusedStepLeavesNothing},
                          {"rule holds elsewhere", ruleHoldsElsewhere}, {"leftover line stays", leftoverLineStays},
                          {"actions of the person", actionsOfThePerson}, {"refused action is kept", refusedActionIsKept},
                          {"variant job", variantJob},                 {"apply by the person", applyByThePerson},
                          {"late answers", lateAnswers},                {"refused at the second", refusedAtTheSecond}};
    int failed = 0;
    for (const auto& c : cases)
        if (const std::string why = c.run(); !why.empty()) {
            std::fprintf(stderr, "%s: %s\n", c.name, why.c_str());
            ++failed;
        }
    if (failed) return 1;
    std::printf("mg4378_proposal_in_ai_song_check: OK\n");
    return 0;
}
