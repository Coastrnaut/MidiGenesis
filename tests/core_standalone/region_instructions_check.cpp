// Qt-free MG-453 region instructions check (mg_core only; every preset including core-only): a 16-bar song (4/4, then
// 3/4 from bar 9) with Bass, Piano and Drums. The resolved scope of "Bass, bars 9-12" equals a hand count (ticks 15360 to
// 21120, 4 notes in scope, 1 sounding into the range, 60 left out, Piano and Drums omitted, the locked note listed,
// one chord); the payload holds exactly those notes and no other id; every problem is reported by field; results are
// accepted only inside the instruction (patch matrix with boundary ticks, chosen notes, other tracks, locks); saved
// instructions are person-only, listed identically after reopen, refused on read-only workspaces; nothing creates a
// song version; 100,000-note timing.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/region_instructions.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
constexpr Tick k44 = 1920, k34 = 1440;
Tick barStart(int bar1) { return bar1 <= 8 ? (bar1 - 1) * k44 : 8 * k44 + (bar1 - 9) * k34; }
Tick barLen(int bar1) { return bar1 <= 8 ? k44 : k34; }
struct Fixture {
    Composition song;
    std::vector<StableId> bass;  // bass[b] = bar b+1 note
    StableId sounding = 0;
    std::vector<StableId> piano;
};
Fixture makeSong() {
    Fixture f;
    Composition& c = f.song;
    c.title = "Region";
    c.timeMap.setMeter(8, 3, 4);
    const char* names[3] = {"Bass", "Piano", "Drums"};
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = names[t];
        for (int b = 1; b <= 16; ++b) {
            const int per = t == 1 ? 2 : 1;
            for (int k = 0; k < per; ++k) {
                Note n;
                n.id = c.allocateId();
                n.start = barStart(b) + k * (barLen(b) / 2);
                n.duration = barLen(b) / 4;
                n.pitch = (t == 0 ? 36 : t == 1 ? 60 : 38) + b % 5;
                n.locked = (t == 0 && b == 10);
                tr.notes.push_back(n);
                if (t == 0) f.bass.push_back(n.id);
                if (t == 1) f.piano.push_back(n.id);
            }
        }
        if (t == 0) {
            Note s;
            s.id = c.allocateId();
            s.start = barStart(8) + k44 / 2;
            s.duration = k44;  // sounds into bar 9
            s.pitch = 40;
            tr.notes.push_back(s);
            f.sounding = s.id;
            tr.sortEvents();
        }
        c.tracks.push_back(tr);
    }
    ChordEvent cc;
    cc.start = 0;
    cc.duration = barStart(9);
    cc.symbol = "C";
    ChordEvent g;
    g.start = barStart(9);
    g.duration = barStart(17) - barStart(9);
    g.symbol = "G";
    c.chords = {cc, g};
    return f;
}
bool hasField(const InstructionScope& s, const std::string& field) {
    for (const auto& d : s.diagnostics)
        if (d.field == field && d.code.rfind("instruction.", 0) == 0) return true;
    return false;
}
bool hasCode(const IngestResult& r, const std::string& prefix) {
    for (const auto& i : r.issues)
        if (i.code.rfind(prefix, 0) == 0) return true;
    return false;
}
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
}  // namespace

MG_TEST_MAIN(region_instructions_check) {
    auto f = makeSong();
    const auto& song = f.song;
    CHECK(song.timeMap.barToTick(8) == 15360);

    RegionInstruction in;
    in.text = "Walk up to the chorus; keep the root notes.";
    in.fromBar = 9;
    in.toBar = 12;
    in.tracks = {"Bass"};
    in.notes = {f.bass[8], f.bass[10]};  // bars 9 and 11
    in.constraints = {"stay below C3"};

    // ---- scope oracle ----
    auto s = resolveInstruction(song, in);
    CHECK(s.ok());
    CHECK(s.fromTick == 15360 && s.toTick == 21120);
    CHECK(s.tracks.size() == 1 && s.tracks[0].name == "Bass");
    CHECK((s.inScope == std::vector<StableId>{f.bass[8], f.bass[9], f.bass[10], f.bass[11]}));
    CHECK((s.soundingInto == std::vector<StableId>{f.sounding}));
    CHECK((s.chosen == std::vector<StableId>{f.bass[8], f.bass[10]}));
    CHECK(s.omittedNotes == 12 + 32 + 16);
    CHECK(s.omittedTracks.size() == 2 && s.omittedTracks[0].name == "Piano" && s.omittedTracks[0].notes == 32 &&
          s.omittedTracks[1].notes == 16);
    CHECK(s.locked.size() == 1 && s.locked[0].find(std::to_string(f.bass[9])) != std::string::npos);
    CHECK(!s.beyondEnd);

    // ---- payload: exactly the scoped notes ----
    auto p = instructionPayload(song, in, "rev_test");
    CHECK(p.ok());
    const Json& pj = p.value().payload;
    CHECK(pj["schema"].asString() == kRegionInstructionPayloadSchema);
    std::set<std::int64_t> ids;
    for (const auto& n : pj["context"]["notes"].asArray()) ids.insert(n["id"].asInt());
    std::set<std::int64_t> expected{static_cast<std::int64_t>(f.bass[8]), static_cast<std::int64_t>(f.bass[9]),
                                    static_cast<std::int64_t>(f.bass[10]), static_cast<std::int64_t>(f.bass[11]),
                                    static_cast<std::int64_t>(f.sounding)};
    CHECK(ids == expected);
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes)
            if (!expected.count(static_cast<std::int64_t>(n.id))) CHECK(!ids.count(static_cast<std::int64_t>(n.id)));
    CHECK(pj["context"]["chords"].asArray().size() == 1 && pj["context"]["chords"].asArray()[0]["symbol"].asString() == "G");
    CHECK(!pj["context"]["chords"].asArray()[0].contains("estimated"));
    Composition guessed = song;  // MG-1602
    guessed.chords[1].estimated = true;
    const auto marked = instructionPayload(guessed, in, "rev_test");
    CHECK(marked.ok() && marked.value().payload["context"]["chords"].asArray()[0]["estimated"].asBool());
    CHECK(pj["context"]["meter"].asString() == "3/4");
    CHECK(pj["omitted"]["notes"].asInt() == 60);
    const std::string& text = p.value().scopeText;
    CHECK(text.find("Bars 9-12") != std::string::npos);
    CHECK(text.find("Piano (32 notes)") != std::string::npos && text.find("Drums (16 notes)") != std::string::npos);
    CHECK(text.find("Chosen notes: 2") != std::string::npos);
    CHECK(text.find("Protected material inside") != std::string::npos && text.find("Nothing has been sent") != std::string::npos);
    CHECK(text.find("rev_test") != std::string::npos);

    // ---- diagnostics ----
    {
        RegionInstruction bad = in;
        bad.text.clear();
        bad.fromBar = 12;
        bad.toBar = 9;
        bad.tracks = {"Bass", "Cello"};
        bad.notes = {f.piano[0]};
        bad.constraints = {"two\nlines"};
        bad.role = "dj";
        auto d = resolveInstruction(song, bad);
        CHECK(!d.ok());
        CHECK(hasField(d, "text") && hasField(d, "bars") && hasField(d, "tracks[1]") && hasField(d, "notes[0]") &&
              hasField(d, "constraints[0]") && hasField(d, "role"));
        CHECK(!instructionPayload(song, bad, "x").ok() && instructionPayload(song, bad, "x").error().code == "orch.instruction.invalid");
        RegionInstruction beyond = in;
        beyond.toBar = 20;
        beyond.notes.clear();
        CHECK(resolveInstruction(song, beyond).beyondEnd);
        RegionInstruction all = in;
        all.tracks.clear();
        all.notes.clear();
        auto a = resolveInstruction(song, all);
        CHECK(a.ok() && a.tracks.size() == 3 && a.omittedTracks.empty());
    }

    // ---- results stay inside the instruction ----
    {
        NotePatch ok;
        ok.modify = {NoteModify{f.bass[8], 37, std::nullopt, std::nullopt, std::nullopt}};
        CHECK(checkInstructionPatch(song, in, ok).outcome == IngestOutcome::Accepted);
        NotePatch lastTick;
        lastTick.add = {NoteAdd{"Bass", 40, 21119, 1, 90}};
        CHECK(checkInstructionPatch(song, in, lastTick).outcome == IngestOutcome::Accepted);
        NotePatch firstOut;
        firstOut.add = {NoteAdd{"Bass", 40, 21120, 10, 90}};
        auto r1 = checkInstructionPatch(song, in, firstOut);
        CHECK(r1.outcome == IngestOutcome::Quarantined && hasCode(r1, "ingest.scope"));
        NotePatch before;
        before.add = {NoteAdd{"Bass", 40, 15359, 1, 90}};
        CHECK(checkInstructionPatch(song, in, before).outcome == IngestOutcome::Quarantined);
        NotePatch other;
        other.add = {NoteAdd{"Piano", 64, barStart(10), 100, 90}};
        auto r2 = checkInstructionPatch(song, in, other);
        CHECK(r2.outcome == IngestOutcome::Quarantined && hasCode(r2, "ingest.scope"));
        NotePatch unchosen;
        unchosen.modify = {NoteModify{f.bass[11], 31, std::nullopt, std::nullopt, std::nullopt}};
        auto r3 = checkInstructionPatch(song, in, unchosen);
        CHECK(r3.outcome == IngestOutcome::Quarantined && hasCode(r3, "ingest.instruction"));
        NotePatch removeUnchosen;
        removeUnchosen.remove = {f.bass[11]};
        CHECK(hasCode(checkInstructionPatch(song, in, removeUnchosen), "ingest.instruction"));
        NotePatch moveOut;
        moveOut.modify = {NoteModify{f.bass[10], std::nullopt, Tick{21120}, std::nullopt, std::nullopt}};
        CHECK(checkInstructionPatch(song, in, moveOut).outcome == IngestOutcome::Quarantined);
        RegionInstruction open = in;
        open.notes.clear();
        NotePatch locked;
        locked.modify = {NoteModify{f.bass[9], 30, std::nullopt, std::nullopt, std::nullopt}};
        auto r4 = checkInstructionPatch(song, open, locked);
        CHECK(r4.outcome == IngestOutcome::Quarantined && hasCode(r4, "ingest.lock"));
        NotePatch outside;
        outside.remove = {f.bass[0]};
        CHECK(checkInstructionPatch(song, open, outside).outcome == IngestOutcome::Quarantined);
        NotePatch openOk;
        openOk.modify = {NoteModify{f.bass[11], 31, std::nullopt, std::nullopt, std::nullopt}};
        CHECK(checkInstructionPatch(song, open, openOk).outcome == IngestOutcome::Accepted);
        // Region locks (MG-443) are respected through the shared check.
        Composition withRegion = song;
        RegionLock rl;
        rl.id = "rl1";
        rl.start = barStart(12);
        rl.end = barStart(13);
        rl.reason = "final bass fill";
        CHECK(setRegionLocks(withRegion, {rl}).ok());
        auto rs = resolveInstruction(withRegion, open);
        bool listed = false;
        for (const auto& l : rs.locked) listed = listed || l.find("final bass fill") != std::string::npos;
        CHECK(listed);
        CHECK(checkInstructionPatch(withRegion, open, openOk).outcome == IngestOutcome::Quarantined);
    }

    // ---- JSON round trip ----
    {
        auto back = regionInstructionFromJson(regionInstructionToJson(in));
        CHECK(back.ok() && back.value() == in);
        CHECK(!regionInstructionFromJson(Json::parse("{\"schema\":\"x\"}").value()).ok());
    }

    // ---- durable records ----
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids2;
    auto svc = ws::WorkspaceService::create(store, "regions", ids2).take();
    auto person = ws::DocumentBridge::attach(svc).take();
    CHECK(person.edit(song, "seed").ok());
    const auto head = svc.snapshot("main").take();
    const std::size_t before = events(store);
    (void)resolveInstruction(head.envelope.score, in);
    (void)instructionPayload(head.envelope.score, in, head.revision.id.str());
    (void)checkInstructionPatch(head.envelope.score, in, NotePatch{});
    CHECK(events(store) == before);
    CHECK(saveRegionInstruction(svc, ids2, "main", in, TaskActor::agent("bass_specialist"), ws::UtcTime{1}).error().code ==
          "orch.instruction.not_permitted");
    RegionInstruction bad = in;
    bad.text.clear();
    CHECK(saveRegionInstruction(svc, ids2, "main", bad, TaskActor::user(), ws::UtcTime{1}).error().code == "orch.instruction.invalid");
    CHECK(events(store) == before);
    auto saved = saveRegionInstruction(svc, ids2, "main", in, TaskActor::user(), ws::UtcTime{1700000000000});
    CHECK(saved.ok() && saved.value().revision == head.revision.id && saved.value().token == head.token.str());
    CHECK(saved.value().summary.find("bars 9-12, Bass, 2 chosen notes") == 0);
    CHECK(svc.snapshot("main").take().token.str() == head.token.str());
    auto list = listRegionInstructions(svc).take();
    CHECK(list.size() == 1 && list[0].instruction == in && list[0].hash == saved.value().hash);
    {
        auto reopened = ws::WorkspaceService::open(store, ids2).take();
        auto l2 = listRegionInstructions(reopened).take();
        CHECK(l2.size() == 1 && l2[0].instruction == in && l2[0].revision == head.revision.id && l2[0].summary == list[0].summary);
        CHECK(loadRegionInstruction(reopened, saved.value().hash).ok());
        CHECK(loadRegionInstruction(reopened, "nope").error().code == "orch.instruction.unknown");
    }
    {
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids2).take();
        const std::size_t n = events(store);
        CHECK(saveRegionInstruction(ro, ids2, "main", in, TaskActor::user(), ws::UtcTime{2}).error().code == "ws.service.read_only");
        CHECK(events(store) == n && listRegionInstructions(ro).take().size() == 1);
        store.setReadOnly(false);
    }
    {
        CHECK(store.corruptBlobForTest(saved.value().hash, "{}"));
        CHECK(listRegionInstructions(svc).error().code == "orch.instruction.damaged");
    }

    // ---- 100,000-note timing ----
    {
        Composition big;
        for (int t = 0; t < 20; ++t) {
            Track tr;
            tr.id = big.allocateId();
            tr.name = "T" + std::to_string(t);
            for (int i = 0; i < 5000; ++i) tr.notes.push_back({big.allocateId(), Tick(i) * 240, 200, 40 + i % 40, 80});
            big.tracks.push_back(tr);
        }
        RegionInstruction bi;
        bi.text = "denser";
        bi.fromBar = 100;
        bi.toBar = 200;
        bi.tracks = {"T3", "T7"};
        const auto t0 = std::chrono::steady_clock::now();
        auto bp = instructionPayload(big, bi, "big");
        const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        CHECK(bp.ok() && bp.value().scope.inScope.size() == 2 * 101 * 8);
        std::printf("resolve + payload for 100,000 notes: %.1f ms\n", ms);
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
        CHECK(ms < 200.0);
#endif
    }

    std::printf("region_instructions_check: OK\n");
    return 0;
}
