// MG-162 MGL editor support (core, Qt-free API): highlighting, completion, plan check, lock probe. Expected spans, contexts and
// names are written by hand from the contract (independent oracle); plans are original. Slots are defined out of line.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <string>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"

using namespace mg;
namespace mgl = mg::mgl;
using HK = mgl::HighlightKind;

namespace {
std::vector<std::string> texts(const mgl::CompletionResult& r) {
    std::vector<std::string> out;
    for (const auto& i : r.items) out.push_back(i.text);
    return out;
}
bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
mgl::CompletionResult at(const std::string& text) { return mgl::completeAt(text, text.size()); }

const char* kNames =
    "MGL 1\n"
    "SECTION INTRO 4 BARS\n"
    "SECTION VERSE 8 BARS { HARMONY verse_h }\n"
    "HARMONY verse_h { C | F }\n"
    "HARMONY { Am | G }\n"
    "THEME MAIN { MOTIF C4 E4; RHYTHM 1/4 1/4 }\n"
    "PHRASE CALL { MAIN }\n"
    "TRACK BASS { ENGINE bass_octave }\n";
}  // namespace

class TestMglEditorSupport : public QObject {
    Q_OBJECT
private slots:
    void highlightsTokenKinds();
    void highlightsSymbolsStringsAndFractions();
    void blockCommentSpansLines();
    void highlightNeverFailsOnBadInput();
    void completesKeywords();
    void completesEnginesRolesInstruments();
    void completesDeclaredNames();
    void noCompletionInDeclarationsStringsComments();
    void checkPlanMatchesCliPipeline();
    void checkPlanJsonAndInvalid();
    void detectsLocks();
};

void TestMglEditorSupport::highlightsTokenKinds() {
    const std::string line = "TRACK BASS { ENGINE bass_octave; PARAM x = 0.5 } // hi";
    auto h = mgl::highlightLine(line);
    const std::vector<mgl::HighlightSpan> expected = {
        {0, 5, HK::Keyword},      {6, 4, HK::Identifier},  {11, 1, HK::Punctuation}, {13, 6, HK::Keyword},
        {20, 11, HK::Identifier}, {31, 1, HK::Punctuation}, {33, 5, HK::Keyword},    {39, 1, HK::Identifier},
        {41, 1, HK::Punctuation}, {43, 3, HK::Number},     {47, 1, HK::Punctuation}, {49, 5, HK::Comment},
    };
    QCOMPARE(h.spans.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) QVERIFY2(h.spans[i] == expected[i], std::to_string(i).c_str());
    QVERIFY(!h.endsInBlockComment);
}

void TestMglEditorSupport::highlightsSymbolsStringsAndFractions() {
    const std::string line = "THEME M { MOTIF F#4 R; RHYTHM 1/8t3:2 1/4. } COMPOSITION \"a \\\"q\\\" b\"";
    auto h = mgl::highlightLine(line);
    auto kindAt = [&](std::size_t pos) -> int {
        for (const auto& s : h.spans) if (pos >= s.start && pos < s.start + s.length) return static_cast<int>(s.kind);
        return -1;
    };
    QCOMPARE(kindAt(line.find("F#4")), static_cast<int>(HK::Symbol));
    QCOMPARE(kindAt(line.find("1/8t3:2") + 6), static_cast<int>(HK::Number));
    QCOMPARE(kindAt(line.find("1/4.") + 3), static_cast<int>(HK::Number));
    const auto q = line.find('"');
    QCOMPARE(kindAt(q), static_cast<int>(HK::String));
    QCOMPARE(kindAt(line.size() - 1), static_cast<int>(HK::String));  // escaped quotes stay inside the string span
    QCOMPARE(h.spans.back().start + h.spans.back().length, line.size());
}

void TestMglEditorSupport::blockCommentSpansLines() {
    auto a = mgl::highlightLine("A /* x");
    QCOMPARE(a.spans.size(), std::size_t(2));
    QVERIFY((a.spans[1] == mgl::HighlightSpan{2, 4, HK::Comment}));
    QVERIFY(a.endsInBlockComment);
    auto mid = mgl::highlightLine("still inside", true);
    QCOMPARE(mid.spans.size(), std::size_t(1));
    QVERIFY((mid.spans[0] == mgl::HighlightSpan{0, 12, HK::Comment}));
    QVERIFY(mid.endsInBlockComment);
    auto b = mgl::highlightLine("y */ B", true);
    QCOMPARE(b.spans.size(), std::size_t(2));
    QVERIFY((b.spans[0] == mgl::HighlightSpan{0, 4, HK::Comment}));
    QVERIFY((b.spans[1] == mgl::HighlightSpan{5, 1, HK::Identifier}));
    QVERIFY(!b.endsInBlockComment);
}

void TestMglEditorSupport::highlightNeverFailsOnBadInput() {
    for (const std::string& line : {std::string("$$$ TRACK"), std::string("\"unterminated"), std::string("12abc TEMPO"), std::string("\xff\xfe KEY"),
                                   std::string(5000, 'A'), std::string()}) {
        auto h = mgl::highlightLine(line);
        std::size_t end = 0;
        for (const auto& s : h.spans) {
            QVERIFY(s.start >= end);
            QVERIFY(s.start + s.length <= line.size());
            end = s.start + s.length;
        }
    }
    auto h = mgl::highlightLine("$$$ TRACK");
    QVERIFY(!h.spans.empty());
    QCOMPARE(h.spans.back().kind, HK::Keyword);
}

void TestMglEditorSupport::completesKeywords() {
    auto r = at("MGL 1\nTR");
    QCOMPARE(QString::fromStdString(r.context), QString("keyword"));
    auto t = texts(r);
    QVERIFY(contains(t, "TRACK"));
    QVERIFY(contains(t, "TRANSFORM"));
    for (const auto& s : t) QVERIFY(s.rfind("TR", 0) == 0);
    QCOMPARE(r.replaceFrom, std::size_t(6));
    QCOMPARE(r.replaceTo, std::size_t(8));
    QVERIFY(contains(texts(at("MGL 1\ntra")), "TRACK"));  // case-insensitive prefix
    QVERIFY(std::is_sorted(t.begin(), t.end()));
}

void TestMglEditorSupport::completesEnginesRolesInstruments() {
    auto e = at("MGL 1\nTRACK L { ENGINE bass_o");
    QCOMPARE(QString::fromStdString(e.context), QString("engine"));
    QVERIFY(contains(texts(e), "bass_octave"));
    for (const auto& i : e.items) QCOMPARE(i.kind, mgl::CompletionKind::Engine);
    QCOMPARE(e.prefix, std::string("bass_o"));
    auto r = at("MGL 1\nTRACK L { ROLE ba");
    QCOMPARE(QString::fromStdString(r.context), QString("role"));
    QCOMPARE(texts(r), std::vector<std::string>{"bass"});
    auto in = at("MGL 1\nTRACK L { INSTRUMENT electric_b");
    QCOMPARE(QString::fromStdString(in.context), QString("instrument"));
    QVERIFY(contains(texts(in), "electric_bass"));
    QVERIFY(at("MGL 1\nTRACK L { ENGINE ").items.size() <= mgl::kMaxCompletionItems);
}

void TestMglEditorSupport::completesDeclaredNames() {
    const std::string base = kNames;
    auto s = at(base + "TRACK L { SECTIONS INTRO, V");
    QCOMPARE(QString::fromStdString(s.context), QString("section"));
    QCOMPARE(texts(s), std::vector<std::string>{"VERSE"});
    QCOMPARE(texts(at(base + "TRACK L { SECTIONS ")), (std::vector<std::string>{"INTRO", "VERSE"}));
    QCOMPARE(texts(at(base + "TRACK L { IN I")), std::vector<std::string>{"INTRO"});
    auto th = at(base + "THEME B FROM M");
    QCOMPARE(QString::fromStdString(th.context), QString("theme"));
    QCOMPARE(texts(th), std::vector<std::string>{"MAIN"});
    QCOMPARE(texts(at(base + "TRACK L { THEME ")), (std::vector<std::string>{"CALL", "MAIN"}));  // MG-164: phrases too
    auto hm = at(base + "TRACK L { FOLLOW HARMONY ");
    QCOMPARE(QString::fromStdString(hm.context), QString("harmony"));
    QCOMPARE(texts(hm), (std::vector<std::string>{"main", "verse_h"}));
    QCOMPARE(texts(at(base + "SECTION C 4 BARS { HARMONY v")), std::vector<std::string>{"verse_h"});
    auto tr = at(base + "TRACK L { FOLLOW TRACK B");
    QCOMPARE(QString::fromStdString(tr.context), QString("track"));
    QCOMPARE(texts(tr), std::vector<std::string>{"BASS"});
    QCOMPARE(texts(at(base + "PATCH TRACK B")), std::vector<std::string>{"BASS"});
    auto ph = at(base + "PHRASE ANSWER { MAIN; C");
    QCOMPARE(QString::fromStdString(ph.context), QString("phrase_item"));
    QCOMPARE(texts(ph), std::vector<std::string>{"CALL"});
    // names declared after the caret count too (whole text is scanned)
    const std::string later = "MGL 1\nTRACK L { SECTIONS O";
    auto lr = mgl::completeAt(later + "\nSECTION OUTRO 2 BARS\n", later.size());
    QCOMPARE(texts(lr), std::vector<std::string>{"OUTRO"});
}

void TestMglEditorSupport::noCompletionInDeclarationsStringsComments() {
    for (const std::string& t : {std::string("MGL 1\nTRACK Ne"), std::string("MGL 1\nSECTION X"), std::string("MGL 1\nCOMPOSITION \"TR"),
                                std::string("MGL 1\n// TR"), std::string("MGL 1\n/* TR")}) {
        auto r = at(t);
        QCOMPARE(QString::fromStdString(r.context), QString("none"));
        QVERIFY(r.items.empty());
    }
    auto clamp = mgl::completeAt("MGL 1\nTR", 9999);
    QCOMPARE(clamp.replaceTo, std::size_t(8));
}

void TestMglEditorSupport::checkPlanMatchesCliPipeline() {
    const std::string bad = "MGL 1\nSECTION S 2 BARS\nTRACK A { ENGINE nope }\n";
    auto c = mgl::checkPlan(bad);
    QVERIFY(c.document.has_value());
    QVERIFY(!c.ok());
    auto parsed = mgl::parseText(bad);
    auto pv = mgl::previewCompile(*parsed.document);
    QCOMPARE(c.diagnostics.size(), parsed.diagnostics.size() + pv.diagnostics.size());
    for (std::size_t i = 0; i < pv.diagnostics.size(); ++i) {
        const auto& a = c.diagnostics[parsed.diagnostics.size() + i];
        QCOMPARE(QString::fromStdString(a.code), QString::fromStdString(pv.diagnostics[i].code));
        QCOMPARE(a.location.line, pv.diagnostics[i].location.line);
        QCOMPARE(a.location.column, pv.diagnostics[i].location.column);
    }
    QVERIFY(mgl::countCode(c.diagnostics, "mgl.sem.unknown_engine") >= 1);
    auto good = mgl::checkPlan("MGL 1\nSECTION S 2 BARS\nTRACK A { ENGINE bass_octave }\n");
    QVERIFY(good.ok());
    QVERIFY(good.preview.has_value() && good.preview->estimate.bars == 2);
}

void TestMglEditorSupport::checkPlanJsonAndInvalid() {
    auto j = mgl::checkPlan("{\"mgl_version\":1,\"sections\":[{\"name\":\"S\",\"bars\":2}]}");
    QVERIFY(j.ok());
    auto syntax = mgl::checkPlan("MGL 1\nTRACK {\n");
    QVERIFY(!syntax.document.has_value());
    QVERIFY(!syntax.preview.has_value());
    QVERIFY(!syntax.diagnostics.empty());
    QVERIFY(syntax.diagnostics.front().code.rfind("mgl.parse.", 0) == 0);
    QCOMPARE(syntax.diagnostics.front().location.line, 2);
    auto empty = mgl::checkPlan("");
    QVERIFY(!empty.ok());
    auto badJson = mgl::checkPlan("{ not json");
    QVERIFY(!badJson.ok());
    QCOMPARE(QString::fromStdString(badJson.diagnostics.front().code), QString("mgl.schema.json_parse"));
    auto huge = mgl::checkPlan(std::string((1u << 20) + 10, ' ') + "MGL 1\n");
    QVERIFY(!huge.ok());
}

void TestMglEditorSupport::detectsLocks() {
    Composition c;
    QVERIFY(!mgl::compositionHasLocks(c));
    c.tracks.push_back(Track{});
    QVERIFY(!mgl::compositionHasLocks(c));
    c.tracks[0].locked = true;
    QVERIFY(mgl::compositionHasLocks(c));
    c.tracks[0].locked = false;
    c.tracks[0].notes.push_back(Note{});
    c.tracks[0].notes[0].locked = true;
    QVERIFY(mgl::compositionHasLocks(c));
    c.tracks[0].notes[0].locked = false;
    c.chords.push_back(ChordEvent{});
    c.chords[0].locked = true;
    QVERIFY(mgl::compositionHasLocks(c));
    c.chords[0].locked = false;
    c.sections.push_back(Section{});
    c.sections[0].locked = true;
    QVERIFY(mgl::compositionHasLocks(c));
    c.sections[0].locked = false;
    QVERIFY(!mgl::compositionHasLocks(c));
    // MG-3933: a region lock counts, and so does a record of region locks that cannot be read
    RegionLock region;
    region.id = "rl1";
    region.end = 1920;
    region.reason = "approved riff";
    QVERIFY(setRegionLocks(c, {region}).ok());
    QVERIFY(mgl::compositionHasLocks(c));
    QVERIFY(setRegionLocks(c, {}).ok());
    QVERIFY(!mgl::compositionHasLocks(c));
    c.metadata[kRegionLocksKey] = "not a list";
    QVERIFY(mgl::compositionHasLocks(c));
}

MG_QTEST_APPLESS_MAIN(test_mgl_editor_support, TestMglEditorSupport)
#include "test_mgl_editor_support.moc"
