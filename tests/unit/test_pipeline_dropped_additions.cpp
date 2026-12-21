// MG-2543: the pipeline apply report names every dropped addition outside the applied region (layer, bar.beat.tick,
// pitch, side), states layer and written lengths and the region, and warns when nothing of a layer was written. What is
// written stays exactly the MG-254 region rule (onset in [start, end), durations clipped at the end).
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/pipeline.h"

using namespace mg;
using namespace mg::gen;

namespace {
constexpr Tick kBar = 1920;  // 4/4 at 480 ppq

Composition song() {
    Composition c;
    c.title = "Dropped";
    c.timeMap = TimeMap(480);
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, 4, 4);
    return c;
}

// A layer of 8 quarter notes in bars 1-2 (C4..) and their sequence repetition two bars later, 2 semitones up: what a
// sequence{interval 2, repetitions 1} stage over a 2-bar region makes (copies shifted by one region span).
PipelineLayer sequenceLayer() {
    PipelineLayer l;
    l.id = "seq";
    l.role = TrackRole::Lead;
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 8; ++i) l.notes.push_back({0, k * 2 * kBar + Tick(i) * 480, 480, 60 + i + 2 * k, 90});
    return l;
}

Pipeline regionPipeline(int startBar, int bars, const std::string& layer = "seq") {
    Pipeline p;
    p.startBar = startBar;
    p.bars = bars;
    p.outputs.push_back({layer, TrackRole::Lead, 0});
    return p;
}

PipelineResult resultOf(PipelineLayer l) {
    PipelineResult r;
    r.layers.push_back(std::move(l));
    return r;
}
}  // namespace

class TestPipelineDroppedAdditions : public QObject {
    Q_OBJECT
private slots:
    void sequenceAdditionsNamed();
    void beforeRegionClippingAndWarning();
    void droppedListIsCapped();
    void writtenSongUnchanged();
    void realSequenceStage();
};

void TestPipelineDroppedAdditions::sequenceAdditionsNamed() {
    Composition c = song();
    auto rep = applyPipeline(c, regionPipeline(0, 2), resultOf(sequenceLayer()));
    QVERIFY(rep.ok());
    const auto& o = rep.value().outputs.at(0);
    QCOMPARE(o.added, std::size_t(8));
    QCOMPARE(o.dropped, std::size_t(8));
    QCOMPARE(o.layerNotes, std::size_t(16));
    QCOMPARE(o.droppedNotes.size(), std::size_t(8));
    for (std::size_t i = 0; i < 8; ++i) {
        QVERIFY(o.droppedNotes[i].after);
        QCOMPARE(o.droppedNotes[i].start, 2 * kBar + Tick(i) * 480);
        QCOMPARE(o.droppedNotes[i].pitch, int(62 + i));
    }
    QCOMPARE(o.layerEnd, 4 * kBar);
    QCOMPARE(o.writtenEnd, 2 * kBar);
    QCOMPARE(o.regionStart, Tick(0));
    QCOMPARE(o.regionEnd, 2 * kBar);
    const std::string text = applyReportText(o, c.timeMap);
    QVERIFY2(text.rfind("lengths seq: layer 16 notes to 5.1.0, written 8 notes to 3.1.0, region 1-2\n", 0) == 0, text.c_str());
    QVERIFY2(text.find("dropped-addition seq at 3.1.0 pitch D4 (62) after the applied region\n") != std::string::npos, text.c_str());
    QVERIFY2(text.find("dropped-addition seq at 4.4.0 pitch A4 (69) after the applied region\n") != std::string::npos, text.c_str());
    std::size_t lines = 0;
    for (std::size_t at = text.find("dropped-addition"); at != std::string::npos; at = text.find("dropped-addition", at + 1)) ++lines;
    QCOMPARE(lines, std::size_t(8));
    QVERIFY(text.find("warning:") == std::string::npos);  // some notes were written
}

void TestPipelineDroppedAdditions::beforeRegionClippingAndWarning() {
    // Region bars 3-4: the first 8 notes fall before it, the repetitions are written; one long note is clipped.
    PipelineLayer l = sequenceLayer();
    l.notes.back().duration = 2 * kBar;  // runs from bar 4 beat 4 past the region end
    Composition c = song();
    auto rep = applyPipeline(c, regionPipeline(2, 2), resultOf(l));
    QVERIFY(rep.ok());
    const auto& o = rep.value().outputs.at(0);
    QCOMPARE(o.dropped, std::size_t(8));
    QCOMPARE(o.clipped, std::size_t(1));
    for (const auto& d : o.droppedNotes) QVERIFY(!d.after);
    QCOMPARE(o.writtenEnd, 4 * kBar);
    QVERIFY(o.layerEnd > o.writtenEnd);
    const std::string text = applyReportText(o, c.timeMap);
    QVERIFY2(text.find("dropped-addition seq at 1.1.0 pitch C4 (60) before the applied region\n") != std::string::npos, text.c_str());
    QVERIFY2(text.find("region 3-4\n") != std::string::npos, text.c_str());

    // Region bars 9-10: nothing of the layer falls in it.
    Composition c2 = song();
    auto none = applyPipeline(c2, regionPipeline(8, 2), resultOf(sequenceLayer()));
    QVERIFY(none.ok());
    const std::string t2 = applyReportText(none.value().outputs.at(0), c2.timeMap);
    QVERIFY2(t2.find("written 0 notes to empty") != std::string::npos, t2.c_str());
    QVERIFY2(t2.find("warning: output seq: none of its 16 notes falls in the applied region (bars 9-10); nothing was written\n") != std::string::npos,
             t2.c_str());

    // An empty layer: no warning, "empty" lengths.
    PipelineLayer empty;
    empty.id = "seq";
    Composition c3 = song();
    auto e = applyPipeline(c3, regionPipeline(0, 2), resultOf(empty));
    QVERIFY(e.ok());
    const std::string t3 = applyReportText(e.value().outputs.at(0), c3.timeMap);
    QCOMPARE(t3, std::string("lengths seq: layer 0 notes to empty, written 0 notes to empty, region 1-2\n"));
}

void TestPipelineDroppedAdditions::droppedListIsCapped() {
    PipelineLayer l;
    l.id = "seq";
    for (int i = 0; i < 40; ++i) l.notes.push_back({0, 4 * kBar + Tick(i) * 120, 120, 60, 80});
    Composition c = song();
    auto rep = applyPipeline(c, regionPipeline(0, 2), resultOf(l));
    QVERIFY(rep.ok());
    const auto& o = rep.value().outputs.at(0);
    QCOMPARE(o.droppedNotes.size(), std::size_t(40));
    const std::string text = applyReportText(o, c.timeMap);
    std::size_t lines = 0;
    for (std::size_t at = text.find(" pitch "); at != std::string::npos; at = text.find(" pitch ", at + 1)) ++lines;
    QCOMPARE(lines, kApplyReportMaxDroppedLines);
    QVERIFY2(text.find("dropped-addition seq ... and 8 more\n") != std::string::npos, text.c_str());
    QVERIFY(text.find("warning: output seq") != std::string::npos);
}

void TestPipelineDroppedAdditions::writtenSongUnchanged() {
    // The written notes are exactly the region rule's: onsets in [S, E), durations clipped at E.
    PipelineLayer l = sequenceLayer();
    l.notes[7].duration = 3 * kBar;
    Composition c = song();
    auto rep = applyPipeline(c, regionPipeline(0, 2), resultOf(l));
    QVERIFY(rep.ok());
    std::vector<std::pair<Tick, Tick>> want;
    for (const auto& n : l.notes)
        if (n.start >= 0 && n.start < 2 * kBar) want.emplace_back(n.start, std::min(n.end(), 2 * kBar) - n.start);
    const Track* t = c.findTrack(rep.value().outputs.at(0).track);
    QVERIFY(t);
    QCOMPARE(t->notes.size(), want.size());
    for (std::size_t i = 0; i < want.size(); ++i) {
        QCOMPARE(t->notes[i].start, want[i].first);
        QCOMPARE(t->notes[i].duration, want[i].second);
    }
    const auto& o = rep.value().outputs.at(0);
    QCOMPARE(o.added + o.dropped, o.layerNotes);
    QVERIFY(o.writtenEnd <= o.regionEnd);
}

void TestPipelineDroppedAdditions::realSequenceStage() {
    // A real stage: generate over 2 bars, then sequence it once; every repetition lands after the region.
    auto p = parsePipelineText(R"({"schema":"midigenesis.pipeline","version":1,"seed":3,"startBar":0,"bars":2,
        "stages":[{"id":"a","op":"generate","strategy":"contour_arch","role":"lead"},
                  {"id":"b","op":"transform","input":"a","transforms":[{"name":"sequence","interval":2,"repetitions":1}]}],
        "outputs":[{"layer":"b","role":"lead"}]})");
    QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
    Composition c = song();
    auto res = runPipeline(p.value(), contextFromComposition(c, 0));
    QVERIFY2(res.ok(), res.ok() ? "" : res.error().message.c_str());
    auto rep = applyPipeline(c, p.value(), res.value());
    QVERIFY(rep.ok());
    const auto& o = rep.value().outputs.at(0);
    QVERIFY(o.layerNotes > 0);
    QCOMPARE(o.dropped, o.droppedNotes.size());
    QVERIFY(o.dropped > 0);
    for (const auto& d : o.droppedNotes) QVERIFY(d.after && d.start >= o.regionEnd);
    QVERIFY(applyReportText(o, c.timeMap).find("after the applied region") != std::string::npos);
}

MG_QTEST_MAIN(test_pipeline_dropped_additions, TestPipelineDroppedAdditions)
#include "test_pipeline_dropped_additions.moc"
