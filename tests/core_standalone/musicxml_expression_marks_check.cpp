// MG-3917 (part b of MG-2118, CAP-0501 AC-2): the MusicXML export writes a part's swells, pedalling and tempo runs as marks.
// Hairpins come from runs of controller 11 or 7 (one direction, change >= 16, at least one beat). Pedal marks come from
// controller 64 on parts that are not percussion parts. "rit." / "accel." mark two or more slower (faster) tempo changes in
// the first part. The controllers drop item counts only what is still not written. A song without such events keeps its
// score bytes. Qt-free; links only mg_core. Planted fault `marks-missing`: the fixture's score with its hairpins removed must
// be refused.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/package.h"

namespace {
using namespace mg;

ControlEvent cc(Tick tick, int number, int value) { return {tick, ControlType::ControlChange, number, value}; }

// Four bars of 4/4 quarter notes on a lead and a drum part.
// Lead: CC 11 rising 40 -> 100 over two beats (one crescendo); sustain pressed at bars 2 and 3 and released just before each
// next bar (inside a note); one pitch bend (not written). Drums: sustain (never a pedal mark). Tempo 120, 110 at bar 3, 100 at
// bar 4: two slower changes, one "rit." at bar 3.
Composition fixture() {
    Composition c;
    c.title = "Expression marks";
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, 4, 4);
    Track lead;
    lead.id = c.allocateId();
    lead.role = TrackRole::Lead;
    lead.name = "Lead";
    Track drums;
    drums.id = c.allocateId();
    drums.role = TrackRole::Drums;
    drums.name = "Drums";
    drums.channel = 9;
    for (int q = 0; q < 16; ++q) {
        lead.notes.push_back({c.allocateId(), q * 480, 480, 60 + q % 5, 90});
        drums.notes.push_back({c.allocateId(), q * 480, 240, 36, 100});
    }
    lead.controls = {cc(0, 11, 40), cc(240, 11, 60), cc(480, 11, 80), cc(960, 11, 100),
                     cc(1920, 64, 127), cc(3780, 64, 0), cc(3840, 64, 127), cc(5700, 64, 0),
                     {480, ControlType::PitchBend, 0, 1000}};
    drums.controls = {cc(0, 64, 127), cc(960, 64, 0)};
    c.tracks = {lead, drums};
    c.timeMap.setTempo(3840, 110);
    c.timeMap.setTempo(5760, 100);
    return c;
}

std::size_t count(const std::string& text, const std::string& what) {
    std::size_t n = 0;
    for (std::size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + what.size())) ++n;
    return n;
}

const exporter::ExportDrop* controllersItem(const exporter::MusicXmlReport& r, const std::string& track) {
    for (const auto& d : r.drops)
        if (d.kind == "controllers" && d.trackName == track) return &d;
    return nullptr;
}

// What the score of the fixture must hold; empty when it does.
std::string problems(const std::string& xml) {
    std::string p;
    const auto need = [&](const std::string& what, std::size_t n) {
        if (count(xml, what) != n) p += "'" + what + "' " + std::to_string(count(xml, what)) + " times, not " + std::to_string(n) + "; ";
    };
    need("<wedge type=\"crescendo\"/>", 1);
    need("<wedge type=\"diminuendo\"/>", 0);
    need("<wedge type=\"stop\"/>", 1);
    need("<pedal type=\"start\" line=\"yes\"/>", 2);
    need("<pedal type=\"stop\" line=\"yes\"/>", 2);
    need("<words>rit.</words>", 1);
    need("<words>accel.</words>", 0);
    // The releases at 3780 and 5700 sit inside the notes at 3360 and 5280: placed by an offset, as tempo marks are.
    need("<pedal type=\"stop\" line=\"yes\"/></direction-type><offset sound=\"yes\">420</offset>", 2);
    if (!exporter::checkMusicXmlStructure(xml).empty()) p += "structure check fails; ";
    const auto back = exporter::readMusicXml(xml);
    if (!back.ok()) p += "score cannot be read back; ";
    for (const auto& f : exporter::scoreNotation(xml)) p += "notation: " + f.text() + "; ";
    return p;
}

std::string strip(std::string xml, const std::string& what) {
    for (std::size_t at = xml.find(what); at != std::string::npos; at = xml.find(what)) {
        const std::size_t from = xml.rfind("<direction ", at), to = xml.find("</direction>", at);
        xml.erase(from, to + 12 - from);
    }
    return xml;
}

std::string scoreOf(const Composition& c) {
    auto r = exporter::toMusicXml(c);
    return r.ok() ? r->xml : std::string();
}
}  // namespace

MG_TEST_MAIN(musicxml_expression_marks_check) {
    const Composition c = fixture();
    auto r = exporter::toMusicXml(c);
    if (!r.ok()) { std::fprintf(stderr, "export failed\n"); return 1; }
    const std::string p = problems(r->xml);
    if (!p.empty()) { std::fprintf(stderr, "musicxml_expression_marks_check: %s\n", p.c_str()); return 1; }

    // The controllers item counts what is still not written: the lead's pitch bend; all of the drums' sustain.
    const auto* lead = controllersItem(r.value(), "Lead");
    const auto* drums = controllersItem(r.value(), "Drums");
    if (!lead || lead->detail != "1 of 9 controller events not written") { std::fprintf(stderr, "lead controllers item: %s\n", lead ? lead->detail.c_str() : "missing"); return 1; }
    if (!drums || drums->detail != "2 controller events not written") { std::fprintf(stderr, "drums controllers item: %s\n", drums ? drums->detail.c_str() : "missing"); return 1; }

    // Every controller event written: no item.
    Composition all = c;
    all.tracks[0].controls.pop_back();
    all.tracks[1].controls.clear();
    auto allR = exporter::toMusicXml(all);
    if (!allR.ok() || controllersItem(allR.value(), "Lead") || controllersItem(allR.value(), "Drums")) { std::fprintf(stderr, "a part whose events are all marks still has a controllers item\n"); return 1; }

    // A press left down to the end is closed at the end of the part's last note.
    Composition open = c;
    open.tracks[0].controls = {cc(0, 64, 127)};
    const std::string openXml = scoreOf(open);
    if (count(openXml, "<pedal type=\"start\" line=\"yes\"/>") != 1 || count(openXml, "<pedal type=\"stop\" line=\"yes\"/>") != 1) {
        std::fprintf(stderr, "an open press is not closed at the end\n");
        return 1;
    }

    // Rise then fall: two hairpins meeting at the peak; accel. from two faster changes.
    Composition swell = c;
    swell.tracks[0].controls = {cc(0, 7, 40), cc(960, 7, 100), cc(1920, 7, 40)};
    swell.timeMap = TimeMap{480};
    swell.timeMap.setMeter(0, 4, 4);
    swell.timeMap.setTempo(0, 100);
    swell.timeMap.setTempo(1920, 110);
    swell.timeMap.setTempo(3840, 120);
    const std::string swellXml = scoreOf(swell);
    if (count(swellXml, "<wedge type=\"crescendo\"/>") != 1 || count(swellXml, "<wedge type=\"diminuendo\"/>") != 1 ||
        count(swellXml, "<wedge type=\"stop\"/>") != 2 || count(swellXml, "<words>accel.</words>") != 1 ||
        swellXml.find("<wedge type=\"stop\"/>") > swellXml.find("<wedge type=\"diminuendo\"/>")) {
        std::fprintf(stderr, "rise then fall / accel. not written as expected\n");
        return 1;
    }

    // A tempo that falls and then rises: "rit." at the first slower change (bar 1), "accel." at the first faster one (bar 3).
    Composition both = c;
    both.timeMap = TimeMap{480};
    both.timeMap.setMeter(0, 4, 4);
    both.timeMap.setTempo(0, 120);
    both.timeMap.setTempo(960, 110);
    both.timeMap.setTempo(1920, 100);
    both.timeMap.setTempo(3840, 110);
    both.timeMap.setTempo(5760, 120);
    const std::string bothXml = scoreOf(both);
    const auto in = [&bothXml](const char* what) { return bothXml.find(what); };
    if (count(bothXml, "<words>rit.</words>") != 1 || count(bothXml, "<words>accel.</words>") != 1 ||
        !(in("<measure number=\"1\"") < in("<words>rit.</words>") && in("<words>rit.</words>") < in("<measure number=\"2\"") &&
          in("<measure number=\"3\"") < in("<words>accel.</words>") && in("<words>accel.</words>") < in("<measure number=\"4\""))) {
        std::fprintf(stderr, "a tempo that falls and then rises has no rit. in bar 1 and accel. in bar 3\n");
        return 1;
    }

    // The edge cases of the spec, on the lead alone.
    const auto leadScore = [&c](std::vector<ControlEvent> controls) {
        Composition one = c;
        one.tracks[0].controls = std::move(controls);
        one.tracks[1].controls.clear();
        return exporter::toMusicXml(one);
    };
    const std::string pedalStart = "<pedal type=\"start\" line=\"yes\"/>", pedalStop = "<pedal type=\"stop\" line=\"yes\"/>";
    // A press while the pedal is down gives no second start; its event counts as written.
    auto edge = leadScore({cc(0, 64, 127), cc(480, 64, 100), cc(960, 64, 0)});
    if (!edge.ok() || count(edge->xml, pedalStart) != 1 || count(edge->xml, pedalStop) != 1 || controllersItem(edge.value(), "Lead")) {
        std::fprintf(stderr, "a press while the pedal is down is not left out as expected\n");
        return 1;
    }
    // A release and a press at one tick: the stop comes before the second start.
    edge = leadScore({cc(0, 64, 127), cc(1920, 64, 0), cc(1920, 64, 127), cc(3840, 64, 0)});
    if (!edge.ok() || count(edge->xml, pedalStart) != 2 || count(edge->xml, pedalStop) != 2 || edge->xml.find(pedalStop) > edge->xml.rfind(pedalStart)) {
        std::fprintf(stderr, "a release and a press at one tick are not written as stop, then start\n");
        return 1;
    }
    // Controllers 7 and 11 over the same beats give a hairpin each.
    edge = leadScore({cc(0, 7, 40), cc(0, 11, 40), cc(960, 7, 100), cc(960, 11, 100)});
    if (!edge.ok() || count(edge->xml, "<wedge type=\"crescendo\"/>") != 2 || count(edge->xml, "<wedge type=\"stop\"/>") != 2) {
        std::fprintf(stderr, "controllers 7 and 11 over the same beats do not give two hairpins\n");
        return 1;
    }
    // An event at the end of the score is no mark and stays counted.
    edge = leadScore({cc(0, 11, 40), cc(7680, 11, 100)});
    const auto* late = edge.ok() ? controllersItem(edge.value(), "Lead") : nullptr;
    if (!late || late->detail != "2 controller events not written" || count(edge->xml, "<wedge ") != 0) {
        std::fprintf(stderr, "an event at the end of the score: %s\n", late ? late->detail.c_str() : "no controllers item");
        return 1;
    }
    // A run over a bar line: it starts in bar 2 and stops in bar 3.
    edge = leadScore({cc(2880, 11, 40), cc(4800, 11, 100)});
    const auto at = [&edge](const char* what) { return edge->xml.find(what); };
    if (!edge.ok() || count(edge->xml, "<wedge type=\"crescendo\"/>") != 1 || count(edge->xml, "<wedge type=\"stop\"/>") != 1 ||
        !(at("<measure number=\"2\"") < at("<wedge type=\"crescendo\"/>") && at("<wedge type=\"crescendo\"/>") < at("<measure number=\"3\"") &&
          at("<measure number=\"3\"") < at("<wedge type=\"stop\"/>") && at("<wedge type=\"stop\"/>") < at("<measure number=\"4\""))) {
        std::fprintf(stderr, "a run over a bar line does not start in its first bar and stop in its last\n");
        return 1;
    }

    // Unchanged bytes: runs below the thresholds and drum sustain write no mark, so the score equals the one of the same song
    // without any controller event; one slower change alone writes no word.
    Composition quiet = c;
    quiet.tracks[0].controls = {cc(0, 11, 60), cc(960, 11, 70), cc(1920, 11, 65), cc(2160, 11, 90)};  // runs of 10 and 5; then 25 in half a beat
    quiet.timeMap = TimeMap{480};
    quiet.timeMap.setMeter(0, 4, 4);
    quiet.timeMap.setTempo(0, 120);
    quiet.timeMap.setTempo(3840, 110);
    Composition bare = quiet;
    for (auto& t : bare.tracks) t.controls.clear();
    const std::string quietXml = scoreOf(quiet);
    if (quietXml.empty() || quietXml != scoreOf(bare) || quietXml.find("<words>rit.") != std::string::npos) {
        std::fprintf(stderr, "a song without marks does not keep its score bytes\n");
        return 1;
    }

    // Planted fault marks-missing: the fixture's score without its hairpins must be refused.
    if (problems(strip(r->xml, "<wedge ")).empty()) { std::fprintf(stderr, "planted fault marks-missing not caught\n"); return 1; }

    std::printf("musicxml_expression_marks_check: OK\n");
    return 0;
}
