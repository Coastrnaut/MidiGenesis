// MG-4136 Qt-free check: the offline way from a brief to a plan follows a length given in the text (contracts/length.md of
// specs/4136-mg-4136-offline-plan-follows-length). Each mode prints "plan_length_check: OK" or "N failures".
//   plan_length_check stated            US1: 90 seconds, 3 minutes and 32 bars give a plan of that length that names it; the
//                                       bar phrases of a part of a song are no song length; 20 typed texts (the reader's
//                                       three of 22 December among them) and the note that keeps the default length
//   plan_length_check default           US2: no length, a field that wins, lengths out of range: today's draft, rows "default";
//                                       a brief saved with the field set is marked, so the cleared field gives the text's length
//   plan_length_check replay FILE.json  US3: unmarked and 2-marked briefs (and the stored fixture FILE) keep today's draft
//   plan_length_check planted FILE.json the planted faults (today's fixed 20 bars, a stored brief read the new way) are caught
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/plan_report.h"

namespace {
using namespace mg;
int failures = 0;
bool quiet = false;
void check(bool ok, const std::string& what) {
    if (ok) return;
    if (!quiet) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

composer::SongBrief newBrief(const std::string& text) {
    composer::SongBrief b;
    b.prompt = text;
    composer::markNewBrief(b);
    return b;
}

using Drafter = std::function<orch::PlanDraft(const composer::SongBrief&)>;
const Drafter realDraft = [](const composer::SongBrief& b) { return composer::planDraftFromBrief(b); };

int sectionBars(const std::vector<orch::PlanSection>& s) {
    int n = 0;
    for (const auto& x : s) n += x.bars;
    return n;
}

// The steps of the offline planner (SongSessionPlanner::planOffline) on a draft, without a workspace.
struct Planned {
    bool ok = false;
    int bars = 0;
    std::size_t sections = 0;
    std::vector<orch::PlanPart> rows;
};
Planned planOffline(const orch::PlanDraft& base) {
    orch::CompositionBrief full;
    full.text = base.brief.prompt;
    full.reading = base.defaults.reading;
    full.tempo = static_cast<double>(base.brief.tempoBpm);
    full.meter = std::make_pair(base.brief.meterNumerator, base.brief.meterDenominator);
    if (base.brief.targetSeconds > 0) full.durationSeconds = static_cast<double>(base.brief.targetSeconds);
    else if (const int bars = sectionBars(base.sections); bars > 0)
        full.durationSeconds = std::clamp(orch::estimatePlanSeconds(bars, base.brief.tempoBpm, base.brief.meterNumerator, base.brief.meterDenominator), 2.0, 1200.0);
    Planned out;
    auto lead = orch::planComposition(full);
    if (!lead.ok()) return out;
    auto text = mgl::formatText(lead.plan->plan);
    if (!text.ok()) return out;
    auto checked = orch::checkLlmPlanReply(*text.text, base);
    if (!checked.ok) return out;
    out.ok = true;
    out.bars = sectionBars(checked.draft.sections);
    out.sections = checked.draft.sections.size();
    out.rows = checked.translation;
    return out;
}
const orch::PlanPart* row(const Planned& p, const std::string& part) {
    for (const auto& r : p.rows)
        if (r.part == part) return &r;
    return nullptr;
}
int barsOf(int seconds, const orch::PlanDraft& d) {  // a length in seconds as bars at the draft's tempo and metre
    const double beats = seconds * d.brief.tempoBpm / 60.0, perBar = d.brief.meterNumerator * 4.0 / d.brief.meterDenominator;
    return static_cast<int>(std::lround(beats / perBar));
}

// US1 (SC-001, SC-002): the three forms. Returns how many of the three plans have the stated length.
int stated(const Drafter& draft) {
    struct Case {
        const char* text;
        int seconds, bars;
        const char* rowBrief;
    };
    int kept = 0;
    for (const Case& c : {Case{"a calm piano piece, 90 seconds", 90, 0, "90 s"}, Case{"a slow jazz tune, 3 minutes", 180, 0, "180 s"},
                          Case{"a 32 bar song in 4/4", 0, 32, "32 bars"}}) {
        const auto b = newBrief(c.text);
        check(b.reading == static_cast<int>(ai::leastReadingLikeNewest(c.text)), std::string("'") + c.text + "' is marked with the reading of a new brief");
        const auto d = draft(b);
        const auto p = planOffline(d);
        check(p.ok, std::string("'") + c.text + "' is planned offline");
        if (!p.ok) continue;
        const int want = c.bars ? c.bars : barsOf(c.seconds, d);
        const bool near = std::abs(p.bars - want) <= static_cast<int>(std::max<std::size_t>(1, p.sections));
        check(near, std::string("'") + c.text + "' gives " + std::to_string(p.bars) + " bars, want " + std::to_string(want) + " within one per section");
        if (near) ++kept;
        const auto* r = row(p, "length");
        check(r && r->brief == c.rowBrief && r->result == orch::kPartKept,
              std::string("'") + c.text + "' names its length: " + (r ? r->brief + " / " + r->plan + " / " + r->result : std::string("no length row")));
    }
    // Bar counts of a part of the song, or no length at all.
    for (const char* t : {"8 bars of intro then a groove", "a 4 bar fill before the chorus", "16 bars each", "a 4-bar intro", "3/4 bar lines",
                          "1.5 bars", "0 bars", "3000 bars", "a bar band", "barsoom"})
        check(!composer::lengthFromText(t, ai::kNewestRequestReading).any(), std::string("'") + t + "' states no song length");
    const auto len = composer::lengthFromText("a 12-bar Blues, 12 bars long", ai::kNewestRequestReading);
    check(len.bars == 12 && len.text == "12 bars", "'12 bars long' is the song length, not the form name, got '" + len.text + "'");
    const auto both = composer::lengthFromText("32 bars, about 2 minutes", ai::kNewestRequestReading);
    check(!both.any(), "two lengths for the whole song that differ give none (the default, with the note)");
    return kept;
}

// The reader's finding of 22 December: bar counts count as the song's length only where the text says so; a stated time wins
// over a form name; in doubt the default length stays and lengthNote says so.
using LengthReader = std::function<composer::StatedLength(const std::string&)>;
const LengthReader realLength = [](const std::string& t) { return composer::lengthFromText(t, ai::kNewestRequestReading); };
void lengthTable(const LengthReader& read) {
    struct Row {
        const char* text;
        int seconds, bars;  // 0, 0: no length for the whole song
    };
    // every text of the readings of 22 and 23 December, the earlier tables and the made-up ones (the table for the reader:
    // MidiGenesis-tmp/rechecks/alias-lengths-table.md, with today's main beside each)
    const Row rows[] = {
        {"a 12-bar blues, 3 minutes", 180, 0},
        {"change the chord every 4 bars", 0, 0},
        {"drums enter after 8 bars", 0, 0},
        {"a 12-bar blues in A", 0, 0},
        {"slow blues, a 12 bar shuffle with a 4-bar intro", 0, 0},
        {"a drum fill every 8 bars, 2 minutes", 120, 0},
        {"switch to the chorus after 16 bars", 0, 0},
        {"the bass drops out for 2 bars before the drop", 0, 0},
        {"repeat the 4-bar riff twice", 0, 0},
        {"build up over 16 bars into the chorus", 0, 0},
        {"two 8 bar phrases per verse", 0, 0},
        {"funk in E minor, 32 bars", 0, 32},
        {"32 bars long, slow and dark", 0, 32},
        {"64 bars in total", 0, 64},
        {"a dark techno track, 48 bars overall", 0, 48},
        {"the song is 40 bars", 0, 40},
        {"a 32-bar song in 4/4", 0, 32},
        {"a groove for 24 bars, drums enter after 8 bars", 0, 0},
        {"length: 56 bars", 0, 56},
        {"8 bars of drums, then a 16-bar track", 0, 16},
        {"a 32-bar funk song", 0, 32},
        {"a 64 bar techno track", 0, 64},
        {"a 16-bar house loop", 0, 16},
        {"give me 32 bars", 0, 32},
        {"make it 32 bars", 0, 32},
        {"I want 64 bars", 0, 64},
        {"Intro: 8 bars, verse: 16 bars, chorus: 16 bars", 0, 0},
        {"intro (8 bars), verse (16 bars)", 0, 0},
        {"an intro lasting 8 bars", 0, 0},
        {"the intro is 8 bars long", 0, 0},
        {"an outro that runs 4 bars", 0, 0},
        {"built on a 2-bar groove", 0, 0},
        {"start with a drum groove for 8 bars, then add bass", 0, 0},
        {"a 3-minute song", 180, 0},
        {"a 90-second jingle", 90, 0},
        {"2 minutes 30 seconds", 150, 0},
        {"two and a half minutes", 150, 0},
        {"a 30 second intro", 0, 0},
        {"a 48-bar trance track with a 16-bar breakdown", 0, 48},
        {"verse 8 bars, chorus 8 bars, 40 bars in total", 0, 40},
        {"an 8 bar intro and a 3 minute song", 180, 0},
        {"two 16-bar verses and a 4-bar outro", 0, 0},
        {"a short jingle, about 30 seconds", 30, 0},
        {"make the track 64 bars long", 0, 64},
        {"fade out over the last 8 bars, 2 minutes", 120, 0},
        {"a song of 24 bars with a 4 bar intro", 0, 24},
        {"the chorus repeats every 8 bars", 0, 0},
        {"a three minute ballad", 180, 0},
        {"drums only for the first 4 bars, then 28 bars of full band", 0, 0},
        {"keep it under 2 minutes", 120, 0},
        {"a 12-bar blues played three times", 0, 0},
        {"the bridge, 8 bars", 0, 0},
        {"32 bars, about 2 minutes", 0, 0},
        {"a 32 bar song, 32 bars long", 0, 32},
        {"lofi at 90 beats a minute, 2 minutes", 120, 0},
        {"the second verse, 8 bars, 52 bars in total", 0, 52},
        {"a calm piano piece, 90 seconds", 90, 0},
        {"a slow jazz tune, 3 minutes", 180, 0},
        {"a 32 bar song in 4/4", 0, 32},
        {"8 bars of intro then a groove", 0, 0},
        {"a 4 bar fill before the chorus", 0, 0},
        {"16 bars each", 0, 0},
        {"a 4-bar intro", 0, 0},
        {"3/4 bar lines", 0, 0},
        {"1.5 bars", 0, 0},
        {"0 bars", 0, 0},
        {"3000 bars", 0, 0},
        {"a bar band", 0, 0},
        {"barsoom", 0, 0},
        {"a 12-bar Blues, 12 bars long", 0, 12},
        {"a calm piano piece, 5000 seconds", 0, 0},
        {"a calm piano piece, 32 bars", 0, 32},
        {"Intro: 8 bars, verse: 16 bars, and something open: 28 bars of full band", 0, 0},
        {"a 32-bar song with an 8-bar intro", 0, 32},
        {"A lighter jazz piece in waltz time, please, F major at 154 BPM, running 52 bars. Elegant rather than showy: a melodic head played warmly, room for an improvised-sounding middle, and a gentle landing.", 0, 52},
        {"Rock arrangement brief. Key: A mixolydian, which gives that flat-seventh swagger. Metre 4/4, tempo 145 BPM, total length 52 bars. Sequence: a 4-bar intro on drums and bass; verse one for 8 bars; the chorus for 8 bars; the second verse, 8 bars; the chorus again, 8 bars; a guitar solo over 8 bars; and a final chorus of 8 bars to finish loud.", 0, 52},
        {"Compose a relaxed jazz waltz in B-flat major, 3/4 at 88 BPM, 52 bars overall. Form: a 4-bar intro from the piano alone, then the head stated over 16 bars, a solo chorus of 16 bars over the same changes, and the head again for 16 bars to close. The melody needs a clear, singable shape so its return is easy to recognise.", 0, 52},
        {"I want a second guitar on top", 0, 0},
        {"a rock song that has a second drummer", 0, 0},
        {"a 3 minute rock song, I want a second guitar", 180, 0},
        {"a rock song with a second guitar", 0, 0},
        {"a song using a 4-bar bassline", 0, 0},
        {"a techno track built on a 2-bar drum beat", 0, 0},
        {"a track based on a 4 bar melody", 0, 0},
        {"a song in 8 bar blocks", 0, 0},
        {"a funk track where the bass plays alone for 4 bars", 0, 0},
        {"a song that starts on drums for 8 bars", 0, 0},
        {"the song modulates 8 bars before the end", 0, 0},
        {"keep the bass out for 8 bars", 0, 0},
        {"give the drums 4 bars alone", 0, 0},
        {"the melody runs 8 bars", 0, 0},
        {"a hundred and twenty seconds", 120, 0},
        {"a song of a hundred and twenty bars", 0, 120},
        {"1 minute 30 seconds", 90, 0},
        {"3 min 30 sec", 210, 0},
        {"a 3 minute 30 second song", 210, 0},
        {"a pop song with intro, verse and chorus, 3 minutes", 180, 0},
        {"funk in E minor with a big bridge, 32 bars", 0, 32},
        {"rock with a guitar solo, 2 minutes", 120, 0},
        {"a 3 minute lofi beat", 180, 0},
        {"a 2-minute waltz", 120, 0},
        {"2 minutes of ambient music", 120, 0},
        {"3 minutes at 120 bpm", 180, 0},
        {"32 bars in E minor", 0, 32},
        {"house at 120 bpm 32 bars", 0, 32},
        {"a 3 minute drum and bass track", 180, 0},
        {"a 3 minute solo piano piece", 180, 0},
        {"32 bars: intro 8, verse 16, outro 8", 0, 32},
        {"a pop song with a 30 second intro", 0, 0},
        {"a minute change in the bridge", 0, 0},
        {"wait a minute, make it funky", 0, 0},
        {"a 4 minute house track with a 16 bar intro and a 32 bar breakdown", 240, 0},
        {"64 bars of deep house", 0, 64},
        {"the intro should be 16 bars, the outro 8 bars", 0, 0},
        {"a 96-bar progressive trance track", 0, 96},
        {"two and a half minutes of jazz", 150, 0},
        {"a 45 second jingle for a podcast", 45, 0},
        {"loop the 2-bar riff for 16 bars", 0, 0},
        {"add a 4-bar fill every 16 bars", 0, 0},
        {"one minute", 60, 0},
        {"the drop hits after 32 bars", 0, 0},
        {"72 bars, dark techno", 0, 72},
        {"a 16-bar solo for the sax", 0, 0},
        {"write a 3 minute song for piano and strings", 180, 0},
        {"compose 32 bars for string quartet", 0, 32},
        {"the verse lasts 16 bars and the chorus 8 bars", 0, 0},
        {"keep the hats going for 4 bars, then stop", 0, 0},
        {"128 bars of techno at 130 bpm", 0, 128},
        {"bass enters at bar 9", 0, 0},
        {"a 4 bar drum intro", 0, 0},
        {"a five minute ambient piece", 300, 0},
        {"a 2 minute intro", 0, 0},
        {"a 2 minute intro, 4 minute song", 240, 0},
        {"40 bars, the first 8 bars are drums only", 0, 40},
        {"every 4 bars the chord changes", 0, 0},
        {"the second chorus, 16 bars", 0, 0},
        {"a 24-bar blues song", 0, 24},
        {"a song with 3 verses of 16 bars", 0, 0},
        {"start with 8 bars of piano", 0, 0},
        {"it should be about 3 minutes long", 180, 0},
        {"the track should run 32 bars", 0, 32},
        {"the guitar solo runs 16 bars", 0, 0},
        {"a 1 bar count-in", 0, 0},
        {"two 8-bar verses", 0, 0},
        {"a 32 bar AABA form", 0, 0},
        {"48 bars please", 0, 48},
        {"90 seconds of lofi", 90, 0},
        {"after 2 minutes the beat drops", 0, 0},
        {"a 10 second silence at the end", 0, 0},
        {"5 seconds", 5, 0},
        {"a song lasting two and a half minutes", 150, 0},
        // the third reader's finding of 23 December: a unit right after the digits
        {"3min techno", 180, 0},
        {"a 2min track", 120, 0},
        {"2mins of jazz", 120, 0},
        {"90sec, lofi", 90, 0},
        {"32bars of funk", 0, 32},
    };
    for (const Row& r : rows) {
        const auto got = read(r.text);
        const bool ok = r.seconds ? got.seconds && *got.seconds == r.seconds && !got.bars
                                  : r.bars ? got.bars && *got.bars == r.bars && !got.seconds : !got.any();
        check(ok, std::string("'") + r.text + "' gives " + (got.seconds ? std::to_string(*got.seconds) + " s" : got.bars ? std::to_string(*got.bars) + " bars"
                                                                                                                        : std::string("no length")) +
                      ", want " + (r.seconds ? std::to_string(r.seconds) + " s" : r.bars ? std::to_string(r.bars) + " bars" : std::string("no length")));
    }
}
void lengthNotes() {
    const std::string tail = "; write one length for the whole song, such as \"32 bars long\" or \"3 minutes\", to set it";
    const std::string every = composer::lengthNote(newBrief("change the chord every 4 bars"));
    check(every == "note: the plan keeps the default length, as the text gives no length for the whole song: \"4 bars\" (a repeat or a form)" + tail,
          "the note on 'every 4 bars': " + every);
    const std::string parts = composer::lengthNote(newBrief("Intro: 8 bars, verse: 16 bars, and something open: 28 bars of full band"));
    check(parts.find(": \"8 bars\" (a part of the song), \"16 bars\" (a part of the song), \"28 bars\" (unclear);") != std::string::npos,
          "the note names each length with what it belongs to: " + parts);
    const std::string two = composer::lengthNote(newBrief("32 bars, about 2 minutes"));
    check(two.find("several lengths for the whole song that differ: \"32 bars\" (the whole song), \"2 minutes\" (the whole song)") != std::string::npos,
          "the note on two lengths that differ: " + two);
    // the lead's rule 3: never a time from an article, and a song under 10 seconds is always said
    check(composer::lengthNote(newBrief("I want a second guitar on top")).empty() && !composer::lengthFromText("I want a second guitar on top", ai::kNewestRequestReading).any(),
          "'a second guitar' is no time and gets no note");
    check(composer::lengthNote(newBrief("5 seconds")).rfind("note: the plan follows \"5 seconds\", a song of only 5 second(s)", 0) == 0,
          "a song under 10 seconds is said: " + composer::lengthNote(newBrief("5 seconds")));
    check(composer::lengthNote(newBrief("a song using a 4-bar bassline")).find("\"4-bar\" (a part of the song)") != std::string::npos,
          "'a song using a 4-bar bassline': the note names the bassline's length as a part's");
    check(composer::lengthNote(newBrief("a calm piano piece, 5000 seconds")).find("\"5000 seconds\" (outside 1 to 2048 bars or 1 second to 60 minutes)") != std::string::npos,
          "a length out of range is named");
    for (const char* t : {"funk in E minor, 32 bars", "a 12-bar blues, 3 minutes", "a calm piano piece", "a 48-bar trance track with a 16-bar breakdown"})
        check(composer::lengthNote(newBrief(t)).empty(), std::string("'") + t + "' gets no length note");
    auto field = newBrief("change the chord every 4 bars");
    field.durationSeconds = 60;
    check(composer::lengthNote(field).empty(), "a brief with a duration field gets no length note");
    composer::SongBrief stored;  // without a reading field: the note too, as every reading keeps the default length
    stored.prompt = "change the chord every 4 bars";
    check(composer::lengthNote(stored) == every, "an unmarked brief with 'every 4 bars' gets the same note: " + composer::lengthNote(stored));
    stored.prompt = "a jazz waltz, running 52 bars";  // the newest reading finds a length: the reading note speaks instead
    check(composer::lengthNote(stored).empty() && composer::readingNote(stored).find("keeps the default length, not \"52 bars\"") != std::string::npos,
          "an unmarked brief with a length gets the reading note, not the length note");
    const auto m = composer::lengthMentions("a 32-bar song with an 8-bar intro");
    check(m.size() == 2 && m[0].owner == composer::LengthOwner::Song && m[1].owner == composer::LengthOwner::Part && m[1].text == "8-bar",
          "lengthMentions: the song's length and the intro's");
    const auto d = composer::planDraftFromBrief(newBrief("a 12-bar blues, 3 minutes"));
    check(d.brief.targetSeconds == 180 && d.defaults.statedBars == 0, "'a 12-bar blues, 3 minutes' plans 180 s, got " + std::to_string(d.brief.targetSeconds));
    const auto e = composer::planDraftFromBrief(newBrief("Intro: 8 bars, verse: 16 bars, chorus: 16 bars"));
    check(e.sections == orch::defaultPlanDraft().sections && e.defaults.statedBars == 0, "parts' lengths keep the default sections");
}

// The lead's rule 4 (23 December): midigenesis_ws compose --brief takes the length the plan and the note take. A route maps a
// brief to the bars of the song compose makes (the sum of its request's sections).
using ComposeRoute = std::function<int(const composer::SongBrief&)>;
int requestBars(const composer::SongBrief& b) {
    const auto r = composer::requestFromBrief(b, 1);
    if (!r.ok()) return -1;
    int bars = 0;
    for (const auto& s : r.value().sections) bars += s.bars;
    return bars;
}
const ComposeRoute realCompose = [](const composer::SongBrief& b) { return requestBars(b); };
void composeAgrees(const ComposeRoute& route) {
    const int plain = route(newBrief("a pop song"));
    const auto timed = [&](int seconds) {  // the same brief with the length field set
        auto field = newBrief("a pop song");
        field.durationSeconds = seconds;
        return route(field);
    };
    check(plain > 0 && timed(180) > 0 && timed(30) != timed(180), "the length field changes what compose makes");
    struct Row { const char* text; int seconds, bars; };  // 0, 0: the default length
    const Row rows[] = {{"a pop song with a 30 second intro", 0, 0}, {"a pop song, 32 bars, about 2 minutes", 0, 0}, {"a 3-minute pop song", 180, 0},
                        {"a pop song, two and a half minutes", 150, 0}, {"a 32-bar pop song", 0, 32}, {"a pop song using a 4-bar bassline", 0, 0},
                        {"a pop song with intro, verse and chorus, 3 minutes", 180, 0}, {"a pop song, 2 minutes 30 seconds", 150, 0}};
    for (const Row& r : rows) {
        const int got = route(newBrief(r.text)), want = r.seconds ? timed(r.seconds) : r.bars ? r.bars : plain;
        check(got == want, std::string("compose of '") + r.text + "' makes " + std::to_string(got) + " bars, want " + std::to_string(want));
    }
}

// The reader's finding of 22 December: a brief saved with its length field set is marked when its text states a length, so
// once the field is cleared the text's length is the plan's length, not ignored without a word.
void fieldMark(const std::function<void(composer::SongBrief&)>& mark) {
    composer::SongBrief f;
    f.prompt = "a calm piano piece, 32 bars";
    f.durationSeconds = 60;
    mark(f);
    check(f.reading == static_cast<int>(ai::leastReadingLikeNewest(f.prompt)), "a brief with its length field set is marked when its text states a length");
    check(composer::planDraftFromBrief(f).brief.targetSeconds == 60, "while the field is set it wins");
    f.durationSeconds.reset();
    const auto d = composer::planDraftFromBrief(f);
    check(sectionBars(d.sections) == 32 && d.defaults.statedBars == 32, "the field cleared: the text's 32 bars are the plan's length, got " +
                                                                          std::to_string(sectionBars(d.sections)));
    composer::SongBrief none;  // the field set and no length in the text: nothing to mark
    none.prompt = "a calm piano piece";
    none.durationSeconds = 60;
    mark(none);
    check(!none.reading, "a brief whose text states no length is not marked for the field");
}

// US2 (SC-003): without a length, with the field, out of range: today's draft and "default" section rows.
void defaults() {
    const orch::PlanDraft usual = orch::defaultPlanDraft();
    for (const char* t : {"a calm piano piece", "a calm piano piece, 5000 seconds", "a calm piano piece, 3000 bars"}) {
        const auto d = composer::planDraftFromBrief(newBrief(t));
        check(d.sections == usual.sections && d.brief.targetSeconds == 0 && d.defaults.sections && d.defaults.statedBars == 0,
              std::string("'") + t + "' keeps the default 20 bars");
        const auto p = planOffline(d);
        check(p.ok && !row(p, "length"), std::string("'") + t + "' has no length row");
        bool allDefault = p.ok;
        int sectionRows = 0;
        for (const auto& r : p.rows)
            if (r.part.rfind("section ", 0) == 0) {
                ++sectionRows;
                allDefault = allDefault && r.result == orch::kPartDefault;
            }
        check(allDefault && sectionRows == 3, std::string("'") + t + "': every section row says default");
    }
    auto b = newBrief("a calm piano piece, 32 bars");
    b.durationSeconds = 60;
    const auto d = composer::planDraftFromBrief(b);
    check(d.brief.targetSeconds == 60 && d.sections == usual.sections && d.defaults.statedBars == 0, "the duration field wins over the text");
    fieldMark([](composer::SongBrief& x) { composer::markNewBrief(x); });
}

// US3 (SC-004): stored briefs keep today's draft; the one without a field gets the note.
void replay(const Drafter& draft, const std::string& fixture) {
    const orch::PlanDraft usual = orch::defaultPlanDraft();
    composer::SongBrief unmarked;
    unmarked.prompt = "a calm piano piece, 90 seconds";
    composer::SongBrief marked = unmarked;
    marked.reading = 2;
    for (const auto* b : {&unmarked, &marked}) {
        const auto d = draft(*b);
        check(d.sections == usual.sections && d.brief.targetSeconds == 0 && d.defaults.statedBars == 0 && d.defaults.sections,
              std::string("a stored brief (reading ") + (b->reading ? "2" : "none") + ") keeps today's draft");
    }
    check(composer::readingNote(unmarked).find("its plan keeps the default length, not \"90 seconds\"") != std::string::npos,
          "the stored brief's note names the length: " + composer::readingNote(unmarked));
    check(composer::readingNote(marked).empty(), "a 2-marked brief gets no note");
    std::ifstream in(fixture, std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    auto stored = composer::parseBrief(text.str());
    check(stored.ok() && !stored.value().reading && !stored.value().durationSeconds, "the fixture " + fixture + " is a stored brief without a reading");
    if (stored.ok()) {
        const auto d = draft(stored.value());
        check(d.sections == usual.sections && d.brief.targetSeconds == 0, "the fixture keeps today's 20 bars although its text says 52 bars");
        auto renewed = stored.value();
        renewed.reading = static_cast<int>(ai::kNewestRequestReading);
        check(sectionBars(composer::planDraftFromBrief(renewed).sections) == 52, "the fixture marked as a new request plans 52 bars");
    }
}

void runPlanted(const std::string& fixture) {
    struct Plant {
        const char* name;
        std::function<void()> run;
    };
    int plantedKept = 3;
    const std::vector<Plant> plants = {
        {"a brief with its length field set is not marked (the reader's finding)", [&] {
             fieldMark([](composer::SongBrief& x) {
                 if (!x.durationSeconds) composer::markNewBrief(x);  // the earlier rule: the length counts only without the field
             });
         }},
        {"a unit right after the digits is not read (the third reader's finding)", [&] {
             lengthTable([](const std::string& t) {
                 for (std::size_t i = 1; i < t.size(); ++i)
                     if (std::isdigit(static_cast<unsigned char>(t[i - 1])) && std::isalpha(static_cast<unsigned char>(t[i]))) return composer::StatedLength{};
                 return realLength(t);
             });
         }},
        {"the first N bars is the song's length (the reader's finding)", [&] {
             lengthTable([](const std::string& t) {
                 composer::StatedLength len;
                 for (std::size_t i = 0; i < t.size(); ++i) {
                     if (!std::isdigit(static_cast<unsigned char>(t[i])) || (i > 0 && std::isdigit(static_cast<unsigned char>(t[i - 1])))) continue;
                     std::size_t j = i;
                     while (j < t.size() && std::isdigit(static_cast<unsigned char>(t[j]))) ++j;
                     const std::size_t k = j < t.size() && (t[j] == ' ' || t[j] == '-') ? j + 1 : j;
                     if (t.compare(k, 3, "bar") == 0) {
                         len.bars = std::atoi(t.substr(i, j - i).c_str());
                         return len;
                     }
                 }
                 return realLength(t);
             });
         }},
        {"compose follows the prompt compiler's time (today's main)", [&] {
             composeAgrees([](const composer::SongBrief& b) {
                 auto old = b;
                 if (const auto d = ai::compilePrompt(b.prompt).durationSeconds) old.durationSeconds = *d;
                 return requestBars(old);
             });
         }},
        {"today's fixed 20 bars", [&] {
             plantedKept = stated([](const composer::SongBrief& b) {
                 auto old = b;
                 old.reading.reset();  // the earlier reading: the text's length is not read
                 return composer::planDraftFromBrief(old);
             });
         }},
        {"a stored brief read the new way", [&] {
             replay([](const composer::SongBrief& b) {
                 auto renewed = b;
                 renewed.reading = static_cast<int>(ai::kNewestRequestReading);
                 return composer::planDraftFromBrief(renewed);
             }, fixture);
         }},
    };
    for (const auto& p : plants) {
        const int before = failures;
        quiet = true;
        p.run();
        quiet = false;
        const int caught = failures - before;
        failures = before;
        std::printf("planted %s: %d failing checks\n", p.name, caught);
        if (caught == 0) {
            std::printf("FAIL planted fault not caught: %s\n", p.name);
            ++failures;
        }
    }
    check(plantedKept == 0, "the planted fixed 20 bars keeps " + std::to_string(plantedKept) + " of the 3 lengths, want 0");  // SC-001
}
}  // namespace

MG_TEST_MAIN_ARGS(plan_length_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "stated";
    const std::string fixture = argc > 2 ? argv[2] : "";
    if (mode == "stated") {
        check(stated(realDraft) == 3, "3 of 3 stated lengths are the plan's length");
        lengthTable(realLength);
        lengthNotes();
        composeAgrees(realCompose);
    } else if (mode == "default") {
        defaults();
    } else if (mode == "replay") {
        replay(realDraft, fixture);
    } else if (mode == "planted") {
        runPlanted(fixture);
    } else {
        std::printf("plan_length_check: unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) { std::printf("plan_length_check: %d failures\n", failures); return 1; }
    std::printf("plan_length_check: OK\n");
    return 0;
}
