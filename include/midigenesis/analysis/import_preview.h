#pragma once
// MG-2995: what a person sees before a MIDI file is opened: each part with its role, and which part leads.
// Contract: specs/2995-mg-2995-cap-export-import-preview-eng/data-model.md. Qt-free; reads and changes only the given song.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::analysis {

struct ImportPart {
    std::string name;
    std::size_t notes = 0;
    TrackRole role = TrackRole::Other;
    bool canLead = false;  // has notes and is not drums or percussion
};

struct ImportPreview {
    std::vector<ImportPart> parts;          // in song order
    std::optional<std::size_t> lead;        // the first part with the role Lead
    std::optional<std::size_t> suggestion;  // by leadLaneByRule; only when no part leads
};

ImportPreview importPreview(const Composition& song);

// Makes the part the only lead; former leads get the role Other. False, and no change, when the part cannot lead.
bool applyLead(Composition& song, std::size_t part);

}  // namespace mg::analysis
