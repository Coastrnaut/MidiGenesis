// MG-3521 and MG-1663: one new part for a song, and several versions of chosen bars of a part. Both work on copies: the song
// that is passed in never changes, and every other part stays as it is. Part of mg_core: no Qt, no network.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/edit.h"

namespace mg::arrange {

struct NewPartRequest {
    TrackRole role = TrackRole::Pad;
    std::string name;                   // empty: the name of the role, with a number when it is taken
    std::string engine;                 // empty: the first engine the app uses for the role
    std::vector<std::string> sections;  // labels; empty: the whole song
    std::uint64_t seed = 1;
    std::optional<bool> guardPadBass;   // MG-1544: the pad and bass guard (unset = the song's stored setting); each repair is a remark
};
struct NewPart {
    Composition song;  // the song with one track more
    StableId track = 0;
    std::string name, engine;
    std::vector<std::string> sections;  // the labels that were written, in song order
    int notes = 0;
    int leftOutForLocks = 0;           // notes that would have sounded in a locked section or bar
    std::vector<std::string> remarks;  // shared channel, engine that stepped in
};
// The part follows key, chords, metres and tempo, and its loudness the energy of each section. Same song, request and seed give
// the same notes. Errors: part.name_taken, part.unknown_section, part.unknown_engine, part.nothing_written, part.other_changed,
// track.* for a bad name, regen.locked for locks that cannot be read.
Result<NewPart> composeNewPart(const Composition& song, const NewPartRequest& request);

struct AlternativesRequest {
    StableId track = 0;
    int startBar = 0, endBar = 4;  // [startBar, endBar), counted from 0; bars without notes of the track are filled
    std::string engine;            // empty: the engine the track was made with
    int count = 3;                 // 1 to kMostAlternatives
    std::uint64_t seed = 1;        // the first seed that is tried; the next ones follow
    std::optional<bool> guardPadBass;  // MG-1544: edit::RegenSpec::guardPadBass (unset = the song's setting)
    bool contextAware = false;           // MG-3852: edit::RegenSpec::contextAware (the context arm; off = unchanged)
    std::optional<int> contextSection;   // MG-3852: edit::RegenSpec::contextSection (1-based; unset = unchanged)
    // MG-4918: edit::RegenSpec::motif, registerLow and registerHigh (MG-1062; context arm only, checked by the library).
    bool motif = false;
    std::optional<int> registerLow, registerHigh;  // MIDI note numbers, both included; unset = no register
};
inline constexpr int kMostAlternatives = 5;

struct Alternative {
    std::uint64_t seed = 0;
    Composition song;
    edit::RegenReport report;
};
struct Alternatives {
    std::vector<Alternative> versions;  // each differs from the others inside the bars; everything outside is unchanged
    std::string remark;                 // not empty when fewer versions than asked for exist
};
// Errors: part.count, part.beyond_song, part.nothing_written, and those of edit::regenerateRegion.
Result<Alternatives> composeAlternatives(const Composition& song, const AlternativesRequest& request);

}  // namespace mg::arrange
