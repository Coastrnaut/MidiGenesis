// MG-064 fix (research RP-164 X8, 2026-12-03) Qt-free check: the prompt compiler reads the key stated in every one of
// the 30 MG-286 tuning prompts (hyphenated and spelled accidentals, bare tonics after "in"), refuses false positives
// (the article "a", lowercase words), announces the default key when none is stated, and never changes a key the
// historical Round 1 grammar already read. Written before the implementation (test-first).
//   prompt_key_check REPO   (REPO = source tree; the embedded phrasings are compared with protocol/prompts/tuning.json)
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/json.h"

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
}  // namespace

MG_TEST_MAIN_ARGS(prompt_key_check, int argc, char** argv) {
    if (argc < 2) { std::printf("usage: prompt_key_check REPO\n"); return 2; }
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
        check(rep.keyNote == "prompt key: E major (stated \"in E\")", "P007 key note: '" + rep.keyNote + "'");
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
