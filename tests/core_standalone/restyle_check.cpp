// MG-1473 core.melody.restyle_bars_keeps_relations: restyling selected bars changes only those bars and keeps their
// motif relations.
//   1. C major, bars 1-6: bar 1 a motif, bars 2 and 3 its sequence one scale step up each, bar 4 another figure, bar 5
//      its repetition, bar 6 outside the selection. Restyling bars 1-5: bar 6 and everything after come back exactly;
//      bars 2-3 are still sequences (+1 step each) of the restyled bars before them and bar 5 still repeats bar 4
//      (same onsets and durations; pitches by the same scale steps); the selection changed; the report lists the
//      three relations and the two chain heads (bars 1 and 4);
//   2. the same seed gives the same notes;
//   3. a locked note in the selection is refused; a bad selection is refused.
// Lead second read 2026-12-13 01:02:
//   4. bar 5 repeats bar 4 at velocity 60 (bar 4 at 90): after the restyle bar 5 keeps velocity 60;
//   5. every amount 0: the notes come back exactly, a note held across a bar line included;
//   6. octave 1 (pitch only) on a note held over the bar line: its duration is not cut;
//   7. an anticipation a sixteenth before a bar line, pushed onto the bar line by syncopation 1: the original note is
//      kept (kept_original), nothing vanishes.
// Lead 2026-12-13 01:38 (a split note with one piece outside the bar):
//   8. a half note on beat 4 held over the bar line, neighbour 1: the neighbour piece would start on the bar line, so
//      both pieces go and the original note comes back once (kept_original 1);
//   9. a note 30 ticks (under a 32nd) before the bar line, ornament 1: the main piece would move past the bar line, so
//      the grace and the main piece go and the original note comes back once.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: restyle_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <vector>

#include "midigenesis/generators/restyle.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {
std::vector<Note> bar(int b, std::vector<std::pair<int, int>> onsetsAndPitches, Tick dur) {
    std::vector<Note> v;
    for (const auto& [q, p] : onsetsAndPitches) v.push_back(Note{0, static_cast<Tick>(b) * 1920 + static_cast<Tick>(q) * 480, dur, p, 90});
    return v;
}
std::vector<Note> inBar(const std::vector<Note>& v, int b) {
    std::vector<Note> o;
    for (const auto& n : v)
        if (n.start >= b * 1920 && n.start < (b + 1) * 1920) o.push_back(n);
    std::stable_sort(o.begin(), o.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
    return o;
}
// The two bars have the same rhythm and every pitch moved by `steps` scale steps (a pitch out of the scale by the
// semitones its nearest scale pitch moves). C major, pitches >= 0.
bool related(const std::vector<Note>& x, const std::vector<Note>& y, int steps, const Context& ctx) {
    if (x.empty() || x.size() != y.size()) return false;
    const theory::Scale s = ctx.scale();
    for (std::size_t i = 0; i < x.size(); ++i) {
        if (x[i].start + 1920 != y[i].start || x[i].duration != y[i].duration) return false;
        const int sx = theory::snapToScale(x[i].pitch, 0, s);
        const int deg = (sx / 12) * 7 + theory::degreeOf(sx, 0, s);
        const int want = x[i].pitch + (theory::degreeToPitch(deg + steps, 0, s) - sx);
        if (y[i].pitch != want) return false;
    }
    return true;
}
}  // namespace

MG_TEST_MAIN(restyle_check) {
    Context ctx;
    ctx.key = KeySignature{0, "major"};
    std::vector<Note> mel;
    for (auto v : {bar(0, {{0, 60}, {1, 62}, {2, 64}, {3, 60}}, 400), bar(1, {{0, 62}, {1, 64}, {2, 65}, {3, 62}}, 400),
                   bar(2, {{0, 64}, {1, 65}, {2, 67}, {3, 64}}, 400), bar(3, {{0, 67}, {2, 72}}, 900), bar(4, {{0, 67}, {2, 72}}, 900),
                   bar(5, {{0, 60}, {1, 64}, {2, 67}}, 300)})
        mel.insert(mel.end(), v.begin(), v.end());
    for (std::size_t i = 0; i < mel.size(); ++i) mel[i].id = 100 + i;  // project notes carry ids
    for (auto& n : mel)
        if (n.start >= 4 * 1920 && n.start < 5 * 1920) n.velocity = 60;  // bar 5 (0-based 4) quieter than bar 4
    CHECK(barRelation(mel, ctx, 1) == std::optional<int>(1));
    CHECK(barRelation(mel, ctx, 2) == std::optional<int>(1));
    CHECK(!barRelation(mel, ctx, 3).has_value());
    CHECK(barRelation(mel, ctx, 4) == std::optional<int>(0));
    VariationOptions o{0.6, 0.6, 0.4, 0.5, 0.0};
    RandomStream rng(9);
    RestyleReport rep;
    auto out = restyleBars(mel, ctx, 0, 4, o, rng, &rep);
    CHECK(out.ok());
    const auto& v = out.value();
    // 1. outside the selection: exact
    const auto b6in = inBar(mel, 5), b6out = inBar(v, 5);
    CHECK(b6in.size() == b6out.size());
    for (std::size_t i = 0; i < b6in.size(); ++i) CHECK(b6in[i].start == b6out[i].start && b6in[i].pitch == b6out[i].pitch && b6in[i].duration == b6out[i].duration);
    CHECK(rep.outsideKept == 3);
    // relations kept
    CHECK(rep.relations.size() == 3 && rep.relations[0].bar == 1 && rep.relations[0].steps == 1 && rep.relations[2].bar == 4 && rep.relations[2].steps == 0);
    CHECK((rep.chainHeads == std::vector<int>{0, 3}));
    CHECK(related(inBar(v, 0), inBar(v, 1), 1, ctx));
    CHECK(related(inBar(v, 1), inBar(v, 2), 1, ctx));
    const auto b4 = inBar(v, 3), b5 = inBar(v, 4);
    CHECK(b4.size() == b5.size());
    for (std::size_t i = 0; i < b4.size(); ++i) CHECK(b4[i].start + 1920 == b5[i].start && b4[i].pitch == b5[i].pitch && b4[i].duration == b5[i].duration);
    for (const auto& n : b5) CHECK(n.velocity == 60);  // 4. own velocities
    // the selection changed
    bool changed = inBar(v, 0).size() != inBar(mel, 0).size();
    const auto o1 = inBar(mel, 0), n1 = inBar(v, 0);
    for (std::size_t i = 0; !changed && i < o1.size(); ++i) changed = o1[i].start != n1[i].start || o1[i].pitch != n1[i].pitch || o1[i].duration != n1[i].duration;
    CHECK(changed);
    for (const auto& n : v) CHECK(n.duration > 0 && n.pitch >= 0 && n.pitch <= 127);
    // 2. deterministic
    RandomStream rng2(9);
    auto again = restyleBars(mel, ctx, 0, 4, o, rng2);
    CHECK(again.ok() && again.value().size() == v.size());
    for (std::size_t i = 0; i < v.size(); ++i) CHECK(again.value()[i].start == v[i].start && again.value()[i].pitch == v[i].pitch);
    // 3. refusals
    auto locked = mel;
    locked[5].locked = true;
    RandomStream rng3(9);
    CHECK(restyleBars(locked, ctx, 0, 4, o, rng3).error().code == "restyle.locked");
    CHECK(restyleBars(mel, ctx, 3, 2, o, rng3).error().code == "restyle.bad_bars");
    // 5. every amount 0: exact
    std::vector<Note> held = mel;
    held.push_back(Note{900, 1920 - 480, 960, 67, 80});  // held across the bar line into bar 2
    RandomStream rz(3);
    auto zero = restyleBars(held, ctx, 0, 4, VariationOptions{0, 0, 0, 0, 0}, rz);
    CHECK(zero.ok() && zero.value() == held);
    // 6. pitch-only restyle: the held note keeps its duration
    std::vector<Note> one{Note{1, 0, 480, 60, 90}, Note{2, 1440, 960, 64, 90}};
    RandomStream ro(4);
    auto oct = restyleBars(one, ctx, 0, 0, VariationOptions{0, 0, 0, 0, 1.0}, ro);
    CHECK(oct.ok() && oct.value().size() == 2);
    for (const auto& n : oct.value()) CHECK(n.duration == (n.id == 2 ? 960 : 480));
    // 7. anticipation
    std::vector<Note> ant{Note{11, 0, 480, 60, 90}, Note{12, 1920 - 120, 600, 64, 90}};
    RandomStream ra(5);
    RestyleReport repA;
    auto antOut = restyleBars(ant, ctx, 0, 0, VariationOptions{0, 0, 0, 1.0, 0}, ra, &repA);
    CHECK(antOut.ok());
    CHECK(std::count_if(antOut.value().begin(), antOut.value().end(), [](const Note& n) { return n.id == 12 && n.start == 1920 - 120 && n.duration == 600; }) == 1);
    CHECK(repA.keptOriginal == 1);
    // 8. neighbour on a held note
    std::vector<Note> heldOver{Note{21, 0, 480, 60, 90}, Note{22, 1440, 960, 64, 90}};
    RandomStream rn(6);
    RestyleReport repN;
    auto nOut = restyleBars(heldOver, ctx, 0, 0, VariationOptions{0, 0, 1.0, 0, 0}, rn, &repN);
    CHECK(nOut.ok() && repN.keptOriginal == 1);
    CHECK(std::count_if(nOut.value().begin(), nOut.value().end(), [](const Note& n) { return n.start >= 1440; }) == 1);
    CHECK(std::count_if(nOut.value().begin(), nOut.value().end(), [](const Note& n) { return n.id == 22 && n.start == 1440 && n.duration == 960 && n.pitch == 64; }) == 1);
    // 9. ornament on a note just before the bar line
    std::vector<Note> early{Note{31, 0, 480, 60, 90}, Note{32, 1920 - 30, 480, 64, 90}};
    RandomStream rg(7);
    RestyleReport repG;
    auto gOut = restyleBars(early, ctx, 0, 0, VariationOptions{1.0, 0, 0, 0, 0}, rg, &repG);
    CHECK(gOut.ok() && repG.keptOriginal == 1);
    CHECK(std::count_if(gOut.value().begin(), gOut.value().end(), [](const Note& n) { return n.start >= 1920 - 30; }) == 1);
    CHECK(std::count_if(gOut.value().begin(), gOut.value().end(), [](const Note& n) { return n.id == 32 && n.start == 1920 - 30 && n.duration == 480; }) == 1);
    std::printf("restyle_check: OK\n");
    return 0;
}
