// MG-3948 Qt-free check: request words are read as whole words (contracts/reading.md of
// specs/3948-mg-3948-request-words-whole-words). Each mode prints "prompt_words_check: OK" or "N failures".
//   prompt_words_check whole     US1 + US2: the ten sharp keys ask for no part; the word table (plurals, joined forms,
//                                mood, creativity, complexity, hyphens, digits, letters outside plain English)
//   prompt_words_check readback  US3: 30 made-up requests name the same instruments in the plan and in the read-back
//   prompt_words_check replay    US4: an unmarked stored brief replays with the earlier reading and gets the note; a marked
//                                brief reads whole words; an unknown mark is refused; markNewBrief keeps every other brief
//   prompt_words_check planted   each planted fault (substring search restored, plurals dropped, mood as a substring, only
//                                the planner corrected, the new reading for a stored brief) makes its check fail
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/brief_readback.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/export/package.h"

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
    check(note == "note: this brief file has no \"reading\" field, so words inside other words count, as when it was stored: \"arp\" in \"sharp\"; "
                  "add \"reading\": 2 to read whole words",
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
    check(fresh.reading == static_cast<int>(ai::kNewestRequestReading), "a new text with 'sharp' is marked");
    for (const char* text : {"jazz in D minor with piano", "", "a dark waltz in 3/4, two minutes"}) {
        composer::SongBrief b;
        b.prompt = text;
        const std::string before = composer::briefHash(b);
        composer::markNewBrief(b);
        check(!b.reading && composer::briefHash(b) == before, std::string("'") + text + "' keeps its hash");
        check(composer::readingNote(b).empty(), std::string("'") + text + "' gets no note");
    }
    // The offline plan of a draft made from the brief reads the text as the brief says.
    check(composer::planDraftFromBrief(stored).defaults.reading == 1 && composer::planDraftFromBrief(fresh).defaults.reading == 2,
          "the plan draft carries the brief's reading");
    check(composer::toCompositionBrief(stored).reading == 1 && composer::toCompositionBrief(fresh).reading == 2, "the lead composer brief carries it");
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

int runPlanted() {
    struct Plant { const char* name; std::function<void()> run; };
    const Reader substring = [](const std::string& t) { return ai::compilePrompt(t); };  // the substring search restored
    const std::vector<Plant> plants = {
        {"substring search restored (US1)", [&] { sharpKeys(substring); }},
        {"substring search restored (US2)", [&] { wordTable(substring); }},
        {"plurals dropped", [&] { wordTable(noPlurals); }},
        {"mood as a substring", [&] { wordTable(moodInside); }},
        {"only the planner corrected", [&] { readBackSame([](const std::string& t) { return ai::statedInstrumentWords(t, ai::RequestReading::Earlier); }); }},
        {"the new reading for a stored brief", [&] {
             replay([](const composer::SongBrief& b) {
                 composer::SongBrief newer = b;
                 newer.reading = static_cast<int>(ai::kNewestRequestReading);
                 return requestText(newer);
             });
         }},
    };
    int missed = 0;
    for (const auto& p : plants) {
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
