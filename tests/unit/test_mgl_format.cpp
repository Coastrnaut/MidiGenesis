// MG-156 MGL canonical formatter and version migration. Acceptance: parse-format-parse equals AST; old versions
// migrate or refuse. Golden texts and migration oracles are hand-written fixtures (tests/fixtures/mgl/format/).
// Slots are defined out of line (moc and raw strings).
#include "mg_test_main.h"
#include <QtTest>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>

#include <algorithm>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

using namespace mg;
using namespace mg::mgl;

namespace {
std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    std::string s = f.readAll().toStdString();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
QString fixture(const QString& rel) { return QStringLiteral(MG_FIXTURE_DIR) + "/mgl/" + rel; }
std::string describe(const std::vector<Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += formatDiagnostic(d) + " [" + d.path + "]\n";
    return s;
}
Document parseOk(const std::string& text) {
    auto r = parseAny(text);
    if (!r.ok()) qFatal("parse failed: %s", describe(r.diagnostics).c_str());
    return *r.document;
}
std::string formatOk(const Document& d) {
    auto r = formatText(d);
    if (!r.ok()) qFatal("format failed: %s\n%s", describe(r.diagnostics).c_str(), dumpCanonical(d).c_str());
    return *r.text;
}
// parse(format(d)) == d and format is idempotent.
void roundTrip(const Document& d, const std::string& where) {
    const std::string text = formatOk(d);
    auto back = parseText(text);
    QVERIFY2(back.ok(), (where + ":\n" + text + "\n" + describe(back.diagnostics)).c_str());
    QVERIFY2(sameAst(*back.document, d), (where + ":\n" + text + "\n---\n" + dumpCanonical(*back.document) + "\n---\n" + dumpCanonical(d)).c_str());
    QVERIFY2(formatOk(*back.document) == text, where.c_str());
}
std::vector<QString> fixtureFiles() {
    std::vector<QString> out;
    for (const char* dir : {"valid", "text", "harmony", "motif", "arrangement", "patch", "format"}) {
        QDir d(fixture(dir));
        for (const auto& f : d.entryList({"*.mgl", "*.json"}, QDir::Files, QDir::Name)) {
            if (f.contains("expected") || f.contains("cases") || f.contains("oracle") || f.contains("golden") || f.contains("base_composition") ||
                f.startsWith("legacy"))
                continue;
            out.push_back(QString(dir) + "/" + f);
        }
    }
    return out;
}

// ---------------- seeded generator of valid-schema plans ----------------
struct Gen {
    std::mt19937 rng;
    explicit Gen(unsigned seed) : rng(seed) {}
    int pick(int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); }
    bool coin() { return rng() % 2 == 0; }
    std::string name() {
        static const char* names[] = {"A", "B", "main", "verse", "Lead_1", "bass", "x_y", "_hidden", "THEME2", "ThemeB"};
        return names[pick(10)];
    }
    std::string engine() { static const char* e[] = {"contour_arch", "bass_octave", "drums_rock", "pad_voice_led", "arp_up"}; return e[pick(5)]; }
    std::string pitch() { static const char* p[] = {"C4", "D#5", "Bb3", "F##2", "Gbb6", "C-1", "G9", "E4"}; return p[pick(8)]; }
    std::string chord() { static const char* c[] = {"Dm", "Bb", "C/E", "G7", "F#m7", "i", "V7/V", "bVII", "#ivo", "IVmaj7"}; return c[pick(10)]; }
    double num() { return pick(2001) / 100.0 - (coin() ? 0.0 : 5.0); }
    double unit() { return pick(101) / 100.0; }
    Duration dur() {
        static const char* d[] = {"1/4", "1/8.", "1/8t", "3/8", "1/16t5:4", "1/2..", "1/1"};
        return Duration::parse(d[pick(7)]).value();
    }
    BeatPosition pos() {
        BeatPosition p;
        p.bar = 1 + pick(16);
        static const Rational beats[] = {Rational(1), Rational(5, 2), Rational(3), Rational(7, 4)};
        p.beat = beats[pick(4)];
        return p;
    }
    MotifTransform transform() {
        MotifTransform t;
        switch (pick(6)) {
            case 0: t.op = "transpose"; t.semitones = pick(25) - 12; break;
            case 1: t.op = "invert"; t.axis = pitch(); break;
            case 2: t.op = "retrograde"; break;
            case 3: t.op = "augment"; t.factor = Rational(1 + pick(4), 1 + pick(2)); break;
            case 4: t.op = "diminish"; t.factor = Rational(2 + pick(3)); break;
            default: t.op = "fragment"; t.from = 1 + pick(2); t.to = 2 + pick(3); break;
        }
        return t;
    }
    std::vector<HarmonyBar> bars(int depth) {
        std::vector<HarmonyBar> out;
        const int n = 1 + pick(4);
        for (int i = 0; i < n; ++i) {
            HarmonyBar b;
            if (depth < 3 && pick(5) == 0) {
                b.group = bars(depth + 1);
                b.repeat = 1 + pick(4);
            } else {
                const int k = 1 + pick(3);
                for (int c = 0; c < k; ++c) b.chords.push_back(chord());
            }
            out.push_back(std::move(b));
        }
        return out;
    }
    Document doc() {
        Document d;
        if (coin()) d.title = coin() ? "Plain title" : "Q\"uote \\ tab\t nl\n é \x01";
        if (coin()) d.ppq = 96 * (1 + pick(10));
        if (pick(4) == 0) d.pickup = dur();
        if (coin()) d.key = KeySpec{coin() ? "D" : "F#", coin() ? "minor" : "harmonic_minor", {}};
        for (int i = pick(3); i > 0; --i) { TempoStmt t; t.bpm = 40 + pick(200) + (coin() ? 0.5 : 0.0); if (coin()) t.at = pos(); d.tempos.push_back(t); }
        for (int i = pick(3); i > 0; --i) { MeterStmt m; m.numerator = 1 + pick(12); m.denominator = 1 << pick(4); if (coin()) m.bar = 1 + pick(20); d.meters.push_back(m); }
        for (int i = pick(4); i > 0; --i) {
            SectionStmt s;
            s.name = name();
            s.bars = 1 + pick(32);
            if (coin()) s.type = coin() ? "verse" : "chorus";
            if (coin()) { s.energy = unit(); if (coin()) s.energyTo = unit(); }
            if (coin()) s.tension = unit();
            if (coin()) s.harmony = name();
            d.sections.push_back(s);
        }
        for (int i = pick(3); i > 0; --i) {
            HarmonyStmt h;
            h.name = name();
            h.bars = bars(0);
            if (coin()) { static const char* v[] = {"close", "open", "drop2", "drop3", "spread"}; h.voicing = v[pick(5)]; }
            for (int k = pick(3); k > 0; --k) { CadenceGoal g; static const char* c[] = {"authentic", "half", "plagal", "deceptive"}; g.type = c[pick(4)]; if (coin()) g.bar = 1 + pick(8); h.cadences.push_back(g); }
            for (int k = pick(2); k > 0; --k) { Modulation m; m.tonic = coin() ? "A" : "Eb"; m.mode = coin() ? "minor" : "major"; m.bar = 1 + pick(8); h.modulations.push_back(m); }
            for (int k = pick(3); k > 0; --k) { LockRange l; l.from = 1 + pick(4); l.to = l.from + pick(3); h.locks.push_back(l); }
            d.harmonies.push_back(std::move(h));
        }
        for (int i = pick(3); i > 0; --i) {
            ThemeStmt t;
            t.name = name();
            if (coin()) t.from = name();
            const int len = 1 + pick(5);
            if (coin()) for (int k = 0; k < len; ++k) t.motif.push_back(pick(5) == 0 ? std::string(kRest) : pitch());
            else if (coin()) { IntervalMotif iv; iv.start = pitch(); for (int k = 0; k < len; ++k) iv.steps.push_back(pick(5) == 0 ? std::nullopt : std::optional<int>(pick(25) - 12)); t.intervals = iv; }
            if (coin()) for (int k = 0; k < len; ++k) t.rhythm.push_back(dur());
            if (coin()) { static const char* dv[] = {"none", "sequential", "inversion", "retrograde_inversion"}; t.development = dv[pick(4)]; }
            for (int k = pick(3); k > 0; --k) t.transforms.push_back(transform());
            d.themes.push_back(std::move(t));
        }
        for (int i = pick(3); i > 0; --i) {
            PhraseStmt ph;
            ph.name = name();
            for (int k = 1 + pick(4); k > 0; --k) {
                PhraseItem it;
                if (pick(3) == 0) it.rest = dur();
                else { it.ref = name(); for (int q = pick(3); q > 0; --q) it.transforms.push_back(transform()); }
                ph.items.push_back(std::move(it));
            }
            d.phrases.push_back(std::move(ph));
        }
        for (int i = pick(4); i > 0; --i) {
            TrackStmt t;
            t.name = name();
            if (coin()) t.engine = engine();
            if (coin()) { static const char* r[] = {"bass", "lead", "drums", "pad"}; t.role = r[pick(4)]; }
            if (coin()) t.follow = FollowSpec{coin() ? FollowKind::Harmony : FollowKind::Track, name()};
            if (coin()) { t.registerLow = pitch(); t.registerHigh = pitch(); }
            if (coin()) t.theme = name();
            if (coin()) t.variation = unit();
            for (int k = pick(3); k > 0; --k) t.params[coin() ? "density" : "rest"] = num();
            for (int k = pick(3); k > 0; --k) t.sections.push_back(name());
            if (coin()) t.channel = 1 + pick(16);
            if (coin()) t.program = pick(128);
            if (coin()) t.instrument = coin() ? "synth_lead" : "electric_bass";
            if (coin()) t.density = unit();
            for (int k = pick(3); k > 0; --k) {
                SectionOverride o;
                o.section = name();
                if (coin()) o.engine = engine();
                if (coin()) o.density = unit();
                if (coin()) o.params["rest"] = unit();
                if (coin()) o.variation = unit();
                o.mute = coin();
                t.overrides.push_back(std::move(o));
            }
            d.tracks.push_back(std::move(t));
        }
        for (int i = pick(3); i > 0; --i) {
            PatchStmt p;
            p.track = name();
            p.from = 1 + pick(8);
            p.to = p.from + pick(3);
            for (int k = 1 + pick(4); k > 0; --k) {
                PatchOp o;
                switch (pick(6)) {
                    case 0: { o.op = "clear"; static const char* tg[] = {"notes", "controls", "all"}; o.target = tg[pick(3)]; break; }
                    case 1: o.op = "note"; o.pitch = pitch(); o.at = pos(); o.length = dur(); if (coin()) o.velocity = 1 + pick(127); if (coin()) o.articulation = "staccato"; break;
                    case 2: o.op = "velocity"; o.velocity = 1 + pick(127); break;
                    case 3: o.op = "articulation"; o.articulation = coin() ? "legato" : "marcato"; break;
                    case 4: o.op = "cc"; o.controller = pick(128); o.value = pick(128); o.at = pos(); break;
                    default: o.op = "bend"; o.value = pick(16384) - 8192; o.at = pos(); break;
                }
                p.ops.push_back(std::move(o));
            }
            d.patches.push_back(std::move(p));
        }
        return d;
    }
};
}  // namespace

class TestMglFormat : public QObject {
    Q_OBJECT
private slots:
    // US1
    void goldenReferencePlan();
    void goldenExtendedPlan();
    void allFixturesRoundTrip();
    void generatedPlansRoundTrip();
    void unrepresentableValuesRefused();
    // US2
    void textJsonStability();
    void clearTargetNormalized();
    // US3
    void legacyPlansMigrate();
    void refusalManifest();
    void currentVersionUnchanged();
    void injectedRegistryChains();
    void textVersionsRefused();
    // US4
    void commentsAndTitlePolicy();
};

void TestMglFormat::goldenReferencePlan() {
    auto r = formatSource(readFile(fixture("format/reference_plan.loose.mgl")), OutputForm::Text);
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    QCOMPARE(*r.text, readFile(fixture("format/reference_plan.canonical.mgl")));
    // The canonical text is the same plan as the loose text.
    QVERIFY(sameAst(parseOk(*r.text), parseOk(readFile(fixture("format/reference_plan.loose.mgl")))));
}

void TestMglFormat::goldenExtendedPlan() {
    auto r = formatSource(readFile(fixture("format/extended.loose.mgl")), OutputForm::Text);
    QVERIFY2(r.ok(), describe(r.diagnostics).c_str());
    QCOMPARE(*r.text, readFile(fixture("format/extended.canonical.mgl")));
    QVERIFY(sameAst(parseOk(*r.text), parseOk(readFile(fixture("format/extended.loose.mgl")))));
}

void TestMglFormat::allFixturesRoundTrip() {
    int count = 0;
    for (const auto& f : fixtureFiles()) {
        const Document d = parseOk(readFile(fixture(f)));
        roundTrip(d, f.toStdString());
        ++count;
    }
    QVERIFY2(count >= 14, std::to_string(count).c_str());
}

void TestMglFormat::generatedPlansRoundTrip() {
    Gen g(156);
    QElapsedTimer timer;
    timer.start();
    int formatted = 0;
    for (int i = 0; i < 1000; ++i) {
        const Document d = g.doc();
        // Generated plans are schema-valid by construction.
        auto valid = fromJson(toJson(d));
        QVERIFY2(valid.ok(), describe(valid.diagnostics).c_str());
        roundTrip(d, "generated plan " + std::to_string(i));
        ++formatted;
    }
    QCOMPARE(formatted, 1000);
    qInfo("1000 generated plans: format + parse + compare in %lld ms", static_cast<long long>(timer.elapsed()));
    QVERIFY(timer.elapsed() < 20000);
}

void TestMglFormat::unrepresentableValuesRefused() {
    auto refused = [](const Document& d, const std::string& path) {
        auto r = formatText(d);
        QVERIFY2(!r.ok(), path.c_str());
        QVERIFY2(std::any_of(r.diagnostics.begin(), r.diagnostics.end(), [&](const Diagnostic& x) { return x.code == "mgl.fmt.unrepresentable" && x.path == path; }),
                 (path + "\n" + describe(r.diagnostics)).c_str());
    };
    Document a;
    a.sections.push_back(SectionStmt{"A", 4, std::nullopt, std::nullopt, std::nullopt, std::nullopt, 0.5, {}});  // energy_to without energy
    refused(a, "/sections/0/energy_to");
    Document b;
    b.tempos.push_back(TempoStmt{1e30, std::nullopt, {}});
    refused(b, "/tempos/0/bpm");
    Document c;
    c.tempos.push_back(TempoStmt{1.0 / 3.0 * 1e-9, std::nullopt, {}});
    refused(c, "/tempos/0/bpm");
    Document e;
    TrackStmt t;
    t.name = "T";
    t.engine = "NOTE";  // a keyword where the grammar only accepts identifiers
    e.tracks.push_back(t);
    refused(e, "/tracks/0/engine");
    Document f;
    ThemeStmt th;
    th.name = "M";
    MotifTransform bad;
    bad.op = "retrograde";
    bad.semitones = 2;
    th.transforms.push_back(bad);
    f.themes.push_back(th);
    refused(f, "/themes/0/transforms/0");
    Document g;
    TrackStmt tp;
    tp.name = "P";
    tp.engine = "contour_arch";
    tp.params["IN"] = 1.0;  // keyword parameter name
    g.tracks.push_back(tp);
    refused(g, "/tracks/0/params/IN");
    // A keyword is fine where the grammar accepts it as a name, including a harmony name.
    Document k = parseOk("MGL 1\nSECTION THEME 4 BARS { HARMONY LOCK }\nHARMONY LOCK { C }\nTRACK NOTE { SECTIONS THEME }");
    roundTrip(k, "keyword names");
}

void TestMglFormat::textJsonStability() {
    for (const auto& f : fixtureFiles()) {
        const std::string src = readFile(fixture(f));
        auto json1 = formatSource(src, OutputForm::Json);
        QVERIFY2(json1.ok(), (f.toStdString() + "\n" + describe(json1.diagnostics)).c_str());
        auto text1 = formatSource(src, OutputForm::Text);
        QVERIFY2(text1.ok(), f.toStdString().c_str());
        auto text2 = formatSource(*json1.text, OutputForm::Text);
        QVERIFY2(text2.ok() && *text2.text == *text1.text, f.toStdString().c_str());
        auto json2 = formatSource(*text2.text, OutputForm::Json);
        QVERIFY2(json2.ok() && *json2.text == *json1.text, f.toStdString().c_str());
        QCOMPARE(*json1.text, dumpCanonical(parseOk(src)));
    }
}

void TestMglFormat::clearTargetNormalized() {
    const Document j = parseOk(R"({"mgl_version":1,"patches":[{"track":"T","from":1,"to":1,"ops":[{"op":"clear"}]}]})");
    QCOMPARE(*j.patches[0].ops[0].target, std::string("all"));
    QVERIFY(sameAst(j, parseOk("MGL 1\nPATCH TRACK T BAR 1 { CLEAR }")));
    QVERIFY(sameAst(j, parseOk(R"({"mgl_version":1,"patches":[{"track":"T","from":1,"to":1,"ops":[{"op":"clear","target":"all"}]}]})")));
}

void TestMglFormat::legacyPlansMigrate() {
    for (const char* name : {"legacy_basic", "legacy_flat"}) {
        const std::string where = name;
        auto in = Json::parse(readFile(fixture(QString("format/%1.json").arg(name))));
        QVERIFY(in.ok());
        auto expected = Json::parse(readFile(fixture(QString("format/%1.expected.json").arg(name))));
        QVERIFY(expected.ok());
        QCOMPARE(*detectVersion(in.value()).version, kLegacyPlanVersion);
        auto m = migrateJson(in.value());
        QVERIFY2(m.ok(), (where + "\n" + describe(m.diagnostics)).c_str());
        QCOMPARE(m.fromVersion, 0);
        QCOMPARE(m.applied, (std::vector<std::string>{"round1_song_plan_to_mgl1"}));
        auto got = fromJson(*m.json);
        QVERIFY2(got.ok(), (where + "\n" + describe(got.diagnostics) + m.json->dump(2)).c_str());
        auto want = fromJson(expected.value()["document"]);
        QVERIFY2(want.ok(), describe(want.diagnostics).c_str());
        QVERIFY2(sameAst(*got.document, *want.document), (where + "\n" + dumpCanonical(*got.document)).c_str());
        auto sem = validateSemantics(*got.document);
        QVERIFY2(sem.ok(), (where + "\n" + describe(sem.diagnostics)).c_str());
        std::vector<std::string> dropped, wantDropped;
        for (const auto& d : m.diagnostics) {
            if (d.code == "mgl.migrate.dropped_field") {
                QCOMPARE(d.severity, Severity::Note);
                dropped.push_back(d.path);
            }
        }
        for (const auto& p : expected.value()["dropped"].asArray()) wantDropped.push_back(p.asString());
        std::sort(dropped.begin(), dropped.end());
        QCOMPARE(dropped, wantDropped);
        // The whole pipeline: legacy JSON text in, canonical MGL text out, with the migration reported.
        auto f = formatSource(readFile(fixture(QString("format/%1.json").arg(name))), OutputForm::Text);
        QVERIFY2(f.ok(), describe(f.diagnostics).c_str());
        QVERIFY(sameAst(parseOk(*f.text), *want.document));
        QVERIFY(countCode(f.diagnostics, "mgl.migrate.dropped_field") == wantDropped.size());
    }
}

void TestMglFormat::refusalManifest() {
    auto manifest = Json::parse(readFile(fixture("format/migrate_cases.json")));
    QVERIFY(manifest.ok());
    QVERIFY(manifest.value().asArray().size() >= 14);
    for (const auto& c : manifest.value().asArray()) {
        const std::string name = c["name"].asString();
        auto m = migrateJson(c["input"]);
        QVERIFY2(!m.ok(), name.c_str());
        QVERIFY2(countCode(m.diagnostics, c["expect"].asString()) >= 1, (name + "\n" + describe(m.diagnostics)).c_str());
        for (const auto& d : m.diagnostics) QVERIFY2(!d.message.empty() && !d.hint.empty(), name.c_str());
        // The same refusal through the formatter entry point.
        auto f = formatSource(c["input"].dump(), OutputForm::Text);
        QVERIFY2(!f.ok() && countCode(f.diagnostics, c["expect"].asString()) >= 1, (name + "\n" + describe(f.diagnostics)).c_str());
    }
}

void TestMglFormat::currentVersionUnchanged() {
    const Json j = Json::parse(readFile(fixture("valid/time_and_groups.json"))).value();
    auto m = migrateJson(j);
    QVERIFY(m.ok());
    QVERIFY(m.applied.empty());
    QCOMPARE(m.fromVersion, 1);
    QVERIFY(*m.json == j);
}

void TestMglFormat::injectedRegistryChains() {
    MigrationRegistry reg;
    auto bump = [](int to, const char* field) {
        return [to, field](const Json& in, std::vector<Diagnostic>&) -> Result<Json> {
            JsonObject o = in.asObject();
            o["mgl_version"] = Json(to);
            o[field] = Json(true);
            return Json(std::move(o));
        };
    };
    reg.steps.push_back(MigrationStep{1, "one_to_two", bump(2, "two")});
    reg.steps.push_back(MigrationStep{2, "two_to_three", bump(3, "three")});
    auto m = migrateJson(Json::parse(R"({"mgl_version":1})").value(), reg, 3);
    QVERIFY2(m.ok(), describe(m.diagnostics).c_str());
    QCOMPARE(m.applied, (std::vector<std::string>{"one_to_two", "two_to_three"}));
    QCOMPARE((*m.json)["mgl_version"].asInt(), std::int64_t(3));
    QVERIFY((*m.json)["two"].asBool() && (*m.json)["three"].asBool());
    // A missing step is refused, never skipped.
    MigrationRegistry gap;
    gap.steps.push_back(reg.steps[0]);
    auto g = migrateJson(Json::parse(R"({"mgl_version":1})").value(), gap, 3);
    QVERIFY(!g.ok());
    QCOMPARE(countCode(g.diagnostics, "mgl.migrate.no_path"), std::size_t(1));
    // A failing step stops the chain.
    MigrationRegistry failing;
    failing.steps.push_back(MigrationStep{1, "broken", [](const Json&, std::vector<Diagnostic>&) -> Result<Json> {
                                              return Result<Json>::fail("test.broken", "cannot convert");
                                          }});
    auto f = migrateJson(Json::parse(R"({"mgl_version":1})").value(), failing, 2);
    QVERIFY(!f.ok());
    QCOMPARE(countCode(f.diagnostics, "mgl.migrate.step_failed"), std::size_t(1));
}

void TestMglFormat::textVersionsRefused() {
    for (const char* src : {"MGL 2\nTEMPO 120", "MGL 0\nTEMPO 120"}) {
        auto f = formatSource(src, OutputForm::Text);
        QVERIFY(!f.ok());
        QCOMPARE(countCode(f.diagnostics, "mgl.parse.unsupported_version"), std::size_t(1));
    }
}

void TestMglFormat::commentsAndTitlePolicy() {
    QCOMPARE(lex("MGL 1 // a\n/* b */ TEMPO 120 /* c\n d */").comments, std::size_t(3));
    QCOMPARE(lex("MGL 1\nCOMPOSITION \"// not a comment /* */\"").comments, std::size_t(0));
    auto r = formatSource(readFile(fixture("format/extended.loose.mgl")), OutputForm::Text);
    QVERIFY(r.ok());
    QCOMPARE(countCode(r.diagnostics, "mgl.fmt.comments_dropped"), std::size_t(1));
    const auto it = std::find_if(r.diagnostics.begin(), r.diagnostics.end(), [](const Diagnostic& d) { return d.code == "mgl.fmt.comments_dropped"; });
    QCOMPARE(it->severity, Severity::Note);
    QVERIFY2(it->message.find("2 comments") != std::string::npos, it->message.c_str());  // one block, one line comment
    auto none = formatSource("MGL 1\nTEMPO 120\n", OutputForm::Text);
    QVERIFY(none.ok() && none.diagnostics.empty());
    // Titles survive exactly, including escapes and non-ASCII text.
    Document d;
    d.title = std::string("tab\tquote\"backslash\\newline\nbell\x07 \xC3\xA9\xE2\x82\xAC");
    roundTrip(d, "title");
    QVERIFY(formatOk(d).find("\\u{7}") != std::string::npos);
}

MG_QTEST_GUILESS_MAIN(test_mgl_format, TestMglFormat)
#include "test_mgl_format.moc"
