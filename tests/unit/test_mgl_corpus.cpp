// MG-165 MGL corpus: original five-minute song plans and short exercises. For every plan listed in
// tests/fixtures/mgl/corpus/corpus.json: zero errors and warnings, canonical text, only realized constructs, duration bounds,
// deterministic compile whose SMF SHA-256 equals the pinned fingerprint; manifest completeness; originality guards (unique
// titles outside a deny list of well-known works, no free text but titles, theme material unique within the corpus and
// distinct from every other fixture). Guards are not proof of non-infringement; the plans are original material written for
// MidiGenesis (provenance in the manifest). Slots are defined out of line.
// MG-616 corpus repair: every plan passes the default hard gate and every LEAD-role track spans at most two octaves
// (24 semitones, a lab rule from research EP-6); the unchanged pre-repair pop song stays pinned for MG-620.
#include "mg_test_main.h"
#include <QDirIterator>
#include <QFile>
#include <QtTest>

#include <algorithm>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"

using namespace mg;
namespace mgl = mg::mgl;

namespace {
const QString kCorpus = QString(MG_FIXTURE_DIR) + "/mgl/corpus";
const QString kPreRepair = QString(MG_FIXTURE_DIR) + "/round5/pre-repair";
constexpr int kMaxLeadSpan = 24;  // two octaves (MG-616)
static_assert(kMaxLeadSpan == 24, "MG-616 acceptance: leads stay within 2 octaves");

struct LeadSpan { std::string track; int lo = 127, hi = 0; int span() const { return hi - lo; } };
// Pitch span of every LEAD-role track that has notes.
std::vector<LeadSpan> leadSpans(const Composition& c) {
    std::vector<LeadSpan> out;
    for (const auto& t : c.tracks) {
        if (t.role != TrackRole::Lead || t.notes.empty()) continue;
        LeadSpan s{t.name};
        for (const auto& n : t.notes) { s.lo = std::min(s.lo, int(n.pitch)); s.hi = std::max(s.hi, int(n.pitch)); }
        out.push_back(s);
    }
    return out;
}

std::string readFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    std::string s = f.readAll().toStdString();
    std::string out;
    for (char c : s) if (c != '\r') out += c;  // CRLF checkouts compare equal
    return out;
}

std::string joined(const std::vector<mgl::Diagnostic>& ds) {
    std::string out;
    for (const auto& d : ds) out += mgl::formatDiagnostic(d) + "\n";
    return out;
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Titles of widely known works (lowercase). A corpus title equal to one of these is refused.
const std::set<std::string> kDenyTitles = {
    "yesterday", "imagine", "bohemian rhapsody", "hey jude", "let it be", "smells like teen spirit", "billie jean", "thriller",
    "hotel california", "stairway to heaven", "purple rain", "like a rolling stone", "respect", "superstition", "take five",
    "so what", "autumn leaves", "fly me to the moon", "my way", "wonderwall", "hallelujah", "happy birthday to you",
    "white christmas", "yellow submarine", "satisfaction", "halo", "shape of you", "despacito", "blinding lights", "clair de lune"};

// Version note (chore RP-178, 2026-12-04): the corpus pins are SMF export version 2 hashes. Version 3 (modal key
// signatures, bank select order, no invented key/tempo) changes the bytes of the modal songs only, so the pins stay
// on version 2 to keep the historical fixture hashes; version 3 is covered by core.smf_* checks.
std::string midiSha(const Composition& c) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V2));
    return sha256Hex(bytes);
}

struct Loaded {
    std::string file, kind, family, purpose, sha;
    std::string shaRules2;  // MG-2796: the pin under sound rules 2; equal to sha when the song did not change
    std::uint64_t seed = 1;
    std::string text;
};

std::vector<Loaded> manifest(Json* rootOut = nullptr) {
    auto j = Json::parse(readFile(kCorpus + "/corpus.json"));
    std::vector<Loaded> out;
    if (!j.ok()) return out;
    if (rootOut) *rootOut = j.value();
    for (const auto& e : j.value()["entries"].asArray()) {
        Loaded l;
        l.file = e["file"].asString();
        l.kind = e["kind"].asString();
        l.family = e["family"].asString();
        l.purpose = e["purpose"].asString();
        l.seed = static_cast<std::uint64_t>(e["seed"].asInt(1));
        // MG-894: a version 2 pin (midi_sha256_v2, reason pin_change_v2) supersedes midi_sha256, which is kept
        l.sha = e["midi_sha256_v2"].asString().empty() ? e["midi_sha256"].asString() : e["midi_sha256_v2"].asString();
        l.shaRules2 = e["midi_sha256_rules2"].asString().empty() ? l.sha : e["midi_sha256_rules2"].asString();
        l.text = readFile(kCorpus + "/" + QString::fromStdString(l.file));
        out.push_back(std::move(l));
    }
    return out;
}
}  // namespace

class TestMglCorpus : public QObject {
    Q_OBJECT
private slots:
    void manifestIsCompleteAndConsistent();
    void everyPlanValidatesCleanly();
    void songsLastFiveMinutesAndExercisesAreShort();
    void everyPlanCompilesAndReproducesItsPin();
    void originalityGuards();
    void everyPlanPassesGateAndLeadsStayInTwoOctaves();
    void repairedLeadsMoveByStepsAndLeaps();  // MG-616 SC-003
    void preRepairPopCopyIsPinned();
    void changedPinsRecordOldHashAndReason();
    void themeRecurrenceIsMeasured();  // MG-615
};

void TestMglCorpus::manifestIsCompleteAndConsistent() {
    Json root;
    const auto entries = manifest(&root);
    QCOMPARE(root["version"].asInt(), std::int64_t(1));
    QVERIFY(root["provenance"].asString().find("original") != std::string::npos);
    std::set<std::string> listed, songFamilies;
    std::size_t songs = 0, exercises = 0;
    for (const auto& e : entries) {
        QVERIFY2(listed.insert(e.file).second, ("listed twice: " + e.file).c_str());
        QVERIFY2(!e.text.empty(), ("missing file: " + e.file).c_str());
        QVERIFY2(e.kind == "song" || e.kind == "exercise", e.file.c_str());
        QVERIFY2(!e.family.empty() && !e.purpose.empty(), e.file.c_str());
        QVERIFY2(e.sha.size() == 64, (e.file + " pin must be 64 hex characters").c_str());
        if (e.kind == "song") { ++songs; songFamilies.insert(e.family); }
        else ++exercises;
    }
    QDirIterator it(kCorpus, {"*.mgl"}, QDir::Files, QDirIterator::Subdirectories);
    std::size_t onDisk = 0;
    while (it.hasNext()) {
        const std::string rel = QDir(kCorpus).relativeFilePath(it.next()).toStdString();
        ++onDisk;
        QVERIFY2(listed.count(rel) == 1, ("plan not in the manifest: " + rel).c_str());
    }
    QCOMPARE(onDisk, entries.size());
    QVERIFY2(songs >= 8 && songFamilies.size() >= 8, std::to_string(songFamilies.size()).c_str());
    QVERIFY(exercises >= 12);
}

void TestMglCorpus::everyPlanValidatesCleanly() {
    // MG-620: the only warnings allowed are the theme/harmony-loop mismatches of the melodies MG-616 kept as written
    // (themes that drift against their loop; FOLLOW HARMONY or a fitting theme length removes them), exactly these.
    const std::map<std::string, std::size_t> themeLoop = {{"songs/cinematic_northern_gate.mgl", 2}, {"songs/folk_hill_country.mgl", 1},
                                                          {"songs/lofi_rain_study.mgl", 1}, {"songs/pop_bright_window.mgl", 1}};
    // MG-637: a HARMONY with CADENCE goals that no pitched ENGINE track plays carries the no-effect warning. Since CADENCE is
    // realized (research mismatch item 14) folk_hill_country, pop_bright_window and ex03_cadences play theirs, so none is left.
    const std::map<std::string, std::size_t> cadenceNoEffect = {};
    // MG-831 (RP-178 F4-04): ex07_pickup sets PICKUP but writes nothing into bar 0, so its pickup is silent and it carries
    // mgl.compile.pickup_empty; it stays as written so its pinned MIDI (corpus.json) does not change.
    const std::map<std::string, std::size_t> pickupEmpty = {{"exercises/ex07_pickup.mgl", 1}};
    auto allowed = [&](const std::string& file, const std::vector<mgl::Diagnostic>& ds) {
        std::size_t loops = 0, cadences = 0, pickups = 0;
        for (const auto& d : ds) {
            if (d.code == "mgl.compile.pickup_empty" && d.severity == mgl::Severity::Warning) { ++pickups; continue; }
            if (d.code == "mgl.compile.theme_loop" && d.severity == mgl::Severity::Warning) { ++loops; continue; }
            if (d.code == "mgl.compile.no_effect" && d.severity == mgl::Severity::Warning && d.path.size() > 9 &&
                d.path.compare(d.path.size() - 9, 9, "/cadences") == 0) { ++cadences; continue; }
            if (d.severity != mgl::Severity::Note) return false;
        }
        const auto it = themeLoop.find(file);
        const auto ct = cadenceNoEffect.find(file);
        const auto pt = pickupEmpty.find(file);
        return loops == (it == themeLoop.end() ? 0 : it->second) && cadences == (ct == cadenceNoEffect.end() ? 0 : ct->second) &&
               pickups == (pt == pickupEmpty.end() ? 0 : pt->second);
    };
    for (const auto& e : manifest()) {
        auto p = mgl::parseText(e.text);
        QVERIFY2(p.ok(), (e.file + "\n" + joined(p.diagnostics)).c_str());
        auto f = mgl::formatText(*p.document);
        QVERIFY2(f.ok() && *f.text == e.text, (e.file + " is not canonical:\n" + f.text.value_or("")).c_str());
        auto pv = mgl::previewCompile(*p.document);
        QVERIFY2(allowed(e.file, pv.diagnostics), (e.file + "\n" + joined(pv.diagnostics)).c_str());
        mgl::CompileOptions o;
        o.seed = e.seed;
        auto c = mgl::compile(*p.document, o);
        QVERIFY2(c.ok(), (e.file + "\n" + joined(c.diagnostics)).c_str());
        QVERIFY2(allowed(e.file, c.diagnostics), (e.file + "\n" + joined(c.diagnostics)).c_str());
        for (const auto& d : c.diagnostics) {
            // recorded-only constructs (MG-164 matrix) would teach intent the compiler ignores
            bool recorded = false;
            for (const char* suffix : {"/variation", "/development", "/voicing", "/energy_to", "/follow"})
                recorded = recorded || (d.path.size() >= std::strlen(suffix) && d.path.compare(d.path.size() - std::strlen(suffix), std::string::npos, suffix) == 0);
            QVERIFY2(!((d.code == "mgl.compile.unrealized" || d.code == "mgl.compile.no_effect") && recorded),  // MG-637 no-effect too
                     (e.file + " uses a recorded-only construct: " + mgl::formatDiagnostic(d)).c_str());
        }
        std::size_t notes = 0;
        for (const auto& t : c.composition->tracks) notes += t.notes.size();
        QVERIFY2(notes > 0, e.file.c_str());
    }
}

void TestMglCorpus::songsLastFiveMinutesAndExercisesAreShort() {
    for (const auto& e : manifest()) {
        auto p = mgl::parseText(e.text);
        QVERIFY(p.ok());
        auto pv = mgl::previewCompile(*p.document);
        if (e.kind == "song") {
            QVERIFY2(pv.estimate.seconds >= 285.0 && pv.estimate.seconds <= 315.0, (e.file + " lasts " + std::to_string(pv.estimate.seconds) + " s").c_str());
        } else {
            QVERIFY2(pv.estimate.bars >= 1 && pv.estimate.bars <= 8, (e.file + " has " + std::to_string(pv.estimate.bars) + " bars").c_str());
        }
    }
}

void TestMglCorpus::everyPlanCompilesAndReproducesItsPin() {
    std::string mismatches;  // every changed pin is listed at once (MG-894), not only the first
    for (const auto& e : manifest()) {
        auto p = mgl::parseText(e.text);
        QVERIFY(p.ok());
        mgl::CompileOptions o;
        o.seed = e.seed;
        auto a = mgl::compile(*p.document, o), b = mgl::compile(*p.document, o);
        QVERIFY2(a.ok() && b.ok(), e.file.c_str());
        const std::string sa = midiSha(*a.composition), sb = midiSha(*b.composition);
        QCOMPARE(sa, sb);
        if (sa != e.shaRules2) mismatches += e.file + ": pinned " + e.shaRules2 + ", compiled " + sa + "\n";
        o.soundRules = 1;  // the earlier pin stays exact under the earlier rules
        auto old = mgl::compile(*p.document, o);
        QVERIFY2(old.ok(), e.file.c_str());
        if (const std::string so = midiSha(*old.composition); so != e.sha) mismatches += e.file + " (sound rules 1): pinned " + e.sha + ", compiled " + so + "\n";
        // the bytes read back as a valid MIDI file
        auto back = midi::readSmf(midi::writeSmf(midi::compositionToSmf(*a.composition)));
        QVERIFY2(back.ok(), e.file.c_str());
    }
    QVERIFY2(mismatches.empty(), mismatches.c_str());
}

void TestMglCorpus::originalityGuards() {
    std::set<std::string> titles, identities;
    for (const auto& e : manifest()) {
        auto p = mgl::parseText(e.text);
        QVERIFY(p.ok());
        QVERIFY2(p.document->title && !p.document->title->empty(), e.file.c_str());
        const std::string t = lower(*p.document->title);
        QVERIFY2(titles.insert(t).second, ("duplicate title " + t).c_str());
        QVERIFY2(!kDenyTitles.count(t), ("title of a well-known work: " + t).c_str());
        QCOMPARE(std::count(e.text.begin(), e.text.end(), '"'), std::ptrdiff_t(2));  // the title is the only string (no lyrics)
        for (const char* banned : {"http", "www.", "://", "\\", "lyric", "cover", "style of", "feat."})
            QVERIFY2(lower(e.text).find(banned) == std::string::npos, (e.file + " contains '" + banned + "'").c_str());
        auto motifs = mgl::resolveMotifs(*p.document);
        for (const auto& [name, m] : motifs.motifs) QVERIFY2(identities.insert(m.identity).second, (e.file + ": theme " + name + " duplicates corpus material").c_str());
    }
    // theme material differs from every other MGL fixture
    QDirIterator it(QString(MG_FIXTURE_DIR) + "/mgl", {"*.mgl"}, QDir::Files, QDirIterator::Subdirectories);
    std::size_t compared = 0;
    while (it.hasNext()) {
        const QString path = it.next();
        if (path.contains("/corpus/")) continue;
        auto p = mgl::parseText(readFile(path));
        if (!p.ok()) continue;
        for (const auto& [name, m] : mgl::resolveMotifs(*p.document).motifs) {
            ++compared;
            QVERIFY2(!identities.count(m.identity), (path.toStdString() + ": theme " + name + " equals corpus material").c_str());
        }
    }
    QVERIFY(compared >= 5);
}

void TestMglCorpus::everyPlanPassesGateAndLeadsStayInTwoOctaves() {
    std::size_t plans = 0, leads = 0;
    for (const auto& e : manifest()) {
        auto p = mgl::parseText(e.text);
        QVERIFY2(p.ok(), e.file.c_str());
        mgl::CompileOptions o;
        o.seed = e.seed;
        auto c = mgl::compile(*p.document, o);
        QVERIFY2(c.ok(), (e.file + "\n" + joined(c.diagnostics)).c_str());
        ++plans;
        const auto gate = analysis::hardGate(*c.composition, {});
        QVERIFY2(gate.passed, (e.file + " fails the hard gate:\n" + formatDiagnostics(gate.diagnostics)).c_str());
        for (const auto& s : leadSpans(*c.composition)) {
            ++leads;
            QVERIFY2(s.span() <= kMaxLeadSpan, (e.file + ": LEAD track " + s.track + " spans " + std::to_string(s.lo) + ".." + std::to_string(s.hi) + " (" +
                                                std::to_string(s.span()) + " semitones, at most " + std::to_string(kMaxLeadSpan) + ")").c_str());
        }
    }
    QVERIFY(plans >= 20);
    QVERIFY(leads >= 9);
}

// MG-616 SC-003: a repaired lead is no two-pitch line, and its share of steps (1 or 2 semitones) among its moves lies between
// 0.3 and 0.95 over the whole track. Repaired: the plans whose pin MG-616 changed. The melody metric reads one lead at a time.
void TestMglCorpus::repairedLeadsMoveByStepsAndLeaps() {
    Json root;
    const auto plans = manifest(&root);
    std::set<std::string> repaired;
    for (const auto& e : root["entries"].asArray())
        if (e["pin_change"].asString().rfind("MG-616 ", 0) == 0) repaired.insert(e["file"].asString());
    std::size_t leads = 0;
    QStringList wrong;
    for (const auto& e : plans) {
        if (!repaired.count(e.file)) continue;
        auto p = mgl::parseText(e.text);
        QVERIFY2(p.ok(), e.file.c_str());
        mgl::CompileOptions o;
        o.seed = e.seed;
        auto c = mgl::compile(*p.document, o);
        QVERIFY2(c.ok(), e.file.c_str());
        for (const auto& t : c.composition->tracks) {
            if (t.role != TrackRole::Lead || t.notes.empty()) continue;
            ++leads;
            Composition alone = *c.composition;
            alone.tracks = {t};
            std::set<int> pitches;
            for (const auto& n : t.notes) pitches.insert(n.pitch);
            double steps = -1;
            for (const auto& m : analysis::computeSymbolicMetrics(alone))
                if (m.id == "melody.stepwise_ratio" && !m.unknown) steps = m.value;
            const QString line = QStringLiteral("%1 %2: %3 pitches, share of steps %4")
                                     .arg(QString::fromStdString(e.file), QString::fromStdString(t.name)).arg(pitches.size()).arg(steps, 0, 'f', 3);
            qInfo("%s", qPrintable(line));
            if (pitches.size() <= 2 || steps < 0.3 || steps > 0.95) wrong << line;
        }
    }
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join("; ")));
    QVERIFY(leads >= 9);
}

void TestMglCorpus::preRepairPopCopyIsPinned() {
    auto j = Json::parse(readFile(kPreRepair + "/pre_repair.json"));
    QVERIFY2(j.ok(), "pre_repair.json missing or invalid");
    QCOMPARE(j.value()["version"].asInt(), std::int64_t(1));
    std::size_t checked = 0;
    for (const auto& e : j.value()["entries"].asArray()) {
        const std::string file = e["file"].asString();
        const std::string text = readFile(kPreRepair + "/" + QString::fromStdString(file));
        QVERIFY2(!text.empty(), file.c_str());
        QVERIFY2(sha256Hex(text) == e["text_sha256"].asString(), (file + ": the pre-repair copy was edited").c_str());
        auto p = mgl::parseText(text);
        QVERIFY2(p.ok(), file.c_str());
        mgl::CompileOptions o;
        o.seed = static_cast<std::uint64_t>(e["seed"].asInt(1));
        o.soundRules = 1;  // historical copies: the rules before MG-3487 and MG-2796
        auto c = mgl::compile(*p.document, o);
        QVERIFY2(c.ok(), (file + "\n" + joined(c.diagnostics)).c_str());
        const std::string sha = midiSha(*c.composition);
        // MG-894: version 2 pin beside the kept version 1 pin (velocity factor of section ENERGY)
        const std::string pin = e["midi_sha256_v2"].asString().empty() ? e["midi_sha256"].asString() : e["midi_sha256_v2"].asString();
        if (!e["midi_sha256_v2"].asString().empty())
            QVERIFY2(e["pin_change_v2"].asString().rfind("MG-894 ", 0) == 0 && pin != e["midi_sha256"].asString(), file.c_str());
        QVERIFY2(sha == pin, (file + ": pinned " + pin + ", compiled " + sha).c_str());
        // negative oracle: the pre-repair copy keeps the failure that the repair removed
        const std::string oracle = e["negative_oracle"].asString();
        if (oracle == "lead_span") {
            int widest = 0;
            for (const auto& s : leadSpans(*c.composition)) widest = std::max(widest, s.span());
            QVERIFY2(widest > kMaxLeadSpan, (file + ": expected the pre-repair lead to exceed two octaves").c_str());
        } else {
            QVERIFY2(oracle == "hard_gate", (file + ": unknown negative_oracle '" + oracle + "'").c_str());
            QVERIFY2(!analysis::hardGate(*c.composition, {}).passed, (file + ": expected the pre-repair copy to fail the hard gate").c_str());
        }
        ++checked;
    }
    QCOMPARE(checked, std::size_t(2));
}

// MG-616: a pin changed by a repair keeps its previous value and the reason beside it (fixture hashes change explicitly).
void TestMglCorpus::changedPinsRecordOldHashAndReason() {
    Json root;
    manifest(&root);
    std::size_t changed = 0;
    for (const auto& e : root["entries"].asArray()) {
        const std::string prev = e["previous_midi_sha256"].asString();
        const std::string why = e["pin_change"].asString();
        QVERIFY2(prev.empty() == why.empty(), (e["file"].asString() + ": previous hash and reason come together").c_str());
        if (prev.empty()) continue;
        ++changed;
        QVERIFY2(prev.size() == 64 && prev != e["midi_sha256"].asString(), e["file"].asString().c_str());
        // MG-616 corpus repair; MG-152: MODULATE writes a song key change (research mismatch item 10, ex04)
        QVERIFY2(why.rfind("MG-616 ", 0) == 0 || why.rfind("MG-152 ", 0) == 0, e["file"].asString().c_str());
    }
    // MG-894: a version 2 pin keeps version 1 (midi_sha256) and names its reason
    for (const auto& e : root["entries"].asArray()) {
        const std::string v2 = e["midi_sha256_v2"].asString(), why2 = e["pin_change_v2"].asString();
        QVERIFY2(v2.empty() == why2.empty(), (e["file"].asString() + ": version 2 hash and reason come together").c_str());
        if (v2.empty()) continue;
        QVERIFY2(v2.size() == 64 && v2 != e["midi_sha256"].asString() && why2.rfind("MG-894 ", 0) == 0, e["file"].asString().c_str());
    }
    // MG-2796: a pin under sound rules 2 keeps the earlier pin and names its reason
    std::size_t rules2 = 0;
    for (const auto& e : root["entries"].asArray()) {
        const std::string pin = e["midi_sha256_rules2"].asString(), why = e["pin_change_rules2"].asString();
        QVERIFY2(pin.empty() == why.empty(), (e["file"].asString() + ": sound rules 2 hash and reason come together").c_str());
        if (pin.empty()) continue;
        ++rules2;
        QVERIFY2(pin.size() == 64 && why.rfind("MG-2796 ", 0) == 0, e["file"].asString().c_str());
    }
    QCOMPARE(rules2, std::size_t(4));
    QCOMPARE(changed, std::size_t(11));  // the nine songs and exercise ex11 (MG-616), exercise ex04 (MG-152)
}

// MG-615 acceptance (research EP-3): written themes are measured. The pop song's chorus HOOK plays in 3 of 10 sections
// (>= 0.3); every corpus song that plays a THEME or PHRASE reports a known theme recurrence above 0.
void TestMglCorpus::themeRecurrenceIsMeasured() {
    std::size_t withThemes = 0;
    for (const auto& e : manifest()) {
        if (e.kind != "song") continue;
        auto p = mgl::parseText(e.text);
        QVERIFY(p.ok());
        mgl::CompileOptions o;
        o.seed = e.seed;
        auto r = mgl::compile(*p.document, o);
        QVERIFY2(r.ok(), e.file.c_str());
        const auto m = analysis::findMetric(analysis::computeMetrics(*r.composition), "longform.theme_recurrence");
        QVERIFY(m.has_value());
        const bool playsTheme = std::any_of(p.document->tracks.begin(), p.document->tracks.end(), [](const mgl::TrackStmt& t) { return t.theme && !t.engine; });
        if (!playsTheme) {
            QVERIFY2(m->unknown, (e.file + ": engine-only song must report unknown").c_str());
            continue;
        }
        ++withThemes;
        QVERIFY2(!m->unknown && m->value > 0.0, (e.file + ": " + m->explanation).c_str());
        if (e.file == "songs/pop_bright_window.mgl") {
            QVERIFY2(m->value >= 0.3 - 1e-9, m->explanation.c_str());
            QVERIFY2(m->explanation.find("HOOK") != std::string::npos && m->explanation.find("3 of 10") != std::string::npos, m->explanation.c_str());
        }
    }
    QCOMPARE(withThemes, std::size_t(4));
}

MG_QTEST_APPLESS_MAIN(test_mgl_corpus, TestMglCorpus)
#include "test_mgl_corpus.moc"
