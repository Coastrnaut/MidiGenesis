// MG-1609 backlog.cap_0223.ac02_clips_arranged_into_form: idea clips kept as versions (a named version, a branch head
// and a revision id) are arranged as Verse, Chorus, Verse, Chorus, Bridge, Chorus into one stored version with six
// numbered sections at consecutive bars, each holding its clip's notes and chords (a note and a chord cut at a clip end),
// the form "ABABCB" (not a plain join of the clips), and refusals (metre, unknown clip, range, empty form, limits, stale
// head) that store nothing. Qt-free, in-memory workspace.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/arrange/clip_form.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::ws;
using namespace mg::arrange;

constexpr Tick kBar = 1920;

// Two tracks with fixed ids; `base` pitch offsets one sketch from another; one note per beat for `bars` bars.
Composition sketch(int base, int bars, bool longLast = false) {
    Composition c;
    c.title = "Sketch";
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = static_cast<StableId>(k + 1);
        t.name = k == 0 ? "Bass" : "Lead";
        t.role = k == 0 ? TrackRole::Bass : TrackRole::Lead;
        t.channel = k;
        c.tracks.push_back(t);
    }
    c.nextId = 3;
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < bars * 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 240;
            n.pitch = base + (k == 0 ? 0 : 24) + i % 4;
            c.tracks[k].notes.push_back(n);
        }
    if (longLast) c.tracks[1].notes.back().duration = 960;  // lasts past the end of the sketch's last bar
    for (int b = 0; b < bars; ++b) {
        ChordEvent ch;
        ch.start = b * kBar;
        ch.duration = longLast && b == bars - 1 ? 2 * kBar : kBar;
        ch.symbol = "S" + std::to_string(base) + "_" + std::to_string(b);
        c.chords.push_back(ch);
    }
    return c;
}

using NoteKey = std::tuple<Tick, int, Tick, int>;
std::vector<NoteKey> notesIn(const Composition& c, StableId track, Tick from, Tick to, Tick shift) {
    std::vector<NoteKey> out;
    for (const auto& t : c.tracks)
        if (t.id == track)
            for (const auto& n : t.notes)
                if (n.start >= from && n.start < to) out.emplace_back(n.start - shift, n.pitch, n.duration, n.velocity);
    return out;
}

std::size_t versions(WorkspaceService& s) { return s.graph().take().size(); }

int run() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    auto main = DocumentBridge::attach(svc).take();
    // Verse idea: 8 bars written, the clip takes bars 3..6 (4 bars). Named version "verse idea".
    CHECK(main.edit(sketch(40, 8), "verse sketch").ok());
    const Composition verse = main.score();
    CHECK(svc.nameVersion(main.head().revision.id.str(), "verse idea", Actor::user()).ok());
    // Chorus idea: 4 bars, its last lead note and chord last past bar 4. Kept by revision id.
    CHECK(main.edit(sketch(50, 4, true), "chorus sketch").ok());
    const Composition chorus = main.score();
    const std::string chorusRev = main.head().revision.id.str();
    // Bridge idea on its own branch: 2 bars.
    CHECK(svc.createBranch("bridge sketch", BranchKind::Alternative, "main", Actor::user()).ok());
    auto bridgeBranch = DocumentBridge::attach(svc, "bridge sketch").take();
    CHECK(bridgeBranch.edit(sketch(60, 2), "bridge sketch").ok());
    const Composition bridge = bridgeBranch.score();

    const std::vector<IdeaClip> clips = {{"verse", "verse idea", 2, 4}, {"chorus", chorusRev, 0, 4}, {"bridge", "bridge sketch", 0, 2}};
    auto sources = resolveClips(svc, clips);
    CHECK(sources.ok() && sources->size() == 3);
    const std::vector<FormSlot> form = {{"verse", "verse", ""}, {"chorus", "chorus", ""}, {"verse", "verse", ""},
                                        {"chorus", "chorus", ""}, {"bridge", "bridge", ""}, {"chorus", "chorus", "Last chorus"}};
    const std::string token = main.token();
    auto a = arrangeClips(main.score(), sources.value(), form);
    CHECK(a.ok());
    CHECK(a->form == "ABABCB");
    CHECK((a->clips == std::vector<std::string>{"verse", "chorus", "bridge"}));
    // Sections: one per slot, numbered labels per type, consecutive bars of each clip's length.
    const std::vector<std::tuple<std::string, std::string, int, int>> want = {
        {"Verse 1", "verse", 0, 4}, {"Chorus 1", "chorus", 4, 4}, {"Verse 2", "verse", 8, 4},
        {"Chorus 2", "chorus", 12, 4}, {"Bridge 1", "bridge", 16, 2}, {"Last chorus", "chorus", 18, 4}};
    CHECK(a->song.sections.size() == want.size());
    for (std::size_t i = 0; i < want.size(); ++i) {
        const Section& s = a->song.sections[i];
        CHECK(std::make_tuple(s.label, s.type, s.startBar, s.bars) == want[i]);
    }
    // Each section holds its clip's notes, moved to it (the chorus clip's long note cut at the clip end: 3 cuts with the chord).
    struct Src { const Composition* song; int start; };
    const Src srcOf[] = {{&verse, 2}, {&chorus, 0}, {&verse, 2}, {&chorus, 0}, {&bridge, 0}, {&chorus, 0}};
    for (std::size_t i = 0; i < want.size(); ++i) {
        const int sb = std::get<2>(want[i]), bars = std::get<3>(want[i]);
        for (StableId track : {StableId(1), StableId(2)}) {
            auto got = notesIn(a->song, track, sb * kBar, (sb + bars) * kBar, sb * kBar);
            auto exp = notesIn(*srcOf[i].song, track, srcOf[i].start * kBar, (srcOf[i].start + bars) * kBar, srcOf[i].start * kBar);
            if (srcOf[i].song == &chorus && track == 2) std::get<2>(exp.back()) = 480;  // cut at the clip end
            CHECK(got == exp);
            CHECK(!got.empty());
        }
    }
    CHECK(a->shortened == 3 * 2);  // the chorus is used three times: one note and one chord cut each time
    CHECK(a->song.chords.size() == 4 + 4 + 4 + 4 + 2 + 4);
    CHECK(a->song.chords[4].start == 4 * kBar && a->song.chords[4].symbol == "S50_0");
    CHECK(a->song.chords[7].duration == kBar);  // cut at the chorus clip end
    // The song keeps the head's tempo and metre; it is not the clips joined end to end (the verse comes back after the chorus).
    CHECK(a->song.timeMap.ppq() == main.score().timeMap.ppq());
    CHECK(a->song.totalBars() == 22);

    // Stored as one version by the person, with the form in its reason.
    const std::size_t v0 = versions(svc);
    auto stored = storeClipArrangement(main, token, a.value());
    CHECK(stored.ok());
    CHECK(versions(svc) == v0 + 1);
    auto head = svc.snapshot("main").take();
    CHECK(head.envelope.score.sections == a->song.sections);
    auto meta = svc.revisionMetadata(head.revision.id.str()).take();
    CHECK(meta.author == "user" && meta.rationale.find("form ABABCB") != std::string::npos);

    // Refusals: nothing stored.
    const std::size_t v1 = versions(svc);
    CHECK(CODE(storeClipArrangement(main, token, a.value()), "ws.service.stale"));  // the head moved since `token`
    CHECK(CODE(arrangeClips(main.score(), sources.value(), {}), "arrange.form_empty"));
    CHECK(CODE(arrangeClips(main.score(), sources.value(), {{"outro", "outro", ""}}), "arrange.clip_unknown"));
    CHECK(CODE(arrangeClips(main.score(), sources.value(), std::vector<FormSlot>(65, FormSlot{"bridge", "bridge", ""})), "arrange.form_limit"));
    CHECK(arrangeClips(main.score(), sources.value(), std::vector<FormSlot>(64, FormSlot{"verse", "verse", ""})).ok());  // 64 slots, 256 bars
    {
        std::vector<ClipSource> big = sources.value();
        big[0].bars = 64;  // 17 slots of 64 bars = 1,088 bars
        CHECK(CODE(arrangeClips(main.score(), big, std::vector<FormSlot>(17, FormSlot{"verse", "verse", ""})), "arrange.form_limit"));
    }
    CHECK(CODE(arrangeClips(main.score(), sources.value(), {{"verse", "", ""}}), "arrange.form_limit"));
    {
        std::vector<ClipSource> odd = sources.value();
        odd[2].song.timeMap.setMeter(0, 3, 4);
        CHECK(CODE(arrangeClips(main.score(), odd, {{"bridge", "bridge", ""}}), "arrange.clip_meter"));
    }
    CHECK(CODE(resolveClips(svc, {{"x", "no such version", 0, 1}}), "arrange.clip_unknown"));
    CHECK(CODE(resolveClips(svc, {{"x", "verse idea", 6, 4}}), "arrange.clip_range"));
    CHECK(CODE(resolveClips(svc, {{"x", "verse idea", 0, 0}}), "arrange.clip_range"));
    CHECK(CODE(resolveClips(svc, {{"x", "verse idea", 0, 1}, {"x", "verse idea", 1, 1}}), "arrange.clip_unknown"));
    CHECK(versions(svc) == v1);
    return 0;
}

}  // namespace

MG_TEST_MAIN(clip_form_check) {
    if (int r = run()) return r;
    std::printf("clip_form_check: OK\n");
    return 0;
}
