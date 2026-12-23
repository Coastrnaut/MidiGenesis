// MG-4262 core.r6_album_missing_track: an album run never names a song that was not made (offline and mock only).
//  - app: the way of the app (runAlbumOnStore) refuses a text that gives no song, names every such track, writes nothing.
//  - no_request: the mock model that a good run asks is not asked by a refused run: a request needs a session, and none is made.
//  - missing: a run whose second track produces nothing ends tracks_missing, names the track and why, and saves the album
//    without a song and without song values there, also when the brief named an older one; the first song is the same as in a run without the fault.
//    The view of the stored run gives the same list, and none for a good run.
//  - other_stop: a run that stopped for another reason keeps that reason. all: every track is missing.
//  - repaired: a repair of the song loop that gives the silent bass its notes takes the warning away; kept: a repair that
//    is not taken leaves it, and so does a repair of another part.
//  - renewed: a repair that writes some bars again takes the warning about a cadence away or brings it, for these bars only.
// The runs of `missing` and after start with a bad text on purpose: AutonomousAlbum::run leaves the check to its callers.
// Usage: r6_album_missing_track_check <repo root>.
#include "mg_test_main.h"

#include "album_loop_common.h"
#include "midigenesis/composer/album_loop_view.h"

using namespace albumtest;

namespace {

int failures = 0;
void expect(bool ok, const char* name, const std::string& got = {}) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s: %s\n", name, got.c_str());
}

// A song of eight bars. The bass is silent in "C#2..C#2": no bass engine has a chord note there.
std::string songText(const std::string& title, const std::string& bass = "C2..C3", const std::string& keys = "C3..C4", int tempo = 120) {
    return "MGL 1\nCOMPOSITION \"" + title + "\"\nKEY G_MAJOR\nTEMPO " + std::to_string(tempo) + "\nMETER 4/4\n"
           "SECTION A 4 BARS { TYPE VERSE; ENERGY 0.5 }\nSECTION B 4 BARS { TYPE CHORUS; ENERGY 0.7 }\n"
           "HARMONY main { G | Em | C | D }\n"
           "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER " + bass + " }\n"
           "TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER " + keys + " }\n";
}
const char* const kBadChord = "MGL 1\nCOMPOSITION \"Bad\"\nKEY G_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { H7 }\n";

AlbumRunOptions twoTracks(const std::string& first, const std::string& second) {
    AlbumRunOptions o;
    o.album.title = "Two";
    o.album.albumConcept = "made up";
    o.album.bible.keys = {"G major"};
    for (const char* id : {"t1", "t2"}) {
        album::Track t;
        t.id = id;
        t.title = std::string("Song ") + id;
        t.key = "G major";
        t.tempo = 120;
        o.album.tracks.push_back(t);
    }
    o.trackPlans = {first, second};
    o.stop.maxIterations = 2;
    return o;
}

// The album a run saved; empty when none can be read.
album::Album savedAlbum(AlbumWorld& aw) {
    auto head = ws::AlbumService(*aw.w.song).head();
    return head.ok() && head.value() ? head.value()->album : album::Album{};
}

void checkApp() {
    World w;
    expect(w.ok, "app: workspace");
    if (!w.ok) return;
    const std::size_t branches = w.song->branches().value().size();
    auto one = runAlbumOnStore(w.store, twoTracks(songText("One"), kBadChord));
    expect(!one.ok(), "app: a bad text is refused");
    if (!one.ok()) {
        const std::string m = one.error().message;
        expect(one.error().code == "orch.auto.loop.plan", "app: code", one.error().code);
        expect(m.rfind("track t2 \"Song t2\" (line 7): [", 0) == 0 && m.find("H7") != std::string::npos, "app: message", m);
        expect(m.find("Nothing was written.") != std::string::npos && m.find("t1") == std::string::npos, "app: only the bad track", m);
    }
    auto both = runAlbumOnStore(w.store, twoTracks("", kBadChord));
    expect(!both.ok() && both.error().message.rfind("track t1 \"Song t1\"", 0) == 0 && both.error().message.find("; track t2 ") != std::string::npos,
           "app: both tracks are named", both.ok() ? "no error" : both.error().message);
    expect(w.song->branches().value().size() == branches, "app: no branch is written");
    auto again = ws::WorkspaceService::open(w.store);
    expect(again.ok() && !ws::AlbumService(again.value()).head().value(), "app: no album is written");
}

void checkNoRequest(const fs::path& root) {
    auto o = loadAlbum(root, "held-break", true);
    expect(o.has_value(), "no_request: the album is read");
    if (!o) return;
    World good, w;
    auto asked = runAlbumOnStore(good.store, *o);
    expect(asked.ok() && asked->providerRequests > 0, "no_request: a good run asks the mock model", asked.ok() ? asked->outcome : asked.error().message);
    const std::size_t sessions = w.sessions->list().value().size();
    o->trackPlans[0] = kBadChord;
    auto refused = runAlbumOnStore(w.store, *o);
    expect(!refused.ok() && refused.error().code == "orch.auto.loop.plan", "no_request: refused", refused.ok() ? refused->outcome : refused.error().code);
    expect(w.sessions->list().value().size() == sessions, "no_request: a refused run makes no session");
}

void checkMissing() {
    AlbumWorld good, aw;
    auto reference = good.album->run(twoTracks(songText("One"), songText("Two", "C2..C3", "C4..C5")));
    expect(reference.ok(), "good: runs");
    if (!reference.ok()) return;
    expect(reference->outcome != "tracks_missing", "good: outcome", reference->outcome);
    for (const char* field : {"missing_tracks", "track_warnings"}) expect(!reference->toJson().contains(field), "good: no new field", field);
    expect(reference->notes().empty(), "good: no notes");
    const Json quiet = albumLoopView(good.records(reference.value()));
    for (const char* field : {"missing_tracks", "track_warnings"}) expect(!quiet.contains(field), "good: no new field in the view", field);

    AlbumRunOptions o = twoTracks(songText("One"), kBadChord);
    o.album.tracks[1].branch = aw.w.song->snapshot("draft-auto").value().branch.id.str();  // an older song
    o.album.tracks[1].song = album::SongValues{"D minor", 90, 0.4, "rev_00000000-0000-4000-8000-000000000001"};  // with the values read from it
    auto run = aw.album->run(o);
    expect(run.ok(), "missing: runs", run.ok() ? "" : run.error().message);
    if (!run.ok()) return;
    const Json j = run->toJson();
    expect(run->outcome == "tracks_missing", "missing: outcome", run->outcome);
    expect(run->trackBranches == std::vector<std::string>{"auto-album/run-1/t1", ""}, "missing: branches", j["track_branches"].dump());
    expect(run->missingTracks.size() == 1 && run->missingTracks[0].track == "t2" && run->missingTracks[0].title == "Song t2" &&
               run->missingTracks[0].code.rfind("plan_malformed:", 0) == 0,
           "missing: which and why", j["missing_tracks"].dump());
    const auto notes = run->notes();
    expect(notes.size() == 1 && notes[0].rfind("track t2 \"Song t2\" has no song (plan_malformed:", 0) == 0, "missing: sentence",
           notes.empty() ? "none" : notes[0]);
    const Json view = albumLoopView(aw.records(run.value()));  // what the panel and `studio auto album-status` show
    expect(view["missing_tracks"].dump() == j["missing_tracks"].dump(), "missing: the view names the track", view["missing_tracks"].dump());
    const album::Album saved = savedAlbum(aw);
    expect(saved.tracks.size() == 2 && saved.tracks[0].branch && !saved.tracks[1].branch, "missing: the saved album names one song");
    expect(saved.tracks.size() == 2 && saved.tracks[0].song && !saved.tracks[1].song, "missing: the values of the older song are not kept");  // MG-4154
    expect(aw.hashOf("auto-album/run-1/t1") == good.hashOf("auto-album/run-1/t1"), "missing: the first song is as in the good run");
}

void checkOthers() {
    AlbumWorld all;
    auto none = all.album->run(twoTracks(kBadChord, kBadChord));
    expect(none.ok() && none->outcome == "tracks_missing" && none->missingTracks.size() == 2, "all: outcome", none.ok() ? none->outcome : none.error().message);
    const album::Album saved = savedAlbum(all);
    expect(saved.tracks.size() == 2 && !saved.tracks[0].branch && !saved.tracks[1].branch, "all: the saved album names no song");

    // A sound of the album that no song has is a fault of the album, so the run does not end satisfied.
    AlbumWorld aw;
    AlbumRunOptions o = twoTracks(songText("One"), kBadChord);
    o.album.bible.palette = {{"harp", 46}};
    auto run = aw.album->run(o);
    expect(run.ok(), "other_stop: runs", run.ok() ? "" : run.error().message);
    if (!run.ok()) return;
    expect(run->outcome != "satisfied" && run->outcome != "tracks_missing", "other_stop: outcome", run->outcome);
    expect(run->missingTracks.size() == 1, "other_stop: the track is named", run->toJson().dump());
}

// A song loop on a song with a silent bass: the keys are too high at first. The mock provider answers with `reply`; with an empty
// `reply` the loop writes the keys again itself.
Result<LoopRun> repairedLoop(const std::string& reply) {
    World w;
    MockScript script;
    script.planText = songText("Two", "C#2..C#2", "C4..C5");
    script.providerRepairs = !reply.empty();
    script.located = {LocatedConstraint{"KEYS", 1, 4, "max_pitch", 60, 0, 0}};
    script.brief.emplace();
    script.brief->tempo = 120.0;
    script.maxIterations = 1;
    ai::StructuredResponse r;
    r.ok = true;
    r.text = reply;
    script.responses = {r};
    auto mock = script.provider();
    return w.loop->run(w.session, script.options(mock.get()));
}

void checkRepairs() {
    auto repaired = repairedLoop(songText("Two", "C2..C3", "C3..C4"));
    expect(repaired.ok() && repaired->outcome == "satisfied", "repaired: outcome", repaired.ok() ? repaired->outcome : repaired.error().message);
    if (repaired.ok()) expect(repaired->songWarnings().empty(), "repaired: no warning is left", repaired->songWarnings().empty() ? "" : repaired->songWarnings()[0]);
    // the first answer has another tempo than the brief, so it is not taken; the second case repairs the keys only
    for (const std::string& reply : {songText("Two", "C2..C3", "C3..C4", 150), std::string()}) {
        auto kept = repairedLoop(reply);
        expect(kept.ok(), "kept: runs", kept.ok() ? "" : kept.error().message);
        if (!kept.ok()) continue;
        const auto w = kept->songWarnings();
        expect(!kept->engineSwaps.empty() && kept->engineSwaps[0].track == "BASS" && kept->engineSwaps[0].played.empty(), "kept: the bass is silent");
        expect(!w.empty() && w[0].rfind("mgl.compile.engine_fallback: ", 0) == 0, "kept: the warning", w.empty() ? "none" : w[0]);
    }
}

// Eight bars that end twice on C, in bar 4 and in bar 8. The loop repairs the lead in bars 1-4, because it is above `bound`; the repair
// is planted: one long note in each bar.
std::vector<std::string> cadenceWarnings(const std::vector<std::string>& all) {
    std::vector<std::string> out;
    for (const std::string& w : all)
        if (w.find("CADENCE") != std::string::npos) out.push_back(w);
    return out;
}
std::vector<std::string> warningsAfterRepair(const std::string& leadRegister, int bound, const std::vector<int>& planted, std::vector<std::string>& before) {
    const std::string text = "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { I | IV | V | I; CADENCE AUTHENTIC }\n"
                             "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3 }\n"
                             "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER " + leadRegister + " }\n";
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) return {"no plan"};
    const auto first = mgl::compile(*parsed.document, mgl::CompileOptions{});
    std::vector<std::string> warned;
    for (const auto& d : first.diagnostics)
        if (d.severity == mgl::Severity::Warning) warned.push_back(d.code + ": " + d.message);
    before = cadenceWarnings(warned);
    World w;
    LoopOptions o;
    o.planText = text;
    o.brief.emplace();
    o.brief->tempo = 100.0;
    o.located = {LocatedConstraint{"LEAD", 1, 4, "max_pitch", bound, 0, 0}};
    o.maxIterations = 1;
    o.candidateHook = [&](mgl::Project& song, int) {
        for (Track& t : song.score.tracks) {
            if (t.name != "LEAD") continue;
            const Tick end = song.score.timeMap.barToTick(4);
            std::erase_if(t.notes, [&](const Note& n) { return n.start < end; });
            for (std::size_t bar = 0; bar < planted.size(); ++bar) {
                Note n;
                n.id = song.score.allocateId();
                n.start = song.score.timeMap.barToTick(static_cast<int>(bar));
                n.duration = song.score.timeMap.barToTick(static_cast<int>(bar) + 1) - n.start;
                n.pitch = planted[bar];
                t.notes.push_back(n);
            }
            t.sortEvents();
        }
    };
    auto run = w.loop->run(w.session, o);
    if (!run.ok()) return {run.error().message};
    const bool taken = std::any_of(run->steps.begin(), run->steps.end(), [](const LoopStep& s) { return s.kind == "select" && s.code.empty(); });
    if (!taken) return {"the repair was not taken: " + run->toJson().dump()};
    return cadenceWarnings(run->songWarnings());
}

void checkRenewed() {
    const auto missed = [](int bar) {
        return "mgl.compile.no_effect: CADENCE AUTHENTIC at score bar " + std::to_string(bar) + " is declared but not realised: track LEAD misses the cadence target";
    };
    const auto all = [](const std::vector<std::string>& w) {
        std::string s;
        for (const auto& x : w) s += x + " | ";
        return s;
    };
    // The lead has no C in its register, so both ends are missed; the planted bars end on C.
    std::vector<std::string> before;
    auto after = warningsAfterRepair("C#4..A#4", 60, {60, 60, 59, 60}, before);
    expect(before == std::vector<std::string>{missed(4), missed(8)}, "renewed: both ends are missed at first", all(before));
    expect(after == std::vector<std::string>{missed(8)}, "renewed: the repaired end is not warned of", all(after));
    // The lead reaches both ends; the planted bars end on G.
    after = warningsAfterRepair("C4..C6", 59, {55, 57, 55, 55}, before);
    expect(before.empty(), "renewed: no warning at first", all(before));
    expect(after == std::vector<std::string>{missed(4)}, "renewed: the end that the repair misses is warned of", all(after));
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_album_missing_track_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: r6_album_missing_track_check <repo root>\n");
        return 2;
    }
    checkApp();
    checkNoRequest(fs::path(argv[1]));
    checkMissing();
    checkOthers();
    checkRepairs();
    checkRenewed();
    if (failures == 0) std::puts("r6_album_missing_track: OK");
    return failures == 0 ? 0 : 1;
}
