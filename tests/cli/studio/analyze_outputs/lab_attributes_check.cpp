// MG-923 core.r7_lab_attributes: the core ports of corpus.key_met, corpus.brief_targets, e63 brief_attrs and the
// e56/e57/e63 attribute verdict rules (midigenesis/analysis/brief_adherence.h). Cases with hand-computed answers (T1:
// written here, never derived through the code under test):
//  - key_met: tonic and family for major/minor (ionian = major, aeolian = minor, no mode = any family), enharmonic
//    tonics, church modes by scale pitch-class set, unparsable realised keys and no stated tonic give null, an unknown
//    stated mode is refused;
//  - verdicts on a planted adherence document with the field names of the real `studio adherence` output (the CLI test
//    checks those names against real output, equivalence-checklist condition 9): e57 (0.5 BPM, exact metre text, key
//    met), e63 (text-stated only, a mode without its tonic dropped), e56 (plan-vs-brief pass, declared key), share,
//    all_met, nothing stated, a non-numeric realised tempo;
//  - brief_targets and brief_attrs conversions;
//  - with a path argument: every key_met pair of tests/fixtures/r7/lab_attributes/oracle.json (computed by the unchanged
//    corpus.key_met) equals the port.
// Usage: r7_lab_attributes_check [oracle.json]. Prints "r7_lab_attributes_check: OK". Offline.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/json.h"

namespace {

using namespace mg;
using namespace mg::analysis;

int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
        ++g_fail;
    }
}

Json J(const char* text) {
    auto j = Json::parse(text);
    if (!j) {
        std::fprintf(stderr, "FAIL: bad test JSON: %s\n", text);
        ++g_fail;
        return Json();
    }
    return j.value();
}

// 1 true, 0 false, -1 null, -2 refused
int km(const char* realised, const char* attrs) {
    auto r = attributeKeyMet(realised ? Json(realised) : Json(), J(attrs));
    if (!r) return -2;
    return r.value() ? (*r.value() ? 1 : 0) : -1;
}

int metOf(const Json& res, const char* name) {
    for (const auto& r : res["attributes"].asArray())
        if (r["name"].asString() == name) return r["met"].isNull() ? -1 : (r["met"].asBool() ? 1 : 0);
    return -3;
}

const char* kDoc = R"({"realised_key": {"evidence": "notes_only", "key": "A minor"}, "declared_key": "C major",
    "score_vs_plan": {"tempo": {"actual": "120"}, "metre": {"actual": "4/4"}},
    "plan_vs_brief": {"tempo": {"actual": "120", "pass": true}, "metre": {"actual": "4/4", "pass": false}}})";
const char* kRow = R"({"id": "R", "tempo": {"value": 120.4, "source": "text"}, "key_tonic": {"value": "A", "pc": 9, "source": "text"},
    "mode": {"value": "minor", "source": "hint"}, "metre": {"value": "3/4", "source": "text"}})";

}  // namespace

MG_TEST_MAIN_ARGS(r7_lab_attributes_check, int argc, char** argv) {
    // ---- key_met ----
    const char* cMaj = R"({"key_tonic": {"value": "C", "pc": 0}, "mode": {"value": "major"}})";
    const char* aMin = R"({"key_tonic": {"value": "A", "pc": 9}, "mode": {"value": "minor"}})";
    const char* fsharp = R"({"key_tonic": {"value": "F#", "pc": 6}, "mode": null})";
    expect(km("C major", cMaj) == 1, "key_met: C major meets C major");
    expect(km("C minor", cMaj) == 0, "key_met: C minor misses C major (family)");
    expect(km("A minor", cMaj) == 0, "key_met: A minor misses C major (tonic, relative key not enough)");
    expect(km("A minor", aMin) == 1, "key_met: A minor meets A minor");
    expect(km("F# minor", fsharp) == 1 && km("Gb major", fsharp) == 1, "key_met: no mode -> tonic only, enharmonic");
    expect(km(" Eb major ", R"({"key_tonic": {"value": "Eb", "pc": 3}, "mode": {"value": "ionian"}})") == 1, "key_met: stripped text, ionian = major");
    expect(km("D# minor", R"({"key_tonic": {"value": "Eb", "pc": 3}, "mode": {"value": "aeolian"}})") == 1, "key_met: aeolian = minor, enharmonic");
    expect(km("Eb major", R"({"key_tonic": {"value": "Eb", "pc": 3}, "mode": {"value": "aeolian"}})") == 0, "key_met: aeolian misses major");
    expect(km("A minor", R"({"key_tonic": {"value": "D", "pc": 2}, "mode": {"value": "dorian"}})") == 1, "key_met: D dorian = C set = A minor");
    expect(km("D minor", R"({"key_tonic": {"value": "D", "pc": 2}, "mode": {"value": "dorian"}})") == 0, "key_met: D minor (F set) misses D dorian");
    expect(km("C major", R"({"key_tonic": {"value": "E", "pc": 4}, "mode": {"value": "phrygian"}})") == 1, "key_met: E phrygian = C set");
    expect(km("C major", R"({"key_tonic": {"value": "F", "pc": 5}, "mode": {"value": "lydian"}})") == 1, "key_met: F lydian = C set");
    expect(km("G major", R"({"key_tonic": {"value": "G", "pc": 7}, "mode": {"value": "mixolydian"}})") == 0, "key_met: G major misses G mixolydian");
    expect(km("C major", R"({"key_tonic": {"value": "G", "pc": 7}, "mode": {"value": "Mixolydian"}})") == 1, "key_met: mode lowercased");
    expect(km("A minor", R"({"key_tonic": {"value": "B", "pc": 11}, "mode": {"value": "locrian"}})") == 1, "key_met: B locrian = C set");
    expect(km("C major", R"({"key_tonic": null, "mode": {"value": "major"}})") == -1, "key_met: no tonic -> null");
    expect(km("Cmajor", cMaj) == -1 && km("H major", cMaj) == -1 && km("C Major", cMaj) == -1 && km("C dorian", cMaj) == -1,
           "key_met: unparsable realised keys -> null");
    expect(km(nullptr, cMaj) == -1 && km("", cMaj) == -1, "key_met: no realised key -> null");
    expect(km("C major", R"({"key_tonic": {"value": "C", "pc": 0}, "mode": {"value": "blues"}})") == -2, "key_met: unknown stated mode refused");

    // ---- verdicts ----
    const Json doc = J(kDoc), row = J(kRow);
    {
        auto r = labAttributeVerdicts(AttributeRule::E57, row, doc);
        expect(r.ok(), "e57: judged");
        if (r.ok()) {
            const Json& v = r.value();
            expect(metOf(v, "tempo") == 1 && metOf(v, "metre") == 0 && metOf(v, "key") == 1, "e57: tempo within 0.5, metre 4/4 != 3/4, key met");
            expect(v["share"].asDouble() == 2.0 / 3.0 && !v["all_met"].asBool() && v["key_met"].asBool(), "e57: share 2/3, not all met, key_met");
            expect(v["tempo_pass"].asBool() && !v["metre_pass"].asBool(), "e57: tempo_pass, metre_pass");
            expect(v["realised"]["tempo"].asDouble() == 120.0 && v["realised"]["key"].asString() == "A minor", "e57: realised values");
        }
        Json r2row = row;
        r2row["tempo"]["value"] = Json(121.0);
        auto r2 = labAttributeVerdicts(AttributeRule::E57, r2row, doc);
        expect(r2.ok() && metOf(r2.value(), "tempo") == 0, "e57: 1 BPM off is not met");
    }
    {
        auto r = labAttributeVerdicts(AttributeRule::E63, row, doc);
        expect(r.ok(), "e63: judged");
        if (r.ok()) {
            const Json& v = r.value();
            expect(metOf(v, "key_tonic") == 1 && metOf(v, "mode") == -1 && metOf(v, "tempo") == 1 && metOf(v, "metre") == 0,
                   "e63: hint mode not judged, tonic met, tempo met, metre missed");
            expect(v["attributes"].size() == 4 && v["attributes"].asArray()[0]["name"].asString() == "key_tonic", "e63: attribute order key_tonic, mode, tempo, metre");
            expect(v["share"].asDouble() == 2.0 / 3.0, "e63: share 2/3");
        }
        // a text mode without its tonic is dropped; a church mode judges the tonic by scale set
        auto r2 = labAttributeVerdicts(AttributeRule::E63, J(R"({"id": "M", "tempo": null, "key_tonic": null, "mode": {"value": "lydian", "source": "text"}, "metre": null})"), doc);
        expect(r2.ok() && metOf(r2.value(), "mode") == -1 && r2.value()["share"].isNull() && !r2.value()["all_met"].asBool(),
               "e63: mode without tonic dropped, nothing stated -> share null");
        auto r3 = labAttributeVerdicts(AttributeRule::E63, J(R"({"id": "D", "tempo": null, "key_tonic": {"value": "D", "pc": 2, "source": "text"}, "mode": {"value": "dorian", "source": "text"}, "metre": null})"), doc);
        expect(r3.ok() && metOf(r3.value(), "key_tonic") == 1 && metOf(r3.value(), "mode") == 1, "e63: D dorian met by A minor (tonic with church mode, mode)");
        auto r4 = labAttributeVerdicts(AttributeRule::E63, J(R"({"id": "E", "tempo": null, "key_tonic": {"value": "C", "pc": 0, "source": "text"}, "mode": {"value": "major", "source": "text"}, "metre": null})"), doc);
        expect(r4.ok() && metOf(r4.value(), "key_tonic") == 0 && metOf(r4.value(), "mode") == 0, "e63: C major missed by A minor (tonic only for major/minor)");
    }
    {
        auto r = labAttributeVerdicts(AttributeRule::E56, row, doc);
        expect(r.ok(), "e56: judged");
        if (r.ok()) {
            const Json& v = r.value();
            expect(metOf(v, "tempo") == 1 && metOf(v, "metre") == 0 && metOf(v, "key") == 1, "e56: plan-vs-brief pass, fail; key met");
            expect(!v["declared_key_met"].asBool() && !v["all_met"].asBool(), "e56: declared C major misses A; not all met");
            expect(v["declared"].size() == 3, "e56: declared verdicts");
        }
        auto r2 = labAttributeVerdicts(AttributeRule::E56, J(R"({"id": "N", "tempo": null, "key_tonic": null, "mode": null, "metre": null})"), doc);
        expect(r2.ok() && r2.value()["share"].isNull() && !r2.value()["all_met"].asBool() && r2.value()["key_met"].isNull(), "e56: nothing stated");
    }
    {
        Json bad = doc;
        bad["score_vs_plan"]["tempo"]["actual"] = Json("n/a");
        auto r = labAttributeVerdicts(AttributeRule::E57, row, bad);
        expect(r.ok() && metOf(r.value(), "tempo") == 0 && r.value()["realised"]["tempo"].isNull(), "e57: non-numeric realised tempo -> null, not met");
    }

    // ---- conversions ----
    {
        const Json bt = briefTargetsFromAttributes(row);
        expect(bt["schema"].asString() == "midigenesis.r6.brief_targets.v1" && bt["brief_id"].asString() == "R", "brief_targets: schema, id");
        expect(bt["tempo_bpm"]["value"].asDouble() == 120.4 && bt["tempo_bpm"]["stated_in_text"].asBool(), "brief_targets: tempo from text");
        expect(bt["key"]["value"].asString() == "A minor" && bt["key"]["stated_in_text"].asBool(), "brief_targets: key with mode");
        const Json bt2 = briefTargetsFromAttributes(J(R"({"id": "T", "tempo": null, "key_tonic": {"value": "C", "pc": 0, "source": "text"}, "mode": null, "metre": {"value": "4/4", "source": "hint"}})"));
        expect(!bt2.contains("key") && !bt2.contains("tempo_bpm") && !bt2["metre"]["stated_in_text"].asBool(), "brief_targets: bare tonic left out, hint metre");
        const Json a1 = attributesFromBriefTargets(J(R"({"tempo_bpm": {"value": 96, "stated_in_text": true}, "metre": {"value": "4/4"}, "key": {"value": "F-sharp minor", "stated_in_text": true}})"), "B1");
        expect(a1["key_tonic"]["value"].asString() == "F#" && a1["key_tonic"]["pc"].asInt() == 6 && a1["mode"]["value"].asString() == "minor" &&
                   a1["metre"]["source"].asString() == "hint" && a1["tempo"]["source"].asString() == "text" && a1["id"].asString() == "B1",
               "brief_attrs: F-sharp minor, hint metre, text tempo");
        const Json a2 = attributesFromBriefTargets(J(R"({"key": {"value": "C-flat Lydian", "stated_in_text": false}})"), "B2");
        expect(a2["key_tonic"]["value"].asString() == "Cb" && a2["key_tonic"]["pc"].asInt() == 11 && a2["mode"]["value"].asString() == "lydian" &&
                   a2["mode"]["source"].asString() == "hint",
               "brief_attrs: C-flat lydian lowercased");
        const Json a3 = attributesFromBriefTargets(J(R"({"key": {"value": "Cbx"}})"), "B3");
        expect(a3["key_tonic"].isNull() && a3["mode"].isNull(), "brief_attrs: Cbx is no key");
        const Json a4 = attributesFromBriefTargets(J(R"({"key": {"value": "Bb blues"}})"), "B4");
        expect(a4["key_tonic"]["pc"].asInt() == 10 && a4["mode"].isNull(), "brief_attrs: unknown mode word gives tonic only");
    }

    // ---- oracle key_met pairs (unchanged corpus.key_met) ----
    if (argc > 1) {
        auto text = readText(argv[1], 4u * 1024u * 1024u);
        expect(text.ok(), "oracle readable");
        if (text.ok()) {
            const Json o = J(text.value().c_str());
            Json rows = Json::object();
            auto side = readText(std::string(argv[1]).substr(0, std::string(argv[1]).find_last_of("/\\") + 1) + "sidecar.json", 1u << 20);
            expect(side.ok(), "sidecar readable");
            const Json sideDoc = side.ok() ? J(side.value().c_str()) : Json::object();  // kept alive for the loop
            if (sideDoc["prompts"].isArray())
                for (const auto& p : sideDoc["prompts"].asArray()) rows[p["id"].asString()] = p;
            int n = 0;
            for (const auto& p : o["key_met_pairs"].asArray()) {
                auto r = attributeKeyMet(p["realised"], rows[p["row"].asString()]);
                const Json got = r.ok() ? (r.value() ? Json(*r.value()) : Json()) : Json("refused");
                expect(got.dump() == p["key_met"].dump(), "oracle pair " + p["row"].asString() + " / " + p["realised"].dump() + ": got " + got.dump() + ", Python " + p["key_met"].dump());
                ++n;
            }
            expect(n >= 50, "at least 50 oracle key_met pairs");
        }
    }

    if (g_fail) {
        std::fprintf(stderr, "r7_lab_attributes_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("r7_lab_attributes_check: OK\n");
    return 0;
}
