// MG-4131: an AI answer is judged with the tuning of its song. Modes:
//   routes    drop C guitar: notes 36 to 39 are accepted for Vary, Regenerate, a revision, variants and a part of a full song
//   standard  no tuning: every program and pitch is judged as before, and a tuning never refuses what passed without it
//   opened    a song read from a file: the synth bass may go down to B0 (23), not lower
//   repair    full-song workflow with a scripted MOCK: no repair request for note 36, exactly one for note 35
//   later     the accepted notes also pass a rebase and the album check; a louder twin is no doubled note
// Offline: scripted MOCK answers only.
#include "mg_test_main.h"

#include <cstdio>
#include <memory>

#include "midigenesis/composer/album_bible_guard.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/dependency_invalidation.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/revision_request.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "tuned_answer_fixture.h"

using namespace tuned;

namespace {

bool refusedForRange(const IngestResult& r) {
    for (const auto& i : r.issues)
        if (i.code == "ingest.instrument_range") return true;
    return false;
}

std::string routes() {
    World w;
    for (int pitch = 36; pitch <= 39; ++pitch) {
        for (const auto kind : {ContextActionKind::Vary, ContextActionKind::Regenerate}) {
            int sent = 0;
            auto v = w.act(w.request(kind), scripted(sent, {answer(guitarNote(pitch, kFree + (pitch - 36) * 120))}));
            T_CHECK(v.ok() && v.value().state == ContextActionState::Stored && v.value().candidates.size() == 1);
            T_CHECK(sent == 1 && v.value().refused == 0 && v.value().reason.empty());
        }
        // A changed pitch of a note that exists.
        NotePatch lower;
        lower.modify = {NoteModify{w.base.tracks[1].notes[4].id, pitch, std::nullopt, std::nullopt, std::nullopt}};
        T_CHECK(checkNotePatch(w.base, guitarScope(), lower).outcome == IngestOutcome::Accepted);
        // A part of a full song.
        T_CHECK(checkWindowDraft(w.base, guitarScope(), answer(guitarNote(pitch)).dump()).accepted);
    }
    T_CHECK(w.patchesWaiting() >= 4);

    // A revision of a candidate, and variants, both with a scripted MOCK answer.
    const auto sid = mgtest::createModeSession(*w.sessions, ws::SessionMode::Guided, "main").take();
    auto parent = mgtest::produceCandidate(*w.song, *w.sessions, sid, "bass@s01", "main", 43).take();
    RevisionRequestSpec spec;
    spec.parent = parent.recordHash;
    spec.text = "lower";
    spec.tracks = {"Guitar"};
    spec.route = RevisionRoute::Provider;
    spec.providerProfile = "pp_0011223344556677";
    spec.model = "mock-model";
    spec.mock = true;
    auto saved = saveRevisionRequest(*w.song, w.ids, spec, TaskActor::user(), ws::UtcTime{1700000300000});
    T_CHECK(saved.ok());
    auto sentOut = beginRevisionDispatch(*w.song, w.ids, saved.value().id, true, false, TaskActor::user(), ws::UtcTime{1700000301000});
    T_CHECK(sentOut.ok());
    auto done = finishRevisionDispatch(*w.song, w.ids, sentOut.value(), Result<RevisionReply>(RevisionReply{answer(guitarNote(36, kModeBar / 2)), 1, {}, {}}),
                                       ws::UtcTime{1700000302000});
    T_CHECK(done.ok() && done.value().state == RevisionState::Stored);

    VariantJobService jobs(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    VariantJobSpec vs;
    vs.task = mgtest::taskId(*w.sessions, sid, "bass@s02");
    vs.count = 2;
    vs.baseSeed = 1;
    vs.tracks = {"Guitar"};
    auto job = jobs.request(vs, TaskActor::user());
    T_CHECK(job.ok());
    auto ran = jobs.run(job.value().id, [](const VariantWork& work) -> Result<VariantProduct> {
        VariantProduct p;
        p.roleResult = answer(guitarNote(37 + work.index));
        return p;
    }, TaskActor::user());
    T_CHECK(ran.ok());
    for (const auto& row : ran.value().rows) T_CHECK(row.result && row.result->outcome == VariantOutcome::Stored);
    return {};
}

std::string standard() {
    Composition plain = songWithGuitar(nullptr);
    Composition low = songWithGuitar("drop_c");
    // Every role and program: without a tuning exactly the usual range, with one never narrower.
    std::vector<Composition> tunedSongs;
    for (const auto& t : theory::lowTunings()) tunedSongs.push_back(songWithGuitar(t.id.c_str()));
    T_CHECK(tunedSongs.size() > 1);
    int judged = 0;
    for (int role = 0; role <= static_cast<int>(TrackRole::Other); ++role)
        for (int program = 0; program < 128; ++program) {
            const auto r = static_cast<TrackRole>(role);
            const auto usual = theory::instrumentForTrack(r, program);
            const auto a = theory::noteRangeInSong(plain, r, program);
            const bool catalogued = r != TrackRole::Drums && usual.source == theory::RangeSource::Program && usual.profile;
            T_CHECK(a.has_value() == catalogued);
            for (const auto& song : tunedSongs) {
                const auto b = theory::noteRangeInSong(song, r, program);
                T_CHECK(b.has_value() == catalogued);
                if (catalogued) T_CHECK(b->low <= usual.profile->low && b->high >= usual.profile->high);
            }
            if (!catalogued) continue;
            ++judged;
            T_CHECK(a->name == usual.profile->name && a->low == usual.profile->low && a->high == usual.profile->high);
        }
    T_CHECK(judged > 20);
    // The text and the code of a refusal are those of today.
    auto r = checkNotePatch(plain, guitarScope(), guitarNote(39));
    T_CHECK(r.outcome == IngestOutcome::Quarantined && r.issues.size() == 1);
    T_CHECK(r.issues[0].code == "ingest.instrument_range" && r.issues[0].path == "/patch/add/0/pitch");
    T_CHECK(r.issues[0].message == "pitch 39 (D#2) is outside distortion_guitar E2..E6 (40..88)");
    T_CHECK(checkNotePatch(plain, guitarScope(), guitarNote(40)).outcome == IngestOutcome::Accepted);
    // Below the lowest string of drop C, and between the tunings.
    r = checkNotePatch(low, guitarScope(), guitarNote(35));
    T_CHECK(refusedForRange(r) && r.issues[0].message == "pitch 35 (B1) is outside drop_c_guitar C2..E6 (36..88)");
    T_CHECK(refusedForRange(checkNotePatch(songWithGuitar("drop_d"), guitarScope(), guitarNote(37))));
    T_CHECK(!refusedForRange(checkNotePatch(songWithGuitar("drop_d"), guitarScope(), guitarNote(38))));
    return {};
}

std::string opened() {
    Composition c = songWithGuitar(nullptr);
    c.tracks[0].program = 38;  // synth bass
    const auto scope = IngestScope::bars("bass_specialist", 5, 6, {"Bass"});
    const auto bass = [](int pitch) {
        NotePatch p;
        p.add = {NoteAdd{"Bass", pitch, kFree, kModeBar / 4, 90}};
        return p;
    };
    const auto usual = theory::noteRangeInSong(c, TrackRole::Bass, 38);
    T_CHECK(usual && usual->low > 23);
    T_CHECK(refusedForRange(checkNotePatch(c, scope, bass(23))));
    c.metadata["source"] = "smf-import";
    T_CHECK(checkNotePatch(c, scope, bass(23)).outcome == IngestOutcome::Accepted);
    T_CHECK(refusedForRange(checkNotePatch(c, scope, bass(22))));
    return {};
}

// Answers the one part it is asked for with a single guitar note: `first`, and 36 when it is asked to repair.
class GuitarMock final : public ai::ModelProvider {
public:
    GuitarMock(int first, Tick at, int& calls) : first_(first), at_(at), calls_(calls) {}
    std::string name() const override { return "mock-guitar"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = c.requiresConsent = c.requiresCredential = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++calls_;
        const auto asked = Json::parse(req.turns.front().text);
        const bool repair = asked.ok() && asked.value().contains("repair");
        ai::StructuredResponse r;
        r.ok = r.isMock = true;
        r.providerName = name();
        r.usage.inputTokens = 100;
        r.usage.outputTokens = 50;
        r.usage.reported = true;
        r.text = answer(guitarNote(repair ? 36 : first_, at_)).dump();
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }

private:
    int first_;
    Tick at_;
    int& calls_;
};

std::string repair() {
    gen::ComposeRequest song = referenceStudyRequest();
    song.preset = "metal";
    song.roles = {TrackRole::Drums, TrackRole::Bass, TrackRole::Guitar};
    song.totalBars = 16;
    auto reference = gen::composeSong(song);
    T_CHECK(reference.ok());
    const auto windows = studyWindows(reference.value());
    const StudyWindow* guitar = nullptr;
    for (const auto& x : windows)
        if (!guitar && x.role == "guitar") guitar = &x;
    for (const auto& x : windows)
        for (const auto& t : reference.value().tracks)
            if (!guitar && t.name == x.track && t.role == TrackRole::Guitar) guitar = &x;
    T_CHECK(guitar);
    for (const int first : {36, 35}) {
        ws::MemoryWorkspaceStore store;
        auto service = ws::WorkspaceService::create(store, "full").take();
        int calls = 0;
        const Tick at = reference.value().timeMap.barToTick(guitar->fromBar - 1);
        FullSongOptions o;
        o.variant = WorkflowVariant::PlanOnly;
        o.request = song;
        o.critiqueRounds = 0;
        o.providerWindows = [key = guitar->key](const StudyWindow& x) { return x.key == key; };
        o.providers = [&calls, first, at]() -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<GuitarMock>(first, at, calls); };
        // The workflow composes its song without a tuning; the song of the person has drop C.
        o.draftValidator = [track = guitar->track](const Composition& base, const IngestScope& scope, const std::string& text) {
            Composition low = base;
            (void)theory::setSongTuning(low, "drop_c");
            std::string own = text;
            for (std::size_t p = 0; track != "Guitar" && (p = own.find("\"Guitar\"", p)) != std::string::npos; p += track.size() + 2)
                own.replace(p, 8, "\"" + track + "\"");
            return checkWindowDraft(low, scope, own);
        };
        auto r = runFullSongWorkflow(service, o);
        T_CHECK(r.ok());
        std::printf("first note %d: %d calls, %d repair requests\n", first, calls, static_cast<int>(r.value().repairTurns));
        T_CHECK(calls == (first == 36 ? 1 : 2) && r.value().repairTurns == (first == 36 ? 0 : 1));
    }
    return {};
}

std::string later() {
    World w;
    int sent = 0;
    auto v = w.act(w.request(ContextActionKind::Regenerate), scripted(sent, {answer(guitarNote(37))}));
    T_CHECK(v.ok() && v.value().candidates.size() == 1);
    auto stored = loadCandidate(*w.song, v.value().candidates[0]);
    T_CHECK(stored.ok());
    Composition edited = w.base;
    edited.tracks[0].notes[19].velocity = 40;  // bar 20 of the Bass: elsewhere
    T_CHECK(w.person->edit(edited, "louder ending").ok());
    auto rebased = rebaseCandidate(*w.song, w.ids, stored.value().record.task, defaultReadSet("bass", ReadRegion::bars(5, 6)), guitarScope(),
                                   StoredCandidate{stored.value().record, v.value().candidates[0], false}, w.song->snapshot("main").take(),
                                   ws::UtcTime{1700000500000});
    T_CHECK(rebased.ok() && rebased.value().kind == RebaseKind::Rebased);

    // The album check of a song whose guitar plays low C.
    album::BibleCandidate album;
    album.album.tracks.emplace_back();
    Composition song = songWithGuitar();
    song.tracks[1].notes[3].pitch = 36;
    const auto registers = [&album](const Composition& s) {
        album.songs = {s};
        int n = 0;
        for (const auto& f : album::checkBible(album)) n += f.check == "register" ? 1 : 0;
        return n;
    };
    T_CHECK(registers(song) == 0);
    song.tracks[1].notes[3].pitch = 35;
    T_CHECK(registers(song) == 1);
    Composition plain = songWithGuitar(nullptr);
    plain.tracks[1].notes[3].pitch = 36;
    T_CHECK(registers(plain) == 1);

    // Two notes at one place stay as they are: a louder one is no new doubled note, a moved one is.
    Composition twins = songWithGuitar();
    Note twin = twins.tracks[1].notes[4];
    twin.id = twins.allocateId();
    twins.tracks[1].notes.push_back(twin);
    NotePatch louder;
    louder.modify = {NoteModify{twin.id, std::nullopt, std::nullopt, std::nullopt, 110}};
    T_CHECK(checkNotePatch(twins, guitarScope(), louder).outcome == IngestOutcome::Accepted);
    auto doubled = checkNotePatch(w.base, guitarScope(), guitarNote(52, 4 * kModeBar));
    T_CHECK(doubled.outcome == IngestOutcome::Quarantined && doubled.issues[0].code == "ingest.duplicate_note");
    const NotePatch same = guitarNote(52, 4 * kModeBar);
    const auto why = refusalReasons(w.base, &same, doubled.issues);
    T_CHECK(why.size() == 1 && has(why[0], "bar 5, beat 1"));
    return {};
}

}  // namespace

MG_TEST_MAIN_ARGS(tuned_answer_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const std::string why = mode == "routes"     ? routes()
                            : mode == "standard" ? standard()
                            : mode == "opened"   ? opened()
                            : mode == "repair"   ? repair()
                            : mode == "later"    ? later()
                                                 : "unknown mode";
    if (!why.empty()) {
        std::fprintf(stderr, "tuned_answer_check %s: %s\n", mode.c_str(), why.c_str());
        return 1;
    }
    std::printf("tuned_answer_check %s: OK\n", mode.c_str());
    return 0;
}
