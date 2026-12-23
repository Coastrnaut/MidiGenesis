// MG-064 fix (research RP-164 X8, 2026-12-03) Qt-free check: the prompt compiler reads the key stated in every one of
// the 30 MG-286 tuning prompts (hyphenated and spelled accidentals, bare tonics after "in"), refuses false positives
// (the article "a", lowercase words), announces the default key when none is stated, and never changes a key the
// historical Round 1 grammar already read. Written before the implementation (test-first).
//   prompt_key_check REPO   (REPO = source tree; the embedded phrasings are compared with protocol/prompts/tuning.json)
// MG-2207 (backlog.cap_0566.ac01_name_unsupported_prompt_words): the compiler names each unsupported word in a notice
// beside the plan, as it does for an unstated key.
//   prompt_key_check unsupported           the cases below, and the same cases against the planted fault (the notice
//                                          dropped), which must fail on every case that has words
//   prompt_key_check unsupported-planted   only the planted side (exits 1)
// MG-3381 (DRAFT-02c): a bare tonic states the tonic only; the mode source is recorded apart from it.
//   prompt_key_check modesource            every stated key above records whether its mode was stated, the Round1
//                                          grammar always records it, the announced line says "tonic stated ...; mode
//                                          not stated, major by default", and the plan and MIDI bytes are the same
//                                          with the flag flipped (provenance only)
//   prompt_key_check modesource presets    every built-in preset keeps a stated mode opposite to its default key
#include "mg_test_main.h"

#include <cctype>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

struct Expect { const char* id; const char* text; int tonic; const char* scale; };
// The 30 MG-286 tuning prompts with the key each states (a bare tonic is a major key by the documented rule).
const Expect kTuning[] = {
    {"P001", "A slow piano reverie in D minor that rises to one hopeful climax and fades out", 2, "minor"},
    {"P002", "Bright pop chorus energy in G major with a punchy bass and handclap backbeat", 7, "major"},
    {"P003", "A tense chase cue in E minor with ostinato strings and sudden stops", 4, "minor"},
    {"P004", "Lazy late-night jazz trio feel in F, walking bass and brushed drums", 5, "major"},
    {"P005", "Four-on-the-floor house groove in A minor with a filtered chord stab", 9, "minor"},
    {"P006", "A gentle lullaby in C major for music box and soft pad", 0, "major"},
    {"P007", "Driving rock verse in E with power-chord guitar and steady eighth-note bass", 4, "major"},
    {"P008", "Funky clavinet riff in B-flat minor over syncopated kick and slap bass", 10, "minor"},
    {"P009", "Folk waltz in G major with fiddle melody and plucked accompaniment", 7, "major"},
    {"P010", "A chorale-like hymn in E-flat major in four clean voices", 3, "major"},
    {"P011", "Minimalist pulsing marimba patterns in C that slowly shift phase", 0, "major"},
    {"P012", "Dark electronic drone in F-sharp minor with sparse metallic percussion", 6, "minor"},
    {"P013", "Bossa-style guitar comping in D with a soft flute melody", 2, "major"},
    {"P014", "Heroic brass fanfare in B-flat major that modulates up a step for the finale", 10, "major"},
    {"P015", "Melancholic indie ballad in A minor with arpeggiated guitar and cello line", 9, "minor"},
    {"P016", "Upbeat chiptune theme in C major with square-wave lead and fast arpeggios", 0, "major"},
    {"P017", "Swing big-band shout chorus in A-flat with call and response sections", 8, "major"},
    {"P018", "Reggae one-drop groove in G with offbeat skank chords", 7, "major"},
    {"P019", "A baroque-style two-part invention in A minor for harpsichord", 9, "minor"},
    {"P020", "Laid-back hip-hop beat in C minor with dusty electric piano chords", 0, "minor"},
    {"P021", "Celtic jig in D mixolydian in 6/8 with tin whistle lead", 2, "mixolydian"},
    {"P022", "Sparse ambient guitar swells in E major with long reverb tails", 4, "major"},
    {"P023", "Tango in D minor with staccato bandoneon-like chords and dramatic pauses", 2, "minor"},
    {"P024", "Gospel-tinged piano groove in F with rich seventh chords and organ pad", 5, "major"},
    {"P025", "Synthwave night drive in F minor with gated drums and arpeggiated bass", 5, "minor"},
    {"P026", "A pastoral oboe melody in F major over gentle string chords", 5, "major"},
    {"P027", "Afro-Cuban son montuno piano pattern in G minor with clave rhythm", 7, "minor"},
    {"P028", "Progressive metal riff in 7/8 in E minor with tight unison drums", 4, "minor"},
    {"P029", "Children's sing-along tune in D major with simple repeating chorus", 2, "major"},
    {"P030", "Lo-fi study loop in E-flat major with swung hats and mellow keys", 3, "major"},
};

// Further stated-key phrasings (accidental spellings, short forms, key-of) and their keys.
const Expect kPhrasings[] = {
    {"X01", "jazz ballad in Bb", 10, "major"},
    {"X02", "slow groove in B\xE2\x99\xAD minor", 10, "minor"},           // B♭ minor
    {"X03", "anthem in F\xE2\x99\xAF major", 6, "major"},                 // F♯ major
    {"X04", "march in B flat major, 110 bpm", 10, "major"},
    {"X05", "drone in F sharp minor", 6, "minor"},
    {"X06", "dance tune in F#", 6, "major"},
    {"X07", "pop song in Em at 120 bpm", 4, "minor"},
    {"X08", "trap beat in F#m", 6, "minor"},
    {"X09", "ballad in Ebm", 3, "minor"},
    {"X10", "calm piano in C, about two minutes", 0, "major"},
    {"X11", "a waltz in the key of A", 9, "major"},
    {"X12", "folk song, key: G", 7, "major"},
    {"X13", "groove in D min with brass", 2, "minor"},
    {"X14", "theme in G maj for strings", 7, "major"},
    {"X15", "hymn in B-sharp major", 0, "major"},
    {"X16", "lament in E-Flat Minor", 3, "minor"},
    {"X17", "song in E by the sea", 4, "major"},
    {"X18", "techno in A.", 9, "major"},
    {"X19", "jig in C-sharp dorian", 1, "dorian"},
    {"X20", "a dark track in e minor", 4, "minor"},                       // Round 1 form: lowercase with a mode word
    {"X21", "ambient in B", 11, "major"},
    // MG-2603: a lowercase note with a joined accidental after "in"/"key"/"key of" is a bare-tonic major key
    {"X22", "lofi hip hop in e-flat, 2 minutes", 3, "major"},
    {"X23", "a reel in f-sharp", 6, "major"},
    {"X24", "a ballad in f#", 6, "major"},
    {"X25", "a hymn in the key of a-flat", 8, "major"},
};

// Controls: no key is stated, so none may be read (and the planner announces its default).
const char* kNoKey[] = {
    "a song in a dark mood",
    "dark progressive trance at 128 bpm",
    "I am in love with this groove",
    "be calm in bed",
    "music in c for kids",
    // MG-2603 controls: a lowercase note needs a joined accidental ("eb" and "a flat" stay unread)
    "a groove in eb",
    "lost in a flat field",
    "a hit in a #1 spot",
    "a song about the sea",
    "a piece in g, slow",
    "played in A4 register",
    "in Eb7 voicings",
    "a beat in the style of a",
    "",
};

std::optional<KeySignature> keyOf(const std::string& text, ai::PromptKeyGrammar g = ai::PromptKeyGrammar::Current) {
    return ai::compilePrompt(text, g).key;
}

void expectKey(const Expect& e) {
    const auto c = ai::compilePrompt(e.text);
    const bool ok = c.key && c.key->tonic == e.tonic && c.key->scale == e.scale;
    check(ok, std::string(e.id) + " '" + e.text + "' -> " + std::to_string(e.tonic) + " " + e.scale + " (got " +
                  (c.key ? std::to_string(c.key->tonic) + " " + c.key->scale : std::string("no key")) + ")");
    check(c.keyResolution.stated && !c.keyResolution.matched.empty(), std::string(e.id) + " key resolution says stated with the matched text");
}

std::string readFile(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
// ---- MG-2207 ----
std::string lowerText(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
struct WordCase { const char* prompt; std::vector<std::string> words; };
const std::vector<WordCase>& wordCases() {
    static const std::vector<WordCase> cases = {
        {"fast dark techno with a wobbly 808 bass", {"fast", "wobbly", "808"}},
        {"dark techno in E minor at 128 bpm with a bass", {}},
        {"Fast fast FAST jazz", {"Fast"}},                          // repeats in other case: once, as first written
        {"progressive trance with shimmering pads", {"shimmering"}},  // genre phrase words and "pads" (read as pad) kept
        // MG-3948: "dark" is read as a whole word only, so "darkness" asks for nothing and is named; a plural still counts
        {"darkness and guitars at 120 bpm in F# minor", {"darkness"}},
        {"a song for my grandmother", {"grandmother"}},             // common words are never named
        {"", {}},
    };
    return cases;
}

std::string expectedNotice(const std::vector<std::string>& words) {
    if (words.empty()) return "";
    std::string s = "notice: unsupported words ignored: ";
    for (std::size_t i = 0; i < words.size(); ++i) s += (i ? ", \"" : "\"") + words[i] + "\"";
    return s;
}

// The plan of a prompt reduced to what a song is made from.
std::string planShape(const std::string& prompt) {
    auto p = ai::planWithFallback(nullptr, prompt, 1, 7);
    if (!p) return "error";
    const auto& v = p.value();
    std::string s = v.genre + "|" + ai::formatBpm(v.tempo) + "|" + ai::describeKey(v.key) + "|" + std::to_string(v.meterNumerator) + "/" +
                    std::to_string(v.meterDenominator) + "|" + v.mood;
    for (const auto& sec : v.sections) s += "|" + sec.label + ":" + std::to_string(sec.bars);
    for (const auto& t : v.tracks) s += "|" + roleName(t.role) + ":" + t.engine + ":" + t.instrument;
    return s;
}

// Runs every case with `notice` standing for the report's notice; returns the number of failing cases.
template <class Notice> int runWordCases(Notice notice, bool quiet) {
    int bad = 0;
    for (const auto& c : wordCases()) {
        const std::string got = notice(std::string(c.prompt)), want = expectedNotice(c.words);
        if (got != want) {
            ++bad;
            if (!quiet) std::printf("FAIL notice for '%s': '%s' want '%s'\n", c.prompt, got.c_str(), want.c_str());
        }
    }
    return bad;
}

int unsupportedMode(bool plantedOnly) {
    const auto planted = [](const std::string&) { return std::string(); };  // the fault: words dropped with no notice
    int withWords = 0;
    for (const auto& c : wordCases()) withWords += c.words.empty() ? 0 : 1;
    if (plantedOnly) {
        const int bad = runWordCases(planted, false);
        std::printf("prompt_key_check: planted fault caught on %d of %d cases with words\n", bad, withWords);
        return 1;
    }
    // the report beside the plan carries the notice (as keyNote does), and the list function agrees
    check(runWordCases([](const std::string& p) {
              ai::FallbackReport rep;
              (void)ai::planWithFallback(nullptr, p, 1, 7, &rep);
              return rep.unsupportedNote;
          }, false) == 0, "FallbackReport.unsupportedNote");
    check(runWordCases([](const std::string& p) { return ai::unsupportedWordsNotice(p); }, false) == 0, "unsupportedWordsNotice");
    for (const auto& c : wordCases()) check(ai::unsupportedPromptWords(c.prompt) == c.words, std::string("word list for '") + c.prompt + "'");
    // MG-3948: a brief stored before that change keeps its reading, where "darkness" sets the mood and is not named
    check(ai::unsupportedPromptWords("darkness and guitars at 120 bpm in F# minor", ai::RequestReading::Earlier).empty(), "darkness in the earlier reading");
    // the planted fault fails on every case that has words
    check(runWordCases(planted, true) == withWords, "the planted fault (no notice) is caught on every case with words");
    // the notice never changes the plan: the plan equals the plan of the prompt with the named words removed
    for (const auto& c : wordCases()) {
        std::string without = c.prompt;
        for (const auto& w : c.words)
            for (std::size_t at = 0; (at = lowerText(without).find(lowerText(w), at)) != std::string::npos;) without.erase(at, w.size());
        check(planShape(c.prompt) == planShape(without), std::string("plan unchanged by the named words of '") + c.prompt + "'");
    }
    // the key and tempo notes stay as they were
    {
        ai::FallbackReport rep;
        (void)ai::planWithFallback(nullptr, "fast dark techno with a wobbly 808 bass", 1, 7, &rep);
        check(rep.keyNote.rfind("notice: key not stated; using ", 0) == 0 && rep.tempoNote.rfind("notice: tempo not stated; using ", 0) == 0,
              "key and tempo notes unchanged: '" + rep.keyNote + "' / '" + rep.tempoNote + "'");
    }
    // a prompt over the word limit is not checked word by word
    {
        std::string longPrompt;
        for (std::size_t i = 0; i <= ai::kUnsupportedWordLimit; ++i) longPrompt += "zork ";
        check(ai::unsupportedPromptWords(longPrompt).empty(), "no list over the word limit");
        check(ai::unsupportedWordsNotice(longPrompt) == "notice: prompt too long to check for unsupported words", "notice over the word limit");
        std::string atLimit;
        for (std::size_t i = 0; i < ai::kUnsupportedWordLimit; ++i) atLimit += "zork ";
        check(ai::unsupportedPromptWords(atLimit) == std::vector<std::string>{"zork"}, "a prompt at the word limit is checked");
    }
    if (failures) { std::printf("prompt_key_check: %d failures\n", failures); return 1; }
    std::printf("prompt_key_check: OK\n");
    return 0;
}
}  // namespace

// ---- MG-3381 ----
// The expected-key entries above that name no mode (a bare tonic, read as major by the documented rule).
const char* kBareTonicIds[] = {"P004", "P007", "P011", "P013", "P017", "P018", "P024", "X01", "X06", "X10", "X11",
                               "X12", "X17", "X18", "X21", "X22", "X23", "X24", "X25"};
bool isBareTonic(const char* id) {
    for (const char* b : kBareTonicIds)
        if (std::string(b) == id) return true;
    return false;
}
std::vector<std::uint8_t> songBytes(const ai::SongPlan& plan) {
    auto comp = gen::composeSong(ai::requestFromPlan(plan, 7));
    if (!comp.ok()) return {};
    return midi::writeSmf(midi::compositionToSmf(comp.value()));
}
int modeSourceMode() {
    int bare = 0, stated = 0;
    auto visit = [&](const Expect& e) {
        const auto c = ai::compilePrompt(e.text);
        const bool wantBare = isBareTonic(e.id);
        check(c.keyResolution.stated, std::string(e.id) + " key stated");
        check(c.keyResolution.modeStated == !wantBare, std::string(e.id) + " mode source " + (wantBare ? "not stated" : "stated") + " for '" + e.text + "'");
        if (wantBare) {
            ++bare;
            check(c.key && c.key->scale == "major", std::string(e.id) + " bare tonic keeps the major key");
            check(c.keyResolution.announcement.find("mode not stated, major by default") != std::string::npos, std::string(e.id) + " resolution says mode not stated: " + c.keyResolution.announcement);
            ai::FallbackReport rep;
            auto plan = ai::planWithFallback(nullptr, e.text, 1, 1, &rep);
            const std::string tail = " major (tonic stated \"" + c.keyResolution.matched + "\"; mode not stated, major by default)";
            check(plan.ok() && rep.keyNote.rfind("prompt key: ", 0) == 0 && rep.keyNote.size() > tail.size() &&
                      rep.keyNote.compare(rep.keyNote.size() - tail.size(), tail.size(), tail) == 0,
                  std::string(e.id) + " announced: '" + rep.keyNote + "'");
            check(rep.keyNote.find(" (stated ") == std::string::npos, std::string(e.id) + " never 'stated' major");
            // provenance only: the plan and the written song are the same with the flag flipped
            auto flipped = c;
            flipped.keyResolution.modeStated = true;
            auto p1 = ai::planFromConstraints(c, 11), p2 = ai::planFromConstraints(flipped, 11);
            check(p1.ok() && p2.ok() && ai::planToJson(p1.value()).dump() == ai::planToJson(p2.value()).dump(), std::string(e.id) + " plan unchanged by the flag");
            if (p1.ok() && p2.ok() && bare <= 3) {
                const auto b1 = songBytes(p1.value()), b2 = songBytes(p2.value());
                check(!b1.empty() && b1 == b2, std::string(e.id) + " MIDI bytes unchanged by the flag");
            }
        } else {
            ++stated;
            check(c.keyResolution.announcement.find("(stated \"") != std::string::npos, std::string(e.id) + " stated mode keeps 'stated': " + c.keyResolution.announcement);
        }
    };
    for (const auto& e : kTuning) visit(e);
    for (const auto& e : kPhrasings) visit(e);
    std::printf("mode source: %d bare tonics, %d stated modes\n", bare, stated);
    check(bare == static_cast<int>(std::size(kBareTonicIds)), "every listed bare tonic was seen");
    // the Round1 grammar needs a full mode word, so every key it reads has a stated mode (MG-286 reports unchanged)
    for (const auto& e : kTuning)
        for (const auto& k : ai::statedKeysInPrompt(e.text, ai::PromptKeyGrammar::Round1)) check(k.modeStated, std::string("round1 mode stated for ") + e.id);
    // several keys: the first key's mode source is recorded
    check(!ai::compilePrompt("a tune in E, later in A minor").keyResolution.modeStated, "first key (bare) decides the mode source");
    check(ai::compilePrompt("a tune in A minor, later in E").keyResolution.modeStated, "first key (stated) decides the mode source");
    // no key: nothing stated
    const auto none = ai::compilePrompt("a song in a dark mood");
    check(!none.keyResolution.stated && !none.keyResolution.modeStated, "no key: neither tonic nor mode stated");
    if (failures) { std::printf("prompt_key_check: %d failures\n", failures); return 1; }
    std::printf("prompt_key_check: OK\n");
    return 0;
}
int presetMode() {
    int n = 0;
    for (const auto& preset : gen::genrePresets()) {
        const bool major = preset.defaultKey.scale == "major";
        const std::string mode = major ? "minor" : "major";
        const std::string prompt = preset.id + " in D " + mode;
        auto c = ai::compilePrompt(prompt);
        c.genre = preset.id;  // the preset is chosen whatever the genre words matched
        auto plan = ai::planFromConstraints(c, 3);
        check(c.key && c.keyResolution.modeStated, preset.id + ": mode stated in '" + prompt + "'");
        check(plan.ok() && plan.value().key.tonic == 2 && plan.value().key.scale == mode,
              preset.id + ": stated D " + mode + " kept over the default " + ai::describeKey(preset.defaultKey) + " (got " + (plan.ok() ? ai::describeKey(plan.value().key) : std::string("no plan")) + ")");
        ++n;
    }
    std::printf("presets checked: %d\n", n);
    check(n > 0, "at least one preset");
    if (failures) { std::printf("prompt_key_check: %d failures\n", failures); return 1; }
    std::printf("prompt_key_check: OK\n");
    return 0;
}

MG_TEST_MAIN_ARGS(prompt_key_check, int argc, char** argv) {
    if (argc < 2) { std::printf("usage: prompt_key_check REPO\n"); return 2; }
    if (std::string(argv[1]) == "unsupported" || std::string(argv[1]) == "unsupported-planted")
        return unsupportedMode(std::string(argv[1]) == "unsupported-planted");
    if (std::string(argv[1]) == "modesource") return argc > 2 && std::string(argv[2]) == "presets" ? presetMode() : modeSourceMode();
    // the embedded phrasings are the committed MG-286 tuning prompts, verbatim and complete
    {
        auto j = Json::parse(readFile(std::string(argv[1]) + "/docs/lab/engineering/protocol/prompts/tuning.json"));
        check(j.ok(), "tuning.json parses");
        if (j.ok()) {
            const auto& ps = j.value()["prompts"].asArray();
            check(ps.size() == std::size(kTuning), "tuning set has 30 prompts");
            for (std::size_t i = 0; i < ps.size() && i < std::size(kTuning); ++i)
                check(ps[i]["id"].asString() == kTuning[i].id && ps[i]["text"].asString() == kTuning[i].text, std::string("tuning prompt ") + kTuning[i].id + " verbatim");
        }
    }
    int round1 = 0, current = 0;
    for (const auto& e : kTuning) {
        const auto r1 = keyOf(e.text, ai::PromptKeyGrammar::Round1);
        const auto cur = keyOf(e.text);
        if (r1 && r1->tonic == e.tonic && r1->scale == e.scale) ++round1;
        if (cur && cur->tonic == e.tonic && cur->scale == e.scale) ++current;
        expectKey(e);
    }
    std::printf("tuning prompts with the stated key parsed: round1 %d/30, current %d/30\n", round1, current);
    check(round1 == 18, "the Round 1 grammar is unchanged (18 of 30, as in research RP-164 X8)");
    for (const auto& e : kPhrasings) expectKey(e);

    // golden stability: wherever Round 1 read a key, the current grammar reads the same key
    for (const auto& e : kTuning)
        if (const auto r1 = keyOf(e.text, ai::PromptKeyGrammar::Round1)) {
            const auto cur = keyOf(e.text);
            check(cur && cur->tonic == r1->tonic && cur->scale == r1->scale, std::string("round1 key kept for ") + e.id);
        }
    for (const char* t : {"calm ambient piece at 70 bpm in C major, 1 minute", "Create a dark progressive trance track at 132 BPM in D minor",
                          "A short pop song in E minor with a driving bass line.", "jazz at 150 bpm in F major", "e b minor groove", "g # major",
                          "bbminor drone", "a minor key ballad", "c flat major"}) {
        const auto r1 = keyOf(t, ai::PromptKeyGrammar::Round1);
        check(r1.has_value(), std::string("round1 reads a key in '") + t + "'");
        const auto cur = keyOf(t);
        check(r1 && cur && cur->tonic == r1->tonic && cur->scale == r1->scale, std::string("current keeps the round1 key of '") + t + "'");
    }

    // controls: no key read, announced default
    for (const char* t : kNoKey) {
        const auto c = ai::compilePrompt(t);
        check(!c.key && !c.keyResolution.stated, std::string("no key in '") + t + "' (got " + (c.key ? std::to_string(c.key->tonic) + " " + c.key->scale : "none") + ")");
        ai::FallbackReport rep;
        auto plan = ai::planWithFallback(nullptr, t, 1, 1, &rep);
        check(plan.ok(), std::string("plan for '") + t + "'");
        if (plan.ok()) {
            const std::string want = "notice: key not stated; using " + ai::describeKey(plan.value().key) + " (default of preset " + plan.value().genre + ")";
            check(rep.keyNote == want, std::string("announced default for '") + t + "': '" + rep.keyNote + "' want '" + want + "'");
        }
    }
    // a stated key is announced with the words that stated it
    {
        ai::FallbackReport rep;
        auto plan = ai::planWithFallback(nullptr, kTuning[6].text, 1, 1, &rep);
        check(plan.ok() && plan.value().key.tonic == 4 && plan.value().key.scale == "major", "P007 plan in E major");
        // MG-3381 amended this expectation: a bare tonic states the tonic only (was "prompt key: E major (stated "in E")")
        check(rep.keyNote == "prompt key: E major (tonic stated \"in E\"; mode not stated, major by default)", "P007 key note: '" + rep.keyNote + "'");
        ai::FallbackReport rep2;
        (void)ai::planWithFallback(nullptr, kTuning[7].text, 1, 1, &rep2);
        check(rep2.keyNote == "prompt key: Bb minor (stated \"in B-flat minor\")", "P008 key note: '" + rep2.keyNote + "'");
    }
    // several keys: the first is used and the conflict is reported (Round 1 behaviour kept)
    {
        const auto c = ai::compilePrompt("calm ambient piece at 180 bpm, in C major and A minor");
        check(c.key && c.key->tonic == 0 && c.key->scale == "major", "first of several keys");
        bool flagged = false;
        for (const auto& f : c.conflicts) flagged = flagged || f.find("several keys") != std::string::npos;
        check(flagged, "several keys flagged");
    }
    check(ai::describeKey(KeySignature{10, "minor"}, true) == "Bb minor" && ai::describeKey(KeySignature{6, "major"}) == "F# major", "describeKey spelling");

    if (failures) { std::printf("prompt_key_check: %d failures\n", failures); return 1; }
    std::printf("prompt_key_check: OK\n");
    return 0;
}
