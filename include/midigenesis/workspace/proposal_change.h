#pragma once
// MG-3014: what a proposal changes, apart from its decision. The change kind compares the stored candidate with the base
// version its staged record names (else the candidate's own recorded base), by stable note and track identity (MG-383
// version diff): notes (notes added, removed, moved or changed), sound (a track's channel, controls, muted, program or solo),
// both, other (only things that don't sound: chords, constraints, locks, plan, sections, song settings, names, the generator that
// wrote a part), nothing (identical versions) or unknown (no base, or a side that cannot be read; the reason says which). Contract:
// specs/3014-mg-3014-cap-workspace-locks-proposal-status-eng/contracts/proposal-change.md. Computed, never stored; reads only.
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::ws {

enum class ProposalChangeKind { Notes, Sound, Both, Other, Nothing, Unknown };
std::string_view proposalChangeKindName(ProposalChangeKind k);  // notes | sound | both | other | nothing | unknown

struct SoundTrackChange {
    StableId track = 0;
    std::vector<std::string> fields;  // sorted, among channel, controls, muted, program, solo
    bool operator==(const SoundTrackChange&) const = default;
};

struct ProposalChange {
    ProposalChangeKind kind = ProposalChangeKind::Unknown;
    std::string base;                       // the base revision used ("" when none)
    std::size_t notes = 0;                  // notes added, removed, moved or changed
    std::vector<SoundTrackChange> soundTracks;  // by track id
    // Sorted names: chords, constraints, locks, plan, renumbered_notes, sections, song, source_route, track_groups, track_names,
    // tracks (added or removed), unnamed (the stored versions differ in something the comparison does not list), written_by.
    std::vector<std::string> other;
    std::vector<std::string> songFields;    // changed song settings by name (VersionDiff::song), sorted
    std::string reason;                     // unknown only
    bool operator==(const ProposalChange&) const = default;
};

// Pure; the base field stays empty.
ProposalChange classifyChange(const VersionDiff& diff);
// `base`: the record's base revision ("" = take the candidate's recorded base). Never fails: read errors give Unknown.
ProposalChange proposalChange(WorkspaceService& service, std::string_view base, std::string_view candidate);
// {kind, base, notes, sound_tracks [{track, fields}], other, song_fields, reason (unknown only)}.
Json proposalChangeJson(const ProposalChange& c);

}  // namespace mg::ws
