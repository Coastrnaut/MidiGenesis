// See analysis/import_estimate.h.
#include "midigenesis/analysis/import_estimate.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/structure_adherence.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

using Vectors = std::vector<std::vector<double>>;  // one vector per bar

bool isDrums(const Track& t) { return t.role == TrackRole::Drums || t.channel == kPercussionChannel; }

// ---- What sounds ----
// Half a bar: the sounding time per pitch class (without drums) and the lowest note that sounds at its first tick.
struct Half {
    std::array<Tick, 12> time{};
    int lowest = 128;
    Half& operator+=(const Half& later) {
        for (std::size_t pc = 0; pc < time.size(); ++pc) time[pc] += later.time[pc];
        return *this;
    }
};

std::vector<Tick> halfStarts(const Composition& song, int bars) {
    std::vector<Tick> at;
    for (int bar = 0; bar < bars; ++bar) {
        const Tick a = song.timeMap.barToTick(bar), b = song.timeMap.barToTick(bar + 1);
        at.push_back(a);
        at.push_back(a + (b - a) / 2);
    }
    at.push_back(song.timeMap.barToTick(bars));
    return at;
}

std::vector<Half> whatSounds(const Composition& song, const std::vector<Tick>& at) {
    std::vector<Half> halves(at.size() - 1);
    for (const Track& t : song.tracks) {
        if (isDrums(t)) continue;
        for (const Note& n : t.notes) {
            std::size_t h = static_cast<std::size_t>(std::upper_bound(at.begin(), at.end(), n.start) - at.begin());
            for (h = h > 0 ? h - 1 : 0; h < halves.size() && at[h] < n.end(); ++h) {
                halves[h].time[static_cast<std::size_t>(((n.pitch % 12) + 12) % 12)] += std::max<Tick>(0, std::min(n.end(), at[h + 1]) - std::max(n.start, at[h]));
                if (n.start <= at[h]) halves[h].lowest = std::min(halves[h].lowest, n.pitch);
            }
        }
    }
    return halves;
}

// ---- Chords ----
struct ChordGuess {
    int root = 0;
    std::string quality;
    double score = 0.0;
    bool operator==(const ChordGuess& o) const { return root == o.root && quality == o.quality; }
};

struct Candidate {
    int root = 0;
    std::string quality;
    std::vector<int> tones;
};
const std::vector<Candidate>& candidates() {
    static const std::vector<Candidate> all = [] {
        std::vector<Candidate> v;
        for (const char* quality : {"", "m", "5", "dim", "7", "maj7", "m7", "sus4"})
            for (int root = 0; root < 12; ++root)
                if (const auto chord = theory::makeChord(root, quality)) v.push_back({root, quality, chord->pitchClasses()});
        return v;
    }();
    return all;
}

// The best chord for what sounds; nullopt when nothing fits well enough.
std::optional<ChordGuess> guessChord(const Half& sounds) {
    constexpr double kMinScore = 0.3, kSounds = 0.05, kMissingTone = 0.25, kExtraTone = 0.05, kLowestIsRoot = 0.1, kClearlyBetter = 1e-9;
    Tick total = 0;
    for (Tick t : sounds.time) total += t;
    if (total <= 0) return std::nullopt;
    std::optional<ChordGuess> best;
    for (const Candidate& c : candidates()) {
        double inside = 0.0;
        int missing = 0;
        for (int pc : c.tones) {
            const double share = static_cast<double>(sounds.time[static_cast<std::size_t>(pc)]) / static_cast<double>(total);
            inside += share;
            if (share < kSounds) ++missing;
        }
        const int count = static_cast<int>(c.tones.size());
        if (missing > 1 || count - missing < 2) continue;
        double score = 2.0 * inside - 1.0 - kMissingTone * missing - kExtraTone * std::max(0, count - 3);
        if (sounds.lowest < 128 && sounds.lowest % 12 == c.root) score += kLowestIsRoot;
        if (score >= kMinScore && (!best || score > best->score + kClearlyBetter)) best = ChordGuess{c.root, c.quality, score};
    }
    return best;
}

void addChord(Composition& song, const std::optional<ChordGuess>& guess, Tick from, Tick to) {
    if (!guess || to <= from) return;
    const auto chord = theory::makeChord(guess->root, guess->quality);
    const std::string symbol = chord->symbol(theory::keyPrefersFlats(song.key.tonic, song.key.scale));
    if (!song.chords.empty() && song.chords.back().symbol == symbol && song.chords.back().start + song.chords.back().duration == from) {
        song.chords.back().duration += to - from;
        return;
    }
    ChordEvent e;
    e.start = from;
    e.duration = to - from;
    e.symbol = symbol;
    e.root = chord->root;
    e.pitchClasses = chord->pitchClasses();
    e.estimated = true;
    song.chords.push_back(std::move(e));
}

void estimateChords(Composition& song, const std::vector<Half>& halves, const std::vector<Tick>& at) {
    constexpr double kHalvesFitBetter = 0.15;
    for (std::size_t h = 0; h + 1 < halves.size(); h += 2) {
        Half bar = halves[h];
        bar += halves[h + 1];
        const auto whole = guessChord(bar), first = guessChord(halves[h]), second = guessChord(halves[h + 1]);
        const bool split = first && second && !(*first == *second) && (!whole || (first->score + second->score) / 2 > whole->score + kHalvesFitBetter);
        if (split) {
            addChord(song, first, at[h], at[h + 1]);
            addChord(song, second, at[h + 1], at[h + 2]);
        } else {
            addChord(song, whole, at[h], at[h + 2]);
        }
    }
}

// ---- Sections ----
double cosine(const std::vector<double>& a, const std::vector<double>& b) {
    double ab = 0.0, aa = 0.0, bb = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        ab += a[i] * b[i];
        aa += a[i] * a[i];
        bb += b[i] * b[i];
    }
    if (aa <= 0.0 && bb <= 0.0) return 1.0;  // both silent
    return aa > 0.0 && bb > 0.0 ? ab / std::sqrt(aa * bb) : 0.0;
}
std::vector<double> sumOfBars(const Vectors& v, int from, int to) {
    std::vector<double> sum(v[0].size());
    for (int bar = from; bar < to; ++bar)
        for (std::size_t i = 0; i < sum.size(); ++i) sum[i] += v[static_cast<std::size_t>(bar)][i];
    return sum;
}

struct Part {
    int start = 0;
    int letter = 0;
};
// Where the music changes: the cuts of formSegment, the clearest first, when the 4 bars before and after differ and no accepted cut is
// nearer than 4 bars. Parts that sound alike get the same letter.
std::vector<Part> findParts(const Vectors& v) {
    const int bars = static_cast<int>(v.size());
    std::vector<std::pair<double, int>> cuts;  // how alike the two sides are, start bar
    for (int start : formSegment(v).starts) {
        if (start < kEstimateMinSectionBars || start > bars - kEstimateMinSectionBars) continue;
        const double alike = cosine(sumOfBars(v, start - kEstimateMinSectionBars, start), sumOfBars(v, start, start + kEstimateMinSectionBars));
        if (alike < kFormSameLabel) cuts.emplace_back(alike, start);
    }
    std::sort(cuts.begin(), cuts.end());
    std::vector<int> starts = {0};
    for (const auto& [alike, start] : cuts)
        if (std::all_of(starts.begin(), starts.end(), [s = start](int other) { return std::abs(s - other) >= kEstimateMinSectionBars; })) starts.push_back(start);
    std::sort(starts.begin(), starts.end());

    std::vector<Part> parts;
    Vectors sound;  // of the first part of each letter
    for (std::size_t i = 0; i < starts.size(); ++i) {
        const std::vector<double> sum = sumOfBars(v, starts[i], i + 1 < starts.size() ? starts[i + 1] : bars);
        int letter = static_cast<int>(sound.size());
        double best = kFormSameLabel;
        for (std::size_t k = 0; k < sound.size(); ++k)
            if (const double alike = cosine(sum, sound[k]); alike >= best && (letter == static_cast<int>(sound.size()) || alike > best)) {
                best = alike;
                letter = static_cast<int>(k);
            }
        if (letter == static_cast<int>(sound.size())) sound.push_back(sum);
        parts.push_back({starts[i], letter});
    }
    return parts;
}

// How many notes each track begins in each bar.
Vectors activity(const Composition& song, int bars) {
    Vectors v(static_cast<std::size_t>(bars), std::vector<double>(song.tracks.size()));
    for (std::size_t t = 0; t < song.tracks.size(); ++t)
        for (const Note& n : song.tracks[t].notes)
            if (const int bar = song.timeMap.tickToBar(n.start).bar; bar >= 0 && bar < bars) v[static_cast<std::size_t>(bar)][t] += 1.0;
    for (auto& bar : v)
        for (double& x : bar) x = std::log1p(x);
    return v;
}
Vectors pitches(const std::vector<Half>& halves) {
    Vectors v;
    for (std::size_t h = 0; h + 1 < halves.size(); h += 2) {
        Half bar = halves[h];
        bar += halves[h + 1];
        std::vector<double> time(bar.time.size());
        for (std::size_t pc = 0; pc < time.size(); ++pc) time[pc] = static_cast<double>(bar.time[pc]);
        v.push_back(std::move(time));
    }
    return v;
}

void estimateSections(Composition& song, const std::vector<Half>& halves, int bars) {
    constexpr int kBlockBars = 8;
    std::vector<Part> parts = findParts(activity(song, bars));
    if (parts.size() == 1) parts = findParts(pitches(halves));
    if (parts.size() == 1 && bars >= 2 * kBlockBars)  // the same music all along
        for (int start = kBlockBars; bars - start >= kEstimateMinSectionBars; start += kBlockBars) parts.push_back({start, 0});
    std::vector<int> used;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const std::size_t letter = static_cast<std::size_t>(parts[i].letter);
        if (letter >= used.size()) used.resize(letter + 1);
        Section s;
        s.label = (letter < 26 ? std::string(1, static_cast<char>('A' + parts[i].letter)) : "S" + std::to_string(letter + 1) + ".") + std::to_string(++used[letter]);
        s.type = "custom";
        s.startBar = parts[i].start;
        s.bars = (i + 1 < parts.size() ? parts[i + 1].start : bars) - parts[i].start;
        song.sections.push_back(std::move(s));
    }
}

}  // namespace

ImportEstimate estimateImportedForm(Composition& song) {
    Tick end = 0;
    for (const Track& t : song.tracks)
        for (const Note& n : t.notes) end = std::max(end, n.end());
    const auto none = [](const std::string& why) { return ImportEstimate{0, 0, why, why}; };
    if (end <= 0) return none("the song has no notes");
    const BarPosition last = song.timeMap.tickToBar(end);
    const int bars = last.bar + (last.tickInBar > 0 ? 1 : 0);
    if (bars < 1 || bars > kEstimateMaxBars)
        return none("the song has " + std::to_string(bars) + " bars, an estimate is made for at most " + std::to_string(kEstimateMaxBars));

    const std::vector<Tick> at = halfStarts(song, bars);
    const std::vector<Half> halves = whatSounds(song, at);
    ImportEstimate made;
    if (song.sections.empty()) {
        estimateSections(song, halves, bars);
        made.sections = static_cast<int>(song.sections.size());
    } else {
        made.whyNoSections = "the file names its own sections";
    }
    if (song.chords.empty()) {
        estimateChords(song, halves, at);
        made.chords = static_cast<int>(song.chords.size());
        if (made.chords == 0) made.whyNoChords = "no chord fits the notes";
    } else {
        made.whyNoChords = "the song has chords of its own";
    }
    return made;
}

SoundingChord soundingChord(const Composition& song, Tick from, Tick to) {
    SoundingChord heard;
    if (to <= from) return heard;
    const Half sounds = whatSounds(song, {from, to}).front();
    for (int pc = 0; pc < 12; ++pc)
        if (sounds.time[static_cast<std::size_t>(pc)] > 0) heard.sounding.push_back(pc);
    Composition named;
    named.key = song.key;
    addChord(named, guessChord(sounds), from, to);
    if (!named.chords.empty()) heard.chord = named.chords.front();
    return heard;
}

}  // namespace mg::analysis
