#pragma once
// MG-1235: the album shared-bible arm passes the bible to each independently realised song. Contract:
// specs/1235-mg-1235-album-shared-bible-arm-passes-the-bible-to-each-song/contracts/album-bible-arm.md.
// One arm over a list of songs: per song one request (with the bible block and id when a bible is set, none otherwise)
// through the given provider, the answer (or the brief's plan when the answer is empty) realised under the bible (key
// into the bible's key set by the nearest circle-of-fifths step, ties to the earlier key; tempos clamped into the band),
// compiled at the arm seed and hashed (SHA-256 of the SMF). Motif and palette application are not part of it.
// Part of mg_core: no Qt, no network (the provider is an interface; the evidence uses a mock).
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mgl/ast.h"

namespace mg::album {

inline constexpr const char* kBibleArmSchema = "mg.album_bible_arm/1";

struct BibleArmSong {
    std::string id;    // album track id
    std::string plan;  // MGL plan text, used when the provider's answer is empty
};

struct BibleArmOptions {
    std::vector<BibleArmSong> songs;  // >= 1 (album.bible_arm.songs)
    std::optional<Bible> bible;       // set: the shared-bible arm; unset: the no-bible arm
    std::uint64_t seed = 1;           // compile seed, the same for every song (and both arms)
    std::string model = "mock";       // request model label
    std::string system = "You write one MGL plan for one album track. Answer with MGL only.";
};

struct BibleArmSongResult {
    std::string track;
    std::optional<std::string> bibleId;
    std::string requestHash;          // the audit digest of the request sent
    std::string songSha256;           // SHA-256 of the realised song's MIDI file (export V3)
    std::vector<std::string> applied; // subset of [key, tempo], in that order
    std::string key;                  // after the bible ("" when the plan has no KEY)
    std::vector<double> tempos;       // after the bible
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: in toJson() only when there are any
    Json toJson() const;
};

struct BibleArmResult {
    std::optional<std::string> bibleId;
    std::vector<BibleArmSongResult> songs;
    Json toJson() const;  // schema mg.album_bible_arm/1, arm shared_bible | no_bible
};

// "bible-" + the first 16 hex digits of the SHA-256 of the bible's canonical JSON.
std::string albumBibleId(const Bible& b);
// "Album bible <id>: keys ...; tempo band MIN-MAX BPM; harmonic signature ...; palette ...; motifs ..." (empty fields omitted).
std::string bibleSystemBlock(const Bible& b);
// Moves the plan's key and tempos under the bible; returns the applied changes (key, tempo) in that order.
std::vector<std::string> applyBibleToPlan(mgl::Document& doc, const Bible& b);
// Errors: album.bible_arm.songs, album.bible_arm.provider, album.bible_arm.mgl (both name the track).
Result<BibleArmResult> realiseBibleArm(const BibleArmOptions& options, ai::ModelProvider& provider);

}  // namespace mg::album
