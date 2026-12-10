#pragma once
// MG-1075 develop-idea path (Qt-free): the hook bars of an imported idea, the accompaniment tracks to add, and the
// words the Develop idea panel shows for a scoped proposal (what changes, what is protected, which strategies), its undo
// and a refused out-of-date accept. Contract: specs/1075-mg-1075-develop-idea-task-path/contracts/develop-idea.md.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/generators/edit.h"

namespace mg::shell {

struct HookBars {
    int startBar = 0, endBar = 0;          // [startBar, endBar), whole bars, 0-based
    std::vector<StableId> sourceTracks;    // the tracks whose notes set the range
};
// Locked tracks with notes; when none is locked, the first track with notes. shell.develop.no_hook when no track has
// notes.
Result<HookBars> hookBars(const Composition& c);

// Adds a "Bass" track (role bass, program 33, channel 1) and a "Drums" track (role drums, channel 9) when the song has
// no track of that role; returns the ids added (none when both exist).
std::vector<StableId> ensureAccompanimentTracks(Composition& c);

// Lines of research R4: "Changes: <names> in bars <a>-<b>.", "Protected: <name> (locked, <n> notes unchanged)." per
// locked track with notes, "Not protected: <names> (not locked)." for the other tracks with notes, and "Strategies:
// <name> <strategy text>, ...". Bars are shown 1-based.
std::vector<std::string> scopeDisplay(const edit::ScopedProposal& p, const Composition& base);
// "Undo takes back: <names> in bars <a>-<b>."
std::string undoScopeText(const edit::ScopedProposal& p, const Composition& base);
// nullopt when the tokens are equal; else the refusal of research R5 naming both versions.
std::optional<std::string> staleMessage(std::string_view baseToken, std::string_view currentToken);

}  // namespace mg::shell
