#pragma once
// MG-866 port of tests/r6/fixture_manifest/draw_targets.py (MG-659, R6-004): the seeded draw of the brief targets of
// the frozen main fixture set. The 24 briefs are 8 genres x 3 stacked-constraint levels; brief NN = 3 x genre index +
// level (1-based). One random.Random(20261203) draws, brief by brief in number order: tempo = randrange(lo, hi + 1),
// metre = choice(metres), key = choice(keys), form = choice(forms). Repeated section names get " 1", " 2" suffixes;
// the length is the sum of the section bars. stated_in_text follows the level: level 1 states tempo, metre and key;
// level 2 also the length; level 3 also the sections. Shared by draw-targets and fixture-manifest.
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "checks/py_random.h"
#include "helpers/py_json.h"

namespace mg::repo_check::drawt {

inline constexpr long long kSeed = 20261203;
inline constexpr const char* kSchemaId = "midigenesis.r6.brief_targets.v1";
inline const std::vector<std::string> kTargets = {"tempo_bpm", "metre", "key", "length_bars", "sections"};

// LEVEL_STATES[level]
inline std::vector<std::string> levelStates(int level) {
    std::vector<std::string> out(kTargets.begin(), kTargets.begin() + (level == 1 ? 3 : level == 2 ? 4 : 5));
    return out;
}

struct Genre {
    std::string name;
    int lo, hi;
    std::vector<std::string> metres;
    std::vector<std::string> keys;
    std::vector<std::vector<std::pair<std::string, int>>> forms;
};

inline const std::vector<Genre>& genres() {
    static const std::vector<Genre> g = {
        {"pop", 96, 124, {"4/4"}, {"C major", "G major", "D major", "A minor", "E minor", "F major"},
         {{{"Intro", 4}, {"Verse", 8}, {"Chorus", 8}, {"Verse", 8}, {"Chorus", 8}, {"Outro", 4}},
          {{"Verse", 8}, {"Prechorus", 4}, {"Chorus", 8}, {"Verse", 8}, {"Prechorus", 4}, {"Chorus", 8}, {"Bridge", 4},
           {"Chorus", 8}},
          {{"Intro", 4}, {"Verse", 8}, {"Chorus", 8}, {"Bridge", 8}, {"Chorus", 8}}}},
        {"rock", 110, 150, {"4/4"}, {"E minor", "A minor", "D major", "G major", "A mixolydian"},
         {{{"Intro", 4}, {"Verse", 8}, {"Chorus", 8}, {"Verse", 8}, {"Chorus", 8}, {"Solo", 8}, {"Chorus", 8}},
          {{"Riff", 4}, {"Verse", 8}, {"Chorus", 8}, {"Riff", 4}, {"Verse", 8}, {"Chorus", 8}, {"Outro", 4}}}},
        {"jazz", 88, 176, {"4/4", "3/4"}, {"F major", "Bb major", "Eb major", "C minor", "D dorian"},
         {{{"Head", 8}, {"Head", 8}, {"Bridge", 8}, {"Head", 8}},
          {{"Intro", 4}, {"Head", 16}, {"Solo", 16}, {"Head", 16}}}},
        {"folk", 72, 112, {"3/4", "6/8", "4/4"}, {"G major", "D major", "A minor", "E dorian"},
         {{{"Verse", 8}, {"Verse", 8}, {"Refrain", 8}, {"Verse", 8}, {"Refrain", 8}},
          {{"Intro", 2}, {"Verse", 8}, {"Refrain", 8}, {"Verse", 8}, {"Refrain", 8}, {"Outro", 2}}}},
        {"ambient", 60, 84, {"4/4", "3/4"}, {"Eb major", "F lydian", "C# minor", "A major"},
         {{{"Drift", 16}, {"Bloom", 16}, {"Drift", 8}}, {{"Opening", 8}, {"Swell", 16}, {"Fade", 8}}}},
        {"house", 120, 128, {"4/4"}, {"F minor", "A minor", "G minor", "D minor"},
         {{{"Intro", 8}, {"Build", 8}, {"Drop", 16}, {"Break", 8}, {"Drop", 16}, {"Outro", 8}},
          {{"Intro", 8}, {"Groove", 16}, {"Break", 8}, {"Groove", 16}}}},
        {"hiphop", 76, 96, {"4/4"}, {"C minor", "F# minor", "Bb minor", "D minor"},
         {{{"Intro", 4}, {"Verse", 16}, {"Hook", 8}, {"Verse", 16}, {"Hook", 8}},
          {{"Verse", 8}, {"Hook", 8}, {"Verse", 8}, {"Hook", 8}, {"Outro", 4}}}},
        {"chamber", 66, 108, {"3/4", "4/4", "6/8"}, {"D minor", "Bb major", "E minor", "A major"},
         {{{"Exposition", 8}, {"Episode", 8}, {"Return", 8}, {"Coda", 4}},
          {{"Statement", 8}, {"Contrast", 8}, {"Statement", 8}}}},
    };
    return g;
}

// number_sections(form): repeated names get ' 1', ' 2', ... in order; unique names stay.
inline py::Value numberSections(const std::vector<std::pair<std::string, int>>& form) {
    std::map<std::string, int> counts, seen;
    for (const auto& s : form) ++counts[s.first];
    py::Value out = py::Value::array();
    for (const auto& [name, bars] : form) {
        py::Value s = py::Value::object();
        s.set("name", py::Value::string(counts[name] > 1 ? name + " " + std::to_string(++seen[name]) : name));
        s.set("bars", py::Value::integer(bars));
        out.push(std::move(s));
    }
    return out;
}

// draw(): the 24 sidecar documents in brief-number order.
inline std::vector<py::Value> draw() {
    pyrandom::Random rng(kSeed);
    std::vector<py::Value> docs;
    const auto& gs = genres();
    for (std::size_t gi = 0; gi < gs.size(); ++gi) {
        const Genre& g = gs[gi];
        for (int level = 1; level <= 3; ++level) {
            const int num = 3 * static_cast<int>(gi) + level;
            const long long tempo = rng.randrange(g.lo, g.hi + 1);
            const std::string metre = rng.choice(g.metres);
            const std::string key = rng.choice(g.keys);
            const auto& form = g.forms[rng.choiceIndex(g.forms.size())];
            py::Value sections = numberSections(form);
            long long length = 0;
            for (const auto& s : sections.items()) length += s["bars"].integer();
            const auto stated = levelStates(level);
            auto isStated = [&](const std::string& t) {
                for (const auto& s : stated)
                    if (s == t) return true;
                return false;
            };
            py::Value doc = py::Value::object();
            doc.set("schema", py::Value::string(kSchemaId));
            char id[16];
            std::snprintf(id, sizeof id, "main-%02d", num);
            doc.set("brief_id", py::Value::string(id));
            for (const auto& t : kTargets) {
                py::Value v;
                if (t == "tempo_bpm") v = py::Value::integer(tempo);
                else if (t == "metre") v = py::Value::string(metre);
                else if (t == "key") v = py::Value::string(key);
                else if (t == "length_bars") v = py::Value::integer(length);
                else v = sections;
                py::Value tv = py::Value::object();
                tv.set("value", std::move(v));
                tv.set("stated_in_text", py::Value::boolean(isStated(t)));
                doc.set(t, std::move(tv));
            }
            py::Value hints = py::Value::object();
            hints.set("genre", py::Value::string(g.name));
            doc.set("hints", std::move(hints));
            docs.push_back(std::move(doc));
        }
    }
    return docs;
}

// genre_level(num) -> (genre, level)
inline std::pair<std::string, int> genreLevel(int num) { return {genres()[static_cast<std::size_t>((num - 1) / 3)].name, (num - 1) % 3 + 1}; }

// render(doc): json.dumps(doc, indent=2, ensure_ascii=False) + "\n"
inline std::string render(const py::Value& doc) { return py::dumps(doc, 2, false) + "\n"; }

}  // namespace mg::repo_check::drawt
