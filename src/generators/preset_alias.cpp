#include "midigenesis/generators/preset_alias.h"

#include <algorithm>
#include <map>
#include <sstream>
#include <tuple>
#include <utility>

#include "midigenesis/generators/genre_profiles.h"

namespace mg::gen {

namespace {

std::vector<std::string> splitWords(const std::string& normalised) {
    std::vector<std::string> out;
    std::istringstream in(normalised);
    for (std::string w; in >> w;) out.push_back(w);
    return out;
}

// Curated synonyms (phrase, preset). Rationale per entry: docs/guides/engines.md. Every preset id and
// display name is added automatically; these are the extra everyday words people use for the same genre.
const std::vector<std::pair<const char*, const char*>>& curatedSynonyms() {
    static const std::vector<std::pair<const char*, const char*>> v = {
        // research F1 acceptance words and the MG-635 popular presets
        {"lofi", "lofi_hiphop"}, {"lo fi", "lofi_hiphop"}, {"lofi hip hop", "lofi_hiphop"}, {"chillhop", "lofi_hiphop"},
        {"hip hop", "boom_bap"}, {"hiphop", "boom_bap"}, {"boombap", "boom_bap"},
        {"hard rock", "rock"}, {"rock n roll", "rock"}, {"rock and roll", "rock"}, {"alternative rock", "rock"}, {"indie rock", "rock"},
        {"prog rock", "progressive_rock"}, {"garage rock", "rock"}, {"blues rock", "rock"},
        {"rhythm and blues", "rnb"}, {"r n b", "rnb"}, {"neo soul", "rnb"}, {"soul", "rnb"},
        // electronic
        {"trance", "progressive_trance"}, {"retrowave", "synthwave"}, {"outrun", "synthwave"}, {"synth wave", "synthwave"},
        {"dnb", "drum_and_bass"}, {"drum n bass", "drum_and_bass"}, {"jungle", "drum_and_bass"},
        {"halftime", "halftime_bass"}, {"half time", "halftime_bass"}, {"dubstep", "halftime_bass"},
        {"two step", "uk_two_step"}, {"2 step", "uk_two_step"}, {"uk garage", "uk_two_step"}, {"garage", "uk_two_step"},
        {"8 bit", "chiptune"}, {"chip tune", "chiptune"}, {"chillout", "downtempo"}, {"chill out", "downtempo"},
        // acoustic
        {"waltz", "folk_waltz"}, {"bluegrass", "bluegrass_breakdown"}, {"celtic", "celtic_jig"}, {"irish", "celtic_jig"},
        {"country", "country_shuffle"},
        // jazz
        {"bossa", "bossa_nova"}, {"blues", "jazz_blues"},
        // classical
        {"orchestral", "classical"}, {"film score", "cinematic"}, {"film music", "cinematic"}, {"soundtrack", "cinematic"},
        {"solo piano", "piano_solo"}, {"hymn", "chorale"}, {"fugue", "baroque_fugue"}, {"baroque", "baroque_fugue"},
        {"sonata", "sonata_allegro"}, {"renaissance", "renaissance_polyphony"},
        // ambient
        {"drone", "drone_meditation"}, {"meditation", "drone_meditation"}, {"generative", "generative_ambient"},
        // experimental
        {"twelve tone", "serial_twelve_tone"}, {"12 tone", "serial_twelve_tone"}, {"serial", "serial_twelve_tone"},
        {"dodecaphonic", "serial_twelve_tone"}, {"minimalist", "minimalist_process"}, {"minimalism", "minimalist_process"},
        {"stochastic", "stochastic_sieve"}, {"fractal", "fractal_lsystem"}, {"l system", "fractal_lsystem"},
        {"polymetric", "polymetric_additive"}, {"spectral", "spectral_drift"}, {"avant garde", "experimental"},
        // popular
        {"funky", "funk"},
        // MG-3743 heavy presets (the ids and names "metal" and "industrial metal" are aliases by themselves)
        {"industrial", "industrial_metal"}, {"industrial rock", "industrial_metal"},
        {"heavy metal", "metal"}, {"thrash", "metal"}, {"thrash metal", "metal"}, {"doom metal", "metal"},
        {"death metal", "metal"}, {"nu metal", "metal"},
    };
    return v;
}

// MG-3743: genre words that name no preset, with the catalogued presets to suggest (docs/guides/engines.md lists them).
// Checked only when the prompt falls back to the default preset; none of these words is an alias.
const std::vector<std::pair<const char*, std::vector<const char*>>>& unmatchedGenreWords() {
    static const std::vector<std::pair<const char*, std::vector<const char*>>> v = {
        {"punk", {"rock"}}, {"grunge", {"rock"}}, {"emo", {"rock"}}, {"shoegaze", {"rock"}}, {"ska", {"rock"}},
        {"hardcore", {"metal"}}, {"grindcore", {"metal"}}, {"ebm", {"industrial_metal"}}, {"goth", {"industrial_metal"}},
        {"disco", {"house"}}, {"gospel", {"rnb"}}, {"afrobeat", {"funk"}}, {"salsa", {"latin_jazz"}},
        {"reggae", {"downtempo"}}, {"dub", {"downtempo"}},
        {"electronic", {"techno", "house", "synthwave"}}, {"edm", {"house", "progressive_trance"}},
        {"folk", {"folk_waltz", "celtic_jig", "singer_songwriter"}}, {"latin", {"latin_jazz", "bossa_nova"}},
        {"chill", {"downtempo", "lofi_hiphop"}}, {"prog", {"progressive_rock", "progressive_trance"}}, {"rap", {"boom_bap", "trap"}},
    };
    return v;
}

int originRank(const std::string& o) { return o == "id" ? 0 : o == "name" ? 1 : 2; }

struct Indexed {
    const PresetAlias* alias;
    std::vector<std::string> words;
};

const std::map<std::string, std::vector<Indexed>>& byFirstWord() {
    static const std::map<std::string, std::vector<Indexed>> m = [] {
        std::map<std::string, std::vector<Indexed>> out;
        for (const auto& a : presetAliases()) {
            auto w = splitWords(a.phrase);
            if (!w.empty()) out[w.front()].push_back({&a, std::move(w)});
        }
        return out;
    }();
    return m;
}

}  // namespace

std::string normalizePromptWords(std::string_view text) {
    std::string out;
    bool pendingSpace = false;
    for (char ch : text) {
        unsigned char c = static_cast<unsigned char>(ch);
        char w = 0;
        if (c >= 'A' && c <= 'Z') w = static_cast<char>(c - 'A' + 'a');
        else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) w = static_cast<char>(c);
        else if (c == '&') w = 'n';
        if (!w) { pendingSpace = !out.empty(); continue; }
        if (pendingSpace) { out += ' '; pendingSpace = false; }
        out += w;
    }
    return out;
}

const std::vector<PresetAlias>& presetAliases() {
    static const std::vector<PresetAlias> table = [] {
        std::vector<PresetAlias> v;
        for (const auto& g : genreProfiles()) {
            v.push_back({normalizePromptWords(g.preset.id), g.preset.id, "id"});
            v.push_back({normalizePromptWords(g.preset.name), g.preset.id, "name"});
        }
        for (const auto& [phrase, preset] : curatedSynonyms()) v.push_back({normalizePromptWords(phrase), preset, "synonym"});
        std::stable_sort(v.begin(), v.end(), [](const PresetAlias& a, const PresetAlias& b) {
            return std::tie(a.phrase, a.preset) < std::tie(b.phrase, b.preset) ||
                   (a.phrase == b.phrase && a.preset == b.preset && originRank(a.origin) < originRank(b.origin));
        });
        // The same phrase for the same preset is one alias (the id beats the name beats a synonym). The same phrase for
        // two different presets stays duplicated so the table self-check (core.preset_aliases) fails loudly.
        v.erase(std::unique(v.begin(), v.end(), [](const PresetAlias& a, const PresetAlias& b) { return a.phrase == b.phrase && a.preset == b.preset; }),
                v.end());
        v.erase(std::remove_if(v.begin(), v.end(), [](const PresetAlias& a) { return a.phrase.empty(); }), v.end());
        return v;
    }();
    return table;
}

std::vector<std::string> findPresetIds(std::string_view text, std::optional<std::pair<int, int>> meter) {
    const auto joined = [](std::string_view words) {  // without the spaces: "lo fi" and "lofi" are one text
        std::string s = normalizePromptWords(words);
        s.erase(std::remove(s.begin(), s.end(), ' '), s.end());
        return s;
    };
    const std::string wanted = joined(text);
    std::vector<std::string> out;
    for (const auto& g : genreProfiles()) {
        if (meter && (g.meterNumerator != meter->first || g.meterDenominator != meter->second)) continue;
        const bool found = std::any_of(presetAliases().begin(), presetAliases().end(), [&](const PresetAlias& a) {
            return a.preset == g.preset.id && joined(a.phrase).find(wanted) != std::string::npos;
        });
        if (found) out.push_back(g.preset.id);
    }
    return out;
}

PresetResolution resolvePromptPreset(std::string_view prompt) {
    const auto words = splitWords(normalizePromptWords(prompt));
    struct Match { std::size_t start, len; const PresetAlias* alias; };
    std::vector<Match> matches;
    const auto& index = byFirstWord();
    for (std::size_t i = 0; i < words.size(); ++i) {
        auto it = index.find(words[i]);
        if (it == index.end()) continue;
        for (const auto& cand : it->second) {
            if (i + cand.words.size() > words.size()) continue;
            if (std::equal(cand.words.begin(), cand.words.end(), words.begin() + static_cast<std::ptrdiff_t>(i)))
                matches.push_back({i, cand.words.size(), cand.alias});
        }
    }
    // Earliest start first; at the same start the longer phrase first; then by phrase for a total order.
    std::sort(matches.begin(), matches.end(), [](const Match& a, const Match& b) {
        if (a.start != b.start) return a.start < b.start;
        if (a.len != b.len) return a.len > b.len;
        return a.alias->phrase < b.alias->phrase;
    });
    PresetResolution r;
    if (matches.empty()) {
        r.preset = kPromptFallbackPreset;
        r.fallback = true;
        r.announcement = std::string("no genre word in the prompt matched a preset; using the default preset ") + kPromptFallbackPreset +
                         " (see: midigenesis aliases)";
        // MG-3743: name the first listed genre word that has no preset and suggest catalogued ones.
        for (const auto& w : words) {
            for (const auto& [word, presets] : unmatchedGenreWords()) {
                if (w != word) continue;
                if (r.unmatchedGenre.empty()) {
                    r.unmatchedGenre = word;
                    for (const char* p : presets) r.suggestions.push_back(p);
                } else if (w != r.unmatchedGenre && std::find(r.otherUnmatched.begin(), r.otherUnmatched.end(), w) == r.otherUnmatched.end()) {
                    r.otherUnmatched.push_back(w);
                }
            }
        }
        if (!r.unmatchedGenre.empty()) {
            r.announcement += "; \"" + r.unmatchedGenre + "\" names no preset (did you mean ";
            for (std::size_t i = 0; i < r.suggestions.size(); ++i)
                r.announcement += (i ? (i + 1 == r.suggestions.size() ? " or " : ", ") : "") + r.suggestions[i];
            r.announcement += "?)";
        }
        return r;
    }
    std::vector<std::pair<std::size_t, std::size_t>> accepted;  // spans of accepted matches
    for (const auto& m : matches) {
        bool inside = std::any_of(accepted.begin(), accepted.end(), [&](const auto& s) { return m.start >= s.first && m.start + m.len <= s.first + s.second; });
        if (inside) continue;
        accepted.push_back({m.start, m.len});
        if (accepted.size() == 1) {
            r.preset = m.alias->preset;
            r.matchedPhrase = m.alias->phrase;
            r.wordIndex = m.start;
        } else if (m.alias->preset != r.preset && std::find(r.alsoMatched.begin(), r.alsoMatched.end(), m.alias->preset) == r.alsoMatched.end()) {
            r.alsoMatched.push_back(m.alias->preset);
        }
    }
    r.announcement = r.preset + " (matched \"" + r.matchedPhrase + "\")";
    if (!r.alsoMatched.empty()) {
        r.announcement += "; also matched: ";
        for (std::size_t i = 0; i < r.alsoMatched.size(); ++i) r.announcement += (i ? ", " : "") + r.alsoMatched[i];
        r.announcement += " (not used)";
    }
    return r;
}

// MG-3841: one fixed text, kept here beside the table it describes.
std::string_view promptWordScope() {
    return "The prompt words are English genre, style and form names. They come mostly from Western popular, dance, jazz "
           "and art-music traditions, because those are the traditions the preset catalogue covers. A word from any other "
           "tradition, language or spelling selects no preset: the default preset is used and the fallback is announced. "
           "No word is translated or guessed. The table records what the catalogue covers; it is not a judgement of any "
           "music.";
}

}  // namespace mg::gen
