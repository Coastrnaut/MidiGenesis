// MG-1613 lyric prosody. See midigenesis/generators/lyric_prosody.h.
#include "midigenesis/generators/lyric_prosody.h"

#include <algorithm>
#include <cstdlib>
#include <optional>

namespace mg::gen {
namespace {

Error bad(const std::string& why) { return Error{"composer.brief.lyrics", "the lyric " + why}; }

bool validUtf8(std::string_view s) {
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
        if (n == 0 || i + n > s.size()) return false;
        for (int k = 1; k < n; ++k)
            if ((static_cast<unsigned char>(s[i + k]) >> 6) != 2) return false;
        i += n;
    }
    return true;
}

// The first slot tick at or after `from` whose strength is `strong`, before `endTick`; nullopt when none.
std::optional<Tick> nextSlot(const TimeMap& tm, Tick from, bool strong, Tick endTick) {
    const Tick slot = std::max<Tick>(1, tm.ppq() / 2);
    for (int bar = std::max(0, tm.tickToBar(from).bar);; ++bar) {
        const Tick start = tm.barToTick(bar);
        if (start >= endTick) return std::nullopt;
        const MeterChange m = tm.meterAtBar(bar);
        const Tick len = tm.ticksPerBar(bar);
        for (int s = 0; static_cast<Tick>(s) * slot < len; ++s) {
            const Tick t = start + static_cast<Tick>(s) * slot;
            if (t >= endTick) return std::nullopt;
            if (t >= from && lyricStrongSlot(m.numerator, m.denominator, s) == strong) return t;
        }
    }
}

Tick barStartAtOrAfter(const TimeMap& tm, Tick t) {
    const BarPosition p = tm.tickToBar(t);
    const Tick start = tm.barToTick(p.bar);
    return start == t ? t : tm.barToTick(p.bar + 1);
}

std::vector<int> chordTones(const Composition& song, Tick t) {
    for (const auto& c : song.chords)
        if (c.start <= t && t < c.start + c.duration) {
            if (!c.pitchClasses.empty()) return c.pitchClasses;
            return {c.root % 12, (c.root + 4) % 12, (c.root + 7) % 12};
        }
    const int tonic = song.key.tonic % 12;
    const bool minor = song.key.scale.find("minor") != std::string::npos;
    return {tonic, (tonic + (minor ? 3 : 4)) % 12, (tonic + 7) % 12};
}

int nearestTone(const std::vector<int>& pcs, int previous) {
    int best = previous;
    int bestDistance = 1000;
    for (int p = 36; p <= 96; ++p) {
        if (std::find(pcs.begin(), pcs.end(), ((p % 12) + 12) % 12) == pcs.end()) continue;
        const int d = std::abs(p - previous);
        if (d < bestDistance) { best = p; bestDistance = d; }
    }
    return best;
}

}  // namespace

std::size_t Lyric::syllableCount() const {
    std::size_t n = 0;
    for (const auto& l : lines) n += l.syllables.size();
    return n;
}

bool Lyric::anyStress() const {
    for (const auto& l : lines)
        for (const auto& s : l.syllables)
            if (s.stressed) return true;
    return false;
}

Result<Lyric> parseLyric(std::string_view text) {
    if (text.size() > kMaxLyricBytes) return bad("is longer than 4,096 bytes");
    if (!validUtf8(text)) return bad("is not valid UTF-8 text");
    for (const char ch : text) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if ((c < 0x20 && c != '\n' && c != '\t' && c != '\r') || c == 0x7f) return bad("contains a control character");
    }
    Lyric out;
    std::size_t count = 0;
    std::size_t lineStart = 0;
    while (lineStart <= text.size()) {
        std::size_t lineEnd = text.find_first_of("/\n", lineStart);
        if (lineEnd == std::string_view::npos) lineEnd = text.size();
        LyricLine line;
        std::string_view lineText = text.substr(lineStart, lineEnd - lineStart);
        std::size_t w = 0;
        while (w < lineText.size()) {
            while (w < lineText.size() && (lineText[w] == ' ' || lineText[w] == '\t' || lineText[w] == '\r')) ++w;
            if (w >= lineText.size()) break;
            std::size_t we = w;
            while (we < lineText.size() && lineText[we] != ' ' && lineText[we] != '\t' && lineText[we] != '\r') ++we;
            const std::string_view word = lineText.substr(w, we - w);
            std::size_t s = 0;
            while (true) {
                std::size_t se = word.find('-', s);
                if (se == std::string_view::npos) se = word.size();
                std::string_view syl = word.substr(s, se - s);
                LyricSyllable ls;
                if (!syl.empty() && syl.front() == '\'') {
                    ls.stressed = true;
                    syl.remove_prefix(1);
                    if (syl.empty()) return bad("has a stress mark with no syllable after it");
                }
                if (syl.empty()) return bad("has an empty syllable in '" + std::string(word.substr(0, 64)) + "'");
                if (syl.size() > kMaxSyllableBytes) return bad("has a syllable longer than 64 bytes");
                ls.text = std::string(syl);
                line.syllables.push_back(std::move(ls));
                if (++count > kMaxLyricSyllables) return bad("has more than 512 syllables");
                if (se == word.size()) break;
                s = se + 1;
            }
            w = we;
        }
        if (!line.syllables.empty()) out.lines.push_back(std::move(line));
        if (lineEnd == text.size()) break;
        lineStart = lineEnd + 1;
    }
    if (out.lines.empty()) return bad("has no syllable");
    return out;
}

bool lyricStrongSlot(int numerator, int denominator, int slot) {
    if (slot == 0) return true;
    if (numerator == 4 && denominator == 4) return slot == 4;
    if (numerator == 6 && denominator == 8) return slot == 3;
    if (numerator == 12 && denominator == 8) return slot == 6;
    return false;
}

LyricPlacement placeLyric(const Lyric& lyric, const Composition& song, int startBar, const std::vector<Note>& lead) {
    LyricPlacement p;
    p.startBar = startBar;
    p.stressMarks = lyric.anyStress();
    const TimeMap& tm = song.timeMap;
    const Tick endTick = tm.barToTick(std::max(song.totalBars(), startBar + 1));
    Tick cursor = tm.barToTick(std::max(0, startBar));
    int previous = 67;
    std::size_t index = 0;
    bool full = false;
    for (const auto& line : lyric.lines) {
        cursor = barStartAtOrAfter(tm, cursor);
        const std::size_t first = p.notes.size();
        for (const auto& syl : line.syllables) {
            std::optional<Tick> at = full ? std::nullopt : nextSlot(tm, cursor, syl.stressed, endTick);
            if (!at) {
                full = true;
                ++p.leftOut;
                ++index;
                continue;
            }
            Note n;
            n.start = *at;
            n.velocity = syl.stressed ? kStressedVelocity : kUnstressedVelocity;
            const Note* sounding = nullptr;
            for (const auto& l : lead)
                if (l.start <= n.start && n.start < l.end() && (!sounding || l.pitch > sounding->pitch)) sounding = &l;
            n.pitch = sounding ? sounding->pitch : nearestTone(chordTones(song, n.start), previous);
            previous = n.pitch;
            p.notes.push_back(n);
            p.syllable.push_back(index++);
            ++p.set;
            cursor = *at + 1;
        }
        // Lengths: to the next onset of the line (at most one bar); the line's last note to its next strong slot.
        for (std::size_t i = first; i < p.notes.size(); ++i) {
            Note& n = p.notes[i];
            const Tick bar = tm.ticksPerBar(tm.tickToBar(n.start).bar);
            Tick until;
            if (i + 1 < p.notes.size()) {
                until = p.notes[i + 1].start;
            } else {
                const auto strong = nextSlot(tm, n.start + 1, true, endTick);
                until = strong ? *strong : std::min(endTick, n.start + std::max<Tick>(1, tm.ppq() / 2));
            }
            n.duration = std::clamp<Tick>(until - n.start, 1, bar);
        }
        if (!p.notes.empty()) cursor = std::max(cursor, p.notes.back().end());
    }
    return p;
}

Result<std::vector<std::string>> applyLyric(Composition& song, std::string_view lyricText) {
    auto lyric = parseLyric(lyricText);
    if (!lyric) return lyric.error();
    std::vector<std::string> lines;
    Track* lead = nullptr;
    for (auto& t : song.tracks)
        if (t.role == TrackRole::Lead) { lead = &t; break; }
    if (!lead) {
        lines.push_back("lyric not set: no lead track");
        return lines;
    }
    int startBar = 0;
    for (const auto& s : song.sections)
        if (s.type == "verse") { startBar = s.startBar; break; }
    LyricPlacement p = placeLyric(lyric.value(), song, startBar, lead->notes);
    if (!p.notes.empty()) {
        const Tick from = p.notes.front().start;
        Tick to = from;
        for (const auto& n : p.notes) to = std::max(to, n.end());
        std::vector<Note> kept;
        for (Note n : lead->notes) {
            if (n.start >= from && n.start < to) continue;
            if (n.start < from && n.end() > from) n.duration = from - n.start;  // no lead note sounds under the lyric
            kept.push_back(n);
        }
        for (Note n : p.notes) {
            n.id = song.allocateId();
            kept.push_back(n);
        }
        lead->notes = std::move(kept);
        lead->sortEvents();
    }
    lines.push_back("lyric: " + std::to_string(p.set) + " syllables set, " + std::to_string(p.leftOut) + " left out");
    if (!p.stressMarks) lines.push_back("lyric: no stress marks were given");
    return lines;
}

// MG-1476: see the header. Scores per syllable: a stressed syllable on a strong onset counts set + 1, an unstressed one
// off a strong onset counts 1, so the first criterion always dominates; the best suffix score is computed backwards and
// the grouping rebuilt forwards taking the smallest start that keeps the optimum (the earliest-start tie-break).
Result<LyricSetting> setLyricOnMelody(const Lyric& lyric, const TimeMap& timeMap, const std::vector<Note>& melody) {
    LyricSetting out;
    out.stressMarks = lyric.anyStress();
    for (const Note& n : melody)
        if (n.duration > 0) out.onsets.push_back(n.start);
    std::sort(out.onsets.begin(), out.onsets.end());
    out.onsets.erase(std::unique(out.onsets.begin(), out.onsets.end()), out.onsets.end());
    if (out.onsets.size() > kMaxLyricMelodyOnsets)
        return Result<LyricSetting>::fail("composer.brief.lyrics", "the melody has more than 4096 onsets");
    struct Syl {
        std::size_t line;
        const LyricSyllable* s;
    };
    std::vector<Syl> syls;
    for (std::size_t li = 0; li < lyric.lines.size(); ++li)
        for (const auto& sy : lyric.lines[li].syllables) syls.push_back({li, &sy});
    const std::size_t N = out.onsets.size();
    const std::size_t S = std::min(syls.size(), N);
    out.set = S;
    out.leftOut = syls.size() - S;
    if (S == 0) return out;
    const Tick slot = std::max<Tick>(1, timeMap.ppq() / 2);
    std::vector<char> strong(N, 0);
    for (std::size_t j = 0; j < N; ++j) {
        const BarPosition p = timeMap.tickToBar(out.onsets[j]);
        if (p.tickInBar % slot != 0) continue;
        const MeterChange m = timeMap.meterAtBar(p.bar);
        strong[j] = lyricStrongSlot(m.numerator, m.denominator, static_cast<int>(p.tickInBar / slot)) ? 1 : 0;
    }
    const long long heavy = static_cast<long long>(S) + 1;
    auto score = [&](std::size_t i, std::size_t j) -> long long {
        return syls[i].s->stressed ? (strong[j] ? heavy : 0) : (strong[j] ? 0 : 1);
    };
    // best[i][j]: the best score of syllables i..S-1 with syllable i starting at onset j (j <= N - (S - i)).
    constexpr long long kNone = -1;
    std::vector<std::vector<long long>> best(S, std::vector<long long>(N, kNone));
    for (std::size_t j = S - 1; j < N; ++j) best[S - 1][j] = score(S - 1, j);
    for (std::size_t i = S - 1; i-- > 0;) {
        long long suffix = kNone;  // max of best[i + 1][k] over k > j
        const std::size_t last = N - (S - i);
        for (std::size_t j = N - 1; j > last; --j) suffix = std::max(suffix, best[i + 1][j]);
        for (std::size_t j = last + 1; j-- > i;) {
            suffix = std::max(suffix, best[i + 1][j + 1]);
            best[i][j] = score(i, j) + suffix;
        }
    }
    std::vector<std::size_t> start(S, 0);
    long long remaining = best[0][0];
    for (std::size_t i = 1; i < S; ++i) {
        remaining -= score(i - 1, start[i - 1]);
        std::size_t k = start[i - 1] + 1;
        while (best[i][k] != remaining) ++k;
        start[i] = k;
    }
    for (std::size_t i = 0; i < S; ++i) {
        LyricGroup g;
        g.syllable = i;
        g.line = syls[i].line;
        g.text = syls[i].s->text;
        g.stressed = syls[i].s->stressed;
        g.firstOnset = start[i];
        g.noteCount = (i + 1 < S ? start[i + 1] : N) - start[i];
        g.startTick = out.onsets[start[i]];
        if (g.stressed) {
            ++out.stressed;
            if (strong[start[i]]) ++out.stressedOnStrong;
        }
        out.groups.push_back(std::move(g));
    }
    if (out.stressed > 0) out.share = static_cast<double>(out.stressedOnStrong) / static_cast<double>(out.stressed);
    return out;
}

}  // namespace mg::gen
