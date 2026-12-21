// MG-2639 (extends MG-673, part 1): the compile result names the evidence of every CADENCE point (section, phrase, score
// bar, local key, approach and arrival chords, per pitched ENGINE track the outcome and the deciding note), and the
// evidence holds on the realised events: every deciding note is a note of the compiled song, and the outcome re-derived
// here from the compiled notes alone (independent of the library's check) equals the reported one. Planted plans as
// core.r6_cadence_realised: AUTHENTIC, HALF, PLAGAL, DECEPTIVE x C, G, F major and D minor x three lead engines x seeds
// 1-5, one 8-bar section over a 4-bar harmony (cadences at score bars 4 and 8). Also: no CADENCE gives no evidence, the
// "declared but not realised" warnings match the entries not realised, and the JSON form. Qt-free (mg_core only).
// Prints "mg2639_cadence_evidence_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::mgl;

namespace {

struct Key { const char* name; const char* tonic; bool minor; };
struct Goal { const char* type; const char* major; const char* minor; const char* approachMajor; const char* approachMinor; const char* arrivalMajor; const char* arrivalMinor; };

const std::vector<Key> kKeys = {{"C_MAJOR", "C", false}, {"G_MAJOR", "G", false}, {"F_MAJOR", "F", false}, {"D_MINOR", "D", true}};
const std::vector<Goal> kGoals = {
    {"AUTHENTIC", "I | IV | V | I", "i | iv | V | i", "V", "V", "I", "i"},
    {"HALF", "I | vi | IV | V", "i | VI | iv | V", "IV", "iv", "V", "V"},
    {"PLAGAL", "I | V | IV | I", "i | V | iv | i", "IV", "iv", "I", "i"},
    {"DECEPTIVE", "I | IV | V | vi", "i | iv | V | VI", "V", "V", "vi", "VI"},
};
const std::vector<const char*> kLeads = {"contour_arch", "phrase_sentence", "ne_piecewise_target"};

std::string plan(const Key& k, const Goal& g, const std::string& lead, bool cadence) {
    return std::string("MGL 1\nKEY ") + k.name + "\nTEMPO 100\nSECTION S 8 BARS\nHARMONY { " + (k.minor ? g.minor : g.major) +
           (cadence ? std::string("; CADENCE ") + g.type : std::string()) + " }\n" +
           "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3 }\n"
           "TRACK KEYS { ENGINE comp_broken; ROLE PIANO }\n"
           "TRACK LEAD { ENGINE " + lead + "; ROLE LEAD; REGISTER G3..C6 }\n";
}

CompileResult run(const std::string& text, std::uint64_t seed) {
    auto r = parseAny(text);
    if (!r.ok()) return {};
    CompileOptions o;
    o.seed = seed;
    return compile(*r.document, o);
}

int pcOf(int p) { return ((p % 12) + 12) % 12; }
bool has(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }

const Track* trackNamed(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

// The outcome from the compiled notes alone (the MG-673 rule restated here, not read from the library).
std::string recompute(const Track& t, const CadenceEvidence& e, Tick sectionEnd) {
    std::vector<const Note*> in;
    for (const auto& n : t.notes)
        if (n.start >= e.startTick && n.start < e.endTick) in.push_back(&n);
    if (in.empty()) return "no_note";
    if (t.role == TrackRole::Lead) {
        const Note* last = in[0];
        for (const Note* n : in)
            if (n->start > last->start || (n->start == last->start && n->pitch > last->pitch)) last = n;
        return has(e.targets, pcOf(last->pitch)) && last->start + last->duration >= std::min(e.endTick, sectionEnd) ? "met" : "missed";
    }
    if (t.role == TrackRole::Bass) {
        const Note* first = in[0];
        for (const Note* n : in)
            if (n->start < first->start || (n->start == first->start && n->pitch < first->pitch)) first = n;
        return pcOf(first->pitch) == e.arrival.root ? "met" : "missed";
    }
    Tick onset = in[0]->start;
    for (const Note* n : in) onset = std::min(onset, n->start);
    int top = -1;
    for (const Note* n : in)
        if (n->start == onset) top = std::max(top, n->pitch);
    return has(e.targets, pcOf(top)) ? "met" : "missed";
}

std::size_t notRealisedWarnings(const std::vector<Diagnostic>& ds) {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [](const Diagnostic& d) {
        return d.code == kNoEffectCode && d.message.find("declared but not realised") != std::string::npos;
    }));
}

}  // namespace

MG_TEST_MAIN(mg2639_cadence_evidence_check) {
    std::size_t compiles = 0, entries = 0, notes = 0, met = 0;
    for (const auto& k : kKeys)
        for (const auto& g : kGoals)
            for (const char* lead : kLeads)
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    const std::string where = std::string(k.name) + "/" + g.type + "/" + lead + "/" + std::to_string(seed);
                    const CompileResult r = run(plan(k, g, lead, true), seed);
                    CHECK_MSG(r.ok(), where);
                    ++compiles;
                    const Composition& c = *r.composition;
                    const Tick sectionEnd = c.timeMap.barToTick(8);
                    CHECK_MSG(r.cadenceEvidence.size() == 2, where);
                    std::size_t notRealised = 0;
                    for (std::size_t i = 0; i < 2; ++i) {
                        const CadenceEvidence& e = r.cadenceEvidence[i];
                        ++entries;
                        CHECK_MSG(e.type == std::string(g.type == std::string("AUTHENTIC") ? "authentic" : g.type == std::string("HALF") ? "half"
                                                         : g.type == std::string("PLAGAL") ? "plagal" : "deceptive"), where);
                        CHECK_MSG(e.harmony == "main" && e.section == "S", where + " " + e.harmony + " " + e.section);
                        CHECK_MSG(e.phrase == static_cast<int>(i) + 1 && e.bar == 4 + 4 * static_cast<int>(i), where);
                        CHECK_MSG(e.key.rfind(std::string(k.tonic) + " ", 0) == 0, where + " key " + e.key);
                        CHECK_MSG(e.key.find(k.minor ? "minor" : "major") != std::string::npos || k.minor, where + " key " + e.key);
                        CHECK_MSG(e.arrival.text == (k.minor ? g.arrivalMinor : g.arrivalMajor), where + " arrival " + e.arrival.text);
                        CHECK_MSG(e.approach && e.approach->text == (k.minor ? g.approachMinor : g.approachMajor), where + " approach");
                        CHECK_MSG(!e.arrival.symbol.empty() && !e.targets.empty(), where);
                        CHECK_MSG(e.tracks.size() == 3, where);
                        bool anyNote = false, missed = false;
                        for (const auto& t : e.tracks) {
                            const Track* ct = trackNamed(c, t.track);
                            CHECK_MSG(ct != nullptr, where + " " + t.track);
                            // The deciding note is a note of the compiled song.
                            if (t.hasNote) {
                                ++notes;
                                const bool found = std::any_of(ct->notes.begin(), ct->notes.end(), [&](const Note& n) { return n.start == t.tick && n.pitch == t.pitch; });
                                CHECK_MSG(found, where + " " + t.track + " deciding note not in the song");
                                CHECK_MSG(t.bar == c.timeMap.tickToBar(t.tick).bar + 1, where);
                            }
                            // The outcome holds on the realised events.
                            CHECK_MSG(recompute(*ct, e, sectionEnd) == t.outcome, where + " " + t.track + " reported " + t.outcome);
                            anyNote = anyNote || t.outcome != "no_note";
                            missed = missed || t.outcome == "missed";
                            if (t.outcome == "met") ++met;
                        }
                        CHECK_MSG(e.realised == (anyNote && !missed), where);
                        if (!e.realised) ++notRealised;
                    }
                    CHECK_MSG(notRealisedWarnings(r.diagnostics) == notRealised, where);
                    // JSON form.
                    const Json j = cadenceEvidenceJson(r.cadenceEvidence);
                    CHECK(j.isArray() && j.size() == 2);
                    const Json& first = j.asArray()[0];
                    CHECK(first["section"].asString() == "S" && first["phrase"].asInt() == 1 && first["bar"].asInt() == 4);
                    CHECK(first["key"].asString() == r.cadenceEvidence[0].key && first["tracks"].size() == 3);
                    CHECK(first["approach"].isObject() && first["arrival"]["text"].asString() == r.cadenceEvidence[0].arrival.text);
                    // Same plan, same evidence.
                    CHECK(cadenceEvidenceJson(run(plan(k, g, lead, true), seed).cadenceEvidence).dump() == j.dump());
                    // Without CADENCE: no evidence.
                    if (seed == 1) CHECK_MSG(run(plan(k, g, lead, false), seed).cadenceEvidence.empty(), where);
                }
    CHECK(compiles == 240 && entries == 480 && notes > 0 && met > 0);
    std::printf("cadence evidence: %zu compiles, %zu cadence points, %zu deciding notes found, %zu met\n", compiles, entries, notes, met);
    std::printf("mg2639_cadence_evidence_check: OK\n");
    return 0;
}
