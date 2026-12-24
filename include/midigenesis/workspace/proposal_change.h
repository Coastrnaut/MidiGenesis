#pragma once
// MG-3014: what a proposal changes, apart from its decision. The change kind compares the stored candidate with the base
// version its staged record names (else the candidate's own recorded base), by stable note and track identity (MG-383
// version diff): notes (notes added, removed, moved or changed), sound (a track's channel, controls, engine, group, muted,
// program or solo), both, other (only chords, constraints, locks, plan, sections, song settings or track names), nothing
// (no difference) or unknown (no base, or a side that cannot be read; the reason says which). Contract:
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
    std::vector<std::string> fields;  // sorted, among channel, controls, engine, group, muted, program, solo
    bool operator==(const SoundTrackChange&) const = default;
};

struct ProposalChange {
    ProposalChangeKind kind = ProposalChangeKind::Unknown;
    std::string base;                       // the base revision used ("" when none)
    std::size_t notes = 0;                  // notes added, removed, moved or changed
    std::vector<SoundTrackChange> soundTracks;  // by track id
    std::vector<std::string> other;         // sorted names: chords, constraints, locks, plan, sections, song, track_names, tracks
                                            // (tracks: added or removed without a sound field)
    std::string reason;                     // unknown only
    bool operator==(const ProposalChange&) const = default;
};

// Pure; the base field stays empty.
ProposalChange classifyChange(const VersionDiff& diff);
// `base`: the record's base revision ("" = take the candidate's recorded base). Never fails: read errors give Unknown.
ProposalChange proposalChange(WorkspaceService& service, std::string_view base, std::string_view candidate);
// {kind, base, notes, sound_tracks [{track, fields}], other, reason (unknown only)}.
Json proposalChangeJson(const ProposalChange& c);

}  // namespace mg::ws
