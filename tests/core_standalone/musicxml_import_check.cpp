// MG-1603, MG-1529, MG-2117: MusicXML scores read back. The notes are compared here, not by the code under test. Modes:
//   round_trip  a song with ties, chords of different lengths, drums, a metre, key and tempo change comes back, and no
//               track without notes (MG-1618: an empty track and a rest-only part are left out, the part order kept)
//   foreign     a hand-written score of another program: divisions, upbeat, transposition, what is not read is named
//   bad_files   damaged and hostile files are refused with their code and line
//   limits      wrong lengths, divisions, octaves and tempos are named or refused and never move a note before the start
//   lint        one wrong spelling, one bar that is too long and one broken tie are listed, and nothing in the clean score
//   losses      planted losses are listed; a simple song loses nothing
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/package.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::exporter;

struct Plain { Tick start, length; int pitch; int velocity = 90; };
void addPart(Composition& c, const std::string& name, TrackRole role, int channel, const std::vector<Plain>& notes) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    for (const auto& n : notes) t.notes.push_back({c.allocateId(), n.start, n.length, n.pitch, n.velocity});
    c.tracks.push_back(t);
}

// F1 of the notes of two songs with the same division of the beat: part, pitch, start and length must agree.
double noteF1(const Composition& a, const Composition& b) {
    using Key = std::tuple<std::size_t, int, Tick, Tick>;
    const auto keys = [](const Composition& c) {
        std::vector<Key> k;
        for (std::size_t i = 0; i < c.tracks.size(); ++i)
            for (const auto& n : c.tracks[i].notes) k.emplace_back(i, n.pitch, n.start, n.duration);
        std::sort(k.begin(), k.end());
        return k;
    };
    const auto x = keys(a), y = keys(b);
    std::vector<Key> both;
    std::set_intersection(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(both));
    return 2.0 * static_cast<double>(both.size()) / static_cast<double>(x.size() + y.size());
}

Composition gridSong() {
    Composition c;
    c.title = "Grid & <song>";
    c.key = {2, "minor"};
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(4, 3, 4);
    c.timeMap.setTempo(c.timeMap.barToTick(4) + 480, 90);
    c.keyChanges = {{4, {7, "major"}}};
    c.sections = {{"a", "a", 0, 4, 0.5, 0.5, false}, {"b", "b", 4, 4, 0.5, 0.5, false}};
    const Tick late = c.timeMap.barToTick(4);
    addPart(c, "Lead", TrackRole::Lead, 0, {{0, 60, 62}, {60, 420, 65}, {480, 3 * 1920, 69, 60}, {late, 720, 67}, {late + 720, 3 * 1440, 71, 110}});
    addPart(c, "Chords", TrackRole::Chords, 2, {{0, 1920, 50}, {0, 960, 57}, {0, 480, 62}, {0, 480, 62}, {1920, 2400, 53}, {1920, 1920, 57}});
    addPart(c, "Drums", TrackRole::Drums, 9, {{0, 120, 36}, {0, 120, 42}, {480, 120, 38}, {1920, 240, 36}, {2400, 60, 51}});
    c.tracks[0].notes[1].articulation = Articulation::Staccato;
    return c;
}

int roundTrip() {
    const Composition c = gridSong();
    const auto score = toMusicXml(c, nullptr, {});
    CHECK(score.ok());
    const auto read = readMusicXml(score.value().xml);
    CHECK(read.ok());
    const Composition& back = read.value().song;
    CHECK(back.timeMap.ppq() == c.timeMap.ppq());
    CHECK(back.tracks.size() == 3 && noteF1(c, back) >= 0.99);
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(back.tracks[i].notes.size() == c.tracks[i].notes.size());  // no tied note is read as two
        CHECK(back.tracks[i].name == c.tracks[i].name && back.tracks[i].channel == c.tracks[i].channel && back.tracks[i].role == c.tracks[i].role);
    }
    CHECK(back.title == c.title && back.key == c.key && back.keyChanges == c.keyChanges);
    CHECK(back.timeMap.barToTick(8) == c.timeMap.barToTick(8));
    // 90 BPM is stored as whole microseconds per quarter (666667), so both songs hold the same 89.99995..., not 90 exactly
    const Tick change = c.timeMap.barToTick(4) + 480;
    CHECK(back.timeMap.tempos().size() == c.timeMap.tempos().size() && back.timeMap.bpmAt(0) == 120 && back.timeMap.bpmAt(change) == c.timeMap.bpmAt(change) &&
          std::abs(back.timeMap.bpmAt(change) - 90) < 0.001 && back.timeMap.bpmAt(c.timeMap.barToTick(4)) == 120);
    CHECK(back.tracks[0].notes[1].articulation == Articulation::Staccato);
    CHECK(read.value().notation.empty());
    Composition withChords = c;  // and its chords, when they are written above the part
    for (const auto& [at, root, symbol] : std::vector<std::tuple<Tick, int, std::string>>{{0, 2, "Dm7"}, {1920, 7, "G7"}}) {
        ChordEvent e;
        e.start = at;
        e.duration = 1920;
        e.symbol = symbol;
        e.root = root;
        withChords.chords.push_back(e);
    }
    ScoreOptions symbols;
    symbols.chordSymbols = true;
    const auto chordScore = toMusicXml(withChords, nullptr, symbols);
    CHECK(chordScore.ok());
    const auto chordsBack = readMusicXml(chordScore.value().xml);
    CHECK(chordsBack.ok() && chordsBack.value().song.chords.size() == 2);
    for (std::size_t i = 0; i < 2; ++i) CHECK(chordsBack.value().song.chords[i].start == Tick(i) * 1920 && chordsBack.value().song.chords[i].root == withChords.chords[i].root);

    // A planted fault: without its tie the long note is in pieces, and the comparison sees it.
    std::string cut = score.value().xml;
    for (std::size_t at; (at = cut.find("<tie type=\"stop\"/>")) != std::string::npos;) cut.erase(at, 18);
    const auto damaged = readMusicXml(cut);
    CHECK(damaged.ok() && noteF1(c, damaged.value().song) < 0.99);

    Composition named = c;
    AiProvenanceMark mark;
    mark.models = {"a model"};
    mark.appVersion = "1";
    const auto marked = toMusicXml(named, &mark, {});
    CHECK(marked.ok());
    const auto markedBack = readMusicXml(marked.value().xml);
    CHECK(markedBack.ok() && markedBack.value().song.metadata.at("ai_provenance") == mark.text());
    return 0;
}

// A score of one part from the inside of its measures.
std::string scoreOf(const std::vector<std::string>& measures, const std::string& head = "<part-name>Horn</part-name>") {
    std::string s = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE score-partwise PUBLIC \"-//Recordare//DTD MusicXML 4.0 Partwise//EN\" "
                    "\"http://www.musicxml.org/dtds/partwise.dtd\">\n<score-partwise version=\"4.0\"><part-list><score-part id=\"P1\">" +
                    head + "</score-part></part-list>\n<part id=\"P1\">\n";
    for (std::size_t i = 0; i < measures.size(); ++i) s += "<measure number=\"" + std::to_string(i) + "\">" + measures[i] + "</measure>\n";
    return s + "</part></score-partwise>\n";
}
std::string note(const std::string& pitch, int duration, const std::string& more = "") {
    const bool altered = pitch.size() == 3;
    return "<note><pitch><step>" + pitch.substr(0, 1) + "</step>" + (altered ? std::string("<alter>") + (pitch[1] == '#' ? "1" : "-1") + "</alter>" : "") + "<octave>" +
           pitch.substr(pitch.size() - 1) + "</octave></pitch><duration>" + std::to_string(duration) + "</duration>" + more + "</note>";
}
// MG-1618: a score of two parts (Horn, Tacet) of one measure each.
std::string twoPartScore(const std::string& first, const std::string& second) {
    std::string s = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE score-partwise PUBLIC \"-//Recordare//DTD MusicXML 4.0 Partwise//EN\" "
                    "\"http://www.musicxml.org/dtds/partwise.dtd\">\n<score-partwise version=\"4.0\"><part-list>"
                    "<score-part id=\"P1\"><part-name>Horn</part-name></score-part><score-part id=\"P2\"><part-name>Tacet</part-name></score-part>"
                    "</part-list>\n";
    s += "<part id=\"P1\"><measure number=\"1\"><attributes><divisions>1</divisions></attributes>" + first + "</measure></part>\n";
    s += "<part id=\"P2\"><measure number=\"1\"><attributes><divisions>1</divisions></attributes>" + second + "</measure></part>\n";
    return s + "</score-partwise>\n";
}
const std::string kTieStart = "<tie type=\"start\"/>", kTieStop = "<tie type=\"stop\"/>";
int count(const std::vector<ScoreFinding>& list, const std::string& kind, int bar = -1) {
    return static_cast<int>(std::count_if(list.begin(), list.end(), [&](const ScoreFinding& f) { return f.kind == kind && (bar < 0 || f.bar == bar); }));
}

int foreign() {
    const std::string attributes = "<attributes><divisions>3</divisions><key><fifths>-1</fifths></key><time><beats>2</beats><beat-type>4</beat-type></time>"
                                   "<transpose><chromatic>-12</chromatic></transpose></attributes>";
    const auto read = readMusicXml(scoreOf({attributes + note("C5", 3),  // an upbeat of one quarter note
                                            "<direction><direction-type><dynamics><p/></dynamics></direction-type></direction>" + note("F5", 1) + note("A5", 2) +
                                                "<note><grace/><pitch><step>G</step><octave>5</octave></pitch></note>" + note("Bb4", 3, "<lyric><text>la</text></lyric>"),
                                            "<barline location=\"right\"><repeat direction=\"backward\"/></barline>" + note("F4", 6, "<notations><slur type=\"start\"/></notations>")}));
    CHECK(read.ok());
    const Composition& c = read.value().song;
    CHECK(c.tracks.size() == 1 && c.tracks[0].notes.size() == 5 && c.tracks[0].name == "Horn");
    const Tick q = c.timeMap.ppq();
    CHECK(q % 3 == 0);
    const std::vector<std::tuple<Tick, Tick, int>> want = {{q, q, 60}, {2 * q, q / 3, 65}, {2 * q + q / 3, 2 * q / 3, 69}, {3 * q, q, 58}, {4 * q, 2 * q, 53}};
    for (std::size_t i = 0; i < want.size(); ++i) CHECK((std::tuple{c.tracks[0].notes[i].start, c.tracks[0].notes[i].duration, c.tracks[0].notes[i].pitch}) == want[i]);
    CHECK(c.tracks[0].notes[0].velocity == 80 && c.tracks[0].notes[1].velocity == 48);
    CHECK(c.timeMap.meterAtBar(0).numerator == 2);
    CHECK(count(read.value().notRead, "grace_note", 2) == 1 && count(read.value().notRead, "repeat", 3) == 1);
    const auto names = [&](const std::string& what) {
        return std::any_of(read.value().notRead.begin(), read.value().notRead.end(), [&](const ScoreFinding& f) { return f.kind == "not_read" && f.detail.find(what) != std::string::npos; });
    };
    CHECK(names("lyric") && names("slur"));

    // Nothing is left out without a word.
    const std::string first = "<attributes><divisions>1</divisions><time><beats>4</beats><beat-type>4</beat-type></time></attributes>";
    const auto direction = [](const std::string& inside) { return "<direction><direction-type>" + inside + "</direction-type></direction>"; };
    std::string two = scoreOf({first + direction("<metronome><beat-unit>quarter</beat-unit><per-minute>ca. 120</per-minute></metronome>") + direction("<dynamics><sfpp/></dynamics>") +
                                   "<note><cue/><pitch><step>C</step><octave>5</octave></pitch><duration>1</duration></note>" + note("C5", 3),
                               "<attributes><time><senza-misura/></time></attributes>" + note("C5", 4),
                               "<attributes><time><beats>3</beats><beat-type>8</beat-type><beats>2</beats><beat-type>4</beat-type></time></attributes>" + note("C5", 4)});
    const std::string end = "</score-partwise>";
    two.replace(two.find(end), end.size(), "<part id=\"P2\"><measure><attributes><divisions>1</divisions><time><beats>3</beats><beat-type>4</beat-type></time></attributes>" + note("E4", 4) + "</measure></part>" + end);
    const auto left = readMusicXml(two);
    CHECK(left.ok() && left.value().song.tracks.size() == 2 && left.value().song.tracks[0].notes.size() == 3);
    const auto& list = left.value().notRead;
    const auto says = [&](int part, int bar, const std::string& what) {
        return std::any_of(list.begin(), list.end(), [&](const ScoreFinding& f) { return f.part == part && f.bar == bar && f.detail.find(what) != std::string::npos; });
    };
    CHECK(says(1, 1, "metronome") && says(1, 1, "dynamics sfpp") && says(1, 1, "cue note"));
    CHECK(says(0, 2, "bars without a metre start here; they are read in 4/4") && says(0, 3, "the time signature 3/8 + ... is not read"));
    CHECK(says(2, 1, "the time signature 3/4 is not used; the first part has 4/4"));
    return 0;
}

int badFiles() {
    const std::string good = scoreOf({note("C5", 1)});
    CHECK(readMusicXml(good).ok());
    const auto with = [&](const std::string& from, const std::string& to) {
        std::string s = good;
        s.replace(s.find(from), from.size(), to);
        return s;
    };
    std::string deep;
    for (int i = 0; i < 100; ++i) deep += "<a>";
    const std::string huge = good + std::string(64u * 1024u * 1024u, ' ');
    const struct { std::string text, code, line; } bad[] = {
        {huge, "musicxml.too_large", "bytes, limit 67108864 bytes"},  // MG-1607: the value and the limit
        {"", "musicxml.syntax", "line 1"},
        {std::string("PK\x03\x04 an archive"), "musicxml.compressed", "save it as .musicxml"},
        {good.substr(0, good.size() / 2), "musicxml.syntax", "line"},
        {with("</measure>", "</part>"), "musicxml.syntax", "line 5"},
        {with("UTF-8", "UTF-16"), "musicxml.encoding", "line 1"},
        {std::string("\xFF\xFE<\0?\0", 6), "musicxml.encoding", "UTF-16"},
        {with("partwise.dtd\">", "partwise.dtd\" [<!ENTITY a SYSTEM \"file:///secret\">]>"), "musicxml.doctype", "line 2"},
        {with("Horn", "&a;"), "musicxml.entity", "line 3"},
        {with("Horn", deep), "musicxml.too_deep", "line 3"},
        {"<score-timewise></score-timewise>", "musicxml.not_partwise", ""},
        {"<html></html>", "musicxml.not_partwise", ""},
        {scoreOf({"<note><rest/><duration>4</duration></note>"}), "musicxml.no_notes", ""},
    };
    for (const auto& b : bad) {
        const auto r = readMusicXml(b.text);
        if (!r.ok() && r.error().code == b.code && r.error().message.find(b.line) != std::string::npos) continue;
        std::fprintf(stderr, "expected %s, got %s\n", b.code.c_str(), r.ok() ? "a song" : (r.error().code + " " + r.error().message).c_str());
        return 1;
    }
    return 0;
}

int limits() {
    const auto timed = [](const std::string& divisions) { return "<attributes><divisions>" + divisions + "</divisions><time><beats>4</beats><beat-type>4</beat-type></time></attributes>"; };
    const auto step = [](const std::string& kind, const std::string& duration) { return "<" + kind + "><duration>" + duration + "</duration></" + kind + ">"; };
    for (const std::string wrong : {"0", "-4", "32768", "1.5", "many", ""}) {
        const auto r = readMusicXml(scoreOf({note("C5", 1), timed(wrong) + note("C5", 1)}));
        CHECK(!r.ok() && r.error().code == "musicxml.divisions" && r.error().message.find("bar 2, part 1") != std::string::npos);
    }

    const auto odd = readMusicXml(scoreOf({timed("1") + note("C5", 1) + step("forward", "-8") + step("backup", "-8") + step("forward", "1000000000") + note("D5", 1000000000) + note("E5", -2) +
                                               note("G5", 0) + note("F5", 1),
                                           step("backup", "3") + note("C5", 4)}));
    CHECK(odd.ok());
    const Composition& c = odd.value().song;
    const Tick q = c.timeMap.ppq();
    CHECK(c.tracks.size() == 1 && c.tracks[0].notes.size() == 3);
    const std::vector<std::tuple<Tick, Tick, int>> want = {{2 * q, q, 72}, {3 * q, q, 77}, {4 * q, 4 * q, 72}};  // a short first bar is an upbeat
    for (std::size_t i = 0; i < want.size(); ++i) CHECK((std::tuple{c.tracks[0].notes[i].start, c.tracks[0].notes[i].duration, c.tracks[0].notes[i].pitch}) == want[i]);
    CHECK(count(odd.value().notRead, "length", 1) == 6 && count(odd.value().notRead, "length", 2) == 1);

    const std::string highest = "<note><pitch><step>C</step><octave>high</octave></pitch><duration>1</duration></note>";
    const auto octave = readMusicXml(scoreOf({timed("1") + highest + note("C5", 3)}));
    CHECK(octave.ok() && octave.value().song.tracks[0].notes.size() == 1 && octave.value().song.tracks[0].notes[0].pitch == 72 && count(octave.value().notRead, "pitch", 1) == 1);

    const auto tempo = [](const std::string& bpm) { return "<sound tempo=\"" + bpm + "\"/>"; };
    const auto tempi = readMusicXml(scoreOf({timed("1") + tempo("0.5") + note("C5", 4), tempo("5") + note("C5", 4), tempo("99999999") + note("C5", 4), tempo("fast") + note("C5", 4), tempo("90") + note("C5", 4)}));
    CHECK(tempi.ok());
    const TimeMap& map = tempi.value().song.timeMap;
    const auto close = [](double a, double b) { return a > b * 0.999 && a < b * 1.001; };
    CHECK(close(map.bpmAt(0), 3.5763) && close(map.bpmAt(map.barToTick(1)), 5) && close(map.bpmAt(map.barToTick(3)), 6e7) && close(map.bpmAt(map.barToTick(4)), 90));
    CHECK(count(tempi.value().notRead, "tempo") == 4);

    const auto tooMany = readMusicXml(scoreOf(std::vector<std::string>(10'001)));
    CHECK(!tooMany.ok() && tooMany.error().code == "musicxml.too_large");
    std::vector<std::string> wide(1000);
    wide[0] = "<attributes><divisions>1</divisions><time><beats>64</beats><beat-type>1</beat-type></time></attributes>" + note("C5", 4);
    const auto tooLong = readMusicXml(scoreOf(wide));
    CHECK(!tooLong.ok() && tooLong.error().code == "musicxml.too_large");
    return 0;
}

int lint() {
    const std::string head = "<attributes><divisions>1</divisions><key><fifths>6</fifths><mode>major</mode></key><time><beats>4</beats><beat-type>4</beat-type></time></attributes>";
    const auto clean = readMusicXml(scoreOf({head + note("F#4", 2) + note("E#4", 2), note("G4", 2) + note("B4", 2, kTieStart), note("B4", 4, kTieStop)}));  // G is outside the key
    CHECK(clean.ok() && clean.value().notation.empty());
    const auto wrong = readMusicXml(scoreOf({head + note("F#4", 2) + note("F4", 2), note("B4", 5), note("B4", 4, kTieStart), note("C#5", 4)}));
    CHECK(wrong.ok());
    const auto& list = wrong.value().notation;
    CHECK(list.size() == 3 && count(list, "spelling", 1) == 1 && count(list, "overfull_bar", 2) == 1 && count(list, "broken_tie", 3) == 1);
    for (const auto& f : list) CHECK(f.part == 1 && f.partName == "Horn" && f.text().rfind("bar ", 0) == 0);
    CHECK(std::any_of(list.begin(), list.end(), [](const ScoreFinding& f) { return f.text() == "bar 1, part 1 \"Horn\": 1 note written as F instead of E#"; }));
    CHECK(scoreNotation(scoreOf({head + note("F#4", 4)})).empty());
    const auto unread = scoreNotation("no score");  // not "no mistakes": nobody looked
    CHECK(unread.size() == 1 && unread[0].kind == "not_checked" && unread[0].text().rfind("the score could not be read back", 0) == 0);
    return 0;
}

int losses() {
    Composition simple;
    simple.timeMap.setTempo(0, 120);
    simple.sections = {{"a", "a", 0, 2, 0.5, 0.5, false}};
    addPart(simple, "Lead", TrackRole::Lead, 0, {{0, 480, 60}, {480, 480, 62}, {960, 1920, 64}});
    const auto xml = toMusicXml(simple);
    CHECK(xml.ok());
    const auto none = musicXmlLosses(simple, xml.value().xml);
    CHECK(none.ok() && none.value().losses.empty() && none.value().kept == 3 && none.value().f1() == 1.0);

    std::string shorter = xml.value().xml;  // one note becomes a rest
    const std::string note62 = "<pitch><step>D</step><octave>4</octave></pitch>";
    CHECK(shorter.find(note62) != std::string::npos);
    shorter.replace(shorter.find(note62), note62.size(), "<rest/>");
    const auto missing = musicXmlLosses(simple, shorter);
    CHECK(missing.ok() && missing.value().kept == 2 && count(missing.value().losses, "note_missing", 1) == 1 && missing.value().losses.size() == 1);
    CHECK(missing.value().losses[0].detail == "D4 at tick 480 is not in the score");

    // A note too many, and one whose tie ends nowhere.
    Composition fewer = simple;
    fewer.tracks[0].notes.pop_back();
    const auto added = musicXmlLosses(fewer, xml.value().xml);
    CHECK(added.ok() && added.value().kept == 2 && count(added.value().losses, "note_added", 1) == 1);
    std::string untied = xml.value().xml;
    const std::size_t at = untied.find(note62), end = untied.find("</duration>", at);
    CHECK(at != std::string::npos && end != std::string::npos);
    untied.insert(end + 11, kTieStart);
    const auto tied = musicXmlLosses(simple, untied);
    CHECK(tied.ok() && count(tied.value().losses, "broken_tie", 1) == 1);

    Composition c = simple;
    c.timeMap.setTempo(0, 123.4);
    c.tracks[0].notes = {{1, 0, 480, 60, 90}, {2, 240, 240, 64, 91}, {3, 1920 + 10, 470, 67, 90, Articulation::Legato}};
    c.tracks[0].controls = {{0, ControlType::ControlChange, 1, 10}};
    const auto score = toMusicXml(c);
    CHECK(score.ok());
    const auto lost = musicXmlLosses(c, score.value().xml);
    CHECK(lost.ok());
    const auto& r = lost.value();
    CHECK(r.notes == 3 && r.kept == 1 && r.f1() < 1);
    // Version note (MG-2319, MG-2991, 2026-12-22): the off-grid onset at tick 1930 is now kept as a note attack offset and
    // the legato note is written as a legato run, so the bar-2 note_start loss and the articulation loss of this song are
    // gone; what the score still cannot carry is the length off the 1/32 grid (G4 470 -> 480 ticks, a bar-2 note_length).
    CHECK(count(r.losses, "note_length", 1) == 1 && count(r.losses, "note_length", 2) == 1 && count(r.losses, "dynamics") == 1);
    CHECK(count(r.losses, "note_start") == 0 && count(r.losses, "articulation") == 0);
    CHECK(count(r.losses, "tempo", 1) == 1 && count(r.losses, "controllers") == 1);
    CHECK(std::any_of(r.losses.begin(), r.losses.end(), [](const ScoreFinding& f) { return f.detail == "C4 at tick 0 lasts 240 instead of 480 ticks"; }));
    CHECK(r.toJson()["losses"].size() == r.losses.size());

    // Still not carried, so still caught: legato on a further voice of a chord (the score writes legato text per part,
    // which cannot cover a second layer), and an onset whose attack offset is taken out of the score.
    Composition layered = simple;
    layered.tracks[0].notes = {{1, 0, 960, 60, 90}, {2, 0, 480, 64, 90, Articulation::Legato}};
    const auto layeredScore = toMusicXml(layered);
    CHECK(layeredScore.ok());
    const auto layeredLost = musicXmlLosses(layered, layeredScore.value().xml);
    CHECK(layeredLost.ok() && count(layeredLost.value().losses, "articulation") == 1);
    std::string noAttack = score.value().xml;
    const std::size_t attackAt = noAttack.find(" attack=\"");
    CHECK(attackAt != std::string::npos);
    noAttack.erase(attackAt, noAttack.find('"', attackAt + 9) + 1 - attackAt);
    const auto moved = musicXmlLosses(c, noAttack);
    CHECK(moved.ok() && count(moved.value().losses, "note_start", 2) == 1);
    return 0;
}

// MG-1618 (CAP-0220 AC-4, fail text "Import creates empty tracks with no notes"): no imported track is without notes.
bool noEmptyTrack(const Composition& c) {
    return std::none_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.notes.empty(); });
}
int emptyParts() {
    // (a) MidiGenesis's own export of three tracks of notes and one track without notes comes back as the three.
    Composition c = gridSong();
    Track empty;
    empty.id = c.allocateId();
    empty.name = "Empty";
    empty.role = TrackRole::Lead;
    empty.channel = 3;
    c.tracks.push_back(empty);
    const auto score = toMusicXml(c, nullptr, {});
    CHECK(score.ok());
    const auto own = readMusicXml(score.value().xml);
    CHECK(own.ok());
    const Composition& back = own.value().song;
    CHECK(back.tracks.size() == 3 && back.tracks[0].name == "Lead" && back.tracks[1].name == "Chords" && back.tracks[2].name == "Drums");
    CHECK(noEmptyTrack(back));
    // (b) a two-part score whose second part holds only rests: one track, the first part's note.
    const std::string rest = "<note><rest/><duration>4</duration></note>";
    const auto tacetLast = readMusicXml(twoPartScore(note("C5", 4), rest));
    CHECK(tacetLast.ok());
    CHECK(tacetLast.value().song.tracks.size() == 1 && tacetLast.value().song.tracks[0].notes.size() == 1 &&
          tacetLast.value().song.tracks[0].notes[0].pitch == 72);
    CHECK(noEmptyTrack(tacetLast.value().song));
    // (c) the rest-only part first: the part with notes is kept, in the score's order.
    const auto tacetFirst = readMusicXml(twoPartScore(rest, note("D5", 4)));
    CHECK(tacetFirst.ok());
    CHECK(tacetFirst.value().song.tracks.size() == 1 && tacetFirst.value().song.tracks[0].notes.size() == 1 &&
          tacetFirst.value().song.tracks[0].notes[0].pitch == 74);
    CHECK(noEmptyTrack(tacetFirst.value().song));
    // (d) a rest-only part between two parts with notes: the other two stay, in the score's order.
    std::string three = twoPartScore(note("C5", 4), rest);
    const auto put = [&](const std::string& before, const std::string& text) { three.insert(three.find(before), text); };
    put("</part-list>", "<score-part id=\"P3\"><part-name>Cello</part-name></score-part>");
    put("</score-partwise>", "<part id=\"P3\"><measure number=\"1\"><attributes><divisions>1</divisions></attributes>" + note("E3", 4) + "</measure></part>\n");
    const auto tacetMiddle = readMusicXml(three);
    CHECK(tacetMiddle.ok());
    const auto& kept = tacetMiddle.value().song.tracks;
    CHECK(kept.size() == 2 && kept[0].name == "Horn" && kept[1].name == "Cello");
    CHECK(kept[0].notes.size() == 1 && kept[0].notes[0].pitch == 72 && kept[1].notes.size() == 1 && kept[1].notes[0].pitch == 52);
    std::printf("musicxml_import_check round_trip: 0 tracks without notes in 4 songs read (MG-1618)\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(musicxml_import_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const int failed = mode == "round_trip" ? roundTrip() + emptyParts() : mode == "foreign" ? foreign() : mode == "bad_files" ? badFiles() : mode == "limits" ? limits() : mode == "lint" ? lint() : mode == "losses" ? losses() : 2;
    if (failed == 0) std::printf("musicxml_import_check %s: OK\n", mode.c_str());
    return failed;
}
