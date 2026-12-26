// MG-3948 Qt-free check: request words are read as whole words (contracts/reading.md of
// specs/3948-mg-3948-request-words-whole-words). Each mode prints "prompt_words_check: OK" or "N failures".
//   prompt_words_check whole     US1 + US2: the ten sharp keys ask for no part; the word table (plurals, joined forms,
//                                mood, creativity, complexity, hyphens, digits, letters outside plain English)
//   prompt_words_check readback  US3: 30 made-up requests name the same instruments in the plan and in the read-back
//   prompt_words_check replay    US4: an unmarked stored brief replays with the earlier reading and gets the note; a marked
//                                brief reads whole words; an unknown mark is refused; markNewBrief keeps every other brief
//   prompt_words_check metre     MG-3952 US1 + US2: note values are no metre; 0/4 and 33/4 give no metre and one conflict
//   prompt_words_check metre-agree   MG-3952 US3: the studio's and the command line's reader agree on 20 made-up requests
//   prompt_words_check metre-replay  MG-3952 US4: an unmarked or 2-marked brief keeps 1/16 as its metre and gets the note
//   prompt_words_check tempo / refusal / correction   MG-4134 US1-US3 (and AC-4 in the tempo table); refusal also: a brief
//                                names its refusals and corrections (composer::requestNotes)
//   prompt_words_check tempo-agree   MG-4134 FR-004: the studio's and the command line's tempo of 20 new briefs
//   prompt_words_check tempo-replay  MG-4134 US5: unmarked and 2-marked briefs keep the earlier tempo and refusal rules
//   prompt_words_check planted   each planted fault (substring search restored, plurals dropped, mood as a substring, only
//                                the planner corrected, the new reading for a stored brief) makes its check fail
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <functional>
#include <cmath>
#include <set>
#include <tuple>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/brief_readback.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/export/package.h"
#include "midigenesis/theory/theory.h"

namespace {
using namespace mg;
int failures = 0;
bool quiet = false;
void check(bool ok, const std::string& what) {
    if (ok) return;
    if (!quiet) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

using Reader = std::function<ai::ConstraintSet(const std::string&)>;

std::set<TrackRole> partsOf(const ai::ConstraintSet& c) {
    std::set<TrackRole> out;
    auto plan = ai::planFromConstraints(c, 1);
    if (!plan.ok()) return out;
    for (const auto& t : plan.value().tracks) out.insert(t.role);
    return out;
}

std::string roles(const std::vector<TrackRole>& rs) {
    std::string out;
    for (auto r : rs) out += (out.empty() ? "" : ",") + roleName(r);
    return out;
}

// US1: a key written with a sharp asks for no part; the parts equal those of the same request without a key.
void sharpKeys(const Reader& read) {
    const auto plain = partsOf(read("jazz"));
    for (const char* tonic : {"C", "D", "F", "G", "A"})
        for (const char* mode : {"major", "minor"}) {
            const std::string text = std::string("jazz in ") + tonic + " sharp " + mode;
            const auto c = read(text);
            check(c.instruments.empty(), "'" + text + "' states no instrument, got " + roles(c.instruments));
            check(partsOf(c) == plain, "'" + text + "' has the parts of 'jazz'");
        }
    check(partsOf(read("jazz in C sharp minor")) == partsOf(read("jazz in D minor")), "C sharp minor and D minor give the same parts");
}

struct Row { const char* text; std::vector<TrackRole> parts; const char* mood; double creativity; double complexity; };

// US2: the word table.
void wordTable(const Reader& read) {
    const std::vector<Row> rows = {
        {"arp in C sharp minor", {TrackRole::Arpeggio}, "", 0.5, 0.5},
        {"guitars", {TrackRole::Guitar}, "", 0.5, 0.5},
        {"two horns", {TrackRole::Brass}, "", 0.5, 0.5},
        {"a bassline and an arpeggiated synth", {TrackRole::Arpeggio, TrackRole::Bass}, "", 0.5, 0.5},
        {"drummers and a guitarist", {TrackRole::Drums, TrackRole::Guitar}, "", 0.5, 0.5},
        {"piano-led tune with the guitar's riff", {TrackRole::Piano, TrackRole::Guitar}, "", 0.5, 0.5},
        {"leading", {}, "", 0.5, 0.5},
        {"turkeys", {}, "", 0.5, 0.5},
        {"thorn", {}, "", 0.5, 0.5},
        {"intense", {}, "", 0.5, 0.5},
        {"wilderness", {}, "", 0.5, 0.5},
        {"808bass and arpège", {}, "", 0.5, 0.5},
        {"darker, sadly simpler", {}, "", 0.5, 0.5},
        {"a dark and sad tune", {}, "dark", 0.5, 0.5},
        {"wild and very complex", {}, "", 0.85, 0.9},
        {"very, complex", {}, "", 0.5, 0.8},
        {"simple traditional song", {}, "", 0.2, 0.2},
        {"strings, strings and chords", {TrackRole::Strings, TrackRole::Chords}, "", 0.5, 0.5},
        {"", {}, "", 0.5, 0.5},
    };
    for (const auto& r : rows) {
        const auto c = read(r.text);
        check(c.instruments == r.parts, std::string("'") + r.text + "' parts " + roles(c.instruments) + ", want " + roles(r.parts));
        check(c.mood.value_or("") == r.mood, std::string("'") + r.text + "' mood '" + c.mood.value_or("") + "', want '" + r.mood + "'");
        check(c.creativity == r.creativity, std::string("'") + r.text + "' creativity " + std::to_string(c.creativity));
        check(c.complexity == r.complexity, std::string("'") + r.text + "' complexity " + std::to_string(c.complexity));
    }
}

const std::vector<std::string>& madeUp() {
    static const std::vector<std::string> texts = {
        "jazz in C sharp minor", "jazz in F sharp major with piano", "a pop song with guitars and keys", "sharp synth arpeggios in techno",
        "a leading melody over strings", "drumming in the rain, ambient", "bassline driven funk", "lofi with a pad and a lead",
        "wilderness folk with flutes", "brass and horns for a march", "a harpsichord piece", "progressive trance in G sharp minor",
        "keys and woodwinds", "a sparse thorny drone", "percussion only", "chords and a trumpet", "a turkey trot with piano",
        "dark house in A sharp minor", "an arpeggiator and subbass", "the guitarist plays alone", "strings swell, piano answers",
        "an intense rock song", "drumkit groove, synthbass", "a harp in D sharp minor", "classical with flute and strings",
        "a sharp-edged lead", "pads and arps", "ambient textures", "hip hop with a drumbeat", "a bassist and a drummer"};
    return texts;
}

std::vector<TrackRole> rolesOfWords(const std::vector<std::string>& words) {
    std::vector<TrackRole> out;
    for (const auto& w : words)
        for (const auto& [kw, role] : ai::instrumentWords())
            if (kw == w && std::find(out.begin(), out.end(), role) == out.end()) out.push_back(role);
    return out;
}

// US3: the read-back names exactly the instruments the planner used. `readBackWords` is what the read-back lists.
void readBackSame(const std::function<std::vector<std::string>(const std::string&)>& readBackWords) {
    int checked = 0;
    for (const auto& text : madeUp()) {
        const auto planned = ai::compileNewPrompt(text).instruments;
        auto want = planned;
        auto got = rolesOfWords(readBackWords(text));
        std::sort(want.begin(), want.end());
        std::sort(got.begin(), got.end());
        check(got == want, "'" + text + "': plan " + roles(planned) + ", read-back " + roles(got));
        ++checked;
    }
    check(checked == 30, "30 made-up requests");
}

std::vector<std::string> readBackSpan(const std::string& text) {
    auto r = ai::briefReadBack(text, {}, 1);
    if (!r.ok()) return {"<error>"};
    for (const auto& f : r.value().fields)
        if (f.field == "instruments") {
            if (f.source != "stated") return {};
            std::vector<std::string> out;
            std::string part;
            for (const char ch : f.span + ",") {
                if (ch == ',') { if (!part.empty()) out.push_back(part); part.clear(); }
                else if (ch != ' ') part += ch;
            }
            return out;
        }
    return {"<no field>"};
}

std::string requestText(const composer::SongBrief& b) {
    auto r = composer::requestFromBrief(b, 1);
    return r.ok() ? exporter::requestToJson(r.value()).dump() : "error " + r.error().code;
}

// US4: stored briefs. `replayed` composes a stored brief (the product: requestFromBrief of the brief as it is).
void replay(const std::function<std::string(const composer::SongBrief&)>& replayed) {
    // The request of an unmarked brief equals the one made with the earlier reading, arpeggio included.
    composer::SongBrief stored;
    stored.prompt = "jazz in C sharp minor";
    auto earlier = ai::compilePrompt(stored.prompt, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current, ai::RequestReading::Earlier);
    check(std::find(earlier.instruments.begin(), earlier.instruments.end(), TrackRole::Arpeggio) != earlier.instruments.end(),
          "the earlier reading finds 'arp' in 'sharp'");
    auto oldRequest = composer::requestFromBrief(stored, 1);
    check(oldRequest.ok() && std::find(oldRequest.value().roles.begin(), oldRequest.value().roles.end(), TrackRole::Arpeggio) != oldRequest.value().roles.end(),
          "the stored brief keeps its arpeggio");
    check(replayed(stored) == requestText(stored), "the stored brief replays as made");
    // The parsed file without "reading" is the same brief, and its note names the word read inside another word.
    auto parsed = composer::parseBrief(R"({"schema": "mg.composer.brief/1", "prompt": "jazz in C sharp minor", "instruments": [], "constraints": []})");
    check(parsed.ok() && !parsed.value().reading, "a file without the mark parses unmarked");
    const std::string note = parsed.ok() ? composer::readingNote(parsed.value()) : "";
    check(note == "note: this brief file has no \"reading\" field, so it is read as when it was stored: \"arp\" counts inside \"sharp\"; "
                  "add \"reading\": 3 to read it as a new request",
          "the note: '" + note + "'");
    // A marked brief reads whole words.
    auto marked = composer::parseBrief(R"({"schema": "mg.composer.brief/1", "prompt": "jazz in C sharp minor", "instruments": [], "constraints": [], "reading": 2})");
    check(marked.ok() && marked.value().reading == 2, "the mark 2 is read");
    if (marked.ok()) {
        check(composer::readingNote(marked.value()).empty(), "a marked brief gets no note");
        auto r = composer::requestFromBrief(marked.value(), 1);
        check(r.ok() && std::find(r.value().roles.begin(), r.value().roles.end(), TrackRole::Arpeggio) == r.value().roles.end(), "a marked brief has no arpeggio");
        check(composer::parseBrief(composer::canonicalBriefText(marked.value())).value() == marked.value(), "the mark survives the round trip");
    }
    // An unknown mark is refused with a typed error; nothing is made.
    for (const char* bad : {"1", "0", "99", "2.5", "\"2\"", "null"}) {
        auto b = composer::parseBrief(std::string(R"({"schema": "mg.composer.brief/1", "prompt": "x", "reading": )") + bad + "}");
        check(!b.ok() && b.error().code == "composer.brief.reading", std::string("mark ") + bad + " refused: " + (b.ok() ? "accepted" : b.error().code));
    }
    // markNewBrief: marks a text whose readings differ; keeps every other brief byte for byte.
    composer::SongBrief fresh;
    fresh.prompt = "jazz in C sharp minor";
    composer::markNewBrief(fresh);
    check(fresh.reading == static_cast<int>(ai::leastReadingLikeNewest(fresh.prompt)), "a new text with 'sharp' is marked");
    check(composer::parseBrief(R"({"schema": "mg.composer.brief/1", "prompt": "x", "reading": 4})").ok(), "the newest mark is read");
    for (const char* text : {"jazz in D minor with piano", "", "a dark waltz in 3/4"}) {
        composer::SongBrief b;
        b.prompt = text;
        const std::string before = composer::briefHash(b);
        composer::markNewBrief(b);
        check(!b.reading && composer::briefHash(b) == before, std::string("'") + text + "' keeps its hash");
        check(composer::readingNote(b).empty(), std::string("'") + text + "' gets no note");
    }
    composer::SongBrief timed;  // MG-4136: a length in words is new to this reading, so the text is marked
    timed.prompt = "a dark waltz in 3/4, two minutes";
    composer::markNewBrief(timed);
    check(timed.reading == static_cast<int>(ai::leastReadingLikeNewest(timed.prompt)), "a new text with a length in words is marked");
    // The offline plan of a draft made from the brief reads the text as the brief says.
    const int newest = static_cast<int>(ai::leastReadingLikeNewest(fresh.prompt));
    check(composer::planDraftFromBrief(stored).defaults.reading == 1 && composer::planDraftFromBrief(fresh).defaults.reading == newest,
          "the plan draft carries the brief's reading");
    check(composer::toCompositionBrief(stored).reading == 1 && composer::toCompositionBrief(fresh).reading == newest, "the lead composer brief carries it");
}

// ---------------- MG-3952: note values are no metre ----------------
struct MeterRow { const char* text; int n, d; const char* source; };
std::string meterOf(const ai::ConstraintSet& c) { return c.meter ? std::to_string(c.meter->first) + "/" + std::to_string(c.meter->second) : "none"; }

// US1 + US2: the metre table, and the impossible metres.
void meterTable(const Reader& read) {
    const std::vector<MeterRow> rows = {
        {"techno with 1/16 hats", 0, 0, ""}, {"in 6/8", 6, 8, "explicit"}, {"7/8 with 1/8 notes in the bass", 7, 8, "explicit"},
        {"1/8 notes over a 7/8 groove", 7, 8, "explicit"}, {"1/16-note hats", 0, 0, ""}, {"1/8 bass line", 0, 0, ""},
        {"1/16 closed hi-hats", 0, 0, ""}, {"steady 1/8 swung hats", 0, 0, ""}, {"a 6/8 arp", 6, 8, "explicit"}, {"a 3/4 roll", 3, 4, "explicit"},
        {"3/16 notes", 0, 0, ""}, {"1/16th notes", 0, 0, ""}, {"a 50/50 mix", 0, 0, ""}, {"on 12/25/2026", 0, 0, ""}, {"1/3 louder", 0, 0, ""},
        {"waltz with 1/8 hats", 3, 4, "inherited"}, {"in 3/4 and later 6/8", 3, 4, "explicit"}, {"Funk at 100 BPM with 1/16 hats", 0, 0, ""},
        {"12/8 bass line blues", 12, 8, "explicit"}, {"1/16 triplets in 5/4", 5, 4, "explicit"}, {"a jig in 6 / 8", 6, 8, "explicit"},
    };
    for (const auto& r : rows) {
        const auto c = read(r.text);
        const std::string want = r.n ? std::to_string(r.n) + "/" + std::to_string(r.d) : "none";
        check(meterOf(c) == want && c.meterSource == r.source, std::string("'") + r.text + "' metre " + meterOf(c) + " (" + c.meterSource + "), want " + want);
    }
    auto plan = ai::planFromConstraints(read("techno with 1/16 hats"), 1);
    check(plan.ok() && plan.value().meterNumerator == 4 && plan.value().meterDenominator == 4, "'techno with 1/16 hats' is planned in 4/4");
    for (const char* text : {"a song in 0/4", "a song in 33/4"}) {
        const auto c = read(text);
        int named = 0;
        const std::string fraction = std::string(text).substr(10), line = "metre " + fraction + " in the text is not used: a metre has 1 to 32 beats";
        for (const auto& x : c.conflicts) named += x.find(fraction) != std::string::npos ? 1 : 0;
        check(std::count(c.conflicts.begin(), c.conflicts.end(), line) == 1, std::string("'") + text + "': the whole line \"" + line + "\"");
        check(!c.meter && named == 1, std::string("'") + text + "': metre " + meterOf(c) + ", " + std::to_string(named) + " conflict(s) naming it");
        // MG-3952 T015, FR-004: the whole sentence that a person reads
        const std::string sentence = "metre " + std::string(text).substr(10) + " in the text is not used: a metre has 1 to 32 beats";
        check(std::count(c.conflicts.begin(), c.conflicts.end(), sentence) == 1, std::string("'") + text + "': the conflict reads: " + sentence);
        // The studio (`studio song generate`) prints no conflict lines: its one note is the list of words without effect.
        composer::SongBrief b;
        b.prompt = text;
        composer::markNewBrief(b);
        const std::string fraction = std::string(text).substr(10), line = composer::unusedWordsText(composer::unusedBriefWords(b));
        check(line == "no effect on this song: " + fraction, std::string("'") + text + "': the studio's note reads: " + line);
        for (const auto& note : composer::requestNotes(b)) check(note.find(fraction) == std::string::npos, "the studio names " + fraction + " twice: " + note);
    }
}

const std::vector<std::string>& meterRequests() {
    static const std::vector<std::string> texts = {
        "techno with 1/16 hats", "in 6/8", "a jig", "waltz", "waltz in 4/4", "a 1/1 pulse", "in 3/32", "7/8 with 1/8 notes", "1/8 notes in 7/8",
        "3/16 notes in 4/4", "a 6/8 arp", "1/16 closed hi-hats", "on 12/25", "a song in 0/4", "a 50/50 mix", "12/8 shuffle", "1/2 time feel",
        "5/4 with 1/16 swung hats", "a 3/4 roll", "plain pop"};
    return texts;
}

// US3: the studio's reader (a new brief's metre) and the command line's reader agree. `studio` gives the studio's metre.
void readersAgree(const std::function<std::optional<composer::Meter>(const std::string&)>& studio) {
    int n = 0;
    for (const auto& t : meterRequests()) {
        const auto c = ai::compileNewPrompt(t);
        const auto m = studio(t);
        const std::string a = meterOf(c), b = m ? std::to_string(m->numerator) + "/" + std::to_string(m->denominator) : "none";
        check(a == b, "'" + t + "': command line " + a + ", studio " + b);
        ++n;
    }
    check(n == 20, "20 made-up requests");
}

std::optional<composer::Meter> studioMeter(const std::string& t) {
    composer::SongBrief b;
    b.prompt = t;
    composer::markNewBrief(b);  // what the brief panel does with a typed text
    const auto c = composer::toCompositionBrief(b);
    const auto pb = composer::toPlanBrief(b);
    const auto viaPlan = composer::meterFromText(t, composer::briefReading(b));
    check(c.meter.has_value() == viaPlan.has_value() && (!viaPlan || (pb.meterNumerator == viaPlan->numerator && pb.meterDenominator == viaPlan->denominator)),
          "'" + t + "': the composition brief and the plan brief agree");
    if (!c.meter) return std::nullopt;
    return composer::Meter{c.meter->first, c.meter->second};
}

std::string meterOfRequest(const composer::SongBrief& b) {
    auto r = composer::requestFromBrief(b, 1);
    if (!r.ok()) return "error " + r.error().code;
    return std::to_string(r.value().meterNumerator) + "/" + std::to_string(r.value().meterDenominator);
}

// US4: stored briefs keep their metre rule.
void meterReplay(const std::function<std::string(const composer::SongBrief&)>& replayed) {
    composer::SongBrief stored;
    stored.prompt = "techno with 1/16 hats";
    check(replayed(stored) == requestText(stored), "the unmarked brief replays as made");
    check(meterOfRequest(stored) == "1/16", "the unmarked brief keeps 1/16, got " + meterOfRequest(stored));
    const std::string note = composer::readingNote(stored);
    check(note == "note: this brief file has no \"reading\" field, so it is read as when it was stored: \"1/16\" is the metre; add \"reading\": 3 to read it as a new request",
          "the note: '" + note + "'");
    composer::SongBrief two = stored;
    two.reading = 2;
    check(meterOfRequest(two) == "1/16" && composer::readingNote(two).empty(), "a brief marked 2 keeps the metre rule it was stored with");
    composer::SongBrief three = stored;
    three.reading = 3;
    check(meterOfRequest(three) == "4/4", "a brief marked 3 has no metre from 1/16 (the genre's 4/4), got " + meterOfRequest(three));
    composer::SongBrief fresh = stored;
    composer::markNewBrief(fresh);
    check(fresh.reading == 3, "a new text with 1/16 is marked 3");
    composer::SongBrief studioOnly;
    studioOnly.prompt = "in 3/32";  // only the studio's earlier reader took it
    composer::markNewBrief(studioOnly);
    check(studioOnly.reading == 3, "a text that only the studio's earlier reader reads differently is marked");
}

// ---------------- MG-4134: tempo words, refusals, corrections ----------------
std::string tempoOf(const ai::ConstraintSet& c) { return c.tempo ? ai::formatBpm(*c.tempo) : "none"; }
int linesWith(const ai::ConstraintSet& c, const std::string& part) {
    int n = 0;
    for (const auto& x : c.conflicts) n += x.find(part) != std::string::npos ? 1 : 0;
    return n;
}

// US1: the spoken tempo form.
void tempoTable(const Reader& read) {
    const std::vector<std::pair<const char*, const char*>> rows = {
        {"funk at one forty BPM", "140"}, {"one eighty bpm drum and bass", "180"}, {"one seventy-four beats per minute", "174"},
        {"forty BPM", "40"}, {"one hundred forty bpm", "140"}, {"ninety bpm", "90"}, {"one forty-five bpm", "145"}, {"two ten bpm", "210"},
        {"one forty", "none"}, {"one-twenty bpm house", "120"}, {"one hundred and forty bpm", "140"}, {"Funk at 100 BPM with 1/16 hats", "100"}};
    for (const auto& [text, want] : rows) {
        const auto c = read(text);
        check(tempoOf(c) == want, std::string("'") + text + "' tempo " + tempoOf(c) + ", want " + want);
    }
    const auto funk = read("Funk at 100 BPM with 1/16 hats");  // AC-4 (MG-3952)
    auto plan = ai::planFromConstraints(funk, 1);
    check(plan.ok() && plan.value().meterNumerator == 4 && plan.value().meterDenominator == 4 && plan.value().tempo == 100.0,
          "'Funk at 100 BPM with 1/16 hats' is planned in 4/4 at 100 BPM");
}

// US2: refusals.
void refusalTable(const Reader& read) {
    struct RefusalRow { const char* text; std::vector<TrackRole> stated, refused; const char* named; };
    const std::vector<RefusalRow> rows = {
        {"ambient without an arpeggio", {}, {TrackRole::Arpeggio}, "\"without an arpeggio\""},
        {"lo-fi beat without drums", {}, {TrackRole::Drums}, "\"without drums\""},
        {"drums and no bass", {TrackRole::Drums}, {TrackRole::Bass}, "\"no bass\""},
        {"minus the strings, more piano", {TrackRole::Piano}, {TrackRole::Strings}, "\"minus the strings\""},
        {"without a doubt, heavy drums", {TrackRole::Drums}, {}, ""},
        {"not too much bass", {TrackRole::Bass}, {}, ""},
        {"no drums at first, drums later", {TrackRole::Drums}, {}, ""},
        // Only blanks or one hyphen stand between the refusal and the part (research's finding of 25 December).
        {"house at 120 bpm, no, drums up front", {TrackRole::Drums}, {}, ""},
        {"no. Drums and bass", {TrackRole::Drums, TrackRole::Bass}, {}, ""},
        {"a no-drums intro", {}, {TrackRole::Drums}, "\"no drums\""},
        {"ballad without\ndrums", {}, {TrackRole::Drums}, "\"without drums\""},
        // A refused two-word name does not ask for the part its last word names.
        {"jazz without electric bass", {}, {TrackRole::Bass}, "\"without electric bass\""},
        {"jazz without an acoustic piano", {}, {TrackRole::Piano}, "\"without an acoustic piano\" is not understood: the text cannot leave a part out, so acoustic piano may still play"},
        {"rock, no violin lead", {}, {TrackRole::Lead, TrackRole::Strings}, "\"no violin lead\""},
        {"jazz without electric bass, more bass later", {TrackRole::Bass}, {}, "\"without electric bass\""},
        {"no sitar", {}, {TrackRole::Guitar}, "\"no sitar\""},
        {"no violin at first, violin later", {}, {}, ""},
    };
    for (const auto& row : rows) {
        const auto c = read(row.text);
        const std::set<TrackRole> got(c.instruments.begin(), c.instruments.end());
        for (auto role : row.stated) check(got.count(role) == 1, std::string("'") + row.text + "' states " + roleName(role));
        for (auto role : row.refused) check(got.count(role) == 0, std::string("'") + row.text + "' does not state " + roleName(role));
        const int lines = linesWith(c, "is not understood: the text cannot leave a part out");
        const int named = *row.named ? linesWith(c, row.named) : 0;
        check(lines == (*row.named ? 1 : 0) && named == (*row.named ? 1 : 0),
              std::string("'") + row.text + "': " + std::to_string(lines) + " refusal line(s), " + std::to_string(named) + " naming it");
    }
    auto plan = ai::planFromConstraints(read("ambient without an arpeggio"), 1);
    check(plan.ok() && std::none_of(plan.value().tracks.begin(), plan.value().tracks.end(), [](const ai::TrackPlan& t) { return t.notes == "added from prompt"; }),
          "no part is added from the text for 'without an arpeggio'");
    // Every catalogued instrument, refused with "without" and with "no": the plan is the one of the same text without the
    // name, no request is made and one line names the refusal.
    auto plain = read("ambient piece");
    ai::readAsNewBrief(plain);
    const auto base = ai::planFromConstraints(plain, 1);
    int names = 0;
    for (const auto& i : theory::instruments()) {
        std::string name = i.name;
        std::replace(name.begin(), name.end(), '_', ' ');
        ++names;
        for (const char* refusal : {"without ", "no "}) {
            const std::string text = "ambient piece " + std::string(refusal) + name;
            auto c = read(text);
            ai::readAsNewBrief(c);
            const auto got = ai::planFromConstraints(c, 1);
            check(c.instrumentRequests.empty() && c.instruments.empty(), "'" + text + "' asks for no instrument");
            bool same = got.ok() && base.ok() && got.value().tracks.size() == base.value().tracks.size();
            for (std::size_t t = 0; same && t < got.value().tracks.size(); ++t)
                same = got.value().tracks[t].role == base.value().tracks[t].role && got.value().tracks[t].instrument == base.value().tracks[t].instrument;
            check(same, "'" + text + "' plans the parts of 'ambient piece'");
            const int lines = linesWith(c, "is not understood: the text cannot leave a part out");
            check(lines == 1, "'" + text + "': " + std::to_string(lines) + " refusal line(s), want 1");
        }
    }
    check(names == 20, std::to_string(names) + " catalogued names read, want 20");
    // The names that are only reported (no catalogued program) and one asked for again.
    for (const char* n : {"sitar", "banjo", "harp", "mandolin", "ukulele", "organ", "accordion", "saxophone", "sax", "oboe", "bassoon", "harmonica",
                          "bagpipes", "marimba", "xylophone", "tuba", "trombone"})
        for (const char* refusal : {"without ", "no "}) {
            const auto c = read(std::string("ambient piece ") + refusal + n);
            check(c.instrumentRequests.empty() && linesWith(c, std::string("\"") + refusal + n + "\" is not understood") == 1, std::string("'") + refusal + n + "' is refused and named");
        }
    const auto later = read("no violin at first, violin later");
    check(later.instrumentRequests.size() == 1 && later.instrumentRequests.front().instrument == "violin", "a name asked for again is a request");
}

// US3: corrections.
void correctionTable(const Reader& read) {
    const std::vector<std::tuple<const char*, const char*, const char*>> rows = {
        {"house at 120 bpm, no, 126", "126", "tempo 120 corrected to 126"},
        {"at 100 bpm, sorry, 104 bpm", "104", "tempo 100 corrected to 104"},
        {"90 bpm, I mean 96", "96", "tempo 90 corrected to 96"},
        {"120 bpm, no, 126, no, 128", "128", "tempo 120 corrected to 128"},
        {"100 bpm then 120 bpm", "100", ""},
        {"120 bpm, no drums", "120", ""},
        {"tempo 80, actually 84", "84", "tempo 80 corrected to 84"},
        // A number after a correction word that is not a tempo: the first tempo stays (the reader's finding of 22 December).
        {"techno at 130 BPM, no 808 drums", "130", ""},
        {"120 bpm, no 16 bar intro", "120", ""},
        {"house at 120 bpm, make that 32 bars", "120", ""},
        {"house at 124 bpm, no 909 cowbell", "124", ""},
        {"funk at 100 bpm, no 16th note hats", "100", ""},
        {"garage at 132 bpm, no 808s please", "132", ""},
        {"rock at 120 bpm, no 2 guitars", "120", ""},
        {"swing at 120 bpm, no 80 percent swing", "120", ""},
        {"120 bpm, no 12 bars of drums", "120", ""},
        {"100 bpm, I mean 350", "100", "\"I mean 350\" is not read as a new tempo, so the tempo stays 100"},
        {"trap at 140 bpm, rather 70 (half time)", "140", "\"rather 70\" is not read as a new tempo, so the tempo stays 140"},
        // The second reader's texts of 22 December: "no" before a tempo refuses it; several words of correction; a sentence end.
        {"house at 124 BPM, no 140 bpm stuff", "124", "\"no 140 bpm\" is not read as a new tempo, so the tempo stays 124"},
        {"120 bpm, no, make that 126", "126", "tempo 120 corrected to 126"},
        {"120 bpm, no wait, 126", "126", "tempo 120 corrected to 126"},
        {"120 bpm. No, 126.", "126", "tempo 120 corrected to 126"},
        {"a hundred and twenty bpm, deep house", "120", ""},
        // ... and more typed texts
        {"hip hop at 90 bpm, wait, 92 bpm", "92", "tempo 90 corrected to 92"},
        {"ballad at 70 bpm, make it 66", "66", "tempo 70 corrected to 66"},
        {"blues at 90 bpm, actually 12/8 feel", "90", ""},
        {"techno at 128 bpm, no 4/4 kick", "128", ""},
        {"reggae at 75 bpm - no, 80.", "80", "tempo 75 corrected to 80"},
        {"punk at 180 bpm, no 200 bpm would be too much", "180", "\"no 200 bpm\" is not read as a new tempo, so the tempo stays 180"},
        // a refused tempo never counts, also before the tempo that does
        {"not 140 bpm, 90 bpm", "90", "\"not 140 bpm\" is refused, so it is not the tempo"},
        {"no 100 bpm please, 128 bpm", "128", "\"no 100 bpm\" is refused, so it is not the tempo"},
        {"a slow groove, not 60 bpm but 70 bpm", "70", "\"not 60 bpm\" is refused, so it is not the tempo"},
        // ... and a correction that is one: a unit, or the end of its phrase.
        {"drum and bass at 174 bpm, actually 172.", "172", "tempo 174 corrected to 172"},
        {"lofi at 80 bpm, actually 85 bpm with vinyl crackle", "85", "tempo 80 corrected to 85"},
        {"120 bpm, no, 126!", "126", "tempo 120 corrected to 126"},
        {"disco at 118 bpm, sorry, 122; four on the floor", "122", "tempo 118 corrected to 122"},
        // the second reader's texts of 23 December: a word after the number, a bracket or a dash before "no", "why not"
        {"120 bpm, no, 126 instead", "126", "tempo 120 corrected to 126"},
        {"120 bpm, make that 126 please", "126", "tempo 120 corrected to 126"},
        {"120 bpm, actually 126 is better", "120", "\"actually 126\" is not read as a new tempo, so the tempo stays 120"},
        {"120 bpm (no, 126)", "126", "tempo 120 corrected to 126"},
        {"120 bpm \xE2\x80\x94 no, 126", "126", "tempo 120 corrected to 126"},
        {"120 bpm\nno, 126", "126", "tempo 120 corrected to 126"},
        {"house at 124 bpm, no 140 bpm", "140", "tempo 124 corrected to 140"},
        {"why not 120 bpm with a funky bass?", "120", ""},
        {"hundred and twenty bpm, deep house", "120", ""}};
    for (const auto& [text, want, line] : rows) {
        const auto c = read(text);
        const int corrected = linesWith(c, " corrected to ");
        check(tempoOf(c) == want, std::string("'") + text + "' tempo " + tempoOf(c) + ", want " + want);
        const auto studio = composer::tempoFromText(text, ai::kNewestRequestReading);  // FR-004: the studio's reader agrees
        check(studio && ai::formatBpm(*studio) == want, std::string("'") + text + "': the studio's tempo " +
                                                                                  (studio ? ai::formatBpm(*studio) : std::string("none")));
        const bool isCorrection = std::string(line).find(" corrected to ") != std::string::npos;
        const int unread = linesWith(c, " is not read as a new tempo") + linesWith(c, " is refused, so it is not the tempo");
        check(*line ? linesWith(c, line) == 1 && corrected == (isCorrection ? 1 : 0) && unread == (isCorrection ? 0 : 1) : corrected == 0 && unread == 0,
              std::string("'") + text + "': the correction line");
        if (*line) check(linesWith(c, "several tempi") == 0, std::string("'") + text + "': a correction is not several tempi");
    }
    check(linesWith(read("100 bpm then 120 bpm"), "several tempi") == 1, "'100 bpm then 120 bpm' keeps the several-tempi line");
    // the second reader: "120 bpm, no, let's do 126 bpm" keeps 120, and the request notes (read-back, brief ways) say so
    const auto lets = read("120 bpm, no, let's do 126 bpm");
    const auto notes = ai::requestNoteLines(lets);
    check(tempoOf(lets) == "120" && std::any_of(notes.begin(), notes.end(), [](const std::string& n) { return n.rfind("several tempi stated", 0) == 0; }),
          "'120 bpm, no, let's do 126 bpm': the request notes name the several tempi");
}

const std::vector<std::string>& tempoRequests() {
    static const std::vector<std::string> texts = {
        "funk at one forty BPM", "one eighty bpm", "one seventy-four beats per minute", "forty BPM", "ninety bpm", "120 bpm, no, 126",
        "at 100 bpm, sorry, 104 bpm", "90 bpm, I mean 96", "tempo 92", "BPM: 128 house", "lofi beat around 92bpm", "100 bpm then 120 bpm",
        "dotted quarter = 60", "two ten bpm", "a 1990s pop song", "plain pop", "one hundred twenty bpm", "Tempo 100.5 BPM", "84 beats a minute",
        "one forty-five bpm"};
    return texts;
}

// US5 / FR-004: the studio's reader and the command line agree on the tempo of a new brief.
void tempoReadersAgree(const std::function<std::optional<double>(const std::string&)>& studio) {
    int n = 0;
    for (const auto& t : tempoRequests()) {
        const auto c = ai::compileNewPrompt(t);
        const std::optional<double> cli = c.tempo && *c.tempo >= 20 && *c.tempo <= 300 ? c.tempo : std::nullopt;
        const auto got = studio(t);
        check(cli == got, "'" + t + "': command line " + (cli ? ai::formatBpm(*cli) : "none") + ", studio " + (got ? ai::formatBpm(*got) : "none"));
        ++n;
    }
    check(n == 20, "20 made-up requests");
    // C1 (analyze): the studio's planner reads the refusal by the brief's reading too
    composer::SongBrief b;
    b.prompt = "lo-fi beat without drums";
    composer::markNewBrief(b);
    const auto lead = ai::compilePrompt(b.prompt, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current,
                                        static_cast<ai::RequestReading>(composer::toCompositionBrief(b).reading));
    check(std::find(lead.instruments.begin(), lead.instruments.end(), TrackRole::Drums) == lead.instruments.end(),
          "the studio's planner does not state refused drums");
}

std::optional<double> studioTempo(const std::string& t) {
    composer::SongBrief b;
    b.prompt = t;
    composer::markNewBrief(b);  // what the brief panel does with a typed text
    const auto c = composer::toCompositionBrief(b);
    const auto pb = composer::toPlanBrief(b);
    check(!c.tempo || pb.tempoBpm == static_cast<int>(std::lround(*c.tempo)), "'" + t + "': the composition brief and the plan brief agree");
    return c.tempo;
}

// US5: stored briefs keep the tempo and refusal rules they were stored with.
void tempoReplay(const std::function<std::string(const composer::SongBrief&)>& replayed) {
    struct StoredRow { const char* text; const char* tempo; const char* note; };
    const std::vector<StoredRow> rows = {
        {"funk at one forty BPM", "40", "\"forty BPM\" is 40 BPM"},
        {"house at 120 bpm, no, 126", "120", "\"120 bpm\" is 120 BPM"},
        {"lo-fi beat without drums", "", "\"without drums\" asks for drums"}};
    for (const auto& row : rows) {
        composer::SongBrief stored;
        stored.prompt = row.text;
        check(replayed(stored) == requestText(stored), std::string("'") + row.text + "': the unmarked brief replays as made");
        auto r = composer::requestFromBrief(stored, 1);
        if (*row.tempo) check(r.ok() && r.value().tempo && ai::formatBpm(*r.value().tempo) == row.tempo, std::string("'") + row.text + "' keeps " + row.tempo + " BPM");
        else check(r.ok() && std::find(r.value().roles.begin(), r.value().roles.end(), TrackRole::Drums) != r.value().roles.end(), std::string("'") + row.text + "' keeps its drums");
        const std::string note = composer::readingNote(stored);
        check(note.find(row.note) != std::string::npos, std::string("'") + row.text + "': the note names " + row.note + ": '" + note + "'");
        composer::SongBrief two = stored;
        two.reading = 2;
        check(requestText(two) == requestText(stored) || std::string(row.text).find("sharp") != std::string::npos,
              std::string("'") + row.text + "': a brief marked 2 keeps the earlier tempo and refusal rules");
        composer::SongBrief fresh = stored;
        composer::markNewBrief(fresh);
        check(fresh.reading == 3, std::string("'") + row.text + "': a new text is marked 3");
    }
    composer::SongBrief studio;
    studio.prompt = "funk at one forty BPM";
    check(composer::toCompositionBrief(studio).tempo == std::optional<double>(40.0), "an unmarked studio brief keeps the studio's earlier tempo");
}

// A planted reader: whole words as the new reading, but without plurals or joined forms.
ai::ConstraintSet noPlurals(const std::string& text) {
    auto c = ai::compileNewPrompt(text);
    c.instruments.clear();
    std::string s;
    for (char ch : text) s += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    std::vector<std::string> words;
    std::string w;
    for (char ch : s + " ") {
        if (std::isalnum(static_cast<unsigned char>(ch)) || static_cast<unsigned char>(ch) >= 0x80) w += ch;
        else { if (!w.empty()) words.push_back(w); w.clear(); }
    }
    for (const auto& [kw, role] : ai::instrumentWords())
        if (std::find(words.begin(), words.end(), kw) != words.end() && std::find(c.instruments.begin(), c.instruments.end(), role) == c.instruments.end())
            c.instruments.push_back(role);
    return c;
}

// A planted reader: instruments by whole words, the mood still found inside words.
ai::ConstraintSet moodInside(const std::string& text) {
    auto c = ai::compileNewPrompt(text);
    c.mood = ai::compilePrompt(text).mood;
    return c;
}

// The reader's finding of 22 December: a brief says its refusals and corrections too (studio song create --brief, compose).
using BriefNotes = std::function<std::vector<std::string>(const composer::SongBrief&)>;
void briefNotes(const BriefNotes& notesOf) {
    const auto has = [](const std::vector<std::string>& ns, const std::string& part) {
        return std::count_if(ns.begin(), ns.end(), [&](const std::string& n) { return n.find(part) != std::string::npos; });
    };
    composer::SongBrief b;
    b.prompt = "lo-fi beat without drums, 90 bpm, no, 96";
    composer::markNewBrief(b);
    const auto ns = notesOf(b);
    check(ns.size() == 2 && has(ns, "\"without drums\" is not understood: the text cannot leave a part out, so drums may still play") == 1 &&
              has(ns, "tempo 90 corrected to 96") == 1,
          "a new brief names its refusal and its correction: " + std::to_string(ns.size()) + " notes");
    check(ns == ai::requestNoteLines(ai::compileNewPrompt(b.prompt)), "the brief's notes are the read-back's notes");
    auto fixed = b;
    fixed.tempo = 100;  // the tempo field wins, so a correction in the text is no news
    const auto fs = notesOf(fixed);
    check(fs.size() == 1 && has(fs, "without drums") == 1, "with a tempo field only the refusal is named");
    composer::SongBrief stored;  // no reading field: the earlier reading reads no refusal; its reading note speaks instead
    stored.prompt = b.prompt;
    check(notesOf(stored).empty(), "a stored brief without a reading gets no request note");
    composer::SongBrief plain;
    plain.prompt = "jazz in D minor at 90 bpm";
    composer::markNewBrief(plain);
    check(notesOf(plain).empty(), "a plain brief gets no request note");
    composer::SongBrief techno;
    techno.prompt = "techno at 130 BPM, no 808 drums";
    composer::markNewBrief(techno);
    check(has(notesOf(techno), "corrected") == 0, "'no 808 drums' corrects nothing in a brief either");
}

int runPlanted() {
    struct Plant { const char* name; std::function<void()> run; };
    const Reader substring = [](const std::string& t) { return ai::compilePrompt(t); };  // the substring search restored
    const std::vector<Plant> plants = {
        {"substring search restored (US1)", [&] { sharpKeys(substring); }},
        {"substring search restored (US2)", [&] { wordTable(substring); }},
        {"plurals dropped", [&] { wordTable(noPlurals); }},
        {"mood as a substring", [&] { wordTable(moodInside); }},
        {"a brief says nothing (the reader's finding)", [&] { briefNotes([](const composer::SongBrief&) { return std::vector<std::string>{}; }); }},
        {"only the planner corrected", [&] { readBackSame([](const std::string& t) { return ai::statedInstrumentWords(t, ai::RequestReading::Earlier); }); }},
        {"the new reading for a stored brief", [&] {
             replay([](const composer::SongBrief& b) {
                 composer::SongBrief newer = b;
                 newer.reading = static_cast<int>(ai::kNewestRequestReading);
                 return requestText(newer);
             });
         }},
    };
    const Reader everyFraction = [](const std::string& t) {  // the earlier pattern: every fraction counts, zero accepted
        return ai::compilePrompt(t, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current, ai::RequestReading::WholeWords);
    };
    std::vector<Plant> all = plants;
    all.push_back({"every fraction counts, zero accepted (MG-3952 US1, US2)", [&] { meterTable(everyFraction); }});
    all.push_back({"only one reader corrected (MG-3952 US3)", [&] {
                       readersAgree([](const std::string& t) { return composer::meterFromText(t); });
                   }});
    all.push_back({"the new reading for a stored brief (MG-3952 US4)", [&] {
                       meterReplay([](const composer::SongBrief& b) {
                           composer::SongBrief newer = b;
                           newer.reading = static_cast<int>(ai::kNewestRequestReading);
                           return requestText(newer);
                       });
                   }});
    // The reader's finding of 22 December: any 2- or 3-digit number after a correction word replaced the tempo.
    const Reader anyNumber = [](const std::string& t) {
        auto c = ai::compileNewPrompt(t);
        std::string low = t;
        for (char& ch : low) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        for (const char* w : {"no ", "make that ", "rather ", "actually ", "sorry, ", "i mean "}) {
            const auto at = low.find(w);
            if (at == std::string::npos || !c.tempo) continue;
            std::size_t k = at + std::char_traits<char>::length(w), e = k;
            while (e < low.size() && std::isdigit(static_cast<unsigned char>(low[e]))) ++e;
            if (e - k >= 2 && e - k <= 3) c.tempo = std::stod(low.substr(k, e - k));
        }
        return c;
    };
    all.push_back({"any number after a correction word (MG-4134, 22 December)", [&] { correctionTable(anyNumber); }});
    const Reader readingTwo = [](const std::string& t) {  // today's reading of tempo words, refusals and corrections
        return ai::compilePrompt(t, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current, ai::RequestReading::WholeWords);
    };
    all.push_back({"today's tempo words (MG-4134 US1)", [&] { tempoTable(readingTwo); }});
    all.push_back({"the refusal word ignored (MG-4134 US2)", [&] { refusalTable(readingTwo); }});
    all.push_back({"the first value wins (MG-4134 US3)", [&] { correctionTable(readingTwo); }});
    all.push_back({"only one tempo reader corrected (MG-4134 FR-004)", [&] {
                       tempoReadersAgree([](const std::string& t) { return composer::tempoFromText(t); });
                   }});
    all.push_back({"the new reading for a stored brief (MG-4134 US5)", [&] {
                       tempoReplay([](const composer::SongBrief& b) {
                           composer::SongBrief newer = b;
                           newer.reading = static_cast<int>(ai::kNewestRequestReading);
                           return requestText(newer);
                       });
                   }});
    int missed = 0;
    for (const auto& p : all) {
        failures = 0;
        quiet = true;
        p.run();
        quiet = false;
        std::printf("planted %s: %d failing checks\n", p.name, failures);
        if (failures == 0) {
            std::printf("FAIL planted fault not caught: %s\n", p.name);
            ++missed;
        }
    }
    failures = missed;
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(prompt_words_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "whole";
    const Reader newest = [](const std::string& t) { return ai::compileNewPrompt(t); };
    if (mode == "whole") {
        sharpKeys(newest);
        wordTable(newest);
        check(ai::compileNewPrompt("jazz in C sharp minor").instruments.empty(), "compileNewPrompt reads whole words");
        // The wizard, the simple window and generate use compileNewPrompt; the fallback plan follows the same reading.
        ai::FallbackReport rep;
        auto p = ai::planWithFallback(nullptr, "jazz in C sharp minor", 1, 1, &rep);
        check(p.ok() && std::none_of(p.value().tracks.begin(), p.value().tracks.end(), [](const ai::TrackPlan& t) { return t.notes == "added from prompt"; }),
              "the fallback planner adds no part for 'sharp'");
        // The earlier reading is still the default for every stored caller.
        check(ai::compilePrompt("jazz in C sharp minor").instruments == std::vector<TrackRole>{TrackRole::Arpeggio}, "the default reading is the earlier one");
        const auto inside = ai::wordsReadInside("jazz in C sharp minor, darker leading");
        check(inside.size() == 3 && inside[0].word == "arp" && inside[0].inside == "sharp" && inside[1].word == "dark" && inside[2].word == "lead",
              "wordsReadInside names arp in sharp, dark in darker, lead in leading; got " + std::to_string(inside.size()));
    } else if (mode == "readback") {
        readBackSame(readBackSpan);
        readBackSame([](const std::string& t) { return ai::statedInstrumentWords(t, ai::kNewestRequestReading); });
        // The unused words follow the planner's reading: "sharp" asks for nothing, and is not hidden as if it did.
        const auto unused = ai::unsupportedPromptWords("jazz in C sharp minor with a harpsichord");
        check(std::find(unused.begin(), unused.end(), "harpsichord") != unused.end(), "'harpsichord' is listed as unused");
    } else if (mode == "replay") {
        replay(requestText);
    } else if (mode == "metre") {
        meterTable(newest);
        // FR-007: a metre in its own field wins over the text, in the composition brief and the plan brief.
        composer::SongBrief b;
        b.prompt = "a jig in 6/8 with 1/16 hats";
        composer::markNewBrief(b);
        b.meter = composer::Meter{3, 4};
        const auto c = composer::toCompositionBrief(b);
        const auto pb = composer::toPlanBrief(b);
        check(c.meter && c.meter->first == 3 && c.meter->second == 4 && pb.meterNumerator == 3 && pb.meterDenominator == 4,
              "FR-007: the metre field 3/4 wins over '6/8' in the text");
    } else if (mode == "metre-agree") {
        readersAgree(studioMeter);
    } else if (mode == "metre-replay") {
        meterReplay(requestText);
    } else if (mode == "tempo") {
        tempoTable(newest);
    } else if (mode == "refusal") {
        refusalTable(newest);
        briefNotes([](const composer::SongBrief& b) { return composer::requestNotes(b); });
    } else if (mode == "correction") {
        correctionTable(newest);
    } else if (mode == "tempo-agree") {
        tempoReadersAgree(studioTempo);
    } else if (mode == "tempo-replay") {
        tempoReplay(requestText);
    } else if (mode == "planted") {
        runPlanted();
    } else {
        std::printf("prompt_words_check: unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) { std::printf("prompt_words_check: %d failures\n", failures); return 1; }
    std::printf("prompt_words_check: OK\n");
    return 0;
}
