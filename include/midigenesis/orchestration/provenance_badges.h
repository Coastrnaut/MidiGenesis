#pragma once
// Provenance badges (MG-471). Contract: specs/471-mg-471-provenance-badges/contracts/provenance-badges.md.
// A short, honest authorship badge for music in the song workspace - the person, Claude, a local Qwen (or another local
// model), the native algorithms - with the model label and version when they were recorded, and never a model label for
// a scripted mock or a replayed recording. Badges are derived only from durable records: the MG-455 proposal detail of a
// stored candidate (provider profile, model label, mock flag and the provider audit rows linked to its result - the
// shared provenance model, reused rather than looked up again) and a song version's recorded author ("user",
// "agent:<role>", "system"). Precedence never upgrades: replay > mock > algorithmic > provider kinds; rows of
// different provider kinds give "unknown provider". Unrecorded models say so. Part of mg_core: no Qt, no network;
// reading writes nothing.
#include <string>
#include <string_view>
#include <utility>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class AuthorKind { Person, Claude, Qwen, LocalModel, Algorithmic, Mock, Replay, UnknownProvider, System };
// person | Claude | Qwen | local model | algorithmic | mock | replay | unknown provider | system
std::string_view authorKindWord(AuthorKind k);

struct ProvenanceBadge {
    AuthorKind kind = AuthorKind::UnknownProvider;
    std::string role;      // role when known
    std::string model;     // recorded model name ("" = not recorded; always "" for mock, replay, algorithmic, person, system)
    std::string version;   // version split from the recorded label, "" when none
    std::string profile;   // opaque provider profile id or "offline"
    std::string evidence;  // which records the badge came from
    bool realModel() const { return kind == AuthorKind::Claude || kind == AuthorKind::Qwen || kind == AuthorKind::LocalModel; }
    std::string text() const;       // "<symbol> <word> - ..." (see contract)
    std::string shortText() const;  // the kind word
};

// From the shared proposal-detail provenance (profile, model label, mock flag, linked audit rows).
ProvenanceBadge badgeForCandidate(const ProposalDetail& detail);
// From a song version's recorded author label.
ProvenanceBadge badgeForRevisionAuthor(std::string_view author);
// A trailing "-YYYYMMDD" / "-YYYY-MM-DD", or a suffix after the last "@" or ":", is the version.
std::pair<std::string, std::string> splitModelVersion(std::string_view label);
// proposalDetail + badgeForCandidate. Errors: cand.*, ws.*.
Result<ProvenanceBadge> candidateBadge(ws::WorkspaceService& service, std::string_view candidateRecordHash);

}  // namespace mg::orch
