// MG-919 (Round 7 G3): the E64 perturbations and the E02 swap (header midigenesis/analysis/lab_perturb.h), following
// scripts/experiments/e64/analysis.py perturb and e02/analysis.py swap_notes line for line. PyRandom is CPython's
// random.Random (MT19937, init_by_array seeding, getrandbits, _randbelow_with_getrandbits, sample, randint), the same
// algorithm as tools/repo_check/checks/py_random.h; it moves to the shared port of MG-898 once that lands.
#include "midigenesis/analysis/lab_perturb.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace mg::analysis::lab {

namespace {
constexpr int kN = 624, kM = 397;
constexpr std::uint32_t kUpper = 0x80000000U, kLower = 0x7fffffffU;
constexpr std::int64_t kDrumChannel = 9;
}  // namespace

PyRandom::PyRandom(std::uint64_t seed) {
    std::vector<std::uint32_t> key;
    for (std::uint64_t a = seed; a; a >>= 32) key.push_back(static_cast<std::uint32_t>(a & 0xffffffffULL));
    if (key.empty()) key.push_back(0);
    mt_[0] = 19650218U;
    for (mti_ = 1; mti_ < kN; ++mti_) mt_[mti_] = 1812433253U * (mt_[mti_ - 1] ^ (mt_[mti_ - 1] >> 30)) + static_cast<std::uint32_t>(mti_);
    int i = 1;
    std::size_t j = 0;
    const std::size_t len = key.size();
    for (std::size_t k = (static_cast<std::size_t>(kN) > len ? static_cast<std::size_t>(kN) : len); k; --k) {
        mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1664525U)) + key[j] + static_cast<std::uint32_t>(j);
        ++i;
        ++j;
        if (i >= kN) {
            mt_[0] = mt_[kN - 1];
            i = 1;
        }
        if (j >= len) j = 0;
    }
    for (int k = kN - 1; k; --k) {
        mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1566083941U)) - static_cast<std::uint32_t>(i);
        ++i;
        if (i >= kN) {
            mt_[0] = mt_[kN - 1];
            i = 1;
        }
    }
    mt_[0] = 0x80000000U;
    mti_ = kN;
}

std::uint32_t PyRandom::genrand() {
    static constexpr std::uint32_t mag01[2] = {0x0U, 0x9908b0dfU};
    std::uint32_t y;
    if (mti_ >= kN) {
        int kk = 0;
        for (; kk < kN - kM; ++kk) {
            y = (mt_[kk] & kUpper) | (mt_[kk + 1] & kLower);
            mt_[kk] = mt_[kk + kM] ^ (y >> 1) ^ mag01[y & 0x1U];
        }
        for (; kk < kN - 1; ++kk) {
            y = (mt_[kk] & kUpper) | (mt_[kk + 1] & kLower);
            mt_[kk] = mt_[kk + (kM - kN)] ^ (y >> 1) ^ mag01[y & 0x1U];
        }
        y = (mt_[kN - 1] & kUpper) | (mt_[0] & kLower);
        mt_[kN - 1] = mt_[kM - 1] ^ (y >> 1) ^ mag01[y & 0x1U];
        mti_ = 0;
    }
    y = mt_[mti_++];
    y ^= (y >> 11);
    y ^= (y << 7) & 0x9d2c5680U;
    y ^= (y << 15) & 0xefc60000U;
    y ^= (y >> 18);
    return y;
}

std::uint64_t PyRandom::getrandbits(int k) {
    if (k <= 0) return 0;
    if (k <= 32) return genrand() >> (32 - k);
    const std::uint64_t lo = genrand();
    const std::uint64_t hi = genrand() >> (64 - k);
    return lo | (hi << 32);
}

std::uint64_t PyRandom::randbelow(std::uint64_t n) {
    if (n == 0) return 0;
    int k = 0;
    for (std::uint64_t t = n; t; t >>= 1) ++k;
    std::uint64_t r = getrandbits(k);
    while (r >= n) r = getrandbits(k);
    return r;
}

std::int64_t PyRandom::randint(std::int64_t a, std::int64_t b) { return a + static_cast<std::int64_t>(randbelow(static_cast<std::uint64_t>(b - a + 1))); }

std::vector<std::size_t> PyRandom::sampleIndices(std::size_t n, std::size_t k) {
    std::vector<std::size_t> result(k);
    std::size_t setsize = 21;
    if (k > 5) setsize += static_cast<std::size_t>(std::pow(4.0, std::ceil(std::log(static_cast<double>(k * 3)) / std::log(4.0))));
    if (n <= setsize) {
        std::vector<std::size_t> pool(n);
        for (std::size_t i = 0; i < n; ++i) pool[i] = i;
        for (std::size_t i = 0; i < k; ++i) {
            const auto j = static_cast<std::size_t>(randbelow(n - i));
            result[i] = pool[j];
            pool[j] = pool[n - i - 1];
        }
    } else {
        std::set<std::size_t> selected;
        for (std::size_t i = 0; i < k; ++i) {
            auto j = static_cast<std::size_t>(randbelow(n));
            while (selected.count(j)) j = static_cast<std::size_t>(randbelow(n));
            selected.insert(j);
            result[i] = j;
        }
    }
    return result;
}

std::optional<PerturbKind> perturbKindFromName(const std::string& n) {
    if (n == "displace") return PerturbKind::Displace;
    if (n == "transpose-top") return PerturbKind::TransposeTop;
    if (n == "jitter") return PerturbKind::Jitter;
    return std::nullopt;
}

const char* perturbKindName(PerturbKind k) {
    switch (k) {
        case PerturbKind::Displace: return "displace";
        case PerturbKind::TransposeTop: return "transpose-top";
        case PerturbKind::Jitter: return "jitter";
    }
    return "displace";
}

double perturbStrength(PerturbKind k, int level) {
    const int i = std::clamp(level, 1, 3) - 1;
    static const double displace[3] = {0.05, 0.15, 0.30};
    static const double transpose[3] = {1, 3, 6};
    static const double jitter[3] = {1.0 / 24, 1.0 / 12, 1.0 / 6};
    return k == PerturbKind::Displace ? displace[i] : k == PerturbKind::TransposeTop ? transpose[i] : jitter[i];
}

Perturbation perturb(const midi::doc::Doc& song, PerturbKind kind, int level, std::uint64_t seed) {
    Perturbation p;
    p.notes = midi::doc::notes(song);
    auto& notes = p.notes;
    const double strength = perturbStrength(kind, level);
    std::vector<std::size_t> pitched;
    for (std::size_t i = 0; i < notes.size(); ++i)
        if (notes[i][5] != kDrumChannel) pitched.push_back(i);
    if (kind != PerturbKind::Jitter && pitched.empty()) {
        p.applicable = false;
        p.notes.clear();
        return p;
    }
    PyRandom rng(seed);
    std::set<std::size_t> changed;
    if (kind == PerturbKind::Displace) {
        const auto k = static_cast<std::size_t>(std::nearbyint(strength * static_cast<double>(pitched.size())));
        static const std::int64_t steps[4] = {-2, -1, 1, 2};
        for (auto pos : rng.sampleIndices(pitched.size(), k)) {
            const std::size_t i = pitched[pos];
            notes[i][2] = std::min<std::int64_t>(127, std::max<std::int64_t>(0, notes[i][2] + steps[rng.randbelow(4)]));
            changed.insert(i);
        }
    } else if (kind == PerturbKind::TransposeTop) {
        std::map<std::int64_t, std::pair<std::int64_t, std::int64_t>> perTrack;  // track -> (pitch sum, count), sorted
        for (auto i : pitched) {
            perTrack[notes[i][0]].first += notes[i][2];
            perTrack[notes[i][0]].second += 1;
        }
        std::int64_t top = 0;
        double best = 0.0;
        bool first = true;
        for (const auto& [t, sc] : perTrack) {
            const double mean = static_cast<double>(sc.first) / static_cast<double>(sc.second);
            if (first || mean > best) {
                top = t;
                best = mean;
                first = false;
            }
        }
        for (auto i : pitched)
            if (notes[i][0] == top) {
                notes[i][2] = std::min<std::int64_t>(127, notes[i][2] + static_cast<std::int64_t>(strength));
                changed.insert(i);
            }
    } else {
        const auto limit = std::max<std::int64_t>(1, static_cast<std::int64_t>(std::nearbyint(static_cast<double>(song.ppq) * strength)));
        for (std::size_t i = 0; i < notes.size(); ++i) {
            const std::int64_t moved = std::max<std::int64_t>(0, notes[i][1] + rng.randint(-limit, limit));
            if (moved != notes[i][1]) {
                notes[i][1] = moved;
                changed.insert(i);
            }
        }
    }
    p.moved = static_cast<int>(changed.size());
    return p;
}

std::int64_t barTicks(const midi::doc::Doc& song) {
    const auto mm = midi::doc::metreMap(song);
    const std::int64_t num = mm.empty() ? 4 : mm[0][1], den = mm.empty() ? 4 : mm[0][2];
    const std::int64_t x = static_cast<std::int64_t>(song.ppq) * 4 * num;
    // Python floor division (den >= 1, x >= 0).
    return den > 0 ? x / den : 0;
}

std::optional<SwapPair> swapPair(const std::vector<mgl::rewrite::PlanSection>& secs) {
    for (std::size_t i = 0; i < secs.size(); ++i)
        for (std::size_t j = i + 1; j < secs.size(); ++j)
            if (secs[i].bars == secs[j].bars && secs[i].type != secs[j].type) return SwapPair{secs[i], secs[j]};
    return std::nullopt;
}

midi::doc::Doc swapNotes(const midi::doc::Doc& song, const SwapPair& pair, std::int64_t bar, int* moved) {
    using midi::doc::Kind;
    midi::doc::Doc out = song;
    const std::int64_t sa = pair.a.start * bar, ea = (pair.a.start + pair.a.bars) * bar;
    const std::int64_t sb = pair.b.start * bar, eb = (pair.b.start + pair.b.bars) * bar;
    int count = 0;
    for (auto& tr : out.tracks) {
        for (auto& e : tr.events) {
            if (e.kind != Kind::On && e.kind != Kind::Off) continue;
            const std::int64_t t = e.tick;
            const std::int64_t regions[2][3] = {{sa, ea, sb}, {sb, eb, sa}};
            for (const auto& r : regions) {
                const bool inside = e.kind == Kind::On ? (r[0] <= t && t < r[1]) : (r[0] < t && t <= r[1]);
                if (inside) {
                    e.tick = t - r[0] + r[2];
                    if (e.kind == Kind::On) ++count;
                    break;
                }
            }
        }
        std::stable_sort(tr.events.begin(), tr.events.end(), [](const midi::doc::Event& x, const midi::doc::Event& y) {
            const int rx = x.kind == Kind::Off ? 0 : 1, ry = y.kind == Kind::Off ? 0 : 1;
            return x.tick != y.tick ? x.tick < y.tick : rx < ry;
        });
    }
    if (moved) *moved = count;
    return out;
}

}  // namespace mg::analysis::lab
