// MG-1056 (the refactor plan G3, POP-01) hook checks: generation from the three slot engines (count, bars, seeds, refusals),
// the checks on hand fixtures with hand values, rejection of invalid and identical candidates, the keep decision and
// deterministic JSON without any score. Qt-free, offline.
// Usage: hook_checks_check [generate|checks|reject|pop|json] (no argument: all).
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/hook_checks.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

ChordEvent chord(Tick start, int root, std::vector<int> pcs) {
    ChordEvent c;
    c.start = start;
    c.duration = 1920;
    c.root = root;
    c.pitchClasses = std::move(pcs);
    return c;
}

// C major, 4/4 at 480 PPQ, C - Am - F - G one bar each.
HookRequest request() {
    HookRequest r;
    r.ctx.key = KeySignature{0, "major"};
    r.ctx.chords = {chord(0, 0, {0, 4, 7}), chord(1920, 9, {9, 0, 4}), chord(3840, 5, {5, 9, 0}), chord(5760, 7, {7, 11, 2})};
    r.seed = 7;
    return r;
}

std::vector<Note> notes(const std::vector<std::vector<int>>& v) {
    std::vector<Note> out;
    StableId id = 1;
    for (const auto& n : v) {
        Note x;
        x.id = id++;
        x.start = n[0];
        x.duration = n[1];
        x.pitch = n[2];
        out.push_back(x);
    }
    return out;
}

// Hand fixture: strong beats at 0, 960, 1920, 2880 (E on C, G on C, A on Am, B on Am -> 3 of 4 chord tones).
std::vector<Note> fixture(int shift = 0) {
    return notes({{0, 480, 64 + shift}, {480, 480, 65 + shift}, {960, 480, 67 + shift}, {1440, 480, 65 + shift},
                  {1920, 480, 69 + shift}, {2400, 480, 67 + shift}, {2880, 480, 71 + shift}, {3360, 480, 69 + shift}});
}

const Finding* find(const HookCandidate& h, const std::string& code) {
    for (const auto& f : h.findings)
        if (f.code == code) return &f;
    return nullptr;
}

int count(const HookCandidate& h, const std::string& code) {
    int n = 0;
    for (const auto& f : h.findings) n += f.code == code ? 1 : 0;
    return n;
}

int caseGenerate() {
    HookRequest r = request();
    auto a = generateHooks(r);
    CHECK(a.ok());
    const HookSet& s = a.value();
    CHECK(s.requested == 3 && s.produced >= 1 && s.produced <= 3 && s.produced == static_cast<int>(s.candidates.size()));
    CHECK(s.rejected == static_cast<int>(s.rejectedCandidates.size()) && s.low == 60 && s.high == 78);
    const char* engines[3] = {"motif_repetition", "motif_sequence_up", "phrase_contrasting_period"};
    for (std::size_t i = 0; i < s.candidates.size(); ++i) {
        const auto& c = s.candidates[i];
        CHECK(c.valid && c.index == static_cast<int>(i) && c.engine == engines[c.slot]);
        CHECK(c.seed == 7u + 1000u * static_cast<std::uint64_t>(c.slot) + static_cast<std::uint64_t>(c.attempt));
        CHECK(c.attempt >= 0 && c.attempt <= 3 && c.notes.size() >= 3);
        for (const auto& n : c.notes) CHECK(n.start >= 0 && n.end() <= 2 * 1920 && n.pitch >= 60 && n.pitch <= 78);
    }
    // Every slot either produced one candidate or used all 4 attempts.
    for (int slot = 0; slot < 3; ++slot) {
        int prod = 0, rej = 0;
        for (const auto& c : s.candidates) prod += c.slot == slot ? 1 : 0;
        for (const auto& c : s.rejectedCandidates) rej += c.slot == slot ? 1 : 0;
        CHECK((prod == 1 && rej <= 3) || (prod == 0 && rej == 4));
    }
    // Same request, same notes.
    auto b = generateHooks(r);
    CHECK(b.ok() && toJson(a.value()).dump() == toJson(b.value()).dump());
    // count 1: only slot 0.
    r.count = 1;
    auto one = generateHooks(r);
    CHECK(one.ok() && one.value().requested == 1 && one.value().produced <= 1);
    for (const auto& c : one.value().candidates) CHECK(c.engine == std::string("motif_repetition"));
    // Bars 4 from bar 1.
    r = request();
    r.bars = 4;
    r.startBar = 1;
    auto four = generateHooks(r);
    CHECK(four.ok());
    for (const auto& c : four.value().candidates)
        for (const auto& n : c.notes) CHECK(n.start >= 1920 && n.end() <= 5 * 1920);
    // Refusals.
    struct Bad { int count, bars, start, low, high; const char* code; };
    const Bad bad[] = {{0, 2, 0, 60, 78, "hooks.count"},  {4, 2, 0, 60, 78, "hooks.count"},  {3, 1, 0, 60, 78, "hooks.bars"},
                       {3, 5, 0, 60, 78, "hooks.bars"},   {3, 2, -1, 60, 78, "hooks.start"}, {3, 2, 0, 60, 71, "hooks.range"},
                       {3, 2, 0, 60, 97, "hooks.range"},  {3, 2, 0, -1, 20, "hooks.range"},  {3, 2, 0, 110, 128, "hooks.range"},
                       {3, 2, 0, 78, 60, "hooks.range"}};
    for (const auto& x : bad) {
        HookRequest q = request();
        q.count = x.count;
        q.bars = x.bars;
        q.startBar = x.start;
        q.low = x.low;
        q.high = x.high;
        auto res = generateHooks(q);
        if (res.ok() || res.error().code != x.code) {
            std::fprintf(stderr, "expected %s, got %s\n", x.code, res.ok() ? "ok" : res.error().code.c_str());
            return 1;
        }
    }
    HookRequest edge = request();
    edge.low = 60;
    edge.high = 72;  // span 12: accepted
    CHECK(generateHooks(edge).ok());
    return 0;
}

int caseChecks() {
    const HookRequest r = request();
    const HookCandidate h = checkHook(fixture(), r, {});
    CHECK(h.valid && h.rejectionCode.empty());
    const Finding* ph = find(h, "hook.phrase");
    CHECK(ph && ph->severity == FindingSeverity::Advisory && ph->extra["bars"].asInt() == 2 && ph->extra["beats"].asInt() == 0 && ph->extra["ticks"].asInt() == 3840);
    const Finding* rh = find(h, "hook.rhythm");
    CHECK(rh && rh->extra["onsets"].asInt() == 8 && rh->extra["distinct_durations"].asInt() == 1);
    const Finding* co = find(h, "hook.contour");
    CHECK(co && co->extra["span"].asInt() == 7 && co->extra["direction_changes"].asInt() == 5);
    const Finding* re = find(h, "hook.repetition");  // cells (1,2) (2,-2) (-2,4) (4,-2) (-2,4) (4,-2): 4 of 6 repeated
    CHECK(re && re->extra["cells"].asInt() == 6 && re->extra["repeated_cells"].asInt() == 4 && std::abs(re->extra["share"].asDouble() - 0.666667) < 1e-9);
    const Finding* sb = find(h, "hook.strong_beat_chord_tones");
    CHECK(sb && sb->status == FindingStatus::Met && sb->actual == "3/4" && sb->extra["strong_beats"].asInt() == 4 && sb->extra["chord_tones"].asInt() == 3);
    CHECK(sb->location.noteIds.size() == 1 && sb->location.noteIds[0] == 7 && sb->location.position == "2.3.0");
    // Non-chord tones are never altered.
    CHECK(h.notes[6].pitch == 71);
    // Order: hard checks first (none here), then phrase, rhythm, contour, repetition, strong-beat chord tones.
    std::vector<std::string> codes;
    for (const auto& f : h.findings) codes.push_back(f.code);
    CHECK(codes == (std::vector<std::string>{"hook.phrase", "hook.rhythm", "hook.contour", "hook.repetition", "hook.strong_beat_chord_tones"}));
    // Declared range 60..77 and a note at 79: one hard hook.bounds locating it; invalid.
    HookRequest narrow = request();
    narrow.low = 60;
    narrow.high = 77;
    auto hi = fixture();
    hi[4].pitch = 79;
    const HookCandidate hb = checkHook(hi, narrow, {});
    CHECK(!hb.valid && count(hb, "hook.bounds") == 1 && hb.rejectionCode == "hook.bounds");
    CHECK(find(hb, "hook.bounds")->location.noteIds[0] == 5 && find(hb, "hook.bounds")->location.position == "2.1.0");
    // No chord map: strong-beat check not estimable, the others still run.
    HookRequest bare = request();
    bare.ctx.chords.clear();
    const HookCandidate hn = checkHook(fixture(), bare, {});
    CHECK(hn.valid && find(hn, "hook.strong_beat_chord_tones")->status == FindingStatus::NotEstimable && find(hn, "hook.contour"));
    // Fewer than 2 cells: repetition share 0.
    const HookCandidate h3 = checkHook(notes({{0, 480, 60}, {480, 480, 62}, {960, 480, 64}}), r, {});
    CHECK(h3.valid && find(h3, "hook.repetition")->extra["cells"].asInt() == 1 && find(h3, "hook.repetition")->extra["share"].asDouble() == 0.0);
    // FR-003b over research.md R4 (research rulings 2026-12-10 section 21, a7 D4): intervals [2, 2, 2] give the pairs
    // (2,2), (2,2); every member of a repeated pair counts, so the share is 2/2 = 1.0. The superseded R4 reading ("cells
    // equal to an earlier cell / all cells") would give 1/2 = 0.5, so a change toward it fails here.
    const HookCandidate h4 = checkHook(notes({{0, 480, 60}, {480, 480, 62}, {960, 480, 64}, {1440, 480, 66}}), r, {});
    const Finding* r4 = h4.valid ? find(h4, "hook.repetition") : nullptr;
    CHECK(r4 && r4->extra["cells"].asInt() == 2 && r4->extra["repeated_cells"].asInt() == 2 && r4->extra["share"].asDouble() == 1.0);
    return 0;
}

int caseReject() {
    const HookRequest r = request();
    const HookCandidate empty = checkHook({}, r, {});
    CHECK(!empty.valid && count(empty, "hook.length") == 1 && count(empty, "hook.too_few") == 1 && empty.rejectionCode == "hook.length");
    const HookCandidate two = checkHook(notes({{0, 480, 64}, {480, 480, 65}}), r, {});
    CHECK(!two.valid && two.rejectionCode == "hook.too_few");
    auto out = fixture();
    out[7].start = 3840;  // bar 3
    const HookCandidate outBars = checkHook(out, r, {});
    CHECK(!outBars.valid && count(outBars, "hook.length") == 1 && outBars.rejectionCode == "hook.length");
    auto high = fixture();
    high[0].pitch = 90;
    CHECK(!checkHook(high, r, {}).valid);
    // Identical and transposed copies of candidate 0.
    HookCandidate first = checkHook(fixture(), r, {});
    first.index = 0;
    const std::vector<HookCandidate> earlier{first};
    const HookCandidate copy = checkHook(fixture(), r, earlier);
    CHECK(!copy.valid && copy.rejectionCode == "hook.identical" && copy.identicalTo == 0 && find(copy, "hook.identical")->extra["identical_to"].asInt() == 0);
    const HookCandidate moved = checkHook(fixture(2), r, earlier);
    CHECK(!moved.valid && moved.identicalTo == 0);
    CHECK(find(copy, "hook.identical")->extra["identity"].asString() == "notes" && !find(copy, "hook.identical")->extra["velocity_differs"].asBool());
    // Amendment 001 (CX012-0150): an accent-only variant (same notes, other velocities) is still a duplicate under the
    // notes-only identity, and the finding says the velocities differ; the plain copy above says they do not.
    auto accents = fixture();
    for (std::size_t i = 0; i < accents.size(); ++i) accents[i].velocity = i % 2 == 0 ? 112 : 64;
    const HookCandidate accent = checkHook(accents, r, earlier);
    const Finding* ai = find(accent, "hook.identical");
    CHECK(!accent.valid && accent.identicalTo == 0 && ai && ai->extra["identity"].asString() == "notes" && ai->extra["velocity_differs"].asBool());
    CHECK(ai->message.find("velocities differ") != std::string::npos && find(copy, "hook.identical")->message.find("velocities differ") == std::string::npos);
    // A different rhythm is not identical.
    auto other = fixture();
    other[7].duration = 240;
    CHECK(checkHook(other, r, earlier).valid);
    // Unusual but valid: one pitch (span 0, 0 changes) and large leaps are kept.
    const HookCandidate flat = checkHook(notes({{0, 480, 64}, {480, 480, 64}, {960, 480, 64}, {1440, 480, 64}}), r, {});
    CHECK(flat.valid && find(flat, "hook.contour")->extra["span"].asInt() == 0 && find(flat, "hook.contour")->extra["direction_changes"].asInt() == 0);
    CHECK(checkHook(notes({{0, 480, 60}, {480, 480, 78}, {960, 480, 60}, {1440, 480, 78}}), r, {}).valid);
    // Keep decision.
    auto set = generateHooks(r);
    CHECK(set.ok());
    HookSet s = set.value();
    CHECK(!s.kept.has_value());
    CHECK(keepHook(s, -1).ok() && s.kept == -1 && toJson(s)["kept_none"].asBool() && toJson(s)["kept"].isNull());
    auto badKeep = keepHook(s, static_cast<int>(s.candidates.size()));
    CHECK(!badKeep.ok() && badKeep.error().code == "hooks.keep");
    CHECK(!keepHook(s, -2).ok());
    if (!s.candidates.empty()) CHECK(keepHook(s, 0).ok() && toJson(s)["kept"].asInt() == 0 && !toJson(s)["kept_none"].asBool());
    return 0;
}

// Amendment 001 (RR15-0025): pop hooks in C major. Three different 2-bar candidates, each with its findings; a
// strong-beat F over the C chord is reported (located) and not changed, the same F on a weak beat is not; keeping #2
// records index 1 and leaves its notes exactly as produced. Placing the kept notes in a lead track is a workspace write,
// outside this analysis feature (FR-007).
int casePop() {
    const HookRequest r = request();
    auto made = generateHooks(r);
    CHECK(made.ok());
    HookSet s = made.value();
    CHECK(s.produced == 3 && s.candidates.size() == 3);
    for (std::size_t i = 0; i < s.candidates.size(); ++i) {
        const auto& c = s.candidates[i];
        CHECK(c.valid && !c.findings.empty() && find(c, "hook.phrase") && find(c, "hook.strong_beat_chord_tones"));
        for (const auto& n : c.notes) CHECK(n.start >= 0 && n.end() <= 2 * 1920);
        for (std::size_t j = 0; j < i; ++j) CHECK(c.notes.size() != s.candidates[j].notes.size() || !find(checkHook(c.notes, r, {s.candidates[j]}), "hook.identical"));
    }
    // F (65) on beat 1 of bar 1 over C: one non-chord tone, located, pitch unchanged.
    auto f = fixture();
    f[0].pitch = 65;
    const HookCandidate hf = checkHook(f, r, {});
    const Finding* sb = find(hf, "hook.strong_beat_chord_tones");
    CHECK(hf.valid && sb && sb->actual == "2/4" && sb->location.position == "1.1.0" && sb->location.noteIds.front() == 1);
    CHECK(hf.notes[0].pitch == 65);
    // Planted: the fixture's F sits on a weak beat (480), so it is not reported.
    const Finding* sw = find(checkHook(fixture(), r, {}), "hook.strong_beat_chord_tones");
    CHECK(sw && std::find(sw->location.noteIds.begin(), sw->location.noteIds.end(), StableId{2}) == sw->location.noteIds.end());
    // Keep #2.
    const std::vector<Note> before = s.candidates[1].notes;
    CHECK(keepHook(s, 1).ok() && s.kept == 1 && toJson(s)["kept"].asInt() == 1);
    CHECK(s.candidates[1].notes.size() == before.size());
    for (std::size_t i = 0; i < before.size(); ++i)
        CHECK(s.candidates[1].notes[i].pitch == before[i].pitch && s.candidates[1].notes[i].start == before[i].start &&
              s.candidates[1].notes[i].duration == before[i].duration && s.candidates[1].notes[i].velocity == before[i].velocity);
    return 0;
}

int caseJson() {
    const HookRequest r = request();
    const Json a = toJson(generateHooks(r).value());
    const Json b = toJson(generateHooks(r).value());
    CHECK(a.dump() == b.dump());
    CHECK(a["schema"].asString() == "midigenesis.hooks/1");
    CHECK(a["range"]["low"].asInt() == 60 && a["range"]["high"].asInt() == 78 && a["range"]["declared"].asBool());
    CHECK(a["range"]["note"].asString() == "declared range; not a singability guarantee");
    std::string text = a.dump();
    for (auto& ch : text) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    for (const char* banned : {"score", "quality", "catch", "rank"}) CHECK(text.find(banned) == std::string::npos);
    for (const auto& c : a["candidates"].asArray()) {
        CHECK(c.contains("engine") && c.contains("seed") && c["valid"].asBool() && c["notes"].isArray() && c["findings"].isArray());
        CHECK(c["notes"].asArray().front().contains("velocity"));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(hook_checks_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    struct Case { const char* name; int (*fn)(); };
    const Case cases[] = {{"generate", caseGenerate}, {"checks", caseChecks}, {"reject", caseReject}, {"pop", casePop}, {"json", caseJson}};
    bool any = false;
    for (const auto& c : cases) {
        if (!which.empty() && which != c.name) continue;
        any = true;
        if (int rc = c.fn()) {
            std::fprintf(stderr, "hook_checks_check: case %s failed\n", c.name);
            return rc;
        }
    }
    if (!any) {
        std::fprintf(stderr, "hook_checks_check: unknown case '%s'\n", which.c_str());
        return 2;
    }
    std::printf("hook_checks_check: OK\n");
    return 0;
}
