// MG-4123 core.mg4123.fit: fitting marked words to a part's existing notes (gen::fitLyricToTrack) and writing them as MIDI
// lyric events (midi/lyric_marks.h through compositionToSmf). US3 and US4: the 4/4 songs of US1 AC1-AC2 and the SC-004
// fixtures ('sun-ny 'day on one bar of 6 eighths in 3/4 and in 6/8): groups, note counts, shares and left-out names; every
// note unchanged (SC-001); the entry survives the song's JSON save and load; the export has exactly one FF 05 per set
// syllable at its tick on the part's track, and with those taken out it is byte for byte the export before the fit
// (SC-003); a song without an entry, or with one that does not parse, writes no lyric event and the same bytes (FR-005); an
// entry tick that no longer starts a note is left out, never moved. Planted faults (quickstart.md): skipping the lyric
// events fails the export counts; treating every eighth as strong fails the 3/4 share; dropping the left-out names fails
// the report. FR-008: the export names each syllable it leaves out (how many, which, on which part), numbers the parts as
// the written file does, and says nothing when every syllable is in the file. FR-007: fittedWordsText names the words a
// compile would drop. Planted: an export that leaves a syllable out without a line fails exportNamesMovedSyllables.
// Qt-free, offline. Prints "mg4123_lyric_fit_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/text.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/generators/lyric_fit.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/midi/smf.h"

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

// A song in numerator/denominator whose lead (track 0) plays `count` notes of `step` ticks from tick 0, plus a bass.
mg::Composition melody(int numerator, int denominator, int count, mg::Tick step) {
    mg::Composition c;
    c.timeMap.setMeter(0, numerator, denominator);
    mg::Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = mg::TrackRole::Lead;
    for (int i = 0; i < count; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * step;
        n.duration = step;
        n.pitch = 62 + i;
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks.push_back(lead);
    mg::Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = mg::TrackRole::Bass;
    bass.channel = 1;
    mg::Note n;
    n.id = c.allocateId();
    n.duration = count * step;
    n.pitch = 38;
    n.velocity = 80;
    bass.notes.push_back(n);
    c.tracks.push_back(bass);
    return c;
}

std::string groupsOf(const mg::gen::LyricFit& f) {
    std::string s;
    for (const auto& g : f.groups) s += g.text + ":" + std::to_string(g.notes) + "@" + std::to_string(g.tick) + " ";
    return s;
}

bool hasLine(const mg::gen::LyricFit& f, const std::string& line) {
    for (const auto& l : f.lines())
        if (l == line) return true;
    return false;
}

bool tracksEqual(const mg::Composition& a, const mg::Composition& b) {
    if (a.tracks.size() != b.tracks.size()) return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i)
        if (!(a.tracks[i] == b.tracks[i])) return false;
    return a.chords == b.chords && a.sections == b.sections;
}

std::vector<std::pair<mg::Tick, std::string>> lyricEvents(const mg::midi::RawTrack& t) {
    std::vector<std::pair<mg::Tick, std::string>> out;
    for (const auto& e : t.events)
        if (e.isMeta() && e.metaType == 0x05) out.emplace_back(e.tick, std::string(e.data.begin(), e.data.end()));
    return out;
}

mg::midi::SmfFile withoutLyrics(mg::midi::SmfFile f) {
    for (auto& t : f.tracks) {
        std::vector<mg::midi::RawEvent> kept;
        for (auto& e : t.events)
            if (!(e.isMeta() && e.metaType == 0x05)) kept.push_back(e);
        t.events = kept;
    }
    return f;
}

void fourFour() {
    const std::string words = "'ev-ery 'night I 'call";
    mg::Composition eight = melody(4, 4, 8, 480);
    const mg::Composition before = eight;
    auto f = mg::gen::fitLyricToTrack(eight, eight.tracks[0].id, words);
    EXPECT(f.ok(), "4/4: the fit");
    if (!f.ok()) return;
    EXPECT(groupsOf(f.value()) == "ev:1@0 ery:1@480 night:1@960 I:1@1440 call:4@1920 ", "4/4 eight quarters: " + groupsOf(f.value()));
    EXPECT(f->stressed == 3 && f->stressedOnStrong == 3 && f->share && *f->share == 1.0 && f->leftOut == 0, "4/4: 3 of 3, none left out");
    EXPECT(f->groups[4].bar == 2, "4/4: call starts in bar 2");
    EXPECT(tracksEqual(before, eight), "SC-001: no note changed");
    auto entry = mg::midi::lyricEntryOf(eight, eight.tracks[0].id);
    EXPECT(entry && entry->words == words && entry->events.size() == 5, "the entry is stored");
    EXPECT(eight.metadata.size() == before.metadata.size() + 1 && eight.metadata.count("lyric.track." + std::to_string(eight.tracks[0].id)),
           "only the lyric entry is added");

    // US3 AC1: the entry survives the song's JSON save and load.
    auto loaded = mg::compositionFromJson(mg::Json::parse(mg::toJson(eight).dump()).value());
    EXPECT(loaded.ok() && mg::midi::lyricEntryOf(loaded.value(), eight.tracks[0].id) == entry, "US3 AC1: kept across save and load");

    // US3 AC2 / SC-003: one FF 05 per set syllable at its tick, on the lead's track only; without them the same bytes.
    const auto smf = mg::midi::compositionToSmf(eight);
    const auto events = lyricEvents(smf.tracks[1]);
    EXPECT(events.size() == 5 && events[0] == std::make_pair(mg::Tick{0}, std::string("ev")) && events[4] == std::make_pair(mg::Tick{1920}, std::string("call")),
           "SC-003: the lyric events of the lead (" + std::to_string(events.size()) + ")");
    EXPECT(lyricEvents(smf.tracks[0]).empty() && lyricEvents(smf.tracks[2]).empty(), "SC-003: no lyric event on other tracks");
    const auto plain = mg::midi::writeSmf(mg::midi::compositionToSmf(before));
    EXPECT(mg::midi::writeSmf(withoutLyrics(smf)) == plain, "SC-003: without the lyric events the export of the song before the fit");
    // Order in the file: the lyric before the note-on of the same tick.
    const auto bytes = mg::midi::writeSmf(smf);
    auto back = mg::midi::readSmf(bytes);
    if (back.ok()) {
        const auto& t = back->tracks[1].events;
        std::size_t lyricAt = t.size(), noteAt = t.size();
        for (std::size_t i = 0; i < t.size(); ++i) {
            if (t[i].isMeta() && t[i].metaType == 0x05 && t[i].tick == 1920 && lyricAt == t.size()) lyricAt = i;
            if (!t[i].isMeta() && t[i].kind() == 0x90 && t[i].tick == 1920 && noteAt == t.size()) noteAt = i;
        }
        EXPECT(lyricAt < noteAt, "the lyric event comes before the note-on of its tick");
    } else {
        EXPECT(false, "the written file reads back");
    }

    // FR-005: a song without an entry, or with one that does not parse, writes no lyric event and the same bytes.
    EXPECT(lyricEvents(mg::midi::compositionToSmf(before).tracks[1]).empty(), "FR-005: no entry, no lyric event");
    mg::Composition broken = before;
    broken.metadata["lyric.track." + std::to_string(broken.tracks[0].id)] = "{not json";
    EXPECT(mg::midi::writeSmf(mg::midi::compositionToSmf(broken)) == plain, "an entry that does not parse is ignored");

    // A stale tick: no note starts there any more, so it is left out, never moved.
    mg::Composition stale = before;
    mg::midi::LyricEntry e{"'la-la", {{100, "la"}, {480, "la"}}};
    stale.metadata[mg::midi::lyricEntryKey(stale.tracks[0].id)] = *mg::midi::encodeLyricEntry(e);
    const auto staleEvents = lyricEvents(mg::midi::compositionToSmf(stale).tracks[1]);
    EXPECT(staleEvents.size() == 1 && staleEvents[0].first == 480, "a stale tick is left out, never moved");

    // US1 AC2: four quarters, the fifth syllable is named.
    mg::Composition four = melody(4, 4, 4, 480);
    auto f4 = mg::gen::fitLyricToTrack(four, four.tracks[0].id, words);
    EXPECT(f4.ok() && f4->set == 4 && f4->leftOut == 1 && f4->leftOutText == std::vector<std::string>{"call"} &&
               hasLine(f4.value(), "stress: 2 of 2 stressed syllables on strong beats") && hasLine(f4.value(), "left out: call"),
           "US1 AC2: left out: call");
}

void metresOfThree() {
    const std::string words = "'sun-ny 'day";
    mg::Composition three = melody(3, 4, 6, 240);
    const mg::Composition before3 = three;
    auto f3 = mg::gen::fitLyricToTrack(three, three.tracks[0].id, words);
    EXPECT(f3.ok() && groupsOf(f3.value()) == "sun:1@0 ny:1@240 day:4@480 ", "SC-004 3/4: " + (f3.ok() ? groupsOf(f3.value()) : std::string("refused")));
    EXPECT(f3.ok() && f3->stressedOnStrong == 1 && f3->stressed == 2 && hasLine(f3.value(), "stress: 1 of 2 stressed syllables on strong beats"),
           "SC-004 3/4: 1 of 2 (beat 1 only)");
    EXPECT(tracksEqual(before3, three), "3/4: no note changed");
    mg::Composition six = melody(6, 8, 6, 240);
    auto f6 = mg::gen::fitLyricToTrack(six, six.tracks[0].id, words);
    EXPECT(f6.ok() && groupsOf(f6.value()) == "sun:1@0 ny:2@240 day:3@720 ", "SC-004 6/8: " + (f6.ok() ? groupsOf(f6.value()) : std::string("refused")));
    EXPECT(f6.ok() && f6->stressedOnStrong == 2 && hasLine(f6.value(), "stress: 2 of 2 stressed syllables on strong beats"), "SC-004 6/8: 2 of 2 (eighths 1 and 4)");
    const auto events = lyricEvents(mg::midi::compositionToSmf(six).tracks[1]);
    EXPECT(events.size() == 3 && events[2].first == 720 && events[2].second == "day", "6/8: the lyric events");
}

void refusals() {
    mg::Composition c = melody(4, 4, 4, 480);
    const mg::Composition before = c;
    auto unknown = mg::gen::fitLyricToTrack(c, 999, "'la");
    EXPECT(!unknown.ok() && unknown.error().code == "lyric.fit.unknown_track", "unknown part");
    auto bad = mg::gen::fitLyricToTrack(c, c.tracks[0].id, "a--b");
    EXPECT(!bad.ok() && bad.error().code == "composer.brief.lyrics", "words that cannot be read");
    mg::Composition empty = c;
    empty.tracks[0].notes.clear();
    auto none = mg::gen::fitLyricToTrack(empty, empty.tracks[0].id, "'la");
    EXPECT(!none.ok() && none.error().code == "lyric.fit.no_melody", "a part without notes");
    EXPECT(c.metadata == before.metadata && tracksEqual(before, c), "refusals change nothing");
    auto noMarks = mg::gen::planLyricFit(c, c.tracks[0].id, "la-la");
    EXPECT(noMarks.ok() && !noMarks->share && hasLine(noMarks.value(), "stress: no stress marks were given"), "no stress marks");
    EXPECT(c.metadata == before.metadata, "planLyricFit stores nothing");
}

// FR-008: ev-ery-night-I-call on five notes; the notes of "ery" and "call" move, so their syllables have no note start.
void exportNamesMovedSyllables() {
    mg::Composition c = melody(4, 4, 5, 480);
    const mg::StableId lead = c.tracks[0].id;
    EXPECT(mg::gen::fitLyricToTrack(c, lead, "'ev-ery 'night I 'call").ok(), "FR-008: the fit");
    mg::midi::SmfExportReport whole;
    const auto all = mg::midi::compositionToSmf(c, mg::midi::SmfExportVersion::V3, &whole);
    EXPECT(lyricEvents(all.tracks[1]).size() == 5 && whole.lyricsLeftOut.empty() && whole.lyricLines().empty() &&
               mg::exporter::midiExportReportText("song.mid", whole).empty(),
           "FR-008: every syllable is in the file, so the export says nothing");

    c.tracks[0].notes[1].start += 60;
    c.tracks[0].notes[4].start += 60;
    mg::midi::SmfExportReport rep;
    const auto smf = mg::midi::compositionToSmf(c, mg::midi::SmfExportVersion::V3, &rep);
    EXPECT(lyricEvents(smf.tracks[1]).size() == 3, "FR-008: three of five syllables are written");
    EXPECT(mg::midi::writeSmf(smf) == mg::midi::writeSmf(mg::midi::compositionToSmf(c)), "FR-008: the file is the same with and without a report");
    const std::string line = "track 1 'Lead': 2 fitted syllables left out, no note starts at their place any more: ery (bar 1), call (bar 2)";
    EXPECT(rep.lyricLines() == std::vector<std::string>{line}, "FR-008: how many and which: " + (rep.lyricLines().empty() ? std::string("no line") : rep.lyricLines()[0]));
    const std::vector<std::string> want{"export_report: song.mid items=2", "midi_lyric_left_out: " + line, "export_drop: lyric_left_out=2"};
    EXPECT(mg::exporter::midiExportReportText("song.mid", rep) == want, "FR-008: the lines a person reads after an export");
    EXPECT(mg::exporter::midiExportReportJson(rep)["lines"].size() == 2, "FR-008: the same lines for the MCP export tools");

    // The report file of an export folder: one item per syllable, at its place, dropped; words make no sound.
    const auto drops = mg::exporter::makeExportDropReport(nullptr, {{"song.mid", rep}}, nullptr);
    EXPECT(drops.items.size() == 2 && drops.items[0].kind == "lyric_left_out" && drops.items[0].disposition == "dropped" && drops.items[0].tick == 480 &&
               drops.items[0].detail.find("'ery'") != std::string::npos && drops.items[1].tick == 1920 && drops.items[1].detail.find("'call'") != std::string::npos,
           "FR-008: the report file lists both syllables");
    EXPECT(mg::exporter::dropAudibility("lyric_left_out") == "cosmetic", "FR-008: a left-out word is not heard");

    // At most 50 syllables of a part are named, the rest is counted.
    mg::midi::SmfExportReport many;
    for (int i = 0; i < 52; ++i) many.lyricsLeftOut.push_back({0, "Lead", i * 10, 1, "s" + std::to_string(i)});
    const auto manyLines = many.lyricLines();
    EXPECT(manyLines.size() == 1 && manyLines[0].find(": 52 fitted syllables left out") != std::string::npos &&
               manyLines[0].find("s49 (bar 1) and 2 more") != std::string::npos && manyLines[0].find("s50") == std::string::npos,
           "FR-008: more than 50 on one part");

    // One syllable: singular. A song file without its muted parts counts the parts as written.
    mg::Composition one = melody(4, 4, 4, 480);
    EXPECT(mg::gen::fitLyricToTrack(one, one.tracks[1].id, "'la").ok(), "FR-008: words on the bass");
    one.tracks[1].notes[0].start = 240;
    one.tracks[0].muted = true;
    mg::exporter::ProductionOptions opt;
    opt.excludeMuted = true;
    const auto p = mg::exporter::buildProductionSmf(one, opt);
    EXPECT(p.ok(), "FR-008: the production file");
    if (p.ok())
        EXPECT(mg::exporter::songFileReport(p.value(), opt).lyricLines() ==
                   std::vector<std::string>{"track 1 'Bass': 1 fitted syllable left out, no note starts at its place any more: la (bar 1)"},
               "FR-008: the part number of the written file");
}

// FR-007: the words a compile would drop, by part, short enough for one sentence.
void wordsOfTheSong() {
    mg::Composition c = melody(4, 4, 5, 480);
    EXPECT(mg::midi::fittedWordsText(c).empty(), "FR-007: a song without fitted words has none to name");
    EXPECT(mg::gen::fitLyricToTrack(c, c.tracks[0].id, "'ev-ery 'night I 'call").ok(), "FR-007: the fit");
    EXPECT(mg::midi::fittedWordsText(c) == "Lead: \"'ev-ery 'night I 'call\"", "FR-007: part and words: " + mg::midi::fittedWordsText(c));
    c.tracks[1].name.clear();
    EXPECT(mg::gen::fitLyricToTrack(c, c.tracks[1].id, "'la").ok(), "FR-007: words on the bass");
    EXPECT(mg::midi::fittedWordsText(c) == "Lead: \"'ev-ery 'night I 'call\"; bass: \"'la\"", "FR-007: a part without a name has its role: " + mg::midi::fittedWordsText(c));
    // Long words are cut at a character, never inside one; a line break becomes a space.
    std::string longWords = "one\ntwo, ";  // 9 bytes, so byte 60 is inside a letter
    for (int i = 0; i < 60; ++i) longWords += "\xC3\xA9";
    c.metadata.erase(mg::midi::lyricEntryKey(c.tracks[1].id));
    c.metadata[mg::midi::lyricEntryKey(c.tracks[0].id)] = *mg::midi::encodeLyricEntry({longWords, {{0, "one"}}});
    const std::string cut = mg::midi::fittedWordsText(c);
    EXPECT(cut.rfind("Lead: \"one two, \xC3\xA9", 0) == 0 && cut.size() < 90 && cut.substr(cut.size() - 4) == "...\"" && mg::text::isValidUtf8(cut), "FR-007: long words: " + cut);
    // An entry that cannot be read holds no words to name; an entry of a part that is gone is still named.
    c.metadata[mg::midi::lyricEntryKey(c.tracks[0].id)] = "{not json";
    EXPECT(mg::midi::fittedWordsText(c).empty(), "FR-007: an entry that cannot be read");
    c.metadata.clear();
    c.metadata[mg::midi::lyricEntryKey(9999)] = *mg::midi::encodeLyricEntry({"la", {{0, "la"}}});
    EXPECT(mg::midi::fittedWordsText(c) == "a removed part: \"la\"", "FR-007: the words of a removed part: " + mg::midi::fittedWordsText(c));
    for (mg::StableId id = 10000; id < 10005; ++id) c.metadata[mg::midi::lyricEntryKey(id)] = *mg::midi::encodeLyricEntry({"la", {{0, "la"}}});
    const std::string six = mg::midi::fittedWordsText(c);
    EXPECT(six.size() > 14 && six.substr(six.size() - 14) == "; 2 more parts", "FR-007: at most four parts are quoted: " + six);
    EXPECT(mg::midi::droppedWordsText("").empty() &&
               mg::midi::droppedWordsText("Lead: \"la\"") == "The words fitted to the melody were dropped (Lead: \"la\"); the version before this one keeps them.",
           "FR-007: the sentence after a compile");
}

}  // namespace

MG_TEST_MAIN(mg4123_lyric_fit_check) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    fourFour();
    metresOfThree();
    refusals();
    exportNamesMovedSyllables();
    wordsOfTheSong();
    if (g_failures) {
        std::printf("mg4123_lyric_fit_check: FAIL %d check(s)\n", g_failures);
        return 1;
    }
    std::printf("mg4123_lyric_fit_check: OK\n");
    return 0;
}
