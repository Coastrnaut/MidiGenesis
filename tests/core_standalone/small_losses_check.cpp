// MG-4869: what an import, a chart and a restore could not keep is kept or named. Every file is made here.
//   small_losses_check text|import|quiet|chart_names|xml|folder|gap|numbers   one part of specs/4869-mg-4869-small-losses-kept-or-named/spec.md
//   small_losses_check write FOLDER                                          the made files, for tests/cli/small_losses.cmake
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/text.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_import.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"

#define SL_CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace std::string_literals;

constexpr Tick kBar = 1920;
constexpr Tick kLongest = 0x0FFFFFFF;

const std::string kUtf8Name = "Caf\xC3\xA9 \xE6\x9B\xB2";                       // "Café" and a Chinese character
const std::string kWideLittle = "\xFF\xFE" "C\0a\0f\0\xE9\0 \0\xF2\x66"s;        // the same as UTF-16
const std::string kWideBig = "\xFE\xFF\0C\0a\0f\0\xE9\0 \x66\xF2"s;
const std::string kLatin = "Caf\xE9";
const std::string kShiftJis = "\x83\x73\x83\x41\x83\x6D";                       // "piano" in Japanese syllable signs

midi::RawEvent event(Tick tick, int status, std::vector<std::uint8_t> data, int metaType = 0) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = static_cast<std::uint8_t>(status);
    e.metaType = static_cast<std::uint8_t>(metaType);
    e.data = std::move(data);
    return e;
}
midi::RawEvent textEvent(Tick tick, int type, const std::string& s) { return event(tick, 0xFF, {s.begin(), s.end()}, type); }
midi::RawEvent keyEvent(Tick tick, int signs, bool minor = false) {
    return event(tick, 0xFF, {static_cast<std::uint8_t>(static_cast<std::int8_t>(signs)), static_cast<std::uint8_t>(minor ? 1 : 0)}, 0x59);
}
void addNote(midi::RawTrack& t, Tick start, Tick end, int pitch = 60) {
    t.events.push_back(event(start, 0x90, {static_cast<std::uint8_t>(pitch), 90}));
    t.events.push_back(event(end, 0x80, {static_cast<std::uint8_t>(pitch), 0}));
}
// One part named `name`: a whole note in each of `bars` bars; `extra` stands before the notes.
midi::SmfFile song(const std::string& name, std::vector<midi::RawEvent> extra = {}, int bars = 2) {
    midi::RawTrack t;
    t.events.push_back(textEvent(0, 0x03, name));
    for (int b = 0; b < bars; ++b) addNote(t, b * kBar, (b + 1) * kBar);
    t.events.insert(t.events.end(), extra.begin(), extra.end());
    std::stable_sort(t.events.begin(), t.events.end(), [](const midi::RawEvent& a, const midi::RawEvent& b) { return a.tick < b.tick; });
    midi::SmfFile f;
    f.format = 1;
    f.tracks = {t};
    return f;
}

midi::OpenedSong open(const midi::SmfFile& f, bool person = true) {
    midi::OpenOptions options;
    options.keepFileSounds = person;
    return midi::openSong(midi::writeSmf(f), "made.mid", options).value();
}
// The messages of one code, each closed by "|".
std::string lines(const midi::OpenedSong& o, const std::string& code) {
    std::string out;
    for (const auto& w : o.report.warnings)
        if (w.code == code) out += w.message + "|";
    return out;
}

// The bytes of a file with the event order as given: the writer puts a controller before the note ends of its tick.
std::vector<std::uint8_t> pedalFile(int places) {
    std::vector<std::uint8_t> body;
    const auto put = [&body](std::uint32_t delta, std::vector<std::uint8_t> bytes) {
        midi::writeVlq(body, delta);
        body.insert(body.end(), bytes.begin(), bytes.end());
    };
    put(0, {0x90, 60, 90});
    put(480, {0x80, 60, 0});
    put(0, {0xB0, 64, 127});
    put(240, {0xB0, 64, 0});
    put(240, {0x90, 62, 90});
    put(480, {0x80, 62, 0});
    if (places == 2) put(0, {0xB0, 64, 127});
    else put(10, {0xB0, 64, 127});
    put(470, {0xB0, 64, 0});
    put(0, {0xFF, 0x2F, 0});
    std::vector<std::uint8_t> out = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 1, 0xE0, 'M', 'T', 'r', 'k', 0, 0, 0, static_cast<std::uint8_t>(body.size())};
    out.insert(out.end(), body.begin(), body.end());
    return out;
}

int textCase() {
    SL_CHECK(text::utf16Text(kWideLittle) == kUtf8Name);
    SL_CHECK(text::utf16Text(kWideBig) == kUtf8Name);
    SL_CHECK(text::utf16Text("P\0i\0a\0n\0o\0"s) == "Piano"s);
    SL_CHECK(text::utf16Text("\0P\0i\0a\0n\0o"s) == "Piano"s);
    SL_CHECK(text::utf16Text("P\0i\0a\0n\0o\0\0\0"s) == "Piano"s);
    SL_CHECK(text::utf16Text("\xFF\xFE\x3D\xD8\x00\xDE"s) == "\xF0\x9F\x98\x80"s);  // a pair for one sign
    SL_CHECK(text::utf16Text("\xFF\xFE\x3D\xD8" "a\0"s) == "\xEF\xBF\xBD" "a"s);   // half a pair
    for (const std::string& other : {""s, "P"s, "Piano"s, "Pi"s, "P\0"s, "P\0i\0a"s, kUtf8Name, kLatin, kShiftJis}) SL_CHECK(!text::utf16Text(other));
    SL_CHECK(text::looksShiftJis(kShiftJis));
    SL_CHECK(text::looksShiftJis("\x8B\xC8\x96\xBC"));  // two Chinese characters
    for (const std::string& other : {""s, "Piano"s, kUtf8Name, kLatin, "\xC9t\xE9"s, "Fl\xF6te"s, "Stra\xDF" "e"s, "\x83"s}) SL_CHECK(!text::looksShiftJis(other));
    SL_CHECK(text::fileText(kLatin) == "Caf\xC3\xA9" && text::fileText(kWideBig) == kUtf8Name && text::fileText("Piano") == "Piano");
    return 0;
}

int importCase() {
    const auto pedal = [](int places) {
        midi::OpenOptions options;
        options.keepFileSounds = true;
        return midi::openSong(pedalFile(places), "made.mid", options).value();
    };
    SL_CHECK(lines(pedal(1), midi::kPedalAtNoteEnd) ==
             "at 1 place the pedal goes down just as a note ends; an exported file has the pedal first, so this note sounds on|");
    SL_CHECK(lines(pedal(2), midi::kPedalAtNoteEnd) ==
             "at 2 places the pedal goes down just as a note ends; an exported file has the pedal first, so these notes sound on|");

    // silence: the end mark stands `bars` bars and `ticks` ticks after the last note
    const auto end = [](int bars, Tick ticks = 0) { return open(song("Piano", {event(2 * kBar + bars * kBar + ticks, 0xFF, {}, 0x2F)})); };
    SL_CHECK(lines(end(2), midi::kSilenceAtEnd) == "2 bars of silence at the end of the file are not kept|");
    SL_CHECK(lines(end(1, 100), midi::kSilenceAtEnd) == "1 bar of silence at the end of the file is not kept|");
    SL_CHECK(lines(end(0, 100), midi::kSilenceAtEnd).empty());
    SL_CHECK(lines(open(song("Piano", {event(4 * kBar, 0xB0, {7, 100}), event(4 * kBar, 0xFF, {}, 0x2F)})), midi::kSilenceAtEnd).empty());

    // names, markers, the title and the copyright line with their letters
    for (const std::string& name : {kWideLittle, kWideBig, kUtf8Name}) {
        const auto o = open(song(name, {textEvent(0, 0x06, name), textEvent(0, 0x02, "(c) A")}));
        SL_CHECK(o.song.title == kUtf8Name && o.song.tracks.at(0).name == kUtf8Name && o.song.sections.at(0).label == kUtf8Name);
        SL_CHECK(lines(o, midi::kCopyrightKeptHere) == "the copyright line \"(c) A\" is not written into an exported MIDI file|");
        SL_CHECK(lines(o, midi::kTextUnreadable).empty());
    }
    SL_CHECK(lines(open(song("Piano", {textEvent(0, 0x02, kWideBig)})), midi::kCopyrightKeptHere).find(kUtf8Name) != std::string::npos);
    SL_CHECK(lines(open(song(kShiftJis)), midi::kTextUnreadable) ==
             "1 text (names, markers or the copyright line) seems to be in the Japanese encoding Shift JIS, which is not read; its letters are wrong|");
    SL_CHECK(lines(open(song(kShiftJis, {textEvent(0, 0x06, kShiftJis)})), midi::kTextUnreadable) ==
             "2 texts (names, markers or the copyright line) seem to be in the Japanese encoding Shift JIS, which is not read; their letters are wrong|");

    // keys: the line says what an exported file has
    for (const bool minor : {false, true})
        for (int signs = -7; signs <= 7; ++signs) {
            const auto o = open(song("Piano", {keyEvent(0, signs, minor), keyEvent(0, signs, minor)}));
            int written = 99;
            for (const auto& t : midi::compositionToSmf(o.song, midi::SmfExportVersion::V3).tracks)
                for (const auto& e : t.events)
                    if (e.isMeta() && e.metaType == 0x59) written = static_cast<std::int8_t>(e.data.at(0));
            const auto say = [](int n) { return std::to_string(std::abs(n)) + (n < 0 ? " flats" : " sharps"); };
            const std::string expected = written == signs ? "" : "the key signature with " + say(signs) + " is written with " + say(written) + " in an exported file; it sounds the same|";
            SL_CHECK(lines(o, midi::kKeyRespelled) == expected);
            SL_CHECK((signs == -7 || signs == 7) == false || !expected.empty());
        }

    for (const char* loss : {midi::kPedalAtNoteEnd, midi::kSilenceAtEnd, midi::kTextUnreadable}) SL_CHECK(midi::isImportLoss(loss) && midi::isOpenNote(loss));
    for (const char* note : {midi::kCopyrightKeptHere, midi::kKeyRespelled}) SL_CHECK(!midi::isImportLoss(note) && midi::isOpenNote(note));
    return 0;
}

// Reading for analysis says nothing of this, and the program's own file has none of these losses.
int quietCase() {
    const std::vector<const char*> codes = {midi::kPedalAtNoteEnd, midi::kSilenceAtEnd, midi::kTextUnreadable, midi::kCopyrightKeptHere, midi::kKeyRespelled};
    const auto many = song(kLatin, {keyEvent(0, -7), textEvent(0, 0x02, kLatin), textEvent(0, 0x06, kShiftJis), event(6 * kBar, 0xFF, {}, 0x2F)});
    const auto off = open(many, false);
    midi::ImportReport plainReport;
    const auto plain = midi::smfToComposition(many, plainReport).value();
    SL_CHECK(off.song.metadata == plain.metadata && off.song.metadata.at("licence") == kLatin);  // the bytes of the file, as before
    // Ruling 631: `many` has a marker, so its last section reaches the file's end and keeps the silence: no silence line.
    for (const char* code : codes)
        SL_CHECK(lines(off, code).empty() &&
                 lines(open(many), code).empty() == (code == midi::kPedalAtNoteEnd || code == midi::kSilenceAtEnd));
    const auto own = open(midi::compositionToSmf(open(song("Piano", {keyEvent(0, -3), textEvent(0, 0x06, "Verse")})).song, midi::SmfExportVersion::V3));
    for (const char* code : codes) SL_CHECK(lines(own, code).empty());
    // Ruling 631: MidiGenesis's own export of a song whose last section ends with a silent bar gives no line on import.
    const auto silentEnd = open(song("Piano", {textEvent(0, 0x06, "Verse"), event(3 * kBar, 0xFF, {}, 0x2F)}));
    SL_CHECK(silentEnd.song.endTick() >= 3 * kBar);
    const auto ownSilent = open(midi::compositionToSmf(silentEnd.song, midi::SmfExportVersion::V3));
    for (const char* code : codes) SL_CHECK(lines(ownSilent, code).empty());
    return 0;
}

int chartNamesCase() {
    const auto read = [](const std::string& title, const std::string& marker, const std::string& name) {
        midi::SmfFile f = song(name, {textEvent(0, 0x06, marker)});
        midi::RawTrack first;
        first.events.push_back(textEvent(0, 0x03, title));
        f.tracks.insert(f.tracks.begin(), first);
        return chart::importMidi(midi::writeSmf(f));
    };
    const auto count = [](const chart::ImportResult& r, const std::string& code) {
        for (const auto& d : r.report["diagnostics"].asArray())
            if (d["code"].asString() == code) return d["count"].asInt();
        return std::int64_t{0};
    };
    for (const std::string& name : {kLatin, kWideBig, " Verse\t"s, "Piano"s}) {
        const auto r = read(name, name, name);
        SL_CHECK(r.ok() && text::isValidUtf8(r.chart) && !r.report.contains("names_changed"));
        SL_CHECK(count(r, "chart.import.names_changed") == 0 && count(r, "chart.import.text_unreadable") == 0);
        SL_CHECK(r.chart.find("SONG \"" + text::trim(text::fileText(name)) + "\"") != std::string::npos);
        SL_CHECK(r.chart.find("SECTION \"" + text::trim(text::fileText(name)) + "\"") != std::string::npos);
    }
    const auto changed = read("My \"Song\"", "A;B", "\"");
    SL_CHECK(changed.ok() && count(changed, "chart.import.names_changed") == 3);
    std::string listed;
    for (const auto& n : changed.report["names_changed"].asArray()) listed += n["kind"].asString() + ":" + n["from"].asString() + ">" + n["to"].asString() + "|";
    SL_CHECK(listed.find("title:My \"Song\">My Song|") != std::string::npos && listed.find("section:A;B>A,B|") != std::string::npos &&
             listed.find("lane:\">|") != std::string::npos);
    const auto japanese = read(kShiftJis, "Verse", "Piano");
    SL_CHECK(japanese.ok() && count(japanese, "chart.import.text_unreadable") == 1 && text::isValidUtf8(japanese.chart));
    return 0;
}

int xmlCase() {
    Composition c = open(song("Piano")).song;
    const std::string plain = exporter::toMusicXml(c).value().xml;
    SL_CHECK(plain.find("Piano") != std::string::npos);
    c.tracks.at(0).name = "Pi\x01" "a\x1F" "n\xEF\xBF\xBE" "o\xEF\xBF\xBF";
    SL_CHECK(exporter::toMusicXml(c).value().xml == plain);
    c.tracks.at(0).name = kLatin + " & \x02<" + "\xE6\x9B\xB2";
    const std::string odd = exporter::toMusicXml(c).value().xml;
    SL_CHECK(text::isValidUtf8(odd) && odd.find("&amp; &lt;") != std::string::npos && odd.find('\x02') == std::string::npos);
    c.tracks.at(0).name = kUtf8Name;
    SL_CHECK(exporter::toMusicXml(c).value().xml.find(kUtf8Name) != std::string::npos);
    return 0;
}

int folderCase() {
    for (const char* kept : {"song", "a/song", "./song", "../song", "my song", ".song", "a.b"}) SL_CHECK(nameTheSystemChanges(pathFromUtf8(kept)).empty());
    SL_CHECK(nameTheSystemChanges(std::filesystem::absolute("song")).empty());
#ifdef _WIN32
    const bool changes = true;
#else
    const bool changes = false;  // these systems keep the name as given
#endif
    SL_CHECK(nameTheSystemChanges("song ") == (changes ? "song " : ""));
    SL_CHECK(nameTheSystemChanges("song.") == (changes ? "song." : ""));
    SL_CHECK(nameTheSystemChanges(std::filesystem::path("songs ") / "one") == (changes ? "songs " : ""));
    return 0;
}

int gapCase() {
    for (const Tick gap : {kLongest, kLongest + 1, Tick{500'000'000}, 3 * kLongest}) {
        midi::SmfFile f = song("Piano", {}, 1);
        addNote(f.tracks[0], kBar + gap, kBar + gap + 480, 72);
        f.tracks[0].events.push_back(event(kBar + 2 * gap + 480, 0xFF, {}, 0x2F));  // and the same gap before the end mark
        const auto bytes = midi::writeSmf(f);
        const auto back = midi::readSmf(bytes).value();
        const auto& events = back.tracks.at(0).events;
        SL_CHECK(events.size() == f.tracks[0].events.size() && events.back().tick == kBar + 2 * gap + 480);
        for (std::size_t i = 0; i < events.size(); ++i) SL_CHECK(events[i].tick == f.tracks[0].events[i].tick && events[i].metaType == f.tracks[0].events[i].metaType);
        SL_CHECK(midi::writeSmf(back) == bytes);
        const auto o = midi::openSong(bytes).value();
        SL_CHECK(o.report.droppedMeta == 0 && o.song.tracks.at(0).notes.back().start == kBar + gap);
    }
    // an empty text event that is no step stays
    const auto kept = midi::readSmf(midi::writeSmf(song("Piano", {event(100, 0xFF, {}, 0x01)}))).value();
    SL_CHECK(std::any_of(kept.tracks[0].events.begin(), kept.tracks[0].events.end(), [](const midi::RawEvent& e) { return e.metaType == 0x01; }));
    return 0;
}

int numbersCase() {
    // `line` is line 6 of the chart
    const auto problems = [](const std::string& head, const std::string& line, const std::string& use = "1-1 g") {
        const auto doc = chart::readChart("CHART 3\nSONG \"a\"\nTEMPO 100\n" + head + "\nPAT g BASS\n" + line + "\nSECTION \"A\" bars=1\n" + use + "\nEND OF SONG\n",
                                          chart::Dialect::Funk);
        std::string out = doc.fatal;
        for (const auto& p : doc.problems)
            if (p.message.rfind("note", 0) != 0) out += std::to_string(p.span.line) + ":" + p.message + "|";
        return out;
    };
    const std::string big = "4294967300", tooLarge = "a number above 1000000 is too large for a chart: ";
    SL_CHECK(problems("METRE 4/4", "M E2 16").empty());
    SL_CHECK(problems("SEED " + big, "M E2 16").empty());  // the seed has its own range
    SL_CHECK(problems("METRE " + big + "/4", "M E2 16").find("4:" + tooLarge) != std::string::npos);
    SL_CHECK(problems("METRE 1000000/4+" + big + "/4", "M E2 16").find("4:" + tooLarge) != std::string::npos);
    for (const std::string& line : std::vector<std::string>{"M E2 " + big, "M @" + big + " E2 16", "BAR " + big, "BARS " + big, "PUMP " + big, "CC 1 7 100 " + big + " 1",
                                    "BEND " + big + " 1 1 1", "BAR 99999999999999999999999"})
        SL_CHECK(problems("METRE 4/4", line).find("6:" + tooLarge) != std::string::npos);
    SL_CHECK(problems("METRE 4/4", "N " + big + ":1:E2:90").find("6:") != std::string::npos);
    SL_CHECK(problems("METRE 4/4", "N 1:1:E2:" + big).find("6:") != std::string::npos);
    for (const std::string& option : std::vector<std::string>{" up=" + big, " vel=" + big, " vel=-" + big, " from=" + big, " fade=" + big + ">1"})
        SL_CHECK(problems("METRE 4/4", "M E2 16", "1-1 g" + option).find("8:" + tooLarge) != std::string::npos);
    SL_CHECK(problems("METRE 4/4", "M E2 16", "1-1:" + big + " g").find("8:" + tooLarge) != std::string::npos);
    // a line that is too long although each number is small enough
    SL_CHECK(problems("METRE 4/4", "M E2 900000 E2 900000").find("6:more than 1000000 steps in one line") != std::string::npos);
    SL_CHECK(problems("METRE 4/4", "M E2 1000000").find("too large") == std::string::npos);
    return 0;
}

int write(const std::string& folder) {
    const auto put = [&folder](const char* name, const std::vector<std::uint8_t>& bytes) { return midi::writeFileAtomic(folder + "/" + name, bytes).ok(); };
    SL_CHECK(put("pedal.mid", pedalFile(2)));
    SL_CHECK(put("losses.mid", midi::writeSmf(song(kShiftJis, {textEvent(0, 0x02, "(c) A"), keyEvent(0, -7), event(4 * kBar, 0xFF, {}, 0x2F)}))));
    SL_CHECK(put("plain.mid", midi::writeSmf(song("Piano"))));
    SL_CHECK(put("wide.mid", midi::writeSmf(song("\xFE\xFF\0O\0r\0g\0e\0l"s))));
    SL_CHECK(put("names.mid", midi::writeSmf(song(kLatin, {textEvent(0, 0x06, "A;B")}))));
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(small_losses_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const std::map<std::string, int (*)()> cases = {{"text", textCase}, {"import", importCase}, {"quiet", quietCase}, {"chart_names", chartNamesCase},
                                                    {"xml", xmlCase}, {"folder", folderCase}, {"gap", gapCase}, {"numbers", numbersCase}};
    int rc = 2;
    if (const auto it = cases.find(mode); it != cases.end()) rc = it->second();
    else if (mode == "write" && argc == 3) rc = write(argv[2]);
    if (rc == 0) std::printf("small_losses_check %s: OK\n", mode.c_str());
    return rc;
}
