// MG-2204 core.album_cues: the album cue sheet and the transition preview (specs/2204-mg-2204-rs-001-residual-no-cue-sheet-or-
// transition-preview-in-src-gi). Constructed songs with known note times:
//   1. seconds parsing and the clock text;
//   2. cue sheet: lengths through tempo changes (8 s, 10 s, 6 s), starts with the default 2 s gap, a gap list, the last
//      gap 0, an empty album, refusals (gap out of range, list of the wrong length, a track without a song), CSV quoting;
//   3. transition: the notes of the last 3 s of song A and the first 4 s of song B, a note cut at the window edge, the
//      second part at window length + gap, B's tempo at its start, the notes at the expected ticks, the SMF read back;
//   4. sounds: a shared channel with another program moves to a free channel; with no free channel, and for drums, the
//      program is sent again where the second part starts; controllers in force at the window start are carried; the
//      program in force at the window start is the track's program;
//   5. planted faults: a preview with a note outside the windows, and one without the program re-send, are rejected by
//      the same checks;
//   6. refusals (tail 0, head over 600 s, gap over 600 s) and byte-identical SMF on a second run.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/composer/album_cues.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::album;

namespace {

// `count` notes one quarter apart from tick 0 on one track; tempo `bpm`.
Composition song(int count, double bpm, int channel = 0, int program = 0, int basePitch = 60) {
    Composition c;
    c.timeMap.setTempo(0, bpm);
    mg::Track t;
    t.id = c.allocateId();
    t.name = "lead";
    t.channel = channel;
    t.program = program;
    for (int i = 0; i < count; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = static_cast<Tick>(i) * 480;
        n.duration = 480;
        n.pitch = basePitch + i % 24;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

Album albumOf(std::size_t n) {
    Album a;
    a.title = "Test";
    for (std::size_t i = 0; i < n; ++i) {
        album::Track t;
        t.id = "t" + std::to_string(i + 1);
        t.title = "Song " + std::to_string(i + 1);
        a.tracks.push_back(t);
    }
    return a;
}

double sec(const Composition& c, Tick t) { return c.timeMap.tickToSeconds(t); }

// Every note of the preview lies inside one of the two parts: [0, wa] or [startB, startB + wb] seconds.
bool notesInsideWindows(const TransitionPreview& p) {
    const double wa = (p.from.toMs - p.from.fromMs) / 1000.0, sb = p.secondStartsMs / 1000.0, wb = (p.to.toMs - p.to.fromMs) / 1000.0;
    for (const auto& t : p.song.tracks)
        for (const auto& n : t.notes) {
            const double s = sec(p.song, n.start), e = sec(p.song, n.end());
            const bool inA = s >= -0.002 && e <= wa + 0.002, inB = s >= sb - 0.002 && e <= sb + wb + 0.002;
            if (!inA && !inB) return false;
        }
    return true;
}

// The program a channel plays at `tick`: track programs at tick 0 in track order, then program changes in time order.
int programAt(const Composition& c, int channel, Tick tick) {
    int prog = -1;
    Tick bestTick = -1;
    for (const auto& t : c.tracks)
        if (t.channel == channel) {
            if (bestTick <= 0) {
                prog = t.program;
                bestTick = 0;
            }
            for (const auto& ce : t.controls)
                if (ce.type == ControlType::ProgramChange && ce.tick <= tick && ce.tick >= bestTick) {
                    prog = ce.a;
                    bestTick = ce.tick;
                }
        }
    return prog;
}

// Each track of the second part plays with its own program where its first note sounds.
bool secondPartSounds(const TransitionPreview& p, const std::vector<int>& programs) {
    std::size_t k = 0;
    for (const auto& t : p.song.tracks) {
        if (t.name.rfind("2: ", 0) != 0) continue;
        if (k >= programs.size() || t.notes.empty()) return false;
        if (programAt(p.song, t.channel, t.notes.front().start) != programs[k]) return false;
        ++k;
    }
    return k == programs.size();
}

}  // namespace

MG_TEST_MAIN(album_cues_check) {
    // 1. parsing and clock text.
    CHECK(parseSecondsMs("2") == 2000);
    CHECK(parseSecondsMs("1.5") == 1500);
    CHECK(parseSecondsMs("0.125") == 125);
    CHECK(parseSecondsMs("600") == 600000);
    for (const char* bad : {"", "1.2345", "-1", ".5", "1.", "1e3", "1,5", " 1"}) CHECK(!parseSecondsMs(bad));
    CHECK(clockText(0) == "0:00:00.000");
    CHECK(clockText(3723456) == "1:02:03.456");

    // 2. cue sheet.
    const Composition a = song(16, 120.0);         // 8 s
    const Composition b = song(10, 60.0, 0, 33);   // 10 s
    Composition c = song(8, 120.0);                 // 2 s at 120, then 4 s at 60 = 6 s
    c.timeMap.setTempo(1920, 60.0);
    CHECK(songLengthMs(a) == 8000 && songLengthMs(b) == 10000 && songLengthMs(c) == 6000);
    CHECK(songLengthMs(Composition{}) == 0);
    Album three = albumOf(3);
    three.tracks[1].title = "Hello, \"World\"";
    const std::vector<const Composition*> scores{&a, &b, &c};
    const std::vector<std::string> revs{"rev_a", "rev_b", "rev_c"};
    {
        auto s = cueSheet(three, scores, revs, {});
        CHECK(s.ok());
        CHECK(s->rows.size() == 3 && s->gapRule == "album");
        CHECK(s->rows[0].startMs == 0 && s->rows[1].startMs == 10000 && s->rows[2].startMs == 22000);
        CHECK(s->rows[0].gapMs == 2000 && s->rows[1].gapMs == 2000 && s->rows[2].gapMs == 0);
        CHECK(s->totalMs == 28000);
        CHECK(s->rows[1].songRevision == "rev_b" && s->rows[2].position == 3);
        const std::string csv = cueSheetCsv(s.value());
        CHECK(csv == "position,id,title,start,start_seconds,length_seconds,gap_seconds\n"
                     "1,t1,Song 1,0:00:00.000,0.000,8.000,2.000\n"
                     "2,t2,\"Hello, \"\"World\"\"\",0:00:10.000,10.000,10.000,2.000\n"
                     "3,t3,Song 3,0:00:22.000,22.000,6.000,0.000\n");
        const Json j = cueSheetJson(s.value());
        CHECK(j["schema"].asString() == kCueSheetSchema);
        CHECK(j["rows"].asArray()[1]["start"].asString() == "0:00:10.000" && j["rows"].asArray()[2]["start_seconds"].asDouble() == 22.0);
        CHECK(j.dump() == cueSheetJson(cueSheet(three, scores, revs, {}).value()).dump());
    }
    {
        CueOptions o;
        o.gapsMs = std::vector<std::int64_t>{1000, 500};
        auto s = cueSheet(three, scores, revs, o);
        CHECK(s.ok() && s->gapRule == "list");
        CHECK(s->rows[1].startMs == 9000 && s->rows[2].startMs == 19500 && s->rows[2].gapMs == 0);
        o.gapsMs = std::vector<std::int64_t>{1000};
        CHECK(cueSheet(three, scores, revs, o).error().code == "studio.usage.gap");
        o.gapsMs = std::vector<std::int64_t>{1000, 600001};
        CHECK(cueSheet(three, scores, revs, o).error().code == "studio.usage.gap");
        CueOptions g;
        g.gapMs = 600001;
        CHECK(cueSheet(three, scores, revs, g).error().code == "studio.usage.gap");
        g.gapMs = 0;
        CHECK(cueSheet(three, scores, revs, g)->rows[2].startMs == 18000);
    }
    {
        const std::vector<const Composition*> missing{&a, nullptr, &c};
        auto s = cueSheet(three, missing, revs, {});
        CHECK(!s.ok() && s.error().code == "ws.album.cue_track" && s.error().message.find("'t2'") != std::string::npos);
        auto empty = cueSheet(albumOf(0), {}, {}, {});
        CHECK(empty.ok() && empty->rows.empty() && empty->totalMs == 0);
        auto one = cueSheet(albumOf(1), {&a}, {"rev_a"}, {});
        CHECK(one.ok() && one->rows.size() == 1 && one->rows[0].gapMs == 0);
    }

    // 3. transition: last 3 s of A (notes at 5.0 .. 7.5 s, plus a long note 4.0-6.0 s cut to 5.0-6.0 s) and the first 4 s
    // of B (notes at 0, 1, 2, 3 s at 60 bpm), gap 2 s -> B starts at 5 s.
    Composition a2 = a;
    {
        Note longNote;
        longNote.id = a2.allocateId();
        longNote.start = 8 * 480;  // 4.0 s
        longNote.duration = 4 * 480;  // to 6.0 s
        longNote.pitch = 40;
        a2.tracks[0].notes.push_back(longNote);
        a2.tracks[0].sortEvents();
    }
    TransitionOptions opt;
    opt.tailMs = 3000;
    opt.headMs = 4000;
    opt.gapMs = 2000;
    auto p = transitionPreview(a2, b, opt);
    CHECK(p.ok());
    CHECK(p->from.fromMs == 5000 && p->from.toMs == 8000 && p->to.fromMs == 0 && p->to.toMs == 4000);
    CHECK(p->secondStartsMs == 5000);
    CHECK(p->from.notes == 7 && p->to.notes == 4);
    CHECK(p->song.tracks.size() == 2);
    CHECK(p->song.tracks[0].name == "1: lead" && p->song.tracks[1].name == "2: lead");
    CHECK(p->song.timeMap.ppq() == kTransitionPpq);
    CHECK(p->song.timeMap.tempos().size() == 2);
    CHECK(p->song.timeMap.tempos()[1].tick == 4800 && p->song.timeMap.tempos()[1].microsPerQuarter == 1000000);
    CHECK(std::abs(p->from.startBpm - 120.0) < 1e-9 && std::abs(p->to.startBpm - 60.0) < 1e-9);
    {
        const auto& ta = p->song.tracks[0];
        const Note* cut = nullptr;
        for (const auto& n : ta.notes)
            if (n.pitch == 40) cut = &n;
        CHECK(cut && cut->start == 0 && cut->duration == 960);  // 5.0-6.0 s of A -> 0-1 s
        for (const auto& n : ta.notes)
            if (n.pitch != 40) CHECK(n.start % 480 == 0 && n.duration == 480);  // 0.5 s apart at 120 bpm, 480 ppq
        const auto& tb = p->song.tracks[1];
        for (std::size_t k = 0; k < tb.notes.size(); ++k) CHECK(tb.notes[k].start == 4800 + static_cast<Tick>(k) * 480);
        CHECK(std::abs(sec(p->song, tb.notes[3].start) - 8.0) < 1e-9);
    }
    CHECK(notesInsideWindows(p.value()));
    const Json rep = transitionJson(p.value(), opt.gapMs);
    CHECK(rep["schema"].asString() == kTransitionSchema && rep["second_part_starts_at"].asDouble() == 5.0);
    CHECK(rep["from"]["window_seconds"].asArray()[0].asDouble() == 5.0 && rep["to"]["notes"].asInt() == 4);
    {
        const auto bytes = midi::writeSmf(midi::compositionToSmf(p->song));
        auto back = midi::readSmf(bytes);
        CHECK(back.ok());
        midi::ImportReport ir;
        auto song = midi::smfToComposition(back.value(), ir);
        CHECK(song.ok());
        std::size_t notes = 0;
        for (const auto& t : song->tracks) notes += t.notes.size();
        CHECK(notes == 11);
        CHECK(bytes == midi::writeSmf(midi::compositionToSmf(transitionPreview(a2, b, opt)->song)));  // byte-identical rerun
    }
    // A song shorter than the window is taken whole.
    {
        TransitionOptions w;
        w.tailMs = 600000;
        w.headMs = 600000;
        auto whole = transitionPreview(a, b, w);
        CHECK(whole.ok() && whole->from.fromMs == 0 && whole->from.toMs == 8000 && whole->to.toMs == 10000);
        CHECK(whole->from.notes == 16 && whole->to.notes == 10 && whole->secondStartsMs == 10000);
    }

    // 4. sounds. B (program 33 on channel 0) after A (program 0 on channel 0): B moves to the free channel 1.
    CHECK(p->song.tracks[0].channel == 0 && p->song.tracks[1].channel == 1 && p->song.tracks[1].program == 33);
    CHECK(!p->channels[1].programResent);
    CHECK(secondPartSounds(p.value(), {33}));
    // No free channel: A uses every melodic channel; B's track keeps channel 0 and its program is sent again.
    Composition full = a;
    for (int ch = 1; ch < 16; ++ch) {
        if (ch == kPercussionChannel) continue;
        mg::Track t = a.tracks[0];
        t.id = full.allocateId();
        t.channel = ch;
        t.program = ch;
        t.name = "part" + std::to_string(ch);
        full.tracks.push_back(t);
    }
    auto shared = transitionPreview(full, b, opt);
    CHECK(shared.ok());
    const auto& last = shared->song.tracks.back();
    CHECK(last.name == "2: lead" && last.channel == 0 && last.program == 0 && shared->channels.back().programResent);
    CHECK(secondPartSounds(shared.value(), {33}));
    CHECK(programAt(shared->song, 0, 0) == 0);  // the first part keeps its sound
    // Drums: two different kits on channel 9; the second kit is sent again where the second part starts.
    {
        const Composition da = song(16, 120.0, kPercussionChannel, 0, 36);
        const Composition db = song(10, 60.0, kPercussionChannel, 25, 36);
        auto d = transitionPreview(da, db, opt);
        CHECK(d.ok() && d->song.tracks[1].channel == kPercussionChannel && d->channels[1].programResent);
        CHECK(secondPartSounds(d.value(), {25}));
    }
    // Controllers and the program in force at the window start (A: program 5 from 2 s, CC7 100 at 0 s and 80 at 6 s).
    {
        Composition ac = a;
        ac.tracks[0].controls = {{0, ControlType::ControlChange, 7, 100}, {4 * 480, ControlType::ProgramChange, 5, 0},
                                 {12 * 480, ControlType::ControlChange, 7, 80}};
        auto q = transitionPreview(ac, b, opt);
        CHECK(q.ok());
        const auto& t = q->song.tracks[0];
        CHECK(t.program == 5);
        CHECK(t.controls.size() == 2);
        CHECK(t.controls[0].tick == 0 && t.controls[0].a == 7 && t.controls[0].b == 100);
        CHECK(t.controls[1].tick == 960 && t.controls[1].b == 80);
        // B (program 33) now meets program 5 on channel 0 and moves to channel 1.
        CHECK(q->song.tracks[1].channel == 1);
    }

    // 5. planted faults are rejected by the same checks.
    {
        TransitionPreview outside = p.value();
        Note stray;
        stray.start = 3 * 960;  // 3.0-3.5 s: inside the gap (window A ends at 3 s, B starts at 5 s)
        stray.duration = 480;
        outside.song.tracks[0].notes.push_back(stray);
        CHECK(!notesInsideWindows(outside));
        TransitionPreview noResend = shared.value();
        auto& ctl = noResend.song.tracks.back().controls;
        ctl.erase(std::remove_if(ctl.begin(), ctl.end(), [](const ControlEvent& ce) { return ce.type == ControlType::ProgramChange; }), ctl.end());
        CHECK(!secondPartSounds(noResend, {33}));
    }

    // 6. refusals.
    {
        TransitionOptions o = opt;
        o.tailMs = 0;
        CHECK(transitionPreview(a, b, o).error().code == "studio.usage.window");
        o = opt;
        o.headMs = 600001;
        CHECK(transitionPreview(a, b, o).error().code == "studio.usage.window");
        o = opt;
        o.gapMs = 600001;
        CHECK(transitionPreview(a, b, o).error().code == "studio.usage.gap");
    }

    std::printf("album_cues_check: OK\n");
    return 0;
}
