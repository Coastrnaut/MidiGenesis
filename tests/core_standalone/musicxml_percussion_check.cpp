// MG-1269 Qt-free check: drum and percussion tracks are exported to MusicXML as percussion parts (percussion clef, no
// key, unpitched notes on the drum staff places, one instrument per drum sound with its General MIDI name), read back
// from the score text, and the export report no longer lists percussion_track items.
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
Track track(Composition& c, const std::string& name, TrackRole role, int channel, std::vector<Note> notes) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    t.notes = std::move(notes);
    return t;
}
void setUp(Composition& c) {
    c.title = "drums";
    c.timeMap.setTempoMicros(0, 500000);
    c.key = {2, "major"};
    c.sections = {{"a", "a", 0, 1, 0.5, 0.5, false}};
}
std::vector<Note> kickSnare(Composition& c) {
    return {note(c, 0, 240, 36), note(c, 480, 240, 38), note(c, 960, 240, 36), note(c, 1440, 240, 38)};
}
std::vector<Note> melody(Composition& c) {
    std::vector<Note> v;
    for (int i = 0; i < 4; ++i) v.push_back(note(c, i * 480, 480, 62 + 2 * i));
    return v;
}

std::string between(const std::string& s, const std::string& a, const std::string& b, std::size_t from = 0) {
    auto i = s.find(a, from);
    if (i == std::string::npos) return {};
    i += a.size();
    auto j = s.find(b, i);
    return j == std::string::npos ? std::string() : s.substr(i, j - i);
}
int count(const std::string& s, const std::string& what) {
    int n = 0;
    for (std::size_t p = s.find(what); p != std::string::npos; p = s.find(what, p + 1)) ++n;
    return n;
}
// The text of part `id` (from <part id="..."> to </part>) and of its score-part declaration.
std::string partText(const std::string& xml, const std::string& id) { return between(xml, "<part id=\"" + id + "\">", "</part>"); }
std::string scorePart(const std::string& xml, const std::string& id) { return between(xml, "<score-part id=\"" + id + "\">", "</score-part>"); }
// Unpitched notes of a part as "step+octave|instrument id|notehead".
std::vector<std::string> hits(const std::string& part) {
    std::vector<std::string> out;
    for (std::size_t p = part.find("<note>"); p != std::string::npos; p = part.find("<note>", p + 1)) {
        const std::string blk = part.substr(p, part.find("</note>", p) - p);
        if (blk.find("<unpitched>") == std::string::npos) continue;
        std::string head = between(blk, "<notehead>", "</notehead>");
        out.push_back(between(blk, "<display-step>", "</display-step>") + between(blk, "<display-octave>", "</display-octave>") + "|" +
                      between(blk, "<instrument id=\"", "\"/>") + "|" + (head.empty() ? "normal" : head));
    }
    return out;
}
exporter::MusicXmlReport exportScore(const Composition& c, const std::string& name) {
    auto r = exporter::toMusicXml(c);
    check(r.ok(), name + ": export succeeds");
    if (!r.ok()) return {};
    for (const auto& p : exporter::checkMusicXmlStructure(r.value().xml)) check(false, name + ": structure: " + p);
    for (const auto& d : r.value().drops) check(d.kind != "percussion_track", name + ": no percussion_track item");
    return r.value();
}
}  // namespace

MG_TEST_MAIN(musicxml_percussion_check) {
    // ---- AS1: pitched track + kick/snare track ----
    {
        Composition c;
        setUp(c);
        c.tracks.push_back(track(c, "lead", TrackRole::Lead, 0, melody(c)));
        c.tracks.push_back(track(c, "drums", TrackRole::Drums, 9, kickSnare(c)));
        const auto r = exportScore(c, "AS1");
        check(r.parts == 2, "AS1: two parts");
        const std::string p2 = partText(r.xml, "P2"), sp2 = scorePart(r.xml, "P2");
        check(p2.find("<clef><sign>percussion</sign></clef>") != std::string::npos, "AS1: percussion clef");
        check(p2.find("<key>") == std::string::npos, "AS1: no key in the drum part");
        check(partText(r.xml, "P1").find("<key>") != std::string::npos, "AS1: the pitched part keeps its key");
        check(p2.find("<pitch>") == std::string::npos, "AS1: no pitched note in the drum part");
        const auto h = hits(p2);
        check(h.size() == 4, "AS1: four unpitched hits");
        check(std::count(h.begin(), h.end(), "F4|P2-I36|normal") == 2, "AS1: two kicks on F4 linked to the kick");
        check(std::count(h.begin(), h.end(), "C5|P2-I38|normal") == 2, "AS1: two snares on C5 linked to the snare");
        check(sp2.find("<score-instrument id=\"P2-I36\"><instrument-name>Bass Drum 1</instrument-name>") != std::string::npos, "AS1: kick instrument named");
        check(sp2.find("<score-instrument id=\"P2-I38\"><instrument-name>Acoustic Snare</instrument-name>") != std::string::npos, "AS1: snare instrument named");
        check(sp2.find("<midi-instrument id=\"P2-I36\"><midi-channel>10</midi-channel>") != std::string::npos && sp2.find("<midi-unpitched>37</midi-unpitched>") != std::string::npos,
              "AS1: kick plays on channel 10 as unpitched key 36");
        check(count(sp2, "<score-instrument ") == 2, "AS1: one instrument per drum sound");
    }
    // ---- AS3: unknown key 81 on E4 named "Drum 81"; hi-hats with x heads; key beyond the table ----
    {
        Composition c;
        setUp(c);
        c.tracks.push_back(track(c, "kit", TrackRole::Percussion, 9,
                                 {note(c, 0, 240, 42), note(c, 480, 240, 46), note(c, 960, 240, 81), note(c, 1440, 240, 90)}));
        const auto r = exportScore(c, "AS3");
        const auto h = hits(partText(r.xml, "P1"));
        check(std::find(h.begin(), h.end(), "G5|P1-I42|x") != h.end(), "AS3: closed hi-hat on G5 with an x head");
        check(std::find(h.begin(), h.end(), "G5|P1-I46|circle-x") != h.end(), "AS3: open hi-hat with a circle-x head");
        check(std::find(h.begin(), h.end(), "E4|P1-I81|normal") != h.end(), "AS3: key 81 on the default E4");
        check(std::find(h.begin(), h.end(), "E4|P1-I90|normal") != h.end(), "AS3: key 90 on the default E4");
        const std::string sp = scorePart(r.xml, "P1");
        check(sp.find("<instrument-name>Open Triangle</instrument-name>") != std::string::npos, "AS3: key 81 uses its General MIDI name");
        check(sp.find("<instrument-name>Drum 90</instrument-name>") != std::string::npos, "AS3: a key outside the table is named Drum 90");
    }
    // ---- Edge: drum track before a pitched track; part numbers follow track order ----
    {
        Composition c;
        setUp(c);
        c.tracks.push_back(track(c, "drums", TrackRole::Drums, 9, kickSnare(c)));
        c.tracks.push_back(track(c, "lead", TrackRole::Lead, 0, melody(c)));
        const auto r = exportScore(c, "order");
        check(r.parts == 2, "order: two parts");
        check(partText(r.xml, "P1").find("<unpitched>") != std::string::npos, "order: P1 is the drum part");
        check(partText(r.xml, "P2").find("<pitch>") != std::string::npos, "order: P2 is the pitched part");
    }
    // ---- Edge: drum-only song has one percussion part; empty drum track has none ----
    {
        Composition c;
        setUp(c);
        c.tracks.push_back(track(c, "drums", TrackRole::Drums, 9, kickSnare(c)));
        c.tracks.push_back(track(c, "empty", TrackRole::Drums, 9, {}));
        const auto r = exportScore(c, "drum-only");
        check(r.parts == 1, "drum-only: one percussion part");
        check(hits(partText(r.xml, "P1")).size() == 4, "drum-only: four hits");
    }
    if (failures) {
        std::printf("musicxml_percussion_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("musicxml_percussion_check: OK\n");
    return 0;
}
