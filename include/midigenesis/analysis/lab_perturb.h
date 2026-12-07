#pragma once
// MG-919 (Round 7 G3): the E64 graded perturbations (scripts/experiments/e64/analysis.py perturb, frozen KINDS) and the
// E02 RT-C17-1 section swap (e02 swap_notes and red_team_swap's pair rule) for `studio lab perturb`.
// E64 draws from Python's random.Random(seed) (Mersenne Twister with CPython's seeding, getrandbits, _randbelow, sample,
// choice and randint), reproduced here exactly; the swap draws nothing. Qt-free; contract
// specs/919-mg-919-studio-lab-control-and-perturb/contracts/lab-inputs-cli.md.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/midi/smf_doc.h"
#include "midigenesis/mgl/plan_rewrite.h"

namespace mg::analysis::lab {

enum class PerturbKind { Displace, TransposeTop, Jitter };
std::optional<PerturbKind> perturbKindFromName(const std::string& name);  // displace, transpose-top, jitter
const char* perturbKindName(PerturbKind k);
// The frozen E64 strength of a level 1..3: displace 0.05/0.15/0.30 (share of pitched non-drum notes), transpose-top
// 1/3/6 (semitones), jitter 1/24, 1/12, 1/6 (quarter notes).
double perturbStrength(PerturbKind k, int level);

struct Perturbation {
    bool applicable = true;  // false: no pitched non-drum note (displace, transpose-top), e64's (None, 0)
    std::vector<midi::doc::Note> notes;
    int moved = 0;  // notes changed (e64 len(changed))
};
Perturbation perturb(const midi::doc::Doc& song, PerturbKind kind, int level, std::uint64_t seed);

// e02 bar_ticks(): ppq * 4 * num // den of the first metre (4/4 when none).
std::int64_t barTicks(const midi::doc::Doc& song);

struct SwapPair {
    mgl::rewrite::PlanSection a, b;
};
// red_team_swap's pair: the first two sections (in plan order, a before b) with equal bars and different TYPE.
std::optional<SwapPair> swapPair(const std::vector<mgl::rewrite::PlanSection>& sections);
// e02 swap_notes(): note-ons in [start, end) and note-offs in (start, end] of a section move to the other section; each
// track stable-sorted by (tick, off before everything else).
midi::doc::Doc swapNotes(const midi::doc::Doc& song, const SwapPair& pair, std::int64_t bar, int* moved = nullptr);

// Python random.Random(seed) for a non-negative seed (exposed for the draw test).
class PyRandom {
public:
    explicit PyRandom(std::uint64_t seed);
    std::uint32_t genrand();
    std::uint64_t getrandbits(int k);  // 0 <= k <= 64
    std::uint64_t randbelow(std::uint64_t n);
    std::int64_t randint(std::int64_t a, std::int64_t b);
    std::vector<std::size_t> sampleIndices(std::size_t n, std::size_t k);  // the positions random.sample picks

private:
    std::uint32_t mt_[624];
    int mti_ = 625;
};

}  // namespace mg::analysis::lab
