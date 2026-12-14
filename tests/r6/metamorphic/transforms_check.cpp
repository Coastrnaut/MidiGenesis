// MG-707 (R6-136) core.r6_metamorphic_transforms: the metamorphic relation catalogue and the declared-change check.
// Written before the implementation. Arguments: <plan item 004 songs dir> <constructed fixtures dir>.
//  (a) the catalogue lists exactly the seven relations, unique names, one expectation per component class in every
//      expectation set (time_shift: bars and ticks), parameter range and inverse stated (US1-AS1, SC-001);
//  (b) every transform on the in-test score, the constructed fixtures and the 24 plan item 004 songs passes checkDeclared:
//      nothing outside the footprint changes and the declared map holds (US1-AS2, US1-AS5);
//  (c) channel remap keeps channel 10 fixed and never fills it, for all 14 rotations and a swap; a permutation that
//      moves channel 10 is refused (US1-AS3, SC-003);
//  (d) a transposition leaving MIDI 0..127 is inapplicable, nothing clamped, the score returned unchanged (US1-AS4);
//  (e) planted faults are reported: a velocity change, a drum transposition, a wrong amount (US1-AS6, SC-005);
//  (f) enharmonic respelling changes spellings, passes checkDeclaredDocument and compiles to a byte-identical SMF for
//      every engine-free song; plan item 004 (engine) song results are printed (US2-AS3, SC-004);
//  (g) every transform is deterministic: applied twice, the same SMF bytes (FR-013).
// Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "mr_test_util.h"

namespace {
using namespace mg;
using namespace mg::analysis::mr;
using mrtest::check;

std::vector<int> channelRotation(int r) {
    std::vector<int> nd;
    for (int ch = 0; ch < 16; ++ch)
        if (ch != kPercussionChannel) nd.push_back(ch);
    std::vector<int> p(16);
    p[kPercussionChannel] = kPercussionChannel;
    for (std::size_t i = 0; i < nd.size(); ++i) p[nd[i]] = nd[(i + static_cast<std::size_t>(r)) % nd.size()];
    return p;
}
std::vector<int> rotation(int n, int r, int fixedFirst) {  // indices fixedFirst..n-1 rotated by r
    std::vector<int> p(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) p[i] = i;
    const int m = n - fixedFirst;
    if (m <= 0) return p;
    for (int i = 0; i < m; ++i) p[fixedFirst + i] = fixedFirst + (i + r) % m;
    return p;
}
std::string joinViolations(const std::vector<Violation>& v) {
    std::string s;
    for (const auto& x : v) s += " [" + x.component + ": " + x.message + "]";
    return s;
}

struct Counts { int applied = 0, identity = 0, inapplicable = 0; };

void expectClean(const std::string& what, std::string_view rel, const RelationParams& p, const Composition& in,
                 const Result<CaseResult<Composition>>& r, Counts& n) {
    check(r.ok(), what + " returns a result" + (r.ok() ? std::string() : " (" + r.error().message + ")"));
    if (!r.ok()) return;
    const auto& cr = r.value();
    if (cr.outcome == CaseOutcome::Inapplicable) {
        ++n.inapplicable;
        check(!cr.reason.empty(), what + " inapplicable has a reason");
        check(smfBytes(cr.value) == smfBytes(in), what + " inapplicable returns the input unchanged");
        return;
    }
    if (cr.outcome == CaseOutcome::Identity) ++n.identity; else ++n.applied;
    const auto v = checkDeclared(rel, p, in, cr.value);
    check(v.empty(), what + " declared-change check" + joinViolations(v));
    // (g) determinism
    Result<CaseResult<Composition>> again = Result<CaseResult<Composition>>::fail("x", "x");
    if (rel == "transpose") again = transpose(in, p.semitones);
    else if (rel == "tempo_scale") again = scaleTempo(in, p.factor);
    else if (rel == "time_shift") again = shiftTime(in, p.unit, p.amount);
    else if (rel == "track_reorder") again = reorderTracks(in, p.permutation);
    else if (rel == "channel_remap") again = remapChannels(in, p.permutation);
    check(again.ok() && smfBytes(again.value().value) == smfBytes(cr.value) && again.value().outcome == cr.outcome,
          what + " deterministic");
}

void catalogueChecks() {
    const auto& cat = catalogue();
    const std::vector<std::string> names = {"transpose", "tempo_scale", "time_shift", "track_reorder",
                                            "channel_remap", "enharmonic_respell", "section_reorder"};
    check(cat.size() == 7, "catalogue has 7 relations");
    std::set<std::string> seen;
    for (std::size_t i = 0; i < cat.size() && i < names.size(); ++i) {
        const auto& r = cat[i];
        check(r.name == names[i], "catalogue entry " + std::to_string(i) + " is " + names[i]);
        check(seen.insert(r.name).second, "relation name unique: " + r.name);
        check(!r.parameterRange.empty(), r.name + " states its parameter range");
        check(r.hasInverse && !r.inverse.empty(), r.name + " states its inverse");
        check(!r.sets.empty(), r.name + " has an expectation set");
        check(findRelation(r.name) == &r, r.name + " found by name");
        for (const auto& s : r.sets) {
            check(s.expectations.size() == kComponentClassCount, r.name + "/" + s.variant + " has 15 expectations");
            for (std::size_t k = 0; k < s.expectations.size(); ++k) {
                const auto& e = s.expectations[k];
                check(static_cast<std::size_t>(e.componentClass) == k, r.name + " expectation " + std::to_string(k) + " in class order");
                if (e.kind == ExpectationKind::Equivariant || e.kind == ExpectationKind::KnownChange)
                    check(!e.map.empty(), r.name + "/" + className(e.componentClass) + " states its map or direction");
            }
        }
    }
    const RelationInfo* ts = findRelation("time_shift");
    check(ts && ts->sets.size() == 2 && ts->sets[0].variant == "bars" && ts->sets[1].variant == "ticks", "time_shift has bars and ticks sets");
    if (ts && ts->sets.size() == 2) {
        const auto& bars = ts->sets[0].expectations;
        const auto& ticks = ts->sets[1].expectations;
        check(bars[static_cast<int>(ComponentClass::BarRelative)].kind == ExpectationKind::Invariant, "whole-bar shift: bar_relative invariant (Q2)");
        check(ticks[static_cast<int>(ComponentClass::MetrePosition)].kind == ExpectationKind::KnownChange, "sub-beat shift: metre_position known-change (Q2)");
        check(ticks[static_cast<int>(ComponentClass::PitchAbsolute)].kind == ExpectationKind::Invariant &&
                  ticks[static_cast<int>(ComponentClass::PitchRelative)].kind == ExpectationKind::Invariant,
              "sub-beat shift: pitch-only classes invariant (Q2)");
    }
    const RelationInfo* sr = findRelation("section_reorder");
    check(sr && sr->sets[0].expectations[static_cast<int>(ComponentClass::SectionLocal)].kind == ExpectationKind::Equivariant &&
              sr->sets[0].expectations[static_cast<int>(ComponentClass::SongRecurrence)].kind == ExpectationKind::Undeclared,
          "section_reorder: section_local equivariant, song_recurrence undeclared");
    check(findRelation("no_such_relation") == nullptr, "unknown relation not found");
    check(kindName(ExpectationKind::KnownChange) == "known-change" && className(ComponentClass::MetrePosition) == "metre_position" &&
              componentName(ScoreComponent::DrumNotePitch) == "drum_note_pitch",
          "kind, class and component names");
}

void transformAll(const std::string& tag, const Composition& c, Counts& n) {
    for (int k : {-11, -3, 3, 11}) {
        RelationParams p; p.semitones = k;
        expectClean(tag + " transpose " + std::to_string(k), "transpose", p, c, transpose(c, k), n);
    }
    for (Rational f : {Rational(1, 2), Rational(3, 4), Rational(3, 2), Rational(2, 1)}) {
        RelationParams p; p.factor = f;
        expectClean(tag + " tempo_scale " + std::to_string(f.num) + "/" + std::to_string(f.den), "tempo_scale", p, c, scaleTempo(c, f), n);
    }
    for (int b : {1, -1}) {
        RelationParams p; p.unit = ShiftUnit::Bars; p.amount = b;
        expectClean(tag + " time_shift bars " + std::to_string(b), "time_shift", p, c, shiftTime(c, ShiftUnit::Bars, b), n);
    }
    for (int d : {c.timeMap.ppq() / 4, -c.timeMap.ppq() / 4}) {
        RelationParams p; p.unit = ShiftUnit::Ticks; p.amount = d;
        expectClean(tag + " time_shift ticks " + std::to_string(d), "time_shift", p, c, shiftTime(c, ShiftUnit::Ticks, d), n);
    }
    const int t = static_cast<int>(c.tracks.size());
    {
        RelationParams p; p.permutation = rotation(t, 1, 0);
        expectClean(tag + " track_reorder rot1", "track_reorder", p, c, reorderTracks(c, p.permutation), n);
    }
    for (int r : {1, 7}) {
        RelationParams p; p.permutation = channelRotation(r);
        expectClean(tag + " channel_remap rot" + std::to_string(r), "channel_remap", p, c, remapChannels(c, p.permutation), n);
    }
    auto id = respellComposition(c);
    check(id.outcome == CaseOutcome::Identity && smfBytes(id.value) == smfBytes(c) && checkDeclared("enharmonic_respell", {}, c, id.value).empty(),
          tag + " respell on the score is the identity");
}

void channelChecks(const std::vector<mrtest::Song>& songs, const Composition& lead) {
    std::vector<const Composition*> all = {&lead};
    for (const auto& s : songs) all.push_back(&s.comp);
    int tried = 0;
    for (const Composition* c : all) {
        std::vector<std::vector<int>> perms;
        for (int r = 1; r <= 14; ++r) perms.push_back(channelRotation(r));
        std::vector<int> swap(16);
        for (int i = 0; i < 16; ++i) swap[i] = i;
        swap[0] = 1; swap[1] = 0;
        perms.push_back(swap);
        for (const auto& p : perms) {
            auto r = remapChannels(*c, p);
            check(r.ok(), "channel remap accepted");
            if (!r.ok()) continue;
            ++tried;
            for (std::size_t i = 0; i < c->tracks.size(); ++i) {
                const bool wasDrum = c->tracks[i].channel == kPercussionChannel;
                const bool isDrum = r.value().value.tracks[i].channel == kPercussionChannel;
                check(wasDrum == isDrum, "channel 10 neither left nor entered (track " + c->tracks[i].name + ")");
            }
        }
    }
    check(tried >= 15 * 25, "channel remap tried on every song and permutation");
    std::vector<int> bad = channelRotation(1);
    std::swap(bad[9], bad[10]);
    auto r = remapChannels(lead, bad);
    check(!r.ok() && r.error().code == "mr.bad_parameter", "a permutation moving channel 10 is refused");
    std::vector<int> notPerm(16, 0);
    check(!remapChannels(lead, notPerm).ok(), "a non-permutation is refused");
    check(!remapChannels(lead, std::vector<int>{0, 1, 2}).ok(), "a short permutation is refused");
}

void outOfRangeChecks() {
    Composition c = mrtest::emptyLeadScore();
    c.tracks[0].notes[0].pitch = 120;
    auto r = transpose(c, 11);
    check(r.ok() && r.value().outcome == CaseOutcome::Inapplicable && r.value().reason == "transpose.out_of_range",
          "transposition leaving 0..127 is inapplicable (transpose.out_of_range)");
    check(r.ok() && smfBytes(r.value().value) == smfBytes(c) && r.value().changed == 0, "nothing clamped: the score is returned unchanged");
    auto ok = transpose(c, 7);
    check(ok.ok() && ok.value().outcome == CaseOutcome::Applied && ok.value().value.tracks[0].notes[0].pitch == 127, "+7 stays in range (127)");
    Composition d = mrtest::emptyLeadScore();
    d.tracks[2].notes[0].pitch = 127;  // drum note: never transposed, so never out of range
    auto dr = transpose(d, 5);
    check(dr.ok() && dr.value().outcome == CaseOutcome::Applied && dr.value().value.tracks[2].notes[0].pitch == 127, "drum notes are not transposed");
    Composition lo = mrtest::emptyLeadScore();
    lo.tracks[1].notes[0].pitch = 2;
    auto lr = transpose(lo, -3);
    check(lr.ok() && lr.value().outcome == CaseOutcome::Inapplicable, "transposition below 0 is inapplicable");
    for (int k : {0, 12, -12, 24}) check(!transpose(c, k).ok(), "transpose " + std::to_string(k) + " refused (mr.bad_parameter)");
    check(!scaleTempo(c, Rational(5, 4)).ok(), "tempo factor 5/4 refused");
    check(!shiftTime(c, ShiftUnit::Ticks, 480).ok() && !shiftTime(c, ShiftUnit::Ticks, 0).ok(), "sub-beat offset of a whole beat or zero refused");
    check(!shiftTime(c, ShiftUnit::Bars, 0).ok(), "zero bar shift refused");
    auto before = shiftTime(c, ShiftUnit::Bars, -5);
    check(before.ok() && before.value().outcome == CaseOutcome::Inapplicable && before.value().reason == "time_shift.before_start",
          "removing bars that hold notes is inapplicable");
    auto before2 = shiftTime(c, ShiftUnit::Ticks, -100);
    check(before2.ok() && before2.value().outcome == CaseOutcome::Applied, "negative sub-beat shift after empty bars applies");
    Composition z = mrtest::emptyLeadScore();
    z.tracks[0].notes.push_back(Note{999, 30, 60, 64, 90});
    auto zr = shiftTime(z, ShiftUnit::Ticks, -60);
    check(zr.ok() && zr.value().outcome == CaseOutcome::Inapplicable && zr.value().reason == "time_shift.before_start",
          "sub-beat shift before tick 0 is inapplicable");
    check(!reorderTracks(c, {0, 0, 1}).ok() && !reorderTracks(c, {0, 1}).ok(), "invalid track permutations refused");
    auto one = Composition{};
    one.tracks.push_back(c.tracks[0]);
    auto ident = reorderTracks(one, {0});
    check(ident.ok() && ident.value().outcome == CaseOutcome::Identity, "one track: track reorder is the identity");
    check(invertPermutation({2, 0, 1}) == std::vector<int>({1, 2, 0}), "inverse permutation");
}

void plantedFaults() {
    const Composition c = mrtest::emptyLeadScore();
    RelationParams p; p.semitones = 3;
    auto good = transpose(c, 3);
    check(good.ok() && checkDeclared("transpose", p, c, good.value().value).empty(), "clean transposition passes");
    if (!good.ok()) return;
    Composition vel = good.value().value;
    vel.tracks[0].notes[1].velocity = 30;
    auto v1 = checkDeclared("transpose", p, c, vel);
    bool hit1 = false;
    for (const auto& v : v1) hit1 = hit1 || v.component == "note_attributes";
    check(hit1, "planted fault: velocity change under transpose reported as note_attributes");
    Composition drum = good.value().value;
    for (auto& n : drum.tracks[2].notes) n.pitch += 3;
    auto v2 = checkDeclared("transpose", p, c, drum);
    bool hit2 = false;
    for (const auto& v : v2) hit2 = hit2 || v.component == "drum_note_pitch";
    check(hit2, "planted fault: drum transposition reported as drum_note_pitch");
    auto wrong = transpose(c, 4);
    auto v3 = wrong.ok() ? checkDeclared("transpose", p, c, wrong.value().value) : std::vector<Violation>{};
    bool hit3 = false;
    for (const auto& v : v3) hit3 = hit3 || v.component == "pitched_note_pitch";
    check(hit3, "planted fault: wrong amount (+4 declared +3) reported as pitched_note_pitch");
    // A track reorder that also changes a channel; a tempo scaling that also moves a note.
    RelationParams tp; tp.permutation = {1, 2, 0};
    auto tr = reorderTracks(c, tp.permutation);
    Composition trf = tr.value().value;
    trf.tracks[0].channel = 5;
    check(!checkDeclared("track_reorder", tp, c, trf).empty(), "planted fault: channel change under track reorder reported");
    RelationParams fp; fp.factor = Rational(1, 2);
    auto ts = scaleTempo(c, fp.factor);
    Composition tsf = ts.value().value;
    tsf.tracks[1].notes[0].start += 1;
    check(!checkDeclared("tempo_scale", fp, c, tsf).empty(), "planted fault: moved note under tempo scaling reported");
    check(!checkDeclared("enharmonic_respell", {}, c, good.value().value).empty(), "planted fault: any score change under respelling reported");
}

void respellChecks(const std::vector<mrtest::Song>& fixtures, const std::vector<mrtest::Song>& songs) {
    check(respellPitchName("C#4", RespellMode::BlackKeys) == "Db4" && respellPitchName("Db4", RespellMode::BlackKeys) == "C#4",
          "black-key twins C#4 <-> Db4");
    check(respellPitchName("C4", RespellMode::BlackKeys).empty(), "naturals have no black-key twin");
    check(respellPitchName("C4", RespellMode::Full) == "B#3" && respellPitchName("B#3", RespellMode::Full) == "C4", "full twins C4 <-> B#3");
    check(respellPitchName("B3", RespellMode::Full) == "Cb4" && respellPitchName("Cb4", RespellMode::Full) == "B3", "full twins B3 <-> Cb4");
    check(respellPitchName("E5", RespellMode::Full) == "Fb5" && respellPitchName("F5", RespellMode::Full) == "E#5", "full twins E <-> Fb, F <-> E#");
    check(respellPitchName("C##5", RespellMode::Full).empty() && respellPitchName("C-1", RespellMode::Full).empty(),
          "double accidentals and names without a valid twin are left unchanged");
    check(respellChordSymbol("F#m7/C#", RespellMode::BlackKeys) == "Gbm7/Db", "chord root and slash bass respelled");
    check(respellChordSymbol("Bbm7b5", RespellMode::BlackKeys) == "A#m7b5", "chord suffix kept");
    check(respellChordSymbol("V7", RespellMode::Full).empty(), "roman numerals are not respelled");
    for (const auto& s : fixtures) {
        if (!s.engineFree) continue;
        for (RespellMode m : {RespellMode::BlackKeys, RespellMode::Full}) {
            const std::string tag = s.name + (m == RespellMode::Full ? " full" : " black_keys");
            auto r = respellDocument(s.doc, m);
            check(r.ok(), tag + " respelled");
            if (!r.ok()) continue;
            RelationParams p; p.mode = m;
            auto v = checkDeclaredDocument("enharmonic_respell", p, s.doc, r.value().value);
            check(v.empty(), tag + " declared-change check" + joinViolations(v));
            if (s.name == "accidentals") check(r.value().changed >= 10, tag + " changes at least 10 spellings");
            auto c2 = mrtest::compileDoc(r.value().value);
            check(c2.has_value() && smfBytes(*c2) == smfBytes(s.comp), tag + " compiles to a byte-identical SMF (engine-free)");
            auto again = respellDocument(s.doc, m);
            check(again.ok() && mgl::sameAst(again.value().value, r.value().value), tag + " deterministic");
        }
    }
    int same = 0, total = 0;
    for (const auto& s : songs) {
        auto r = respellDocument(s.doc, RespellMode::Full);
        if (!r.ok()) { check(false, s.name + " respelled"); continue; }
        auto v = checkDeclaredDocument("enharmonic_respell", RelationParams{}, s.doc, r.value().value);
        check(v.empty(), s.name + " respell declared-change check" + joinViolations(v));
        auto c2 = mrtest::compileDoc(r.value().value);
        ++total;
        if (c2 && smfBytes(*c2) == smfBytes(s.comp)) ++same;
        else std::printf("note: %s respelled (engine song) compiles to a different SMF\n", s.name.c_str());
    }
    std::printf("respell R6-004 songs (with engines): %d/%d byte-identical SMF\n", same, total);
}

void sectionChecks(const std::vector<mrtest::Song>& all) {
    int applied = 0;
    for (const auto& s : all) {
        const int n = static_cast<int>(s.doc.sections.size());
        RelationParams p; p.permutation = rotation(n, 1, 1);
        auto r = reorderSections(s.doc, p.permutation);
        check(r.ok(), s.name + " section reorder accepted");
        if (!r.ok()) continue;
        if (r.value().outcome == CaseOutcome::Applied) ++applied;
        auto v = checkDeclaredDocument("section_reorder", p, s.doc, r.value().value);
        check(v.empty(), s.name + " section reorder declared-change check" + joinViolations(v));
        if (n >= 3) check(r.value().value.sections[0].name == s.doc.sections[0].name, s.name + " first section stays first");
    }
    check(applied >= 1, "section reorder applied at least once");
    if (!all.empty() && all[0].doc.sections.size() >= 2) {
        std::vector<int> bad(all[0].doc.sections.size());
        for (std::size_t i = 0; i < bad.size(); ++i) bad[i] = static_cast<int>(bad.size() - 1 - i);
        auto r = reorderSections(all[0].doc, bad);
        check(!r.ok() && r.error().code == "mr.bad_parameter", "a permutation moving the first section is refused");
    }
    // planted fault: a section reorder that also renames a track
    for (const auto& s : all) {
        if (s.doc.sections.size() < 3 || s.doc.tracks.empty()) continue;
        RelationParams p; p.permutation = rotation(static_cast<int>(s.doc.sections.size()), 1, 1);
        auto r = reorderSections(s.doc, p.permutation);
        mgl::Document bad = r.value().value;
        bad.tracks[0].name += "_X";
        check(!checkDeclaredDocument("section_reorder", p, s.doc, bad).empty(), "planted fault: track rename under section reorder reported");
        mgl::Document badSpell = s.doc;
        RelationParams rp;
        bool changedName = false;
        for (auto& th : badSpell.themes)
            for (auto& m : th.motif)
                if (!changedName && m != "r" && m != "R") { m = m == "C4" ? "D4" : "C4"; changedName = true; }
        if (changedName)
            check(!checkDeclaredDocument("enharmonic_respell", rp, s.doc, badSpell).empty(), "planted fault: a changed pitch under respelling reported");
        break;
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_metamorphic_transforms_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r6_metamorphic_transforms_check <r6 songs dir> <metamorphic fixtures dir>\n");
        return 2;
    }
    const auto songs = mrtest::loadSongs(argv[1]);
    const auto fixtures = mrtest::loadSongs(argv[2]);
    check(songs.size() == 24, "24 R6-004 songs loaded (got " + std::to_string(songs.size()) + ")");
    check(fixtures.size() == 4, "4 constructed fixtures loaded (got " + std::to_string(fixtures.size()) + ")");
    for (const auto& f : fixtures) check(f.engineFree, f.name + " is engine-free");

    catalogueChecks();
    Counts n;
    const Composition lead = mrtest::emptyLeadScore();
    transformAll("lead-score", lead, n);
    for (const auto& s : fixtures) transformAll(s.name, s.comp, n);
    for (const auto& s : songs) transformAll(s.name, s.comp, n);
    std::printf("transforms: applied %d, identity %d, inapplicable %d\n", n.applied, n.identity, n.inapplicable);
    check(n.applied > 0, "transforms applied");
    channelChecks(songs, lead);
    outOfRangeChecks();
    plantedFaults();
    respellChecks(fixtures, songs);
    std::vector<mrtest::Song> all = fixtures;
    all.insert(all.end(), songs.begin(), songs.end());
    sectionChecks(all);

    if (mrtest::failures) {
        std::printf("r6_metamorphic_transforms_check: %d failure(s)\n", mrtest::failures);
        return 1;
    }
    std::printf("r6_metamorphic_transforms_check: OK\n");
    return 0;
}
