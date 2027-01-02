// MG-3806: matched spans, reuse within the song and the piano-roll baseline (see originality_spans.h).
#include "midigenesis/analysis/originality_spans.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <tuple>

#include "midigenesis/analysis/motif_search.h"

namespace mg::analysis {

namespace {

double sixPlaces(double x) { return std::floor(x * 1e6 + 0.5) / 1e6; }

bool pitchedTrack(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

// ---------------- lines ----------------

// One melodic line. Each note's id is the index of its track in Song::names, so a merged line knows where its notes
// come from.
struct Line {
    std::string voice;
    std::vector<Note> notes;
};

struct Song {
    const Composition* score = nullptr;
    std::vector<std::string> names;  // of the pitched tracks that have notes
    std::vector<Track> tracks;       // the same tracks, note ids replaced by the track index
};

Song songOf(const Composition& c) {
    Song s;
    s.score = &c;
    for (const auto& t : c.tracks) {
        if (!pitchedTrack(t) || t.notes.empty()) continue;
        Track copy = t;
        for (auto& n : copy.notes) n.id = static_cast<StableId>(s.names.size());
        s.names.push_back(t.name);
        s.tracks.push_back(std::move(copy));
    }
    return s;
}

Track merged(const std::vector<const Track*>& parts) {
    Track t;
    for (const Track* p : parts) t.notes.insert(t.notes.end(), p->notes.begin(), p->notes.end());
    return t;
}

void addTopLine(std::vector<Line>& out, const Track& t) {
    auto voices = voiceLines(t);
    if (!voices.empty()) out.push_back({voices.front().label, std::move(voices.front().notes)});
}

std::vector<Line> trackLines(const Song& s) {
    std::vector<Line> out;
    for (const auto& t : s.tracks) addTopLine(out, t);
    return out;
}

// The lines of one song, the simplest first: of two equal passages the one from the simpler line is reported.
std::vector<Line> allLines(const Song& s, bool pairs) {
    std::vector<Line> out = trackLines(s);
    const std::size_t n = std::min(s.tracks.size(), kSpanMaxPairTracks);
    for (std::size_t i = 0; pairs && i < n; ++i)
        for (std::size_t j = i + 1; j < n; ++j) addTopLine(out, merged({&s.tracks[i], &s.tracks[j]}));
    std::vector<const Track*> all;
    for (const auto& t : s.tracks) all.push_back(&t);
    for (auto& v : voiceLines(merged(all))) out.push_back({v.label, std::move(v.notes)});
    return out;
}

// ---------------- locator ----------------

struct Passage {
    std::size_t source = 0;
    const Line* a = nullptr;  // the song (reuse: the first place)
    const Line* b = nullptr;  // the reference (reuse: the second place)
    std::size_t firstA = 0, firstB = 0, length = 0;
    int equal = 0;
    Tick beatTicks = 0;  // from the first onset to the end of the last note in b
    int ppq = 480;       // of b

    Tick startA() const { return a->notes[firstA].start; }
    Tick startB() const { return b->notes[firstB].start; }
    Tick endA() const { return std::max(a->notes[firstA + length - 1].end(), startA() + 1); }
    Tick endB() const { return std::max(b->notes[firstB + length - 1].end(), startB() + 1); }
    int transposition() const { return a->notes[firstA].pitch - b->notes[firstB].pitch; }
    bool same(std::size_t i) const { return a->notes[firstA + i].pitch - b->notes[firstB + i].pitch == transposition(); }
};

bool reachesMinimum(const Passage& p) {
    if (p.equal < kSpanMinNotes || p.beatTicks < static_cast<Tick>(kSpanMinBeats) * p.ppq) return false;
    std::set<int> pitches;
    for (std::size_t i = 0; i < p.length; ++i)
        if (p.same(i)) pitches.insert(p.b->notes[p.firstB + i].pitch);
    return static_cast<int>(pitches.size()) >= kSpanMinPitches;
}

// MG-5009: whether a passage on this line could reach the minimum at all; `beats` are measured in the reference only.
bool lineCanReach(const Line& line, int ppq, bool beats) {
    if (line.notes.size() < static_cast<std::size_t>(kSpanMinNotes)) return false;
    std::set<int> pitches;
    Tick end = 0;
    for (const auto& n : line.notes) {
        pitches.insert(n.pitch);
        end = std::max(end, n.end());
    }
    return static_cast<int>(pitches.size()) >= kSpanMinPitches &&
           (!beats || end - line.notes.front().start >= static_cast<Tick>(kSpanMinBeats) * ppq);
}

using SeedKey = std::tuple<int, int, int>;  // the intervals of kSpanSeedNotes notes
static_assert(kSpanSeedNotes == 4);

SeedKey seedAt(const std::vector<Note>& n, std::size_t i) {
    return {n[i + 1].pitch - n[i].pitch, n[i + 2].pitch - n[i + 1].pitch, n[i + 3].pitch - n[i + 2].pitch};
}

using SeedIndex = std::map<SeedKey, std::vector<std::size_t>>;

// Seeds on one held pitch are left out: they are everywhere, and a passage that counts has other seeds.
SeedIndex indexOf(const Line& l) {
    SeedIndex out;
    for (std::size_t i = 0; i + kSpanSeedNotes <= l.notes.size(); ++i)
        if (const SeedKey k = seedAt(l.notes, i); k != SeedKey{0, 0, 0}) out[k].push_back(i);
    return out;
}

// Every passage of line a that is also in line b at one transposition. With `self`, a and b are the same line and only
// later places are taken, each cut where it would run into itself.
void locate(const Line& a, const Line& b, const SeedIndex& index, int ppq, bool self, std::vector<Passage>& out) {
    const auto& x = a.notes;
    const auto& y = b.notes;
    std::vector<std::size_t> doneTo(x.size() + y.size(), 0);  // per diagonal: the notes of a already in a passage
    for (std::size_t i = 0; i + kSpanSeedNotes <= x.size(); ++i) {
        const auto found = index.find(seedAt(x, i));
        if (found == index.end()) continue;
        for (const std::size_t r : found->second) {
            if (self && r <= i) continue;
            std::size_t& done = doneTo[i + y.size() - r];
            if (i < done) continue;
            const int shift = x[i].pitch - y[r].pitch;
            // Grow from the seed one side at a time; `total` and `changed` cover the passage up to its last equal note.
            int total = kSpanSeedNotes, changed = 0;
            auto grow = [&](auto pitchesAt, std::size_t room) {
                std::size_t kept = 0;
                int inARow = 0;
                for (std::size_t k = 1; k <= room; ++k) {
                    const auto [px, py] = pitchesAt(k);
                    if (px - py != shift) {
                        if (++inARow > kSpanMaxChangedInARow) break;
                        continue;
                    }
                    const int newTotal = total + inARow + 1, newChanged = changed + inARow;
                    if (newChanged * kSpanChangedDivisor > newTotal) break;
                    total = newTotal;
                    changed = newChanged;
                    inARow = 0;
                    kept = k;
                }
                return kept;
            };
            const std::size_t last = i + kSpanSeedNotes - 1, lastR = r + kSpanSeedNotes - 1;
            const std::size_t after = grow([&](std::size_t k) { return std::pair(x[last + k].pitch, y[lastR + k].pitch); },
                                           std::min(x.size() - 1 - last, y.size() - 1 - lastR));
            const std::size_t before = grow([&](std::size_t k) { return std::pair(x[i - k].pitch, y[r - k].pitch); }, std::min(i, r));
            Passage p;
            p.a = &a;
            p.b = &b;
            p.firstA = i - before;
            p.firstB = r - before;
            p.length = before + kSpanSeedNotes + after;
            done = p.firstA + p.length;
            if (self) p.length = std::min(p.length, p.firstB - p.firstA);
            while (p.length > 1 && !p.same(p.length - 1)) --p.length;
            for (std::size_t k = 0; k < p.length; ++k) p.equal += p.same(k);
            p.ppq = ppq;
            p.beatTicks = p.endB() - p.startB();
            out.push_back(p);
        }
    }
}

bool overlap(const Passage& p, const Passage& q) {
    return p.startA() < q.endA() && q.startA() < p.endA() && p.startB() < q.endB() && q.startB() < p.endB();
}

// The longest passages first; of passages at one place in both songs only the first is kept.
std::vector<Passage> onePerPlace(std::vector<Passage> found) {
    std::stable_sort(found.begin(), found.end(), [](const Passage& p, const Passage& q) {
        return std::make_tuple(-p.equal, p.startA(), p.startB()) < std::make_tuple(-q.equal, q.startA(), q.startB());
    });
    std::vector<Passage> kept;
    for (const auto& p : found)
        if (std::none_of(kept.begin(), kept.end(), [&](const Passage& q) { return overlap(p, q); })) kept.push_back(p);
    return kept;
}

// ---------------- report ----------------

std::vector<std::string> tracksIn(const Line& l, std::size_t first, const Passage& p, const Song& s) {
    std::set<std::size_t> used;
    for (std::size_t i = 0; i < p.length; ++i)
        if (p.same(i)) used.insert(static_cast<std::size_t>(l.notes[first + i].id));
    std::vector<std::string> out;
    for (const std::size_t t : used) out.push_back(s.names[t]);
    return out;
}

Json placeJson(const Line& l, std::size_t first, const Passage& p, const Song& s, Tick start, Tick end) {
    Json j = Json::object();
    Json tracks = Json::array();
    for (const auto& name : tracksIn(l, first, p, s)) tracks.push(name);
    j["tracks"] = std::move(tracks);
    j["voice"] = l.voice;
    j["start_tick"] = static_cast<std::int64_t>(start);
    j["end_tick"] = static_cast<std::int64_t>(end);
    Json bars = Json::array();
    bars.push(static_cast<std::int64_t>(s.score->timeMap.tickToBar(start).bar + 1));
    bars.push(static_cast<std::int64_t>(s.score->timeMap.tickToBar(end - 1).bar + 1));
    j["bars"] = std::move(bars);
    return j;
}

Json passageJson(const Passage& p, const Song& a, const Song& b, const char* nameA, const char* nameB) {
    Json e = Json::object();
    e[nameA] = placeJson(*p.a, p.firstA, p, a, p.startA(), p.endA());
    e[nameB] = placeJson(*p.b, p.firstB, p, b, p.startB(), p.endB());
    e["notes_equal"] = static_cast<std::int64_t>(p.equal);
    e["notes_changed"] = static_cast<std::int64_t>(p.length) - p.equal;
    e["transposition"] = static_cast<std::int64_t>(p.transposition());
    e["beats"] = sixPlaces(static_cast<double>(p.beatTicks) / p.ppq);
    return e;
}

// MG-3382: one passage of a report as a place in the summary of its reference.
Json placeInSummary(const Json& passage) {
    Json p = Json::object();
    p["song_bars"] = passage["song"]["bars"];
    p["reference_bars"] = passage["reference"]["bars"];
    p["notes_equal"] = passage["notes_equal"];
    return p;
}

Json minimumJson() {
    Json m = Json::object();
    m["notes"] = static_cast<std::int64_t>(kSpanMinNotes);
    m["beats"] = static_cast<std::int64_t>(kSpanMinBeats);
    m["pitches"] = static_cast<std::int64_t>(kSpanMinPitches);
    m["rule"] = "a passage with fewer equal notes, fewer quarter-note beats or fewer different pitches is no hit";
    return m;
}

Json toleranceJson() {
    Json t = Json::object();
    t["changed_in_a_row"] = static_cast<std::int64_t>(kSpanMaxChangedInARow);
    t["changed_share"] = 1.0 / kSpanChangedDivisor;
    t["seed_notes"] = static_cast<std::int64_t>(kSpanSeedNotes);
    t["transposition"] = "invariant";
    t["rhythm"] = "not compared";
    t["added_or_removed"] = "end the passage";
    return t;
}

Json reuseOf(const Song& s) {
    const std::vector<Line> lines = trackLines(s);
    std::vector<SeedIndex> index;
    for (const auto& l : lines) index.push_back(indexOf(l));
    std::vector<Passage> found;
    for (std::size_t i = 0; i < lines.size(); ++i)
        for (std::size_t j = i; j < lines.size(); ++j) {
            std::vector<Passage> raw;
            locate(lines[i], lines[j], index[j], s.score->timeMap.ppq(), i == j, raw);
            for (Passage& p : raw) {
                if (p.startA() > p.startB()) {  // the earlier place first
                    std::swap(p.a, p.b);
                    std::swap(p.firstA, p.firstB);
                }
                // Two tracks that play the same line together are no reuse.
                if (p.b->notes[p.firstB].start < p.a->notes[p.firstA + p.length - 1].start + 1) continue;
                p.beatTicks = p.endB() - p.startB();
                if (reachesMinimum(p)) found.push_back(p);
            }
        }
    const auto kept = onePerPlace(std::move(found));
    Json r = Json::object();
    r["note"] = "passages of this song that come back later in it; normal in a song, listed apart and never a hit";
    Json entries = Json::array();
    for (std::size_t i = 0; i < kept.size() && i < kSpanMaxEntries; ++i) entries.push(passageJson(kept[i], s, s, "first", "again"));
    r["entries"] = std::move(entries);
    r["dropped"] = static_cast<std::int64_t>(kept.size() - std::min(kept.size(), kSpanMaxEntries));
    return r;
}

// ---------------- piano roll ----------------

constexpr int kRollStepsPerBeat = 4;  // a sixteenth-note grid
constexpr int kRollMaxTransposition = 12;

struct Cells {
    std::uint64_t low = 0, high = 0;  // one bit per sounding pitch
    int count() const { return std::popcount(low) + std::popcount(high); }
};

Cells moved(const Cells& c, int semitones) {
    if (semitones == 0) return c;
    if (semitones > 0) return {c.low << semitones, (c.high << semitones) | (c.low >> (64 - semitones))};
    const int s = -semitones;
    return {(c.low >> s) | (c.high << (64 - s)), c.high >> s};
}

std::vector<Cells> rollOf(const Composition& c) {
    const Tick ppq = std::max(1, c.timeMap.ppq());
    std::vector<Cells> roll;
    for (const auto& t : c.tracks) {
        if (!pitchedTrack(t)) continue;
        for (const auto& n : t.notes) {
            if (n.duration <= 0 || n.start < 0 || n.pitch < 0 || n.pitch > 127) continue;
            const auto first = static_cast<std::size_t>(n.start * kRollStepsPerBeat / ppq);
            const auto last = static_cast<std::size_t>((n.end() * kRollStepsPerBeat - 1) / ppq);
            if (roll.size() <= last) roll.resize(last + 1);
            for (std::size_t s = first; s <= last; ++s)
                (n.pitch < 64 ? roll[s].low : roll[s].high) |= std::uint64_t{1} << (n.pitch % 64);
        }
    }
    return roll;
}

struct RollMatch {
    double similarity = 0.0;
    int transposition = 0;    // semitones added to the reference
    std::int64_t offset = 0;  // beats from the start of the song to the start of the reference
};

RollMatch bestRollMatch(const std::vector<Cells>& song, const std::vector<Cells>& ref) {
    const bool refShorter = ref.size() <= song.size();
    const auto& shorter = refShorter ? ref : song;
    const auto& longer = refShorter ? song : ref;
    std::vector<std::int64_t> before(longer.size() + 1, 0);  // cells before each step
    for (std::size_t i = 0; i < longer.size(); ++i) before[i + 1] = before[i] + longer[i].count();
    RollMatch best;
    for (int k = 0; k <= 2 * kRollMaxTransposition; ++k) {  // 0, 1, -1, 2, -2, ...: the smallest move wins a tie
        const int semitones = k % 2 ? (k + 1) / 2 : -(k / 2);
        std::vector<Cells> moving;
        std::int64_t cells = 0;
        for (const auto& c : shorter) {
            moving.push_back(moved(c, refShorter ? semitones : -semitones));
            cells += moving.back().count();
        }
        for (std::size_t at = 0; at + shorter.size() <= longer.size(); at += kRollStepsPerBeat) {
            const std::int64_t there = before[at + shorter.size()] - before[at];
            if (cells == 0 || there == 0) continue;
            std::int64_t shared = 0;
            for (std::size_t i = 0; i < moving.size(); ++i)
                shared += Cells{moving[i].low & longer[at + i].low, moving[i].high & longer[at + i].high}.count();
            const double value = sixPlaces(static_cast<double>(shared) / std::sqrt(static_cast<double>(cells) * static_cast<double>(there)));
            if (value > best.similarity) {
                const auto beats = static_cast<std::int64_t>(at / kRollStepsPerBeat);
                best = {value, semitones, refShorter ? beats : -beats};
            }
        }
    }
    return best;
}

}  // namespace

SpanReport findSpans(const Composition& song, const std::vector<SpanReference>& references) {
    const Song s = songOf(song);
    const std::vector<Line> songLines = allLines(s, true);
    SpanReport out;
    out.songCanReach = std::any_of(songLines.begin(), songLines.end(), [](const Line& l) { return lineCanReach(l, 0, false); });
    Json entries = Json::array(), longestShort = Json::array();
    std::int64_t shortMatches = 0;
    std::size_t total = 0;
    for (std::size_t si = 0; si < references.size(); ++si) {
        const Song ref = songOf(*references[si].song);
        std::vector<Passage> raw, longEnough, tooShort;
        const std::vector<Line> refLines = allLines(ref, false);
        for (const auto& rl : refLines) {
            const SeedIndex index = indexOf(rl);
            for (const auto& sl : songLines) locate(sl, rl, index, ref.score->timeMap.ppq(), false, raw);
        }
        for (const auto& p : raw) (reachesMinimum(p) ? longEnough : tooShort).push_back(p);
        const auto kept = onePerPlace(std::move(longEnough));
        ReferenceSpans mine;
        mine.canReach = std::any_of(refLines.begin(), refLines.end(), [&](const Line& l) { return lineCanReach(l, ref.score->timeMap.ppq(), true); });
        mine.places = kept.size();
        if (!kept.empty()) {  // the longest passage stands first
            const Json e = passageJson(kept.front(), s, ref, "song", "reference");
            mine.longest = placeInSummary(e);
            mine.longest["notes_changed"] = e["notes_changed"];
            mine.longest["beats"] = e["beats"];
        }
        for (const auto& p : kept) {
            for (const auto& track : tracksIn(*p.a, p.firstA, p, s)) out.hits.insert({si, track});
            mine.equalNotes += p.equal;
            if (total++ >= kSpanMaxEntries) continue;
            Json e = passageJson(p, s, ref, "song", "reference");
            mine.listed.push(placeInSummary(e));
            e["source"] = references[si].label;
            entries.push(std::move(e));
        }
        out.perReference.push_back(std::move(mine));
        // A short match inside a span is part of it. The others are counted once per pair of places.
        std::set<std::pair<Tick, Tick>> places;
        const Passage* longest = nullptr;
        for (const auto& p : tooShort) {
            if (std::any_of(kept.begin(), kept.end(), [&](const Passage& q) { return overlap(p, q); })) continue;
            places.insert({p.startA(), p.startB()});
            if (!longest || p.equal > longest->equal) longest = &p;
        }
        shortMatches += static_cast<std::int64_t>(places.size());
        if (longest) {
            Json e = passageJson(*longest, s, ref, "song", "reference");
            e["source"] = references[si].label;
            longestShort.push(std::move(e));
        }
    }
    Json r = Json::object();
    r["version"] = kSpanVersion;
    r["lines"] =
        "song: the top line of every pitched track, the merged top line of every pair of the first 16 of them, and the voice "
        "lines (MG-687) of all of them merged; reference: the top line of every pitched track and the voice lines of all merged";
    r["minimum"] = minimumJson();
    r["tolerance"] = toleranceJson();
    r["entries"] = std::move(entries);
    r["dropped"] = static_cast<std::int64_t>(total - std::min(total, kSpanMaxEntries));
    r["short_matches"] = shortMatches;
    r["longest_short"] = std::move(longestShort);
    out.spans = std::move(r);
    out.reuse = reuseOf(s);
    return out;
}

Json pianoRollBaseline(const Composition& song, const std::vector<SpanReference>& references) {
    Json b = Json::object();
    b["name"] = "piano_roll_cosine";
    b["version"] = kSpanVersion;
    b["rule"] =
        "one cell per sounding pitch and sixteenth note of all pitched tracks; the shorter song slides along the longer one in "
        "steps of a beat and up to 12 semitones up and down; similarity = the largest value of shared cells / square root of "
        "(cells of one x cells of the other there)";
    b["note"] = "a simple measure for comparison; it never changes the outcome";
    const auto roll = rollOf(song);
    const char* absent = references.empty() ? "no reference sources" : roll.empty() ? "the song has no pitched notes" : nullptr;
    b["status"] = absent ? "absent" : "computed";
    if (absent) b["reason"] = absent;
    Json entries = Json::array();
    for (const auto& ref : references) {
        if (absent) break;
        Json e = Json::object();
        e["source"] = ref.label;
        const auto refRoll = rollOf(*ref.song);
        if (refRoll.empty()) {
            e["reason"] = "the reference has no pitched notes";
        } else {
            const RollMatch m = bestRollMatch(roll, refRoll);
            e["similarity"] = m.similarity;
            e["transposition"] = static_cast<std::int64_t>(m.transposition);
            e["offset_beats"] = m.offset;
        }
        entries.push(std::move(e));
    }
    b["entries"] = std::move(entries);
    return b;
}

}  // namespace mg::analysis
