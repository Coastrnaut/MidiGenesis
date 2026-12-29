// MG-1267 / MG-1268 Qt-free check: the MusicXML export keeps each note of an onset at its own length (a further voice
// per length) and keeps doubled pitches (a further voice per copy), reads the notes back from the score text, and the
// export report no longer lists chord_duration or duplicate_pitch items. Songs without such onsets stay in voice 1.
#include "mg_test_main.h"
#include <algorithm>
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

Note note(Composition& c, Tick start, Tick dur, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 80;
    return n;
}

Composition song(const std::vector<std::vector<Note>>& trackNotes, Composition c = {}) {
    c.title = "voices";
    c.timeMap.setTempoMicros(0, 500000);
    c.key = {0, "major"};
    c.sections = {{"a", "a", 0, 2, 0.5, 0.5, false}};
    for (std::size_t i = 0; i < trackNotes.size(); ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = "keys" + std::to_string(i + 1);
        t.role = TrackRole::Piano;
        t.channel = static_cast<int>(i);
        t.notes = trackNotes[i];
        c.tracks.push_back(t);
    }
    return c;
}

// One note read back from the score text.
struct Read {
    int part = 0, measure = 0, voice = 0, duration = 0;
    std::string pitch;  // step + octave, e.g. "C4"; empty for a rest
    bool tieStart = false, tieStop = false;
};
std::string between(const std::string& s, const std::string& a, const std::string& b) {
    auto i = s.find(a);
    if (i == std::string::npos) return {};
    i += a.size();
    auto j = s.find(b, i);
    return j == std::string::npos ? std::string() : s.substr(i, j - i);
}
std::vector<Read> readNotes(const std::string& xml) {
    std::vector<Read> out;
    int part = 0, measure = 0;
    std::size_t p = 0;
    while (true) {
        const std::size_t np = xml.find("<part id=\"", p), nm = xml.find("<measure number=\"", p), nn = xml.find("<note>", p);
        const std::size_t next = std::min({np, nm, nn});
        if (next == std::string::npos) break;
        if (next == np) { ++part; measure = 0; p = np + 1; continue; }
        if (next == nm) { measure = std::stoi(xml.substr(nm + 17)); p = nm + 1; continue; }
        const std::size_t end = xml.find("</note>", nn);
        const std::string blk = xml.substr(nn, end - nn);
        Read r;
        r.part = part;
        r.measure = measure;
        r.voice = std::stoi(between(blk, "<voice>", "</voice>"));
        r.duration = std::stoi(between(blk, "<duration>", "</duration>"));
        if (blk.find("<rest/>") == std::string::npos) r.pitch = between(blk, "<step>", "</step>") + between(blk, "<octave>", "</octave>");
        r.tieStart = blk.find("<tie type=\"start\"/>") != std::string::npos;
        r.tieStop = blk.find("<tie type=\"stop\"/>") != std::string::npos;
        out.push_back(r);
        p = end;
    }
    return out;
}
std::vector<Read> pitched(const std::vector<Read>& v, const std::string& pitch = {}) {
    std::vector<Read> o;
    for (const auto& r : v)
        if (!r.pitch.empty() && (pitch.empty() || r.pitch == pitch)) o.push_back(r);
    return o;
}
int count(const std::string& s, const std::string& what) {
    int n = 0;
    for (std::size_t p = s.find(what); p != std::string::npos; p = s.find(what, p + 1)) ++n;
    return n;
}
bool hasKind(const exporter::MusicXmlReport& r, const std::string& kind) {
    return std::any_of(r.drops.begin(), r.drops.end(), [&](const exporter::ExportDrop& d) { return d.kind == kind; });
}
exporter::MusicXmlReport exportScore(const Composition& c, const std::string& name) {
    auto r = exporter::toMusicXml(c);
    check(r.ok(), name + ": export succeeds");
    if (!r.ok()) return {};
    for (const auto& p : exporter::checkMusicXmlStructure(r.value().xml)) check(false, name + ": structure: " + p);
    return r.value();
}
}  // namespace

MG_TEST_MAIN(musicxml_voices_check) {
    // ---- MG-1267 AS1: half C4 + quarter E4 at bar 1 beat 1 keep their own lengths ----
    {
        Composition c;
        Note a = note(c, 0, 960, 60), b = note(c, 0, 480, 64);
        const auto r = exportScore(song({{a, b}}, c), "half+quarter");
        const auto n = pitched(readNotes(r.xml));
        check(n.size() == 2, "half+quarter: 2 notes read back");
        if (n.size() == 2) {
            check(n[0].pitch == "C4" && n[0].voice == 1 && n[0].duration == 960, "half+quarter: C4 half in voice 1");
            check(n[1].pitch == "E4" && n[1].voice == 2 && n[1].duration == 480, "half+quarter: E4 quarter in voice 2");
        }
        check(count(r.xml, "<backup><duration>1920</duration></backup>") == 1, "half+quarter: one move back to the measure start");
        check(r.xml.find("<forward><duration>1440</duration><voice>2</voice></forward>") != std::string::npos, "half+quarter: voice 2 forward over the rest of the bar");
        check(!hasKind(r, "chord_duration"), "half+quarter: no chord_duration item");
    }
    // ---- MG-1267 AS2: three lengths at one onset give voices 1, 2, 3 ----
    {
        Composition c;
        Note a = note(c, 0, 1920, 60), b = note(c, 0, 960, 64), d = note(c, 0, 480, 67);
        const auto r = exportScore(song({{d, b, a}}, c), "three lengths");
        const auto n = pitched(readNotes(r.xml));
        check(n.size() == 3, "three lengths: 3 notes");
        if (n.size() == 3) {
            check(n[0].pitch == "C4" && n[0].voice == 1 && n[0].duration == 1920, "three lengths: whole C4 voice 1");
            check(n[1].pitch == "E4" && n[1].voice == 2 && n[1].duration == 960, "three lengths: half E4 voice 2");
            check(n[2].pitch == "G4" && n[2].voice == 3 && n[2].duration == 480, "three lengths: quarter G4 voice 3");
        }
        check(count(r.xml, "<backup>") == 2, "three lengths: two backups");
    }
    // ---- MG-1267: a further voice tied across the bar line ----
    {
        Composition c;
        Note a = note(c, 960, 1920, 60), b = note(c, 960, 1440, 64);
        const auto r = exportScore(song({{a, b}}, c), "bar crossing");
        const auto e = pitched(readNotes(r.xml), "E4");
        check(e.size() == 2, "bar crossing: E4 split at the bar line");
        if (e.size() == 2) {
            check(e[0].voice == 2 && e[0].measure == 1 && e[0].duration == 960 && e[0].tieStart, "bar crossing: E4 first half tie start in voice 2");
            check(e[1].voice == 2 && e[1].measure == 2 && e[1].duration == 480 && e[1].tieStop, "bar crossing: E4 rest tie stop in voice 2");
        }
        const auto cc = pitched(readNotes(r.xml), "C4");
        check(cc.size() == 2 && cc[0].voice == 1 && cc[1].voice == 1 && cc[0].duration + cc[1].duration == 1920, "bar crossing: C4 in voice 1, full length");
    }
    // ---- MG-1267 FR-008: each voice carries the articulation of its own first note, once; the tied rest in bar 2 has none ----
    {
        Composition c;
        Note a = note(c, 960, 1920, 60), b = note(c, 960, 1440, 64), d = note(c, 960, 1440, 67);
        a.articulation = Articulation::Tenuto;
        b.articulation = Articulation::Accent;
        d.articulation = Articulation::Staccato;  // the second note of voice 2: its own mark is not written
        const auto r = exportScore(song({{a, b, d}}, c), "articulation");
        std::vector<std::string> blocks;
        for (std::size_t p = r.xml.find("<note>"); p != std::string::npos; p = r.xml.find("<note>", p + 1)) {
            const std::string blk = r.xml.substr(p, r.xml.find("</note>", p) - p);
            if (blk.find("<articulations>") != std::string::npos) blocks.push_back(blk);
        }
        check(blocks.size() == 2, "articulation: one mark for each of the two voices, none on a tied continuation");
        if (blocks.size() == 2) {
            const auto marked = [](const std::string& blk, const std::string& octave4, const std::string& voice, const std::string& mark) {
                return blk.find("<step>" + octave4 + "</step>") != std::string::npos && blk.find("<voice>" + voice + "</voice>") != std::string::npos &&
                       blk.find("<articulations><" + mark + "/></articulations>") != std::string::npos && blk.find("<tie type=\"start\"/>") != std::string::npos &&
                       blk.find("<tie type=\"stop\"/>") == std::string::npos;
            };
            check(marked(blocks[0], "C", "1", "tenuto"), "articulation: voice 1 starts with its tenuto: " + blocks[0]);
            check(marked(blocks[1], "E", "2", "accent"), "articulation: voice 2 starts with the accent of its first note: " + blocks[1]);
        }
    }
    // ---- MG-1267 AS3 / MG-1268 AS4: one length per onset and no doubling stays in voice 1 ----
    {
        Composition c;
        std::vector<Note> ns;
        for (int i = 0; i < 8; ++i) ns.push_back(note(c, i * 480, 480, 60 + (i % 5)));
        ns.push_back(note(c, 0, 480, 67));  // a same-length chord member
        const auto r = exportScore(song({ns}, c), "one length");
        const auto all = readNotes(r.xml);
        check(std::all_of(all.begin(), all.end(), [](const Read& x) { return x.voice == 1; }), "one length: voice 1 only");
        check(r.xml.find("<backup>") == std::string::npos && r.xml.find("<forward>") == std::string::npos, "one length: no backup or forward");
        check(pitched(all).size() == 9, "one length: 9 notes");
    }
    // ---- MG-1268 AS1: two tracks on C4 give two parts with one C4 each ----
    {
        Composition c;
        Note a = note(c, 0, 480, 60), b = note(c, 0, 480, 60);
        const auto r = exportScore(song({{a}, {b}}, c), "two tracks");
        const auto n = pitched(readNotes(r.xml), "C4");
        check(r.parts == 2, "two tracks: two parts");
        check(n.size() == 2 && n[0].part == 1 && n[1].part == 2, "two tracks: one C4 in each part");
        check(!hasKind(r, "duplicate_pitch"), "two tracks: no duplicate_pitch item");
    }
    // ---- MG-1268 AS2 / AS3: C4 twice and three times in one track ----
    for (int copies = 2; copies <= 3; ++copies) {
        Composition c;
        std::vector<Note> ns;
        for (int k = 0; k < copies; ++k) ns.push_back(note(c, 0, 480, 60));
        ns.push_back(note(c, 0, 480, 64));
        const std::string name = "C4 x" + std::to_string(copies);
        const auto r = exportScore(song({ns}, c), name);
        const auto n = pitched(readNotes(r.xml), "C4");
        check(static_cast<int>(n.size()) == copies, name + ": every copy read back");
        for (int k = 0; k < static_cast<int>(n.size()); ++k) check(n[k].voice == k + 1 && n[k].duration == 480, name + ": copy in voice " + std::to_string(k + 1));
        check(pitched(readNotes(r.xml), "E4").size() == 1, name + ": E4 once, in voice 1");
        check(!hasKind(r, "duplicate_pitch"), name + ": no duplicate_pitch item");
    }
    // ---- MG-1268 edge: a doubled pitch with two lengths is split by length only ----
    {
        Composition c;
        Note a = note(c, 0, 960, 60), b = note(c, 0, 480, 60);
        const auto r = exportScore(song({{a, b}}, c), "doubled two lengths");
        const auto n = pitched(readNotes(r.xml), "C4");
        check(n.size() == 2 && n[0].voice == 1 && n[0].duration == 960 && n[1].voice == 2 && n[1].duration == 480, "doubled two lengths: voices 1 and 2 by length");
        check(count(r.xml, "<backup>") == 1, "doubled two lengths: one further voice");
    }
    if (failures) {
        std::printf("musicxml_voices_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("musicxml_voices_check: OK\n");
    return 0;
}
