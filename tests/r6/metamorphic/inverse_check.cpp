// MG-707 (R6-136) core.r6_metamorphic_inverse: every relation round-trips through its inverse to a byte-identical SMF.
// Written before the implementation. Arguments: <plan item 004 songs dir> <constructed fixtures dir>.
// For the 24 plan item 004 songs, the constructed fixtures and an in-test score, every relation and every value of its grid:
//   transpose +/-1..11; tempo_scale 1/2, 3/4, 3/2, 2; time_shift bars +/-1, +/-2, +/-4 and ticks +/-ppq/4, +/-ppq/2,
//   +/-ppq/3 (when integral); track_reorder rotations and reversal; channel_remap rotations 1..14 and a swap;
//   enharmonic_respell black_keys and full (twice = the same document); section_reorder rotations and reversal
// is applied and then inverted; the SMF of the result must equal the original's byte for byte (MGL relations: the same
// document and the same compiled SMF) (US2-AS1, AS3, AS4). Applied / identity / inapplicable counts with reasons are
// printed per relation and grid value (US2-AS2); every grid value needs at least one applied case (FR-011). A planted
// broken inverse is reported with relation, parameter and song (US2-AS5). Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "mr_test_util.h"

namespace {
using namespace mg;
using namespace mg::analysis::mr;
using mrtest::check;

struct Tally {
    int applied = 0, identity = 0, inapplicable = 0;
    std::map<std::string, int> reasons;
};
std::map<std::string, Tally> tallies;  // "relation | grid value"

using Fwd = std::function<Result<CaseResult<Composition>>(const Composition&)>;

// Forward, then inverse; true when the round trip gives the original SMF (inapplicable cases are counted, not passed).
bool roundTrip(const std::string& rel, const std::string& grid, const std::string& song, const Composition& c, const Fwd& fwd,
               const Fwd& back, bool expectFailure = false) {
    auto& t = tallies[rel + " | " + grid];
    auto f = fwd(c);
    if (!f.ok()) {
        if (f.error().code == "mr.bad_parameter" && f.error().message.rfind("time_shift.not_sub_beat", 0) == 0) {
            ++t.inapplicable;
            ++t.reasons["time_shift.not_sub_beat (beat too short for this song)"];
            return true;
        }
        check(false, rel + " " + grid + " on " + song + ": " + f.error().message);
        return false;
    }
    if (f.value().outcome == CaseOutcome::Inapplicable) {
        if (!expectFailure) { ++t.inapplicable; ++t.reasons[f.value().reason]; }
        return true;
    }
    if (!expectFailure) (f.value().outcome == CaseOutcome::Identity ? t.identity : t.applied)++;
    auto b = back(f.value().value);
    if (!b.ok() || b.value().outcome == CaseOutcome::Inapplicable) {
        if (!expectFailure) check(false, rel + " " + grid + " on " + song + ": the inverse is not applicable");
        return false;
    }
    const bool same = smfBytes(b.value().value) == smfBytes(c);
    if (!same && !expectFailure) check(false, rel + " " + grid + " on " + song + ": round trip SMF differs");
    if (!same && expectFailure) std::printf("planted broken inverse detected: relation %s, parameter %s, song %s\n", rel.c_str(), grid.c_str(), song.c_str());
    return same;
}

std::vector<int> rotation(int n, int r, int fixedFirst) {
    std::vector<int> p(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) p[i] = i;
    const int m = n - fixedFirst;
    if (m <= 0) return p;
    for (int i = 0; i < m; ++i) p[fixedFirst + i] = fixedFirst + (i + r) % m;
    return p;
}
std::vector<int> reversal(int n, int fixedFirst) {
    std::vector<int> p(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) p[i] = i < fixedFirst ? i : n - 1 - (i - fixedFirst);
    return p;
}
std::vector<int> channelRotation(int r) {
    std::vector<int> nd;
    for (int ch = 0; ch < 16; ++ch)
        if (ch != kPercussionChannel) nd.push_back(ch);
    std::vector<int> p(16);
    p[kPercussionChannel] = kPercussionChannel;
    for (std::size_t i = 0; i < nd.size(); ++i) p[nd[i]] = nd[(i + static_cast<std::size_t>(r)) % nd.size()];
    return p;
}
std::string signedText(int v) { return (v > 0 ? "+" : "") + std::to_string(v); }

void compositionSweep(const std::string& song, const Composition& c) {
    for (int k = -11; k <= 11; ++k) {
        if (k == 0) continue;
        roundTrip("transpose", signedText(k), song, c, [k](const Composition& x) { return transpose(x, k); },
                  [k](const Composition& x) { return transpose(x, -k); });
    }
    for (Rational f : {Rational(1, 2), Rational(3, 4), Rational(3, 2), Rational(2, 1)}) {
        const Rational g(f.den, f.num);
        roundTrip("tempo_scale", std::to_string(f.num) + "/" + std::to_string(f.den), song, c,
                  [f](const Composition& x) { return scaleTempo(x, f); }, [g](const Composition& x) { return scaleTempo(x, g); });
    }
    for (int b : {1, -1, 2, -2, 4, -4})
        roundTrip("time_shift", "bars " + signedText(b), song, c, [b](const Composition& x) { return shiftTime(x, ShiftUnit::Bars, b); },
                  [b](const Composition& x) { return shiftTime(x, ShiftUnit::Bars, -b); });
    const int ppq = c.timeMap.ppq();
    std::vector<std::pair<std::string, int>> sub = {{"ppq/4", ppq / 4}, {"ppq/2", ppq / 2}};
    if (ppq % 3 == 0) sub.push_back({"ppq/3", ppq / 3});
    for (const auto& [label, d0] : sub)
        for (int sgn : {1, -1}) {
            const int d = sgn * d0;
            roundTrip("time_shift", "ticks " + std::string(sgn > 0 ? "+" : "-") + label, song, c,
                      [d](const Composition& x) { return shiftTime(x, ShiftUnit::Ticks, d); },
                      [d](const Composition& x) { return shiftTime(x, ShiftUnit::Ticks, -d); });
        }
    const int t = static_cast<int>(c.tracks.size());
    std::vector<std::pair<std::string, std::vector<int>>> tperms;
    for (int r = 1; r < t; ++r) tperms.push_back({"rotation " + std::to_string(r), rotation(t, r, 0)});
    tperms.push_back({"reversal", reversal(t, 0)});
    for (const auto& [label, p] : tperms) {
        const auto q = invertPermutation(p);
        roundTrip("track_reorder", label, song, c, [p](const Composition& x) { return reorderTracks(x, p); },
                  [q](const Composition& x) { return reorderTracks(x, q); });
    }
    std::vector<std::pair<std::string, std::vector<int>>> cperms;
    for (int r = 1; r <= 14; ++r) cperms.push_back({"rotation " + std::to_string(r), channelRotation(r)});
    std::vector<int> swap(16);
    for (int i = 0; i < 16; ++i) swap[i] = i;
    swap[0] = 1; swap[1] = 0;
    cperms.push_back({"swap 1<->2", swap});
    for (const auto& [label, p] : cperms) {
        const auto q = invertPermutation(p);
        roundTrip("channel_remap", label, song, c, [p](const Composition& x) { return remapChannels(x, p); },
                  [q](const Composition& x) { return remapChannels(x, q); });
    }
    auto id = respellComposition(c);
    check(smfBytes(respellComposition(id.value).value) == smfBytes(c), "respell identity on the score of " + song);
}

void documentSweep(const mrtest::Song& s) {
    for (RespellMode m : {RespellMode::BlackKeys, RespellMode::Full}) {
        auto& t = tallies[std::string("enharmonic_respell | ") + (m == RespellMode::Full ? "full" : "black_keys")];
        auto a = respellDocument(s.doc, m);
        check(a.ok(), s.name + " respelled");
        if (!a.ok()) continue;
        (a.value().outcome == CaseOutcome::Identity ? t.identity : t.applied)++;
        auto b = respellDocument(a.value().value, m);
        check(b.ok() && mgl::sameAst(b.value().value, s.doc), s.name + " respelled twice gives the original document");
        if (!b.ok()) continue;
        auto c2 = mrtest::compileDoc(b.value().value);
        check(c2.has_value() && smfBytes(*c2) == smfBytes(s.comp), s.name + " respell round trip compiles to the original SMF");
    }
    const int n = static_cast<int>(s.doc.sections.size());
    std::vector<std::pair<std::string, std::vector<int>>> perms;
    for (int r = 1; r < n - 1; ++r) perms.push_back({"rotation " + std::to_string(r), rotation(n, r, 1)});
    perms.push_back({"reversal", reversal(n, 1)});
    for (const auto& [label, p] : perms) {
        auto& t = tallies["section_reorder | " + label];
        auto a = reorderSections(s.doc, p);
        check(a.ok(), s.name + " section reorder " + label);
        if (!a.ok()) continue;
        (a.value().outcome == CaseOutcome::Identity ? t.identity : t.applied)++;
        auto b = reorderSections(a.value().value, invertPermutation(p));
        check(b.ok() && mgl::sameAst(b.value().value, s.doc), s.name + " section reorder " + label + " inverse gives the original document");
        if (!b.ok()) continue;
        auto c2 = mrtest::compileDoc(b.value().value);
        check(c2.has_value() && smfBytes(*c2) == smfBytes(s.comp), s.name + " section reorder " + label + " round trip compiles to the original SMF");
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_metamorphic_inverse_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r6_metamorphic_inverse_check <r6 songs dir> <metamorphic fixtures dir>\n");
        return 2;
    }
    const auto songs = mrtest::loadSongs(argv[1]);
    const auto fixtures = mrtest::loadSongs(argv[2]);
    check(songs.size() == 24, "24 R6-004 songs loaded (got " + std::to_string(songs.size()) + ")");
    check(fixtures.size() == 4, "4 constructed fixtures loaded (got " + std::to_string(fixtures.size()) + ")");

    const Composition lead = mrtest::emptyLeadScore();
    compositionSweep("lead-score", lead);
    for (const auto& s : fixtures) { compositionSweep(s.name, s.comp); documentSweep(s); }
    for (const auto& s : songs) { compositionSweep(s.name, s.comp); documentSweep(s); }

    // plan item 004 songs alone: every applicable case round-trips (counted above); report their applied total.
    std::printf("relation | grid value: applied / identity / inapplicable (reasons)\n");
    for (const auto& [key, t] : tallies) {
        std::string reasons;
        for (const auto& [r, n] : t.reasons) reasons += " " + r + "=" + std::to_string(n);
        std::printf("  %s: %d / %d / %d%s\n", key.c_str(), t.applied, t.identity, t.inapplicable, reasons.c_str());
        check(t.applied >= 1, "at least one applied case for " + key);
    }
    std::printf("grid values: %zu\n", tallies.size());
    check(tallies.size() >= 7, "every relation swept");

    // Planted broken inverse: transpose +5 then -4 must be detected.
    const bool caught = !roundTrip("transpose", "+5 with a broken inverse (-4)", "lead-score", lead,
                                   [](const Composition& x) { return transpose(x, 5); }, [](const Composition& x) { return transpose(x, -4); }, true);
    check(caught, "planted broken inverse detected");

    if (mrtest::failures) {
        std::printf("r6_metamorphic_inverse_check: %d failure(s)\n", mrtest::failures);
        return 1;
    }
    std::printf("r6_metamorphic_inverse_check: OK\n");
    return 0;
}
