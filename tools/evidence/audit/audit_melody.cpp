// MG-1110: chains, M2a/M2b tokens and their canonical strings, the exemptions E1-E3 and the motif measures (RULES
// sections 2.3, 3 and 7). See audit.h. One canonical token string serves briefs and corpus melodies (CORPUS ruling D2).
#include "audit.h"

#include <algorithm>
#include <numeric>

namespace mgevidence::audit {

std::vector<Chain> splitChains(std::vector<Note> notes, std::int64_t bridgeTicks) {
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.onset < b.onset; });
    std::vector<Chain> chains;
    for (const Note& n : notes) {
        if (chains.empty()) {
            chains.push_back({n});
            continue;
        }
        const Note& prev = chains.back().back();
        const std::int64_t gap = n.onset - (prev.onset + prev.dur);  // the rest before n (negative = overlap)
        if (gap > bridgeTicks) chains.push_back({n});
        else chains.back().push_back(n);
    }
    return chains;
}

namespace {

int pc(int p) { return ((p % 12) + 12) % 12; }

std::string ratio(std::int64_t num, std::int64_t den) {
    const std::int64_t g = std::gcd(num, den);
    return std::to_string(num / g) + "/" + std::to_string(den / g);
}

std::vector<int> pitchesOf(const Chain& c) {
    std::vector<int> p;
    p.reserve(c.size());
    for (const Note& n : c) p.push_back(n.pitch);
    return p;
}

}  // namespace

bool windowExempt(const std::vector<int>& p, std::size_t s, std::size_t n, const Rules& rules) {
    std::vector<int> steps;
    for (std::size_t k = s + 1; k < s + n; ++k) steps.push_back(p[k] - p[k - 1]);
    // E1 stepwise line: every |step| <= 2 and the sign of the non-zero steps changes at most once.
    {
        bool small = std::all_of(steps.begin(), steps.end(), [](int d) { return d >= -2 && d <= 2; });
        int changes = 0, last = 0;
        for (int d : steps) {
            if (d == 0) continue;
            const int sg = d > 0 ? 1 : -1;
            if (last != 0 && sg != last) ++changes;
            last = sg;
        }
        if (small && changes <= 1) return true;
    }
    std::set<int> pcs;
    for (std::size_t k = s; k < s + n; ++k) pcs.insert(pc(p[k]));
    // E2 at most two pitch classes.
    if (pcs.size() <= 2) return true;
    // E3 one-way arpeggio inside one chord of the closed list, on some root.
    bool up = false, down = false;
    for (int d : steps) {
        if (d > 0) up = true;
        if (d < 0) down = true;
    }
    if (up != down) {
        for (const auto& chord : rules.e3Chords)
            for (int root = 0; root < 12; ++root) {
                std::set<int> ch;
                for (int off : chord) ch.insert((root + off) % 12);
                if (std::includes(ch.begin(), ch.end(), pcs.begin(), pcs.end())) return true;
            }
    }
    return false;
}

std::string m2aString(const Chain& c, std::size_t s, std::size_t n) {
    std::string out = "m2a|";
    for (std::size_t k = s + 1; k < s + n; ++k) {
        if (k > s + 1) out += ',';
        out += std::to_string(c[k].pitch - c[k - 1].pitch) + ":" + ratio(c[k].dur, c[k - 1].dur);
    }
    return out;
}

std::string m2bString(const Chain& c, std::size_t s, std::size_t n) {
    std::string out = "m2b|";
    for (std::size_t k = s + 1; k < s + n; ++k) {
        if (k > s + 1) out += ',';
        out += std::to_string(c[k].pitch - c[k - 1].pitch);
    }
    return out;
}

std::string noteListString(const std::vector<Note>& notes) {
    std::string out = "notes|";
    for (std::size_t k = 0; k < notes.size(); ++k) {
        if (k) out += ',';
        out += std::to_string(notes[k].pitch) + ":" + std::to_string(notes[k].onset) + ":" + std::to_string(notes[k].dur);
    }
    return out;
}

namespace {

// exempt6[s] for every 6-note window start of the pitch list.
std::vector<bool> exemptWindows(const std::vector<int>& p, const Rules& rules) {
    std::vector<bool> e;
    const std::size_t w = static_cast<std::size_t>(rules.windowNotes);
    for (std::size_t s = 0; s + w <= p.size(); ++s) e.push_back(windowExempt(p, s, w, rules));
    return e;
}

// A window of n notes at s is live when one of its 6-note windows is not exempt.
bool live(const std::vector<bool>& ex, std::size_t s, std::size_t n, std::size_t w) {
    if (n < w) return false;
    for (std::size_t k = s; k + w <= s + n; ++k)
        if (!ex[k]) return true;
    return false;
}

// M2c fingerprints (RULES 2.3): joined themes, rests ignored, consecutive notes of one pitch class merged, intervals
// folded into -5..+6; every 12-note window and every 12-note subsequence of a 13-note window that drops one interior
// note; live judged on pitches rebuilt from the folded intervals.
int fold(int d) {
    int f = ((d % 12) + 12) % 12;
    return f > 6 ? f - 12 : f;
}

void m2cFingerprints(const std::vector<std::vector<int>>& themes, const Rules& rules, std::set<std::string>& out) {
    std::vector<int> seq;
    for (const auto& t : themes)
        for (int p : t)
            if (seq.empty() || pc(seq.back()) != pc(p)) seq.push_back(p);
    const std::size_t n = static_cast<std::size_t>(rules.m2cWindowNotes);
    auto emit = [&](const std::vector<int>& pitches) {
        std::vector<int> folded;
        for (std::size_t k = 1; k < pitches.size(); ++k) folded.push_back(fold(pitches[k] - pitches[k - 1]));
        std::vector<int> rebuilt{60};
        for (int f : folded) rebuilt.push_back(rebuilt.back() + f);
        const auto ex = exemptWindows(rebuilt, rules);
        if (!live(ex, 0, rebuilt.size(), static_cast<std::size_t>(rules.windowNotes))) return;
        std::string s = "m2c|";
        for (std::size_t k = 0; k < folded.size(); ++k) s += (k ? "," : "") + std::to_string(folded[k]);
        out.insert(s);
    };
    for (std::size_t s = 0; s + n <= seq.size(); ++s) emit(std::vector<int>(seq.begin() + static_cast<std::ptrdiff_t>(s), seq.begin() + static_cast<std::ptrdiff_t>(s + n)));
    for (std::size_t s = 0; s + n + 1 <= seq.size(); ++s)
        for (std::size_t drop = 1; drop + 1 < n + 1; ++drop) {
            std::vector<int> sub;
            for (std::size_t k = 0; k < n + 1; ++k)
                if (k != drop) sub.push_back(seq[s + k]);
            emit(sub);
        }
}

}  // namespace

MelodyFeatures melodyFeatures(const Melody& m, const Rules& rules) {
    MelodyFeatures f;
    f.present = !m.chains.empty();
    const std::size_t w = static_cast<std::size_t>(rules.windowNotes);
    for (const Chain& c : m.chains) {
        const auto p = pitchesOf(c);
        const auto ex = exemptWindows(p, rules);
        f.windows += static_cast<std::int64_t>(ex.size());
        f.exemptWindows += static_cast<std::int64_t>(std::count(ex.begin(), ex.end(), true));
        const bool chainLive = live(ex, 0, c.size(), w);
        if (!chainLive) ++f.readList;  // under 6 notes, or no live window
        auto addLive = [&](std::size_t n, bool a, std::set<std::string>& set) {
            for (std::size_t s = 0; s + n <= c.size(); ++s)
                if (live(ex, s, n, w)) set.insert(a ? m2aString(c, s, n) : m2bString(c, s, n));
        };
        addLive(static_cast<std::size_t>(rules.m2aHardNotes), true, f.m2aLive8);
        addLive(static_cast<std::size_t>(rules.m2aReviewNotes), true, f.m2aLive7);
        addLive(static_cast<std::size_t>(rules.m2bReviewNotes), false, f.m2bLive10);
        addLive(static_cast<std::size_t>(rules.corpusRunNotes), true, f.corpusLive);
        for (std::size_t s = 0; s + w <= c.size(); ++s) f.m2aAll6.insert(m2aString(c, s, w));
        for (std::size_t n = static_cast<std::size_t>(rules.m2bChainMin); n <= static_cast<std::size_t>(rules.m2bChainMax); ++n)
            for (std::size_t s = 0; s + n <= c.size(); ++s) f.m2bAllByLen[n].insert(m2bString(c, s, n));
        if (chainLive && c.size() == w) f.m2aWhole6.insert(m2aString(c, 0, c.size()));
        if (chainLive && c.size() >= static_cast<std::size_t>(rules.m2bChainMin) &&
            c.size() <= static_cast<std::size_t>(rules.m2bChainMax))
            f.m2bWhole.insert(m2bString(c, 0, c.size()));
    }
    m2cFingerprints(m.themePitches, rules, f.m2cLive);
    return f;
}

namespace {

std::int64_t intersect(const std::set<std::string>& a, const std::set<std::string>& b, std::set<std::string>& shared) {
    std::int64_t n = 0;
    for (const auto& x : a)
        if (b.count(x)) {
            ++n;
            shared.insert(x);
        }
    return n;
}

// Whole chains of one side found anywhere in the other side's windows of the same length; distinct strings counted.
std::int64_t wholeIn(const std::set<std::string>& whole, const std::set<std::string>& other, std::set<std::string>& hit) {
    std::int64_t n = 0;
    for (const auto& x : whole)
        if (other.count(x) && hit.insert(x).second) ++n;
    return n;
}

std::size_t m2bLen(const std::string& s) { return static_cast<std::size_t>(std::count(s.begin(), s.end(), ',')) + 2; }

}  // namespace

MelodyPair measureMelody(const MelodyFeatures& a, const MelodyFeatures& b) {
    MelodyPair r;
    if (!a.present || !b.present) return r;
    r.m2a8 = intersect(a.m2aLive8, b.m2aLive8, r.shared["M2a-8"]);
    auto& s7 = r.shared["M2a-7"];
    r.m2a7 = intersect(a.m2aLive7, b.m2aLive7, s7);
    r.m2a7 += wholeIn(a.m2aWhole6, b.m2aAll6, s7) + wholeIn(b.m2aWhole6, a.m2aAll6, s7);
    auto& s10 = r.shared["M2b-10"];
    r.m2b10 = intersect(a.m2bLive10, b.m2bLive10, s10);
    for (const auto* side : {&a, &b}) {
        const MelodyFeatures& other = side == &a ? b : a;
        for (const auto& x : side->m2bWhole) {
            const auto it = other.m2bAllByLen.find(m2bLen(x));
            if (it != other.m2bAllByLen.end() && it->second.count(x) && s10.insert(x).second) ++r.m2b10;
        }
    }
    r.m2c12 = intersect(a.m2cLive, b.m2cLive, r.shared["M2c-12"]);
    return r;
}

}  // namespace mgevidence::audit
