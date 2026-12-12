// MG-1266 Qt-free check: the MusicXML export writes dynamics marks from note velocities (eight levels, one mark at a
// part's first onset and one at every level change, the onset's loudest note decides, playback loudness carried), read
// back from the score text, and the export report's velocities item says the velocities were changed, not dropped.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

Note note(Composition& c, Tick start, Tick dur, int pitch, int velocity) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = static_cast<decltype(n.velocity)>(velocity);
    return n;
}
Composition song(Composition c, std::vector<Note> notes, int bars) {
    c.title = "dynamics";
    c.timeMap.setTempoMicros(0, 500000);
    c.key = {0, "major"};
    c.sections = {{"a", "a", 0, bars, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "piano";
    t.role = TrackRole::Piano;
    t.channel = 0;
    t.notes = std::move(notes);
    c.tracks.push_back(t);
    return c;
}
// Dynamics marks read back from the score: level, playback value and the measure they sit in.
struct Mark {
    std::string level;
    int sound = 0, measure = 0;
    bool beforeNote = false;  // the next element after the mark is a note (not a rest)
};
std::vector<Mark> marks(const std::string& xml) {
    std::vector<Mark> out;
    int measure = 0;
    for (std::size_t p = 0; p < xml.size();) {
        const std::size_t m = xml.find("<measure number=\"", p), d = xml.find("<dynamics>", p);
        if (d == std::string::npos) break;
        if (m != std::string::npos && m < d) { measure = std::stoi(xml.substr(m + 17)); p = m + 1; continue; }
        Mark k;
        k.measure = measure;
        const std::size_t l = d + 11;
        k.level = xml.substr(l, xml.find("/>", l) - l);
        const std::size_t s = xml.find("<sound dynamics=\"", d) + 17;
        k.sound = std::stoi(xml.substr(s));
        const std::size_t after = xml.find("</direction>", d) + 12;
        const std::size_t next = xml.find("<note>", after);
        k.beforeNote = next != std::string::npos && xml.compare(next, 12, "<note><pitch") == 0 && xml.find_first_not_of("\n", after) == next;
        out.push_back(k);
        p = after;
    }
    return out;
}
exporter::MusicXmlReport exportScore(const Composition& c, const std::string& name) {
    auto r = exporter::toMusicXml(c);
    check(r.ok(), name + ": export succeeds");
    if (!r.ok()) return {};
    for (const auto& p : exporter::checkMusicXmlStructure(r.value().xml)) check(false, name + ": structure: " + p);
    return r.value();
}
}  // namespace

MG_TEST_MAIN(musicxml_dynamics_check) {
    // ---- AS1: ramp pp p mp mf f ff, one level per bar (each bar: two notes of that level) ----
    {
        Composition c;
        const int vel[6] = {30, 50, 64, 80, 96, 112};
        std::vector<Note> ns;
        for (int b = 0; b < 6; ++b) {
            ns.push_back(note(c, b * 1920 + 480, 480, 60, vel[b]));  // a rest first: the mark sits at the first note
            ns.push_back(note(c, b * 1920 + 960, 960, 62, vel[b]));
        }
        const auto r = exportScore(song(c, ns, 6), "ramp");
        const auto m = marks(r.xml);
        const std::vector<std::string> want = {"pp", "p", "mp", "mf", "f", "ff"};
        check(m.size() == 6, "ramp: exactly 6 marks");
        for (std::size_t i = 0; i < m.size() && i < 6; ++i) {
            check(m[i].level == want[i], "ramp: mark " + std::to_string(i + 1) + " is " + want[i]);
            check(m[i].measure == static_cast<int>(i) + 1, "ramp: mark " + std::to_string(i + 1) + " in its bar");
            check(m[i].beforeNote, "ramp: mark " + std::to_string(i + 1) + " placed at the first note of the level");
            check(m[i].sound == static_cast<int>(std::lround(100.0 * vel[i] / 90.0)), "ramp: mark " + std::to_string(i + 1) + " carries the playback loudness");
        }
        check(r.xml.find("<direction placement=\"below\"><direction-type><dynamics><pp/></dynamics></direction-type><sound dynamics=\"33\"/></direction>") != std::string::npos,
              "ramp: mark written below the staff with its sound value");
    }
    // ---- AS2: flat velocities give exactly one mark at the first note ----
    {
        Composition c;
        std::vector<Note> ns;
        for (int i = 0; i < 8; ++i) ns.push_back(note(c, i * 480, 480, 60 + i % 3, 80));
        const auto m = marks(exportScore(song(c, ns, 2), "flat").xml);
        check(m.size() == 1 && m[0].level == "mf" && m[0].measure == 1 && m[0].beforeNote, "flat: one mf mark at the first note");
    }
    // ---- AS3: the loudest note of an onset decides its level; a return to a level is marked again ----
    {
        Composition c;
        std::vector<Note> ns = {note(c, 0, 480, 60, 40), note(c, 0, 480, 64, 100),  // p and f together: f
                                note(c, 480, 480, 60, 50),                          // p
                                note(c, 960, 480, 60, 95)};                         // f again
        const auto m = marks(exportScore(song(c, ns, 1), "loudest").xml);
        check(m.size() == 3, "loudest: three marks");
        if (m.size() == 3) check(m[0].level == "f" && m[1].level == "p" && m[2].level == "f", "loudest: f, p, f again");
    }
    // ---- Edge: a note tied across the bar line gets no new mark; extra voices carry none ----
    {
        Composition c;
        std::vector<Note> ns = {note(c, 960, 1920, 60, 30), note(c, 960, 480, 64, 30), note(c, 2880, 480, 62, 30)};
        const auto r = exportScore(song(c, ns, 2), "tie");
        check(marks(r.xml).size() == 1, "tie: one mark for the tied note, its further voice and the later same-level note");
    }
    // ---- AS4: the velocities item is changed, with the mark count ----
    {
        Composition c;
        std::vector<Note> ns = {note(c, 0, 480, 60, 30), note(c, 480, 480, 60, 100)};
        const auto r = exportScore(song(c, ns, 1), "report");
        const auto it = std::find_if(r.drops.begin(), r.drops.end(), [](const exporter::ExportDrop& d) { return d.kind == "velocities"; });
        check(it != r.drops.end() && it->disposition == "changed" && it->track == 0, "report: velocities item changed for the part");
        if (it != r.drops.end()) check(it->detail == "velocities of 2 notes written as 2 dynamics marks", "report: detail names notes and marks: " + it->detail);
        check(std::none_of(r.drops.begin(), r.drops.end(), [](const exporter::ExportDrop& d) { return d.kind == "velocities" && d.disposition == "dropped"; }),
              "report: no velocities dropped");
    }
    if (failures) {
        std::printf("musicxml_dynamics_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("musicxml_dynamics_check: OK\n");
    return 0;
}
