#pragma once
// Layered piano roll: deterministic large-score stress fixture (MG-430). Qt-free, part of mg_core.
// Seven tracks (drums on the percussion channel, bass, piano chords, lead, pad with a few whole-song pedal notes,
// strings, arpeggio) over `bars` bars of 4/4 at 480 PPQ with exactly `notes` notes; pitches follow each track's
// register, starts lie on a sixteenth grid, lengths are mixed. The same seed always produces the same song.
//
// MG-543 stress-case catalogue: named cases with known per-track counts, bounds checked before any allocation and a
// content fingerprint (contract: specs/543-mg-543-stress-fixtures/contracts/stress-catalog.md). Content is generated
// from a seed and code constants only: no file, corpus or melody table is read.
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::roll {

Composition stressSong(std::uint64_t seed, std::size_t notes = 100000, int bars = 160);

inline constexpr std::size_t kStressMaxNotes = 2'000'000;
inline constexpr int kStressMaxBars = 1000;
inline constexpr std::size_t kStressTracks = 7;

struct StressCase {
    std::string_view name;
    std::uint64_t seed = 0;
    std::size_t notes = 0;
    int bars = 160;
};

// song160 (seed 543001, 7,000 notes), notes100k (543100, 100,000), notes1m (543999, 1,000,000); all 160 bars, 7 tracks.
std::span<const StressCase> stressCatalog();
std::optional<StressCase> findStressCase(std::string_view name);
// Per-track counts stressSong produces: floor(notes * w[i] / 100) for the first six tracks (w = 30, 8, 20, 10, 5, 12),
// the remainder for the seventh (arpeggio, nominal 15%).
std::array<std::size_t, kStressTracks> stressTrackCounts(std::size_t notes);
// Errors: stress.notes (fewer than 7 or more than kStressMaxNotes), stress.bars (< 1 or > kStressMaxBars).
Status checkStressBounds(std::size_t notes, int bars);
// checkStressBounds first (nothing is allocated for a refused request), then stressSong.
Result<Composition> makeStressSong(std::uint64_t seed, std::size_t notes, int bars);
// Errors: stress.unknown_case, plus those of makeStressSong.
Result<Composition> makeStressCase(std::string_view name);
// SHA-256 content hash (ws::contentHash, kind diagnostic) of a canonical listing: "mg.stress.v1\n", per track
// "T <role> <channel> <program> <count>\n", per note "<start> <duration> <pitch> <velocity>\n". IDs are excluded.
std::string stressFingerprint(const Composition& c);

}  // namespace mg::roll
