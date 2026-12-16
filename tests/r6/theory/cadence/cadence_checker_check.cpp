// MG-753 (R6-217) core.r6_theory_cadence_checker (spec US1; SC-001, SC-002, SC-005). Written from the frozen theory
// definitions, the MG-725 notes and label files, MG-728's contracts/reference-cli.md and the MG-753 spec only (B5).
//   (a) chord-map findings == label `expected` on the 31 dev cadence passages (shared exact-multiset rule);
//   (b) realised findings with the construction key supplied == `expected`;
//   (c) realised with the notes_only key: source and key as MG-736 gives them; findings == `expected` where the keys
//       match; mismatches listed, never counted as passes;
//   (d) no chord map -> chord-map rule-level no_chord_map, realised report unchanged;
//   (e) penultimate roman V/V -> chord-map unknown_chord;
//   (f) empty notes -> realised no_key; keyDeclared false -> chord-map no_key;
//   (g) the 24 plan item 004 songs: one finding or location-level entry per section end per mode, deterministic, timed;
//   (h) definitions_sha256 equals the fixture manifest;
//   (j) scope: declared_voices on dev passages, diagnostic_polyphonic on a copy with an overlapping note, counts per
//       texture; realised limitations appoggiatura_at_tc;
//   (k) an applied dominant sounding in the penultimate span -> realised unknown_chord;
//   (l) phrase end at tick 0 -> realised no_penultimate (chord map unknown_chord); final span an open fifth ->
//       realised unlabelled_span no_template;
//   (m) every dev passage twice -> byte-identical reports;
//   (n) classifier-table.json rows in both modes (FR-021);
//   (o) realised-spans.json fixtures (FR-024);
//   (p) empty declared phrase_ends -> no_phrase_end; two section ends at one tick -> shared_phrase_end; a tied
//       notes_only key -> no_key detail tied; finding tracks follow the voice order (mean pitch: composition_tracks);
//   (q) MG-885 quantisation guard versions: pre/1 snap edges, V1 identity, 230-tick ends, off-grid onsets;
//   (i) optional --compare-reference <dir>: chord-map agreement with saved reference outputs (never changes the exit).
// Usage: r6_theory_cadence_checker_check <dev fixture dir> <songs dir> <cadence test dir> [--compare-reference <dir>]
//        [--dump-song <name>] (prints that song's canonical result, for evidence)
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "cadence_support.h"
#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/theory/checkers.h"

namespace {
using namespace mg;
using namespace mg::theory;
using namespace mg::cadtest;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 120) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

std::string dump(const CadenceModeReport& r) { return toJson(r).dump(); }

bool sameKey(const KeySignature& a, const KeySignature& b) {
    const bool am = a.scale != "major", bm = b.scale != "major";
    return ((a.tonic % 12) + 12) % 12 == ((b.tonic % 12) + 12) % 12 && am == bm;
}

std::size_t locationEntries(const CadenceModeReport& r) {
    std::size_t n = 0;
    for (const auto& e : r.notApplicable)
        if (e.tick) ++n;
    return n;
}

bool hasRuleLevel(const CadenceModeReport& r) {
    for (const auto& e : r.notApplicable)
        if (!e.tick) return true;
    return false;
}

const CadenceFinding* findingAt(const CadenceModeReport& r, Tick t) {
    for (const auto& f : r.findings)
        if (f.tick == t) return &f;
    return nullptr;
}

std::string verdictOf(const CadenceFinding& f) {
    std::string s = f.subtype + "|";
    for (const auto& x : f.evidence["iac_reason"].asArray()) s += x.asString() + ",";
    s += "|" + (f.evidence["none_reason"].isNull() ? std::string("null") : f.evidence["none_reason"].asString());
    return s;
}

std::string verdictOfExpected(const Json& e) {
    std::string s = e["subtype"].asString() + "|";
    for (const auto& x : e["iac_reason"].asArray()) s += x.asString() + ",";
    s += "|" + (e["none_reason"].isNull() ? std::string("null") : e["none_reason"].asString());
    return s;
}

// Replaces the notes of every voice sounding in [a, b) by the given pitches (one per voice, highest first).
Composition withSpanPitches(const Composition& c, Tick a, Tick b, const std::vector<int>& pitches) {
    Composition x = c;
    for (std::size_t i = 0; i < x.tracks.size() && i < pitches.size(); ++i) {
        auto& notes = x.tracks[i].notes;
        std::vector<Note> keep;
        for (const auto& n : notes)
            if (n.end() <= a || n.start >= b) keep.push_back(n);
        Note n;
        n.id = x.allocateId();
        n.start = a;
        n.duration = b - a;
        n.pitch = pitches[i];
        n.velocity = 80;
        keep.push_back(n);
        std::sort(keep.begin(), keep.end(), [](const Note& p, const Note& q) { return p.start < q.start; });
        notes = keep;
    }
    return x;
}

void classifierTable(const fs::path& dir, std::size_t& rows) {
    auto tj = readJson(dir / "classifier-table.json");
    EXPECT(tj.has_value(), "classifier-table.json missing or not JSON");
    if (!tj) return;
    std::set<std::string> seen;
    for (const auto& row : (*tj)["rows"].asArray()) {
        const std::string id = row["id"].asString();
        const Composition c = compositionFromInline(row);
        CadenceOptions o;
        std::vector<Tick> pe;
        for (const auto& t : row["phrase_ends"].asArray()) pe.push_back(t.asInt());
        o.phraseEnds = pe;
        o.voiceOrder = declaredOrder(c);
        const Tick tf = pe.front();
        const auto cm = checkCadencesChordMap(c, o);
        const auto rl = checkCadencesRealisedWithKey(c, c.key, o);
        const Json& ex = row["expected"];
        for (const auto* r : {&cm, &rl}) {
            const std::string where = "classifier row " + id + " (" + r->mode + ")";
            if (ex.contains("not_applicable")) {
                EXPECT(r->findings.empty(), where + ": unexpected finding");
                EXPECT(hasNa(*r, tf, ex["not_applicable"].asString()), where + ": expected " + ex["not_applicable"].asString() + ", got " + dump(*r));
                seen.insert("na:" + ex["not_applicable"].asString());
                continue;
            }
            const auto* f = findingAt(*r, tf);
            EXPECT(f != nullptr && r->findings.size() == 1, where + ": expected one finding, got " + dump(*r));
            if (!f) continue;
            EXPECT(verdictOf(*f) == verdictOfExpected(ex), where + ": expected " + verdictOfExpected(ex) + ", got " + verdictOf(*f));
            EXPECT(f->voices.size() == 2 && f->voices.front() == "S" && f->voices.back() == "B", where + ": voices not [S, B]");
            EXPECT(f->tracks == std::vector<int>({0, 3}), where + ": tracks not [0, 3]");
            seen.insert(verdictOfExpected(ex));
        }
        ++rows;
    }
    for (const char* v : {"PAC||null", "IAC|inversion,|null", "IAC|soprano_not_tonic,|null", "IAC|no_top,|null",
                          "IAC|inversion,leading_tone_chord,|null", "IAC|leading_tone_chord,|null",
                          "IAC|inversion,soprano_not_tonic,|null", "DC||null", "PC||null", "HC||null", "none||v7_final",
                          "none||inverted_v_final", "none||v_to_iv", "none||other", "na:unknown_chord"})
        EXPECT(seen.count(v), std::string("classifier table: no row for ") + v);
}

Composition shifted(const Composition& c, Tick s) {
    Composition x = c;
    for (auto& t : x.tracks)
        for (auto& n : t.notes) {
            const Tick end = n.end() + s;
            n.start = std::max<Tick>(0, n.start + s);
            n.duration = end - n.start;
        }
    return x;
}

void realisedSpans(const fs::path& dir, std::size_t& variants) {
    auto rj = readJson(dir / "realised-spans.json");
    EXPECT(rj.has_value(), "realised-spans.json missing or not JSON");
    if (!rj) return;
    for (const auto& fx : (*rj)["fixtures"].asArray()) {
        const std::string id = fx["id"].asString();
        const Composition base = compositionFromInline(fx);
        CadenceOptions o;
        o.voiceOrder = declaredOrder(base);
        if (fx.contains("phrase_ends")) {
            std::vector<Tick> pe;
            for (const auto& t : fx["phrase_ends"].asArray()) pe.push_back(t.asInt());
            o.phraseEnds = pe;
        }
        std::vector<Tick> shifts = {0};
        for (const auto& s : fx["shifts"].asArray()) shifts.push_back(s.asInt());
        const Json& ex = fx["expected"];
        for (Tick s : shifts) {
            const Composition c = s == 0 ? base : shifted(base, s);
            const std::string where = "realised fixture " + id + " shift " + std::to_string(s);
            const auto r = checkCadencesRealisedWithKey(c, c.key, o);
            // spans as [start, label]
            std::vector<std::string> got, want;
            for (const auto& sp : r.spans.asArray()) got.push_back(std::to_string(sp.asArray()[0].asInt()) + ":" + sp.asArray()[2].asString());
            for (const auto& sp : ex["spans"].asArray()) want.push_back(std::to_string(sp.asArray()[0].asInt()) + ":" + sp.asArray()[1].asString());
            EXPECT(got == want, where + ": spans " + joinKeys(got) + " expected " + joinKeys(want));
            std::vector<std::string> gf, wf;
            for (const auto& f : r.findings) gf.push_back(std::to_string(f.tick) + ":" + verdictOf(f));
            for (const auto& f : ex["findings"].asArray()) wf.push_back(std::to_string(f["tick"].asInt()) + ":" + verdictOfExpected(f));
            EXPECT(gf == wf, where + ": findings " + joinKeys(gf) + " expected " + joinKeys(wf) + " report " + dump(r));
            EXPECT(r.notApplicable.empty(), where + ": unexpected not-applicable entries " + dump(r));
            const std::string scope = s == 0 ? ex["scope"].asString() : "diagnostic_unquantised";
            EXPECT(r.scope == scope, where + ": scope " + r.scope + " expected " + scope);
            if (s != 0) EXPECT(r.offGridNotes > 0, where + ": off_grid_notes 0");
            // No span shorter than one beat in the humanised fixtures (no 5-tick final span).
            for (const auto& sp : r.spans.asArray())
                EXPECT(sp.asArray()[1].asInt() - sp.asArray()[0].asInt() >= 240, where + ": short span " + sp.dump());
            ++variants;
        }
    }
}

// (q) MG-885 quantisation guard versions (MG-756 red team B2): V2 judges onsets only after the pre/1 snap (PPQ/16
// window, inclusive, PPQ/4 first on a tie); V1 (default) is byte-identical to MG-753 and carries no guard field.
void quantisationGuards(const fs::path& dir, std::size_t& cases) {
    // snap helper at PPQ 480 (grid 120 and 80, window 30)
    const auto snap = [](Tick t) { return snapOnsetPre1(t, 480); };
    EXPECT(snap(0) == Tick(0) && snap(3) == Tick(0) && snap(30) == Tick(0), "pre/1 snap: within the window");
    EXPECT(!snap(31) && !snap(40) && !snap(200) && !snap(203), "pre/1 snap: beyond the window");
    EXPECT(snap(100) == Tick(120), "pre/1 snap: tie between 80 and 120 goes to the PPQ/4 point");
    EXPECT(snap(83) == Tick(80) && snap(-3) == Tick(0), "pre/1 snap: nearest PPQ/6 point, negative tick");
    EXPECT(snapOnsetPre1(5, 0) == std::nullopt, "pre/1 snap: PPQ 0 has no grid");
    cases += 5;
    auto rj = readJson(dir / "realised-spans.json");
    EXPECT(rj.has_value(), "realised-spans.json missing or not JSON");
    if (!rj) return;
    const Json& fx = (*rj)["fixtures"].asArray().front();
    const Composition base = compositionFromInline(fx);
    EXPECT(base.timeMap.ppq() == 480, "guard fixture PPQ 480");
    CadenceOptions v1, v2;
    v1.voiceOrder = declaredOrder(base);
    v2.voiceOrder = v1.voiceOrder;
    v2.quantisationGuard = QuantisationGuard::V2;
    const auto run = [&](const Composition& c, const CadenceOptions& o) { return checkCadencesRealisedWithKey(c, c.key, o); };
    // base: on the grid under both guards, V1 bytes equal the default options' bytes, no guard field in V1
    {
        CadenceOptions dflt;
        dflt.voiceOrder = v1.voiceOrder;
        const auto a = run(base, dflt), b = run(base, v1), g = run(base, v2);
        EXPECT(dump(a) == dump(b), "default options and explicit V1 differ");
        EXPECT(dump(a).find("quantisation_guard") == std::string::npos, "V1 report carries a guard field");
        EXPECT(toJson(g)["quantisation_guard"].asString() == "v2_onset_pre1", "V2 report lacks the guard record");
        EXPECT(toJson(checkCadencesChordMap(base, v2))["quantisation_guard"].asString() == "v2_onset_pre1",
               "V2 chord-map report lacks the guard record");
        EXPECT(a.scope != "diagnostic_unquantised" && g.scope == a.scope && g.offGridNotes == 0, "base fixture scope moved under V2");
        cases += 5;
    }
    // 230-tick note ends, onsets unchanged: V1 flags, V2 keeps the base scope
    {
        Composition c = base;
        for (auto& t : c.tracks)
            for (auto& n : t.notes) n.duration = 230;
        const auto a = run(c, v1), g = run(c, v2);
        EXPECT(a.scope == "diagnostic_unquantised" && a.offGridNotes > 0, "230-tick ends not flagged by V1: " + a.scope);
        EXPECT(g.scope != "diagnostic_unquantised" && g.offGridNotes == 0, "230-tick ends flagged by V2: " + g.scope);
        cases += 2;
    }
    // first voice note moved: +3 ticks (inside the snap window) stays on the grid; to 240k+40 (40 from every grid
    // point) is off the grid under V2
    {
        std::size_t ti = 0;
        while (ti < base.tracks.size() && base.tracks[ti].notes.empty()) ++ti;
        EXPECT(ti < base.tracks.size(), "guard fixture has notes");
        if (ti == base.tracks.size()) return;
        Composition near = base, far = base;
        near.tracks[ti].notes.front().start += 3;
        auto& fn = far.tracks[ti].notes.front();
        const Tick end = fn.end();
        fn.start = (fn.start / 240) * 240 + 40;
        fn.duration = std::max<Tick>(1, end - fn.start);
        const auto gn = run(near, v2), gf = run(far, v2), af = run(far, v1);
        EXPECT(gn.offGridNotes == 0 && gn.scope != "diagnostic_unquantised", "+3-tick onset flagged by V2");
        EXPECT(gf.scope == "diagnostic_unquantised" && gf.offGridNotes == 1, "40-tick off-grid onset not flagged by V2: " + gf.scope);
        EXPECT(af.scope == "diagnostic_unquantised", "40-tick off-grid onset not flagged by V1");
        cases += 3;
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_theory_cadence_checker_check, int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: r6_theory_cadence_checker_check <dev dir> <songs dir> <cadence test dir> [--compare-reference <dir>]\n");
        return 2;
    }
    const fs::path dev = argv[1], songsDir = argv[2], cadDir = argv[3];
    fs::path refDir;
    std::string dumpSong;
    for (int i = 4; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--compare-reference") refDir = argv[i + 1];
        if (std::string(argv[i]) == "--dump-song") dumpSong = argv[i + 1];
    }

    // (h) definitions hash.
    {
        auto m = readJson(dev.parent_path() / "manifest.json");
        EXPECT(m && (*m)["definitions"]["sha256"].asString() == kTheoryDefinitionsSha256, "definitions_sha256 differs from the fixture manifest");
    }

    std::vector<std::string> errors;
    const auto passages = cadencePassages(dev, errors);
    for (const auto& e : errors) fail(e);

    struct Count {
        std::size_t n = 0, chordMap = 0, supplied = 0, notesOnlyMatch = 0, notesOnlyKeyMismatch = 0;
    };
    std::map<std::string, Count> perTexture;
    std::vector<std::string> keyMismatches;
    std::size_t refAgree = 0, refNa = 0, refCompared = 0;
    for (const auto& p : passages) {
        auto& cnt = perTexture[p.texture];
        ++cnt.n;
        const auto o = p.options();
        const auto want = expectedCadenceKeys(p.label);
        EXPECT(!want.empty(), p.id + ": label has no cad.type expected entry");
        // (a)
        const auto cm = checkCadencesChordMap(p.comp, o);
        if (reportKeys(cm) == want) ++cnt.chordMap;
        else fail(p.id + " chord_map: got " + joinKeys(reportKeys(cm)) + " expected " + joinKeys(want) + " " + dump(cm));
        EXPECT(cm.mode == "chord_map" && cm.keySource == "declared" && cm.keyScope == "phrase_end", p.id + ": chord-map report fields");
        // (b)
        const auto rs = checkCadencesRealisedWithKey(p.comp, p.constructionKey, o);
        if (reportKeys(rs) == want) ++cnt.supplied;
        else fail(p.id + " realised(supplied): got " + joinKeys(reportKeys(rs)) + " expected " + joinKeys(want) + " " + dump(rs));
        EXPECT(rs.keySource == "supplied" && rs.keyScope == "song", p.id + ": realised supplied report fields");
        // (c)
        auto both = checkCadences(p.comp, o);
        EXPECT(both.ok(), p.id + ": checkCadences failed");
        if (both.ok()) {
            const auto& rn = both.value().realised;
            analysis::KeyOptions ko;
            ko.mode = analysis::KeyMode::NotesOnly;
            const auto k = analysis::estimateKeyWith(p.comp, ko);
            EXPECT(rn.keySource == "notes_only", p.id + ": realised key source");
            EXPECT(k.ok() && rn.keyEstimate.dump() == analysis::toJson(k.value()).dump(), p.id + ": key_estimate differs from MG-736");
            EXPECT(dump(both.value().chordMap) == dump(cm), p.id + ": checkCadences chord map differs");
            if (k.ok() && k.value().key && !k.value().tied && sameKey(*k.value().key, p.constructionKey)) {
                EXPECT(rn.key && sameKey(*rn.key, p.constructionKey), p.id + ": realised key");
                if (reportKeys(rn) == want) ++cnt.notesOnlyMatch;
                else fail(p.id + " realised(notes_only): got " + joinKeys(reportKeys(rn)) + " expected " + joinKeys(want));
            } else {
                ++cnt.notesOnlyKeyMismatch;
                keyMismatches.push_back(p.id + " construction " + keyName(p.constructionKey) + " notes_only " +
                                        (k.ok() && k.value().key ? keyName(*k.value().key) : std::string("none")) +
                                        (k.ok() && k.value().tied ? " (tied)" : ""));
            }
            EXPECT(toJson(both.value())["schema"].asString() == "mg.theory.cadence_result/1", p.id + ": result schema");
        }
        // (j) scope and limitations
        EXPECT(cm.scope == "declared_voices" && rs.scope == "declared_voices", p.id + ": scope not declared_voices");
        EXPECT(rs.limitations == std::vector<std::string>({"appoggiatura_at_tc"}), p.id + ": realised limitations");
        // (m) determinism
        EXPECT(dump(checkCadencesChordMap(p.comp, o)) == dump(cm), p.id + ": chord-map report not deterministic");
        EXPECT(dump(checkCadencesRealisedWithKey(p.comp, p.constructionKey, o)) == dump(rs), p.id + ": realised report not deterministic");
        // (d) no chord map
        {
            Composition x = p.comp;
            x.chords.clear();
            const auto cm2 = checkCadencesChordMap(x, o);
            EXPECT(cm2.findings.empty() && hasNa(cm2, std::nullopt, "no_chord_map"), p.id + ": no chord map -> no_chord_map");
            EXPECT(dump(checkCadencesRealisedWithKey(x, p.constructionKey, o)) == dump(rs), p.id + ": realised changed without chord map");
        }
        // (e) penultimate roman V/V
        for (Tick tf : p.phraseEnds) {
            Composition x = p.comp;
            for (auto& ch : x.chords)
                if (ch.start + ch.duration == tf) ch.roman = "V/V";
            const auto cm2 = checkCadencesChordMap(x, o);
            EXPECT(hasNa(cm2, tf, "unknown_chord") && !findingAt(cm2, tf), p.id + ": V/V penultimate -> unknown_chord");
        }
        // (i) reference agreement (inter-implementation agreement, never accuracy).
        if (!refDir.empty()) {
            ++refCompared;
            auto rj = readJson(refDir / (p.id + ".json"));
            if (!rj || (*rj)["schema"].asString() != "mg.theory.reference_result/1") {
                ++refNa;
            } else {
                std::vector<std::string> ref;
                for (const auto& f : (*rj)["findings"].asArray())
                    if (f["rule_id"].asString() == "cad.type") ref.push_back(matchKey(f));
                std::sort(ref.begin(), ref.end());
                if (ref == reportKeys(cm)) ++refAgree;
                else std::printf("reference disagreement %s: reference %s product %s\n", p.id.c_str(), joinKeys(ref).c_str(),
                                 joinKeys(reportKeys(cm)).c_str());
            }
        }
    }

    // (f) empty notes / undeclared key.
    if (!passages.empty()) {
        const auto& p = passages.front();
        Composition x = p.comp;
        for (auto& t : x.tracks) t.notes.clear();
        auto r = checkCadences(x, p.options());
        EXPECT(r.ok() && hasNa(r.value().realised, std::nullopt, "no_key") && r.value().realised.findings.empty(),
               "empty notes -> realised no_key");
        Composition y = p.comp;
        y.keyDeclared = false;
        const auto cm = checkCadencesChordMap(y, p.options());
        EXPECT(hasNa(cm, std::nullopt, "no_key") && cm.findings.empty(), "keyDeclared false -> chord-map no_key");
        // refusal of a key result that is not notes_only
        analysis::KeyOptions ko;  // shipped
        auto k = analysis::estimateKeyWith(p.comp, ko);
        auto bad = checkCadencesRealised(p.comp, k.value(), p.options());
        EXPECT(!bad.ok() && bad.error().code == "cadence.key_not_notes_only", "shipped key result not refused");
    }

    // (j) polyphonic copy, (k) applied dominant, (l) edge cases, (p) voice order: on we-11a.
    for (const auto& p : passages) {
        if (p.id != "we-11a") continue;
        const auto o = p.options();
        {
            Composition x = p.comp;
            Note n = x.tracks[1].notes.front();
            n.id = x.allocateId();
            n.pitch += 3;
            x.tracks[1].notes.push_back(n);
            const auto cm = checkCadencesChordMap(x, o);
            const auto rs = checkCadencesRealisedWithKey(x, p.constructionKey, o);
            EXPECT(cm.scope == "diagnostic_polyphonic" && rs.scope == "diagnostic_polyphonic", "polyphonic copy: scope");
            EXPECT(rs.polyphonicTracks == std::vector<int>({1}), "polyphonic copy: polyphonic_tracks");
        }
        {
            // pen span [960, 1920): D F# A C (V7/V) in every voice.
            const Composition x = withSpanPitches(p.comp, 960, 1920, {72, 66, 57, 50});
            const auto rs = checkCadencesRealisedWithKey(x, p.constructionKey, o);
            EXPECT(hasNa(rs, 1920, "unknown_chord") && rs.findings.empty(), "applied dominant -> realised unknown_chord: " + dump(rs));
        }
        {
            CadenceOptions z = o;
            z.phraseEnds = std::vector<Tick>{0};
            const auto rs = checkCadencesRealisedWithKey(p.comp, p.constructionKey, z);
            EXPECT(hasNa(rs, 0, "no_penultimate"), "phrase end 0 -> realised no_penultimate: " + dump(rs));
            const auto cm = checkCadencesChordMap(p.comp, z);
            EXPECT(hasNa(cm, 0, "unknown_chord"), "phrase end 0 -> chord map unknown_chord: " + dump(cm));
        }
        {
            const Composition x = withSpanPitches(p.comp, 1920, 3840, {72, 67, 60, 48});
            const auto rs = checkCadencesRealisedWithKey(x, p.constructionKey, o);
            EXPECT(hasNa(rs, 1920, "unlabelled_span", "no_template"), "open fifth final -> unlabelled_span no_template: " + dump(rs));
        }
        {
            CadenceOptions z = o;
            z.phraseEnds = std::vector<Tick>{};
            EXPECT(hasNa(checkCadencesChordMap(p.comp, z), std::nullopt, "no_phrase_end"), "empty phrase_ends -> chord map no_phrase_end");
            EXPECT(hasNa(checkCadencesRealisedWithKey(p.comp, p.constructionKey, z), std::nullopt, "no_phrase_end"),
                   "empty phrase_ends -> realised no_phrase_end");
        }
        {
            // Tracks stored lowest first and no declared order: mean pitch recovers S..B.
            Composition x = p.comp;
            std::reverse(x.tracks.begin(), x.tracks.end());
            CadenceOptions z;
            z.phraseEnds = p.phraseEnds;
            const std::vector<CadenceModeReport> reps = {checkCadencesChordMap(x, z), checkCadencesRealisedWithKey(x, p.constructionKey, z)};
            for (const auto& rr : reps) {
                const auto* r = &rr;
                EXPECT(r->voiceOrderSource == "mean_pitch" && r->scope == "monophonic_tracks", r->mode + ": mean-pitch order fields");
                EXPECT(r->findings.size() == 1, r->mode + ": mean-pitch order finding");
                if (r->findings.size() == 1) {
                    const auto& f = r->findings.front();
                    EXPECT(f.tracks == std::vector<int>({0, 3}) && f.voices == std::vector<std::string>({"S", "B"}), r->mode + ": tracks/voices");
                    EXPECT(f.evidence["composition_tracks"].dump() == "[3,0]", r->mode + ": composition_tracks " + f.evidence.dump());
                    EXPECT(f.subtype == "PAC", r->mode + ": mean-pitch order subtype");
                }
            }
        }
        {
            // Two section ends at the same tick (sections [0, 2) and [1, 1) both end at bar 2): the later one is
            // unknown_phrase_end detail shared_phrase_end.
            Composition x = p.comp;
            x.sections = {Section{"a", "verse", 0, 2}, Section{"b", "verse", 1, 1}};
            CadenceOptions z;
            z.voiceOrder = p.voiceOrder;
            const std::vector<CadenceModeReport> shared = {checkCadencesChordMap(x, z), checkCadencesRealisedWithKey(x, p.constructionKey, z)};
            for (const auto& r : shared) {
                EXPECT(r.findings.size() == 1 && hasNa(r, 3840, "unknown_phrase_end", "shared_phrase_end"),
                       r.mode + ": shared section end " + dump(r));
            }
        }
    }
    {
        // Tied notes_only key: an augmented triad C E G# (MG-736: kk ties) -> realised no_key detail tied.
        const Composition c = buildComposition({{"S", {{0, 1920, 68}}}, {"A", {{0, 1920, 64}}}, {"B", {{0, 1920, 48}}}}, {}, 0, false);
        CadenceOptions o;
        o.phraseEnds = std::vector<Tick>{960};
        o.voiceOrder = declaredOrder(c);
        auto r = checkCadences(c, o);
        EXPECT(r.ok() && hasNa(r.value().realised, std::nullopt, "no_key", "tied") && !r.value().realised.key,
               "tied notes_only key -> no_key tied: " + (r.ok() ? dump(r.value().realised) : std::string("error")));
    }

    // (n), (o)
    std::size_t rows = 0, variants = 0;
    classifierTable(cadDir, rows);
    realisedSpans(cadDir, variants);
    std::size_t guardCases = 0;
    quantisationGuards(cadDir, guardCases);

    // (g) the 24 plan item 004 songs.
    std::vector<std::string> songErrors;
    const auto songs = loadSongs(songsDir, songErrors);
    for (const auto& e : songErrors) fail(e);
    std::size_t songFindings = 0, songUnknownEnds = 0, songLocation = 0;
    double maxMs = 0, totalMs = 0;
    std::map<std::string, std::size_t> songScopes;
    for (const auto& s : songs) {
        const auto t0 = std::chrono::steady_clock::now();
        auto r1 = checkCadences(s.comp);
        const auto t1 = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        maxMs = std::max(maxMs, ms);
        totalMs += ms;
        EXPECT(r1.ok(), s.name + ": checkCadences failed");
        if (!r1.ok()) continue;
        if (s.name == dumpSong) std::printf("dump %s: %s\n", s.name.c_str(), toJson(r1.value()).dump().c_str());
        auto r2 = checkCadences(s.comp);
        EXPECT(r2.ok() && toJson(r1.value()).dump() == toJson(r2.value()).dump(), s.name + ": song reports not byte-identical");
        for (const auto* r : {&r1.value().realised, &r1.value().chordMap}) {
            ++songScopes[r->mode + ":" + r->scope];
            if (hasRuleLevel(*r)) continue;
            EXPECT(r->findings.size() + locationEntries(*r) == s.comp.sections.size(),
                   s.name + " " + r->mode + ": " + std::to_string(r->findings.size()) + " findings + " +
                       std::to_string(locationEntries(*r)) + " entries for " + std::to_string(s.comp.sections.size()) + " section ends");
            songFindings += r->findings.size();
            songLocation += locationEntries(*r);
            for (const auto& e : r->notApplicable)
                if (e.reason == "unknown_phrase_end") ++songUnknownEnds;
        }
        std::printf("song %s: %.1f ms realised=%s/%zu findings chord_map=%s/%zu findings\n", s.name.c_str(), ms,
                    r1.value().realised.scope.c_str(), r1.value().realised.findings.size(), r1.value().chordMap.scope.c_str(),
                    r1.value().chordMap.findings.size());
    }

    for (const auto& m : keyMismatches) std::printf("notes_only key mismatch: %s\n", m.c_str());
    for (const auto& [tex, c] : perTexture)
        std::printf("texture %s: passages=%zu chord_map=%zu/%zu realised_supplied=%zu/%zu realised_notes_only=%zu/%zu key_mismatch=%zu\n",
                    tex.c_str(), c.n, c.chordMap, c.n, c.supplied, c.n, c.notesOnlyMatch, c.n - c.notesOnlyKeyMismatch,
                    c.notesOnlyKeyMismatch);
    for (const auto& [k, n] : songScopes) std::printf("product songs scope %s: %zu\n", k.c_str(), n);
    if (!refDir.empty())
        std::printf("reference agreement: %zu/%zu (oracle n/a: %zu)\n", refAgree, refCompared - refNa, refNa);

    if (failures) {
        std::printf("r6_theory_cadence_checker_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("MG-885 quantisation guard cases: %zu\n", guardCases);
    std::printf("r6_theory_cadence_checker_check: OK passages=%zu classifier_rows=%zu realised_fixtures=%zu songs=%zu "
                "song_findings=%zu song_entries=%zu unknown_phrase_end=%zu key_mismatch=%zu max_ms=%.1f mean_ms=%.1f\n",
                passages.size(), rows, variants, songs.size(), songFindings, songLocation, songUnknownEnds, keyMismatches.size(),
                maxMs, songs.empty() ? 0.0 : totalMs / double(songs.size()));
    return 0;
}
