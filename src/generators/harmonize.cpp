// MG-1469 melody harmonizer (see harmonize.h). Original implementation.
#include "midigenesis/generators/harmonize.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <set>
#include <string>

#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/theory/theory.h"

namespace mg::gen {

namespace {
struct Candidate {
    std::string roman;
    std::vector<int> pcs;
    ChordEvent event;  // start and duration set per span
};
bool holds(const Candidate& c, int pitch) { return std::find(c.pcs.begin(), c.pcs.end(), theory::pc(pitch)) != c.pcs.end(); }
}  // namespace

bool isStrongBeat(const TimeMap& tm, Tick t) {
    const auto pos = tm.tickToBar(t);
    if (pos.tickInBar == 0) return true;
    const auto m = tm.meterAtBar(pos.bar);
    const Tick bar = tm.ticksPerBar(pos.bar);
    return m.numerator % 2 == 0 && bar % 2 == 0 && pos.tickInBar == bar / 2;
}

std::optional<Tick> strongBeatNear(const TimeMap& tm, Tick t, Tick tolerance) {
    if (t < 0) return std::nullopt;
    if (tolerance <= 0) return isStrongBeat(tm, t) ? std::optional<Tick>(t) : std::nullopt;
    const int bar = tm.tickToBar(t).bar;
    std::optional<Tick> best;
    for (int b = std::max(0, bar - 1); b <= bar + 1; ++b) {
        const Tick start = tm.barToTick(b), len = tm.ticksPerBar(b);
        std::vector<Tick> beats{start};
        if (tm.meterAtBar(b).numerator % 2 == 0 && len % 2 == 0) beats.push_back(start + len / 2);
        for (Tick x : beats)
            if (std::abs(x - t) <= tolerance && (!best || std::abs(x - t) < std::abs(*best - t))) best = x;
    }
    return best;
}

std::pair<int, int> melodyBarRange(const std::vector<Note>& melody, const TimeMap& tm, Tick tolerance) {
    if (melody.empty()) return {0, -1};
    Tick first = melody.front().start, end = 0;
    for (const auto& n : melody) {
        first = std::min(first, n.start);
        end = std::max(end, n.start + std::max<Tick>(n.duration, 1));
    }
    if (auto near = strongBeatNear(tm, first, tolerance)) first = std::max(first, *near);
    return {tm.tickToBar(std::max<Tick>(0, first)).bar, tm.tickToBar(end - 1).bar};
}

Result<std::vector<ChordEvent>> harmonizeMelody(const std::vector<Note>& melody, const TimeMap& tm, const KeySignature& key, int startBar, int bars,
                                                const HarmonizeOptions& options, HarmonizeReport* report) {
    using R = Result<std::vector<ChordEvent>>;
    if (startBar < 0 || bars < 1 || bars > 4096) return R::fail("harmonize.bad_span", "harmonize needs 1..4096 bars from bar 1 or later");
    auto scale = theory::findScale(key.scale);
    if (!scale) return R::fail("harmonize.bad_key", "unknown scale '" + key.scale + "'");
    static const std::set<std::string> kGrammars{"pop", "classical", "jazz", "trance", "ambient", "modal"};
    if (!kGrammars.count(options.grammar)) return R::fail("harmonize.bad_grammar", "unknown grammar '" + options.grammar + "'");
    const auto& iv = scale.value().intervals;
    const bool minor = std::find(iv.begin(), iv.end(), 3) != iv.end() && std::find(iv.begin(), iv.end(), 4) == iv.end();
    const theory::HarmonicGrammar g = theory::grammarFor(options.grammar, minor);
    // Vocabulary: every chord named in the grammar's rules, in first-seen order.
    std::vector<Candidate> vocab;
    auto add = [&](const std::string& roman) {
        if (std::any_of(vocab.begin(), vocab.end(), [&](const Candidate& c) { return c.roman == roman; })) return;
        auto ch = theory::romanToChord(roman, key);
        if (!ch) return;
        Candidate c;
        c.roman = roman;
        c.pcs = ch.value().pitchClasses();
        c.event.symbol = ch.value().symbol(theory::keyPrefersFlats(key.tonic, key.scale));
        c.event.roman = roman;
        c.event.root = ch.value().root;
        c.event.pitchClasses = c.pcs;
        vocab.push_back(std::move(c));
    };
    add(g.start);
    for (const auto& r : g.rules) {
        add(r.from);
        add(r.to);
    }
    add(g.final);
    if (vocab.empty()) return R::fail("harmonize.bad_grammar", "the grammar has no chord this key can spell");
    // Spans.
    struct Span { Tick a, b; std::vector<int> strong, weak; };
    std::vector<Span> spans;
    // A note within the tolerance of a strong beat counts there (and in that beat's span).
    auto fill = [&](Span& s) {
        for (const auto& n : melody) {
            const auto beat = strongBeatNear(tm, n.start, options.strongTolerance);
            const Tick at = beat ? *beat : n.start;
            if (at >= s.a && at < s.b) (beat ? s.strong : s.weak).push_back(n.pitch);
        }
    };
    for (int b = startBar; b < startBar + bars; ++b) {
        Span whole{tm.barToTick(b), tm.barToTick(b + 1), {}, {}};
        fill(whole);
        const Tick len = whole.b - whole.a;
        bool split = false;
        if (options.splitBars && whole.strong.size() >= 2 && tm.meterAtBar(b).numerator % 2 == 0 && len % 2 == 0) {
            std::size_t best = 0;
            for (const auto& c : vocab)
                best = std::max<std::size_t>(best, static_cast<std::size_t>(std::count_if(whole.strong.begin(), whole.strong.end(), [&](int p) { return holds(c, p); })));
            split = 5 * best < 4 * whole.strong.size();
        }
        if (!split) {
            spans.push_back(std::move(whole));
        } else {
            Span x{whole.a, whole.a + len / 2, {}, {}}, y{whole.a + len / 2, whole.b, {}, {}};
            fill(x);
            fill(y);
            spans.push_back(std::move(x));
            spans.push_back(std::move(y));
        }
    }
    // Best path (Viterbi).
    const std::size_t n = spans.size(), k = vocab.size();
    auto local = [&](std::size_t s, std::size_t c) {
        double v = 0;
        for (int p : spans[s].strong) v += holds(vocab[c], p) ? 10 : 0;
        for (int p : spans[s].weak) v += holds(vocab[c], p) ? 1 : 0;
        return v;
    };
    auto step = [&](std::size_t from, std::size_t to) {
        double w = -4;
        for (const auto& r : g.rules)
            if (r.from == vocab[from].roman && r.to == vocab[to].roman) w = r.weight;
        if (from == to) w = -3;
        return w;
    };
    std::vector<std::vector<double>> score(n, std::vector<double>(k, 0));
    std::vector<std::vector<std::size_t>> back(n, std::vector<std::size_t>(k, 0));
    for (std::size_t c = 0; c < k; ++c) score[0][c] = local(0, c) + (vocab[c].roman == g.start ? 1 : 0);
    for (std::size_t s = 1; s < n; ++s)
        for (std::size_t c = 0; c < k; ++c) {
            double best = -std::numeric_limits<double>::infinity();
            std::size_t arg = 0;
            for (std::size_t p = 0; p < k; ++p) {
                const double v = score[s - 1][p] + step(p, c);
                if (v > best) {
                    best = v;
                    arg = p;
                }
            }
            score[s][c] = best + local(s, c);
            back[s][c] = arg;
        }
    std::size_t last = 0;
    double bestEnd = -std::numeric_limits<double>::infinity();
    for (std::size_t c = 0; c < k; ++c) {
        const double v = score[n - 1][c] + (vocab[c].roman == g.final ? 3 : 0);
        if (v > bestEnd) {
            bestEnd = v;
            last = c;
        }
    }
    std::vector<std::size_t> path(n);
    path[n - 1] = last;
    for (std::size_t s = n - 1; s > 0; --s) path[s - 1] = back[s][path[s]];
    // Chords (adjacent equal spans merge) and the report.
    HarmonizeReport rep;
    rep.spans = static_cast<int>(n);
    std::vector<ChordEvent> out;
    std::set<std::string> distinct;
    for (std::size_t s = 0; s < n; ++s) {
        const Candidate& c = vocab[path[s]];
        rep.romans.push_back(c.roman);
        distinct.insert(c.roman);
        for (int p : spans[s].strong) {
            ++rep.strongNotes;
            rep.strongChordTones += holds(c, p) ? 1 : 0;
        }
        if (!out.empty() && out.back().roman == c.roman && out.back().start + out.back().duration == spans[s].a) {
            out.back().duration = spans[s].b - out.back().start;
            continue;
        }
        ChordEvent e = c.event;
        e.start = spans[s].a;
        e.duration = spans[s].b - spans[s].a;
        out.push_back(std::move(e));
    }
    rep.distinctChords = static_cast<int>(distinct.size());
    rep.strongShare = rep.strongNotes > 0 ? static_cast<double>(rep.strongChordTones) / rep.strongNotes : 0.0;
    if (report) *report = rep;
    return out;
}

// ---------------- MG-3828 key changes ----------------
std::vector<KeyStretch> keyStretches(const Composition& song, int firstBar, int lastBar) {
    std::vector<KeyStretch> out;
    if (lastBar < firstBar) return out;
    std::vector<KeyChange> changes = song.keyChanges;
    std::stable_sort(changes.begin(), changes.end(), [](const KeyChange& a, const KeyChange& b) { return a.bar < b.bar; });
    out.push_back({firstBar, lastBar, song.key});
    for (const auto& change : changes) {
        if (change.bar > lastBar) break;
        if (change.bar <= out.back().firstBar) {
            out.back().key = change.key;  // holds from the start of this stretch
            if (out.size() > 1 && out[out.size() - 2].key == change.key) {
                out.pop_back();
                out.back().lastBar = lastBar;
            }
        } else if (!(change.key == out.back().key)) {
            out.back().lastBar = change.bar - 1;
            out.push_back({change.bar, lastBar, change.key});
        }
    }
    return out;
}

std::string keyStretchText(const std::vector<KeyStretch>& stretches) {
    static const char* const kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    std::string text;
    for (const auto& s : stretches)
        text += (text.empty() ? "" : ", ") + std::string(kNames[theory::pc(s.key.tonic)]) + " " + s.key.scale + " from bar " + std::to_string(s.firstBar + 1);
    return text;
}

Result<std::vector<ChordEvent>> harmonizeStretches(const std::vector<Note>& melody, const TimeMap& tm, const std::vector<KeyStretch>& stretches,
                                                   const HarmonizeOptions& options, HarmonizeReport* report) {
    using R = Result<std::vector<ChordEvent>>;
    if (stretches.empty() || stretches.back().lastBar - stretches.front().firstBar >= 4096)
        return R::fail("harmonize.bad_span", "harmonize needs 1..4096 bars from bar 1 or later");
    HarmonizeReport sum;
    std::vector<ChordEvent> out;
    for (const auto& s : stretches) {
        HarmonizeReport one;
        auto chords = harmonizeMelody(melody, tm, s.key, s.firstBar, s.lastBar - s.firstBar + 1, options, &one);
        if (!chords) return chords.error();
        if (stretches.size() == 1) {
            if (report) *report = one;
            return chords;
        }
        out.insert(out.end(), chords.value().begin(), chords.value().end());
        sum.spans += one.spans;
        sum.strongNotes += one.strongNotes;
        sum.strongChordTones += one.strongChordTones;
        sum.romans.insert(sum.romans.end(), one.romans.begin(), one.romans.end());
    }
    std::set<std::string> distinct;
    for (const auto& c : out) distinct.insert(c.symbol);
    sum.distinctChords = static_cast<int>(distinct.size());
    sum.strongShare = sum.strongNotes > 0 ? static_cast<double>(sum.strongChordTones) / sum.strongNotes : 0.0;
    if (report) *report = sum;
    return out;
}

namespace {
// [s, e) minus the sorted, disjoint `cuts`.
std::vector<std::pair<Tick, Tick>> minus(Tick s, Tick e, const std::vector<std::pair<Tick, Tick>>& cuts) {
    std::vector<std::pair<Tick, Tick>> out;
    Tick at = s;
    for (const auto& [ca, cb] : cuts) {
        if (cb <= at || ca >= e) continue;
        if (ca > at) out.push_back({at, ca});
        at = std::max(at, cb);
        if (at >= e) break;
    }
    if (at < e) out.push_back({at, e});
    return out;
}
// Sorted, merged spans.
std::vector<std::pair<Tick, Tick>> normalized(std::vector<std::pair<Tick, Tick>> v) {
    std::stable_sort(v.begin(), v.end());
    std::vector<std::pair<Tick, Tick>> out;
    for (const auto& x : v) {
        if (x.second <= x.first) continue;
        if (!out.empty() && x.first <= out.back().second) out.back().second = std::max(out.back().second, x.second);
        else out.push_back(x);
    }
    return out;
}
}  // namespace

HarmonizeMerge mergeHarmonizedChords(const std::vector<ChordEvent>& existing, const std::vector<ChordEvent>& generated, Tick a, Tick b,
                                     std::vector<std::pair<Tick, Tick>> protectedSpans) {
    HarmonizeMerge m;
    // The span the new chords may fill: [a, b) without the protected spans.
    const auto prot = normalized(std::move(protectedSpans));
    const auto open = minus(a, b, prot);
    for (const auto& c : existing) {
        const auto kept = minus(c.start, c.start + std::max<Tick>(c.duration, 1), open);
        if (kept.size() != 1 || kept.front().first != c.start || kept.front().second != c.start + std::max<Tick>(c.duration, 1)) ++m.replaced;
        for (const auto& [s, e] : kept) {
            ChordEvent x = c;
            x.start = s;
            x.duration = e - s;
            m.chords.push_back(std::move(x));
        }
    }
    for (const auto& g : generated)
        for (const auto& [s, e] : minus(g.start, g.start + g.duration, prot)) {
            if (s < a || e > b) continue;  // generated chords lie in [a, b)
            ChordEvent x = g;
            x.start = s;
            x.duration = e - s;
            m.added.push_back(x);
            m.chords.push_back(std::move(x));
        }
    std::stable_sort(m.chords.begin(), m.chords.end(), [](const ChordEvent& x, const ChordEvent& y) { return x.start < y.start; });
    return m;
}

std::vector<Note> chordTrackNotes(const std::vector<ChordEvent>& chords, int low, int high) {
    std::vector<Note> out;
    for (const auto& c : chords) {
        std::vector<int> pitches;
        int floor = low;
        for (int pc : c.pitchClasses) {
            int p = floor + ((theory::pc(pc) - theory::pc(floor)) + 12) % 12;
            while (p > high) p -= 12;
            if (p < low) continue;
            pitches.push_back(p);
            floor = p + 1;
            if (floor > high) floor = low;
        }
        std::sort(pitches.begin(), pitches.end());
        pitches.erase(std::unique(pitches.begin(), pitches.end()), pitches.end());
        for (int p : pitches) out.push_back(Note{0, c.start, c.duration, p, 72});
    }
    return out;
}

// ---------------- MG-1535 accompaniment for a played part ----------------
// MG-3827: moved unchanged from the command `harmonize` (MG-1469).
Status harmonizeSong(Composition& song, std::size_t melodyTrack, const HarmonizeSongOptions& options, HarmonizeSongReport* report) {
    HarmonizeSongReport local;
    HarmonizeSongReport& rep = report ? *report : local;
    rep = {};
    if (melodyTrack >= song.tracks.size()) return Error{"harmonize.unknown_track", "the song has no such track"};
    const Track& mel = song.tracks[melodyTrack];
    if (mel.role == TrackRole::Drums || mel.role == TrackRole::Percussion || mel.channel == 9)
        return Error{"harmonize.drum_melody", "track '" + mel.name + "' is a drum track, not a melody"};
    if (mel.notes.empty()) return Error{"harmonize.empty", "track '" + mel.name + "' has no notes"};
    const std::string& name = options.name;
    if (std::any_of(song.tracks.begin(), song.tracks.end(), [&](const Track& t) { return t.name == name; }))
        return Error{"harmonize.name_taken", "a track named '" + name + "' already exists"};
    int channel = -1;
    std::set<int> used;
    for (const auto& x : song.tracks) used.insert(x.channel);
    for (int ch = 0; ch < 16 && channel < 0; ++ch)
        if (ch != 9 && !used.count(ch)) channel = ch;
    if (channel < 0) return Error{"harmonize.no_channel", "every melodic MIDI channel is taken; remove or merge a track first"};

    HarmonizeOptions o;
    o.grammar = options.grammar;
    o.splitBars = options.splitBars;
    o.strongTolerance = std::max<Tick>(1, song.timeMap.ppq() / 8);  // a 32nd note: played timing still counts
    rep.strongTolerance = o.strongTolerance;
    rep.keyAssumed = !song.keyDeclared;
    // Only the melody's own bars, from its first bar to its last; every other chord stays.
    const auto [firstBar, lastBar] = melodyBarRange(mel.notes, song.timeMap, o.strongTolerance);
    rep.firstBar = firstBar;
    rep.lastBar = lastBar;
    rep.keys = keyStretches(song, firstBar, lastBar);
    rep.keysDiffer = rep.keys.size() > 1 || (rep.keys.size() == 1 && !(rep.keys.front().key == song.key));
    auto chords = harmonizeStretches(mel.notes, song.timeMap, rep.keys, o, &rep.chords);
    if (!chords) return chords.error();

    // Protected: locked chords, locked sections and region locks that cover chords keep what they have.
    std::vector<std::pair<Tick, Tick>> prot;
    for (const auto& c : song.chords)
        if (c.locked) prot.push_back({c.start, c.start + std::max<Tick>(c.duration, 1)});
    for (const auto& l : lockedSectionRegions(song)) prot.push_back({l.start, l.end});
    if (auto locks = regionLocksOf(song))
        for (const auto& l : locks.value())
            if (l.kinds & kRegionChords) prot.push_back({l.start, l.end});
    rep.protectedSpans = prot.size();
    const Tick a = song.timeMap.barToTick(firstBar), b = song.timeMap.barToTick(lastBar + 1);
    auto merged = mergeHarmonizedChords(song.chords, chords.value(), a, b, prot);
    rep.replaced = merged.replaced;

    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const Track& x = song.tracks[i];
        const bool playsChords = x.role == TrackRole::Chords || x.role == TrackRole::Pad || x.role == TrackRole::Piano ||
                                 x.role == TrackRole::Strings || x.role == TrackRole::Guitar;
        if (playsChords && x.name != mel.name &&
            std::any_of(x.notes.begin(), x.notes.end(), [&](const Note& n) { return n.start >= a && n.start < b; }))
            rep.oldPlayers.push_back(i);
    }

    Track t;
    t.name = name;
    t.role = TrackRole::Chords;
    t.channel = channel;
    t.program = 0;
    t.engine = "harmonize";
    t.notes = chordTrackNotes(merged.added, o.low, o.high);
    t.id = song.allocateId();
    for (auto& n : t.notes) n.id = song.allocateId();
    song.chords = std::move(merged.chords);
    song.tracks.push_back(std::move(t));
    return Unit{};
}

Result<Composition> accompanyPlayedPart(const Composition& played, StableId track, const AccompanyOptions& options, AccompanyReport* report) {
    using R = Result<Composition>;
    const Track* part = nullptr;
    for (const auto& t : played.tracks)
        if (t.id == track) part = &t;
    if (!part) return R::fail("accompany.unknown_track", "the played song has no track with id " + std::to_string(track));
    if (part->role == TrackRole::Drums || part->role == TrackRole::Percussion)
        return R::fail("accompany.unpitched_part", "track '" + part->name + "' is drums or percussion: there is no harmony to follow");
    if (part->notes.empty()) return R::fail("accompany.empty_part", "track '" + part->name + "' has no notes to accompany");

    const TimeMap& tm = played.timeMap;
    const Tick tolerance = options.strongTolerance >= 0 ? options.strongTolerance : Tick(tm.ppq() / 8);
    std::vector<Note> notes = part->notes;
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    const auto [firstBar, lastBar] = melodyBarRange(notes, tm, tolerance);
    // MG-3849: one key per stretch of played bars, the harmonize command's rule; one stretch is the old single-key result.
    const auto keys = keyStretches(played, firstBar, lastBar);

    HarmonizeOptions ho;
    ho.grammar = options.grammar;
    ho.splitBars = options.splitBars;
    ho.low = options.chordLow;
    ho.high = options.chordHigh;
    ho.strongTolerance = tolerance;
    HarmonizeReport hr;
    auto chords = harmonizeStretches(notes, tm, keys, ho, &hr);
    if (!chords) return chords.error();

    Composition out;
    out.title = played.title + " (accompaniment)";
    out.timeMap = played.timeMap;
    out.key = played.key;
    out.keyChanges = played.keyChanges;
    out.keyDeclared = played.keyDeclared;
    out.tempoDeclared = played.tempoDeclared;
    out.nextId = played.nextId;
    keepImportOrigin(out, played);  // MG-4036: the played part is in it
    out.tracks.push_back(*part);
    out.chords = chords.value();

    Track chordTrack;
    chordTrack.id = out.allocateId();
    chordTrack.name = "CHORDS";
    chordTrack.role = TrackRole::Chords;
    chordTrack.channel = 1;
    chordTrack.engine = "accompany";
    for (auto n : chordTrackNotes(out.chords, options.chordLow, options.chordHigh)) {
        n.id = out.allocateId();
        chordTrack.notes.push_back(n);
    }
    Track bass;
    bass.id = out.allocateId();
    bass.name = "BASS";
    bass.role = TrackRole::Bass;
    bass.channel = 2;
    bass.program = 32;
    bass.engine = "accompany";
    for (const auto& c : out.chords) {
        int p = options.bassLow;
        while (p <= options.bassHigh && theory::pc(p) != theory::pc(c.root)) ++p;
        if (p > options.bassHigh) continue;
        Note n{out.allocateId(), c.start, c.duration, p, 80};
        bass.notes.push_back(n);
    }
    out.tracks.push_back(std::move(chordTrack));
    out.tracks.push_back(std::move(bass));

    if (report) {
        report->spans = hr.spans;
        report->strongNotes = hr.strongNotes;
        report->strongChordTones = hr.strongChordTones;
        report->strongShare = hr.strongShare;
        report->firstBarBpm = tm.bpmAt(tm.barToTick(firstBar));
        report->firstBar = firstBar;
        report->lastBar = lastBar;
        report->keys = keys;
    }
    return out;
}

}  // namespace mg::gen
