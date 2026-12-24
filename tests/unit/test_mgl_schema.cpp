// MG-163 MGL schema tooling: pinned schema and reference hashes, the subset validator, soundness of the schema over every
// loadable fixture plan, rejection of schema-level invalid fixtures (expected paths from tests/fixtures/mgl/invalid/expected.json),
// agreement of value patterns with the notation checks, a hand-written maximal plan (every optional field), and the model
// examples proven by the compiler. Oracles are independent of the schema code: fixtures, the loader and hand-written cases.
// Slots are defined out of line (moc and raw strings inside the class body do not mix).
#include "mg_test_main.h"
#include <QDirIterator>
#include <QFile>
#include <QtTest>

#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/schema.h"

using namespace mg;
namespace mgl = mg::mgl;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll().toStdString();
}
Json parseJson(const std::string& s) { return Json::parse(s).value(); }
bool hasCode(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    for (const auto& d : ds) if (d.code == code) return true;
    return false;
}
std::string joined(const std::vector<mgl::Diagnostic>& ds) {
    std::string out;
    for (const auto& d : ds) out += mgl::formatDiagnostic(d) + "\n";
    return out;
}
// A schema that references one $defs entry of the MGL schema (validated by the real validator).
Json defRef(const Json& schema, const std::string& def) {
    Json w = Json::object();
    w["$defs"] = schema["$defs"];
    w["$ref"] = Json("#/$defs/" + def);
    return w;
}
bool accepts(const Json& schema, const Json& v) { return mgl::validateJsonSchema(schema, v).empty(); }
void collectKeys(const Json& j, std::set<std::string>& out) {
    if (j.isObject()) for (const auto& [k, v] : j.asObject()) { out.insert(k); collectKeys(v, out); }
    else if (j.isArray()) for (const auto& v : j.asArray()) collectKeys(v, out);
}
void collectSchemaProps(const Json& j, std::set<std::string>& out) {
    if (j.isObject()) {
        for (const auto& [k, v] : j.asObject()) {
            if (k == "properties" && v.isObject()) for (const auto& [p, s] : v.asObject()) { out.insert(p); collectSchemaProps(s, out); }
            else collectSchemaProps(v, out);
        }
    } else if (j.isArray()) for (const auto& v : j.asArray()) collectSchemaProps(v, out);
}

// Hand-written maximal plan: every optional field of contract §3 and §9.1-§9.5 (and the later schema revisions) is present once (loader-valid, not
// necessarily semantically valid).
const char* kMaximal = R"({
 "mgl_version": 1, "title": "Maximal", "genre": "pop", "style": "dreamy", "channels": "repeat", "arrange": "energy", "ppq": 480, "pickup": "1/4", "scale": "blues",
 "tuning": {"name": "semi", "cents": [0, 90, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 1100]},
 "key": {"tonic": "D", "mode": "minor"},
 "tempos": [{"bpm": 120, "at": {"bar": 1, "beat": "3/2"}}], "cue_seconds": 7.5,
 "meters": [{"numerator": 3, "denominator": 4, "bar": 1}],
 "sections": [{"name": "A", "bars": 4, "type": "verse", "energy": 0.2, "energy_to": 0.6, "tension": 0.3, "harmony": "h",
   "velocity": 60, "velocity_to": 100, "levels": [{"from": 1, "to": 2, "intensity": 0.5, "polyphony": 2}],
   "ending": "hit", "ending_beat": "3", "ending_bars": 2}],
 "harmonies": [{"name": "h", "bars": [["Dm", "A7/C#"], {"repeat": 2, "bars": [["bVII"], ["V7/V"]]}], "voicing": "drop2",
   "cadences": [{"type": "half", "bar": 2}], "modulations": [{"key": {"tonic": "F", "mode": "major"}, "bar": 3}],
   "locks": [{"from": 1, "to": 2}]}],
 "themes": [{"name": "T", "from": "U", "motif": ["D5", "r"], "rhythm": ["1/8t3:2", "1/4."], "development": "inversion",
   "intervals": {"start": "D5", "steps": [2, "r", -3]}, "meter": {"numerator": 3, "denominator": 4}, "pickup": "1/8",
   "transforms": [{"op": "fragment", "semitones": 2, "axis": "D5", "factor": "3/2", "from": 1, "to": 2}]}],
 "phrases": [{"name": "P", "items": [{"ref": "T", "transforms": [{"op": "retrograde"}]}, {"rest": "1/4"}]}],
 "tracks": [{"name": "L", "instrument": "synth_lead", "density": 0.5, "engine": "contour_arch", "role": "lead",
   "follow": {"kind": "track", "target": "B"}, "register": {"low": "C4", "high": "C6"}, "theme": "T", "variation": 0.2,
   "params": {"rest": 0.1}, "sections": ["A"], "channel": 2, "program": 81,
   "overrides": [{"section": "A", "anchors": [{"pitch": "A4", "at": {"bar": 1, "beat": "1"}, "length": "1/4", "velocity": 90}], "engine": "contour_wave", "density": 0.9, "params": {"rest": 0.3}, "variation": 0.4, "mute": true,
     "theme": "T", "theme_transforms": [{"op": "transpose", "semitones": 2}], "controllers": [{"controller": 74, "from": 10, "to": 90}]}], "max_leap": 7, "drum_map": [36, 38], "key_change": "keep"}],
 "patches": [{"track": "L", "from": 1, "to": 2, "ops": [{"op": "note", "target": "notes", "pitch": "E5", "at": {"bar": 1, "beat": "2"},
   "length": "1/8", "velocity": 90, "articulation": "staccato", "controller": 64, "value": 127}]}]
})";
}  // namespace

class TestMglSchema : public QObject {
    Q_OBJECT
private slots:
    void validatorKeywords();
    void validatorRefsOneOfAndLimits();
    void schemaIsPinnedAndDeterministic();
    void schemaAcceptsEveryLoadableFixture();
    void schemaRejectsInvalidFixtures();
    void patternsAgreeWithNotation();
    void maximalPlanCoversSchema();
    void legacyAndWrongVersionRejected();
    void deepHarmonyGroupsAccepted();
    void examplesAreProvenByCompiler();
    void referenceIsPinned();
};

void TestMglSchema::validatorKeywords() {
    const Json s = parseJson(R"({"type": "object", "required": ["a"], "additionalProperties": false,
        "properties": {"a": {"type": "integer", "minimum": 1, "maximum": 3}, "b": {"enum": ["x", "y"]}, "c": {"const": true},
                       "d": {"type": "string", "pattern": "^[a-z]+$", "minLength": 2, "maxLength": 3},
                       "e": {"type": "array", "items": {"type": "number"}, "minItems": 1},
                       "f": {"type": "object", "propertyNames": {"pattern": "^k"}, "additionalProperties": {"type": "number"}}}})");
    QVERIFY(accepts(s, parseJson(R"({"a": 2, "b": "x", "c": true, "d": "ab", "e": [1, 2.5], "f": {"k1": 1}})")));
    auto ds = mgl::validateJsonSchema(s, parseJson(R"({"b": "z", "c": false, "d": "A", "e": [], "f": {"z": 1, "k": "s"}, "g": 1})"));
    for (const char* code : {"mgl.jsonschema.required", "mgl.jsonschema.enum", "mgl.jsonschema.const", "mgl.jsonschema.pattern",
                             "mgl.jsonschema.length", "mgl.jsonschema.min_items", "mgl.jsonschema.additional", "mgl.jsonschema.type"})
        QVERIFY2(hasCode(ds, code), (std::string(code) + "\n" + joined(ds)).c_str());
    QVERIFY(hasCode(mgl::validateJsonSchema(s, parseJson(R"({"a": 4})")), "mgl.jsonschema.range"));
    QVERIFY(hasCode(mgl::validateJsonSchema(s, parseJson(R"({"a": 1.5})")), "mgl.jsonschema.type"));
    QVERIFY(hasCode(mgl::validateJsonSchema(s, parseJson(R"([1])")), "mgl.jsonschema.type"));
    // paths are JSON pointers
    auto p = mgl::validateJsonSchema(s, parseJson(R"({"a": 1, "e": ["no"]})"));
    QCOMPARE(p.size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(p[0].path), QString("/e/0"));
    // maxLength counts code points, not bytes
    QVERIFY(accepts(parseJson(R"({"type": "string", "maxLength": 2})"), Json("\xC3\xA9\xC3\xA9")));
    QVERIFY(!accepts(parseJson(R"({"type": "string", "maxLength": 2})"), Json("\xC3\xA9\xC3\xA9x")));
    // unsupported keywords are reported, never ignored
    QVERIFY(hasCode(mgl::validateJsonSchema(parseJson(R"({"type": "string", "format": "email"})"), Json("a")), "mgl.jsonschema.unsupported"));
}

void TestMglSchema::validatorRefsOneOfAndLimits() {
    const Json s = parseJson(R"({"$defs": {"n": {"type": "integer"}, "s": {"type": "string"},
        "tree": {"type": "array", "items": {"oneOf": [{"$ref": "#/$defs/n"}, {"$ref": "#/$defs/tree"}]}}},
        "$ref": "#/$defs/tree"})");
    QVERIFY(accepts(s, parseJson("[1, [2, [3]]]")));
    QVERIFY(hasCode(mgl::validateJsonSchema(s, parseJson(R"([1, ["x"]])")), "mgl.jsonschema.one_of"));
    const Json both = parseJson(R"({"oneOf": [{"type": "integer"}, {"type": "number"}]})");
    QVERIFY(hasCode(mgl::validateJsonSchema(both, Json(1)), "mgl.jsonschema.one_of"));  // two matches
    QVERIFY(hasCode(mgl::validateJsonSchema(parseJson(R"({"$ref": "#/$defs/none"})"), Json(1)), "mgl.jsonschema.ref"));
    std::string deep = "1";
    for (int i = 0; i < 100; ++i) deep = "[" + deep + "]";
    QVERIFY(hasCode(mgl::validateJsonSchema(s, parseJson(deep)), "mgl.jsonschema.too_deep"));
    // diagnostics are bounded
    std::string many = "[";
    for (int i = 0; i < 500; ++i) many += std::string(i ? "," : "") + "\"x\"";
    many += "]";
    auto ds = mgl::validateJsonSchema(parseJson(R"({"type": "array", "items": {"type": "integer"}})"), parseJson(many), 10);
    QVERIFY(ds.size() <= 11);
    QVERIFY(hasCode(ds, "mgl.too_many_diagnostics"));
}

void TestMglSchema::schemaIsPinnedAndDeterministic() {
    const std::string a = mgl::mglSchemaText(), b = mgl::mglSchemaText();
    QCOMPARE(a, b);
    QVERIFY(a.back() == '\n' && a.find('\r') == std::string::npos);
    QCOMPARE(QString::fromStdString(sha256Hex(a)), QString(mgl::kMglSchemaSha256));
    const Json s = mgl::mglJsonSchema();
    QCOMPARE(QString::fromStdString(s["$id"].asString()), QString(mgl::kMglSchemaId));
    QCOMPARE(QString::fromStdString(s["$schema"].asString()), QString("https://json-schema.org/draft/2020-12/schema"));
    QCOMPARE(s["x-mgl-schema-revision"].asInt(), std::int64_t(mgl::kMglSchemaRevision));
    QVERIFY(s["description"].asString().find("power of two") != std::string::npos);  // non-schema rules are stated
    QVERIFY(mgl::validateJsonSchema(s, parseJson(R"({"mgl_version": 1})")).empty());
}

void TestMglSchema::schemaAcceptsEveryLoadableFixture() {
    const Json schema = mgl::mglJsonSchema();
    int loaded = 0, rawJson = 0;
    QDirIterator it(QString(MG_FIXTURE_DIR) + "/mgl", {"*.mgl", "*.json"}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const std::string text = readFile(path);
        auto l = mgl::loadPlanSource(text);
        if (!l.document || mgl::hasErrors(l.diagnostics)) continue;
        ++loaded;
        auto ds = mgl::validateJsonSchema(schema, mgl::toJson(*l.document));
        QVERIFY2(ds.empty(), (path.toStdString() + "\n" + joined(ds)).c_str());
        if (path.endsWith(".json") && mgl::loadJson(text).ok()) {  // the raw file as written, not only the canonical dump
            ++rawJson;
            auto raw = mgl::validateJsonSchema(schema, parseJson(text));
            QVERIFY2(raw.empty(), (path.toStdString() + "\n" + joined(raw)).c_str());
        }
    }
    QVERIFY2(loaded >= 20, std::to_string(loaded).c_str());
    QVERIFY(rawJson >= 1);
}

void TestMglSchema::schemaRejectsInvalidFixtures() {
    const Json schema = mgl::mglJsonSchema();
    const Json expected = parseJson(readFile(QString(MG_FIXTURE_DIR) + "/mgl/invalid/expected.json"));
    int checked = 0;
    for (const auto& [file, exp] : expected.asObject()) {
        const std::string text = readFile(QString(MG_FIXTURE_DIR) + "/mgl/invalid/" + QString::fromStdString(file));
        auto j = Json::parse(text);
        if (!j.ok()) { QCOMPARE(QString::fromStdString(exp["code"].asString()), QString("mgl.schema.json_parse")); continue; }
        auto ds = mgl::validateJsonSchema(schema, j.value());
        QVERIFY2(!ds.empty(), file.c_str());
        const std::string want = exp["path"].asString();
        bool located = false;
        for (const auto& d : ds)
            located = located || d.path == want || (!d.path.empty() && want.rfind(d.path + "/", 0) == 0);
        QVERIFY2(located, (file + " expected " + want + "\n" + joined(ds)).c_str());
        ++checked;
    }
    QVERIFY(checked >= 19);
}

void TestMglSchema::patternsAgreeWithNotation() {
    const Json schema = mgl::mglJsonSchema();
    const std::vector<std::string> corpus = {
        "", "a", "A", "_x", "x1", "1x", "C", "C4", "C#4", "C##4", "Cb4", "Cbb4", "Cbbb4", "C#b4", "B-1", "B-2", "C10", "H4", "c4",
        "F#", "Bb", "Dm", "Dm7", "A7/C#", "C/E", "C/e", "G7b9", "Cmaj7(#11)", "C+", "C/", "Bb/D", "Ebb", "I", "iv", "V7/V", "bVII",
        "#ivo", "viio7", "IV/x", "VIII", "vii/vii", "b", "#", "x", "r", "R", "major", "Major", "drop2", std::string(64, 'a'),
        std::string(65, 'a'), std::string(32, 'C'), "C" + std::string(31, 'm'), "C" + std::string(32, 'm'), "IV" + std::string(30, 'x'),
        "IV" + std::string(31, 'x'), "C$", "C m", "C(", "D#5", "E#-1"};
    const Json id = defRef(schema, "identifier"), pitch = defRef(schema, "pitch"), pc = defRef(schema, "pitchClass"),
               chord = defRef(schema, "chord"), enumWord = defRef(schema, "enumWord");
    for (const auto& s : corpus) {
        QVERIFY2(accepts(id, Json(s)) == mgl::isIdentifier(s), ("identifier " + s).c_str());
        QVERIFY2(accepts(enumWord, Json(s)) == mgl::isEnumWord(s), ("enum " + s).c_str());
        QVERIFY2(accepts(pitch, Json(s)) == mgl::isPitchName(s), ("pitch " + s).c_str());
        QVERIFY2(accepts(pc, Json(s)) == mgl::isPitchClassName(s), ("pitch class " + s).c_str());
        QVERIFY2(accepts(chord, Json(s)) == (mgl::isChordSymbol(s) || mgl::isRomanNumeral(s)), ("chord " + s).c_str());
    }
    // durations and beats: every value the parser accepts matches the pattern (soundness); syntax garbage is rejected by both
    const Json dur = defRef(schema, "duration"), beat = defRef(schema, "beat");
    for (const std::string s : {"1/4", "3/8", "1/4.", "1/4..", "1/8t", "1/8t3", "1/8t3:2", "1/8t5", "65536/65536", "7/16"}) {
        QVERIFY2(mgl::Duration::parse(s).ok(), s.c_str());
        QVERIFY2(accepts(dur, Json(s)), s.c_str());
    }
    for (const std::string s : {"", "1", "1/", "/4", "1/4...", "1/4x", "a/4", "1/4t:2", "-1/4", "1 /4", "12345678/4", "0/4", "1/0", "1/00."}) {
        QVERIFY2(!mgl::Duration::parse(s).ok(), s.c_str());
        QVERIFY2(!accepts(dur, Json(s)), s.c_str());
    }
    for (const std::string s : {"1", "5/2", "3/4", "1234567", "01", "3/02"}) QVERIFY2(mgl::parseBeat(s).ok() && accepts(beat, Json(s)), s.c_str());
    for (const std::string s : {"", "a", "1/", "/2", "1.5", "-1", "1/2/3", "0", "00", "1/0", "0/2", "12345678"}) QVERIFY2(!mgl::parseBeat(s).ok() && !accepts(beat, Json(s)), s.c_str());
}

void TestMglSchema::maximalPlanCoversSchema() {
    const Json schema = mgl::mglJsonSchema();
    auto l = mgl::loadJson(kMaximal);
    QVERIFY2(l.ok(), joined(l.diagnostics).c_str());
    const Json raw = parseJson(kMaximal);
    QVERIFY2(accepts(schema, raw), joined(mgl::validateJsonSchema(schema, raw)).c_str());
    // the serializer keeps every field of the maximal plan (nothing silently dropped) ...
    std::set<std::string> rawKeys, dumpKeys, schemaProps;
    collectKeys(raw, rawKeys);
    collectKeys(mgl::toJson(*l.document), dumpKeys);
    QVERIFY(rawKeys == dumpKeys);
    // ... and every property the schema describes occurs in the hand-written plan (the schema invents no fields)
    collectSchemaProps(schema, schemaProps);
    for (const auto& p : schemaProps) QVERIFY2(rawKeys.count(p) == 1, ("schema property not in the maximal plan: " + p).c_str());
    // (parameter names are free identifiers; the maximal plan uses "rest", which is also a phrase item field)
    for (const auto& k : rawKeys) QVERIFY2(schemaProps.count(k) == 1, ("plan field not in schema: " + k).c_str());
    // removing any required field or adding an unknown one is rejected
    Json extra = raw;
    extra["tracks"].mutArray()[0]["notes"] = Json(1);
    QVERIFY(hasCode(mgl::validateJsonSchema(schema, extra), "mgl.jsonschema.additional"));
    Json missing = raw;
    missing["sections"].mutArray()[0].mutObject().erase("bars");
    QVERIFY(hasCode(mgl::validateJsonSchema(schema, missing), "mgl.jsonschema.required"));
    Json both = raw;
    both["phrases"].mutArray()[0]["items"].mutArray()[1]["ref"] = Json("T");
    QVERIFY(hasCode(mgl::validateJsonSchema(schema, both), "mgl.jsonschema.one_of"));
}

void TestMglSchema::deepHarmonyGroupsAccepted() {
    std::string bars = "C";
    for (int i = 0; i < 8; ++i) bars = "[ " + bars + " | F ] x2";  // the parser's maximum nesting
    auto p = mgl::parseText("MGL 1\nHARMONY { " + bars + " }\n");
    QVERIFY2(p.ok(), joined(p.diagnostics).c_str());
    const Json j = mgl::toJson(*p.document);
    QVERIFY2(accepts(mgl::mglJsonSchema(), j), joined(mgl::validateJsonSchema(mgl::mglJsonSchema(), j)).c_str());
}

void TestMglSchema::legacyAndWrongVersionRejected() {
    const Json schema = mgl::mglJsonSchema();
    QVERIFY(!accepts(schema, parseJson(readFile(QString(MG_FIXTURE_DIR) + "/mgl/format/legacy_basic.json"))));
    QVERIFY(!accepts(schema, parseJson(R"({"mgl_version": 2})")));
    QVERIFY(!accepts(schema, parseJson(R"({"mgl_version": 1, "tracks": [{"name": "A", "mute": false}]})")));
    QVERIFY(!accepts(schema, parseJson(R"({"mgl_version": 1, "tracks": [{"name": "A", "overrides": [{"section": "S", "mute": false}]}]})")));
    QVERIFY(!accepts(schema, parseJson(R"({"mgl_version": 1, "themes": [{"name": "A", "intervals": {"start": "C4", "steps": [128]}}]})")));
    QVERIFY(!accepts(schema, parseJson(R"({"mgl_version": 1, "ppq": 4294967296})")));
}

void TestMglSchema::examplesAreProvenByCompiler() {
    const Json schema = mgl::mglJsonSchema();
    const auto& ex = mgl::modelExamples();
    QVERIFY(ex.size() >= 8);
    std::set<std::string> ids;
    for (const auto& e : ex) {
        QVERIFY2(mgl::isIdentifier(e.id) && ids.insert(e.id).second, e.id.c_str());
        QVERIFY(!e.purpose.empty() && e.purpose.find('\n') == std::string::npos);
        QVERIFY2(std::count(e.text.begin(), e.text.end(), '\n') <= 20, e.id.c_str());
        auto p = mgl::parseText(e.text);
        QVERIFY2(p.ok(), (e.id + "\n" + joined(p.diagnostics)).c_str());
        auto f = mgl::formatText(*p.document);
        QVERIFY2(f.ok() && *f.text == e.text, (e.id + " is not canonical:\n" + f.text.value_or("")).c_str());
        auto pv = mgl::previewCompile(*p.document);
        QVERIFY2(pv.ok && !mgl::hasErrors(pv.diagnostics), (e.id + "\n" + joined(pv.diagnostics)).c_str());
        mgl::CompileOptions o;
        o.seed = 1;
        auto c1 = mgl::compile(*p.document, o), c2 = mgl::compile(*p.document, o);
        QVERIFY2(c1.ok() && c2.ok(), (e.id + "\n" + joined(c1.diagnostics)).c_str());
        QCOMPARE(toJson(*c1.composition).dump(), toJson(*c2.composition).dump());
        std::size_t notes = 0;
        for (const auto& t : c1.composition->tracks) notes += t.notes.size();
        QVERIFY2(notes > 0, (e.id + " compiles to silence").c_str());
        const Json j = mgl::toJson(*p.document);
        QVERIFY2(accepts(schema, j), (e.id + "\n" + joined(mgl::validateJsonSchema(schema, j))).c_str());
        auto back = mgl::fromJson(j);
        QVERIFY(back.ok() && mgl::sameAst(*back.document, *p.document));
    }
}

void TestMglSchema::referenceIsPinned() {
    const std::string r = mgl::modelReference();
    QCOMPARE(r, mgl::modelReference());
    QCOMPARE(QString::fromStdString(sha256Hex(r)), QString(mgl::kModelReferenceSha256));
    QVERIFY(r.find(mgl::kMglSchemaSha256) != std::string::npos);
    QVERIFY(r.find(mgl::kMglSchemaId) != std::string::npos);
    for (const auto& e : mgl::modelExamples()) QVERIFY2(r.find(e.text) != std::string::npos, e.id.c_str());
    QVERIFY(r.find('\r') == std::string::npos);
}

MG_QTEST_APPLESS_MAIN(test_mgl_schema, TestMglSchema)
#include "test_mgl_schema.moc"
