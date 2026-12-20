// MG-1573 (CAP-0204 AC-1): recording with a count-in. The count-in plan plays clicks (and drums when chosen) for the
// count-in only; the take starts after it and drops notes begun during it (also a note held across its end); notes
// played on the beats after it (with up to 20 ms of human timing error) land within one sixteenth of the beat; the song
// after the take and its exported MIDI file hold no click or count-in drum note. Count-in off is unchanged. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <set>

#include "midigenesis/midi/count_in.h"
#include "midigenesis/midi/live.h"
#include "midigenesis/midi/recording.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::midi;

Composition song(int num = 4) {
    Composition c;
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, num, 4);
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.notes.push_back({c.allocateId(), 0, 480, 55, 90});
    c.tracks.push_back(lead);
    return c;
}

live::ShortMessage msg(bool on, int pitch, std::int64_t ms) {
    live::ShortMessage m;
    m.kind = on ? live::MessageKind::NoteOn : live::MessageKind::NoteOff;
    m.data1 = pitch;
    m.data2 = on ? 100 : 0;
    m.timeMs = ms;
    return m;
}

int countNotes(const SmfFile& f) {
    int n = 0;
    for (const auto& t : f.tracks)
        for (const auto& e : t.events)
            if ((e.status & 0xF0) == 0x90 && e.data.size() == 2 && e.data[1] > 0) ++n;
    return n;
}

}  // namespace

MG_TEST_MAIN(record_count_in_check) {
    // ---- the plan: 1 bar in 4/4 at 120 BPM: 4 clicks over 2 s, accent first; drums add a kick and 8 hi-hats ----
    const Composition s = song();
    auto p1 = countin::countInPlan(s, 1920 * 2, {1, false});
    CHECK(p1.ok());
    const auto& plan = p1.value();
    CHECK(plan.lengthMs == 2000 && plan.beats == 4 && plan.click.tracks.size() == 1);
    const auto& clicks = plan.click.tracks[0].notes;
    CHECK(clicks.size() == 4 && plan.click.tracks[0].channel == countin::kChannel);
    CHECK(clicks[0].pitch == countin::kAccentPitch && clicks[1].pitch == countin::kClickPitch && clicks[3].start == 1440);
    auto p2 = countin::countInPlan(s, 0, {2, true});
    CHECK(p2.ok() && p2.value().lengthMs == 4000 && p2.value().beats == 8);
    int kicks = 0, hats = 0;
    for (const auto& n : p2.value().click.tracks[0].notes) {
        kicks += n.pitch == countin::kKickPitch;
        hats += n.pitch == countin::kHatPitch;
    }
    CHECK(kicks == 2 && hats == 16);
    auto p3 = countin::countInPlan(song(3), 0, {1, false});
    CHECK(p3.ok() && p3.value().beats == 3 && p3.value().lengthMs == 1500);  // 3/4: 3 clicks
    auto p0 = countin::countInPlan(s, 0, {0, false});
    CHECK(p0.ok() && p0.value().lengthMs == 0 && p0.value().click.tracks.empty());
    CHECK(!countin::countInPlan(s, 0, {3, false}).ok() && countin::countInPlan(s, 0, {3, false}).error().code == "record.count_in");
    CHECK(countin::countInText({1, false}) == "Count-in: 1 bar" && countin::countInText({2, true}) == "Count-in: 2 bars, with drums");

    // ---- the take: started at 10 000 ms with a 1-bar count-in; the take clock starts at 12 000 ms ----
    const std::int64_t pressed = 10000, origin = pressed + plan.lengthMs;
    recording::TakeCapture cap;
    cap.start(origin, recording::BeforeOrigin::Drop);
    cap.feed(msg(true, 40, pressed + 500));   // played during the count-in: dropped
    cap.feed(msg(false, 40, pressed + 700));
    cap.feed(msg(true, 41, origin - 30));     // held across the end of the count-in: dropped
    const int jitter[] = {0, 18, -20, 12, -7, 20, -15, 9};
    for (int b = 0; b < 8; ++b) {  // eight notes on the beats after the count-in, up to 20 ms early or late
        const std::int64_t on = origin + b * 500 + jitter[b];
        cap.feed(msg(true, 60 + b, on));
        if (b == 0) cap.feed(msg(false, 41, origin + 100));  // the held count-in note is released during the take
        cap.feed(msg(false, 60 + b, on + 250));
    }
    const auto take = cap.finish(origin + 5000);
    CHECK(take.size() == 8);
    for (const auto& n : take) CHECK(n.pitch >= 60);
    const Tick recordTick = 1920 * 2;
    const auto notes = recording::takeToNotes(take, s.timeMap, recordTick);
    const Tick sixteenth = s.timeMap.ppq() / 4;
    Tick worst = 0;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const Tick beat = recordTick + static_cast<Tick>(i) * 480;
        const Tick off = std::abs(notes[i].start - beat);
        worst = std::max(worst, off);
        CHECK(off <= sixteenth);
    }
    CHECK(notes.front().start >= recordTick - sixteenth);  // the take does not start during the count-in
    std::printf("take: %zu notes kept, 2 count-in notes dropped, worst placement %lld ticks (grid %lld)\n", notes.size(),
                static_cast<long long>(worst), static_cast<long long>(sixteenth));

    // ---- the default rule is unchanged: a note before the origin counts as at the origin ----
    recording::TakeCapture old;
    old.start(1000);
    old.feed(msg(true, 50, 900));
    old.feed(msg(false, 50, 1200));
    const auto oldTake = old.finish(1500);
    CHECK(oldTake.size() == 1 && oldTake[0].onMs == 0);

    // ---- keep and export: only the song's notes, no click or count-in drum note ----
    Composition kept = s;
    CHECK(recording::applyTake(kept, kept.tracks[0].id, notes).ok());
    CHECK(kept.tracks.size() == 1 && kept.tracks[0].notes.size() == 9);
    std::set<int> pitches;
    for (const auto& n : kept.tracks[0].notes) pitches.insert(n.pitch);
    for (int click : {countin::kAccentPitch, countin::kClickPitch, countin::kKickPitch, countin::kHatPitch, 40, 41})
        CHECK(!pitches.count(click));
    const auto bytes = writeSmf(compositionToSmf(kept));
    auto back = readSmf(bytes);
    CHECK(back.ok());
    CHECK(countNotes(back.value()) == 9);
    for (const auto& t : back.value().tracks)
        for (const auto& e : t.events) CHECK(!((e.status & 0xF0) == 0x90 && (e.status & 0x0F) == countin::kChannel));
    std::printf("export: %d notes, none on the count-in channel\n", countNotes(back.value()));
    std::printf("record_count_in_check: OK\n");
    return 0;
}
