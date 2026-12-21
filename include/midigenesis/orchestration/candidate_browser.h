#pragma once
// Candidate browser (MG-497). Contract: specs/497-mg-497-candidate-browser/contracts/candidate-browser.md.
// One read-only list of every stored candidate (MG-363) of the song, decided or not, from any session (MG-359) in any
// status and free-standing results without a session: task and plan key, session branch, the section or bars of the
// task, role, provider profile, model label, mock flag, change counts and a status derived only from durable records
// (the newest patch decision on the candidate: approved, rejected or revise; otherwise stale when the candidate's base
// is no longer the head of its branch, else undecided). Filters by task, branch, section, provider profile, status and tag
// intersect; the offered values are exactly the distinct values of the full list. Candidates are enumerated from the
// append-only candidate events, so reopening the workspace yields an identical list. Nothing here writes or contacts a
// provider. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class CandidateStatus { Undecided, Approved, Rejected, Revise, Stale };
std::string_view candidateStatusName(CandidateStatus s);  // undecided | approved | rejected | revise | stale
std::optional<CandidateStatus> candidateStatusFromName(std::string_view name);

inline constexpr const char* kNoSession = "none";
inline constexpr const char* kWholeSong = "whole song";
inline constexpr const char* kUnknownSection = "unknown section";

struct CandidateRow {
    std::string candidate;  // MG-363 record hash
    ws::TaskId task;
    std::string taskKey;                  // plan key, "" without a session
    std::optional<ws::SessionId> session;
    std::string branch = kNoSession;      // the session's branch name
    std::string candidateBranch;          // the candidate's own draft branch
    std::string section = kUnknownSection;  // "whole song" | section label | "bars a-b" | "unknown section"
    bool wholeSong = false;
    int fromBar = 0, toBar = 0;           // 0 for whole song or unknown
    std::string role, providerProfile, model;
    bool mock = false;
    std::size_t added = 0, removed = 0, modified = 0;
    ws::RevisionId baseRevision;
    ws::UtcTime createdAt;
    CandidateStatus status = CandidateStatus::Undecided;
    bool baseMoved = false;  // the base is no longer the head of the candidate's branch (also for decided candidates)
    ws::UtcTime sessionCreatedAt;
    int queue = 0;
    std::size_t storageIndex = 0;  // position among the candidate events, oldest first
    std::vector<std::string> tags;  // MG-2542: tags of the person's latest notes (MG-503), sorted
    std::string text() const;      // one complete line, status in words, no colour or symbol needed
    bool operator==(const CandidateRow&) const = default;
};

struct CandidateFilter {
    std::optional<std::string> task;  // task id string
    std::optional<std::string> branch, section, provider;
    std::optional<CandidateStatus> status;
    std::optional<std::string> tag = std::nullopt;  // MG-2542: the candidate carries this tag
    bool matches(const CandidateRow& row) const;  // every set field equal; unset matches everything
};

struct CandidateFacets {
    std::vector<std::string> tasks, branches, sections, providers, tags;  // distinct, sorted
    std::vector<CandidateStatus> statuses;                          // distinct, enum order
};

struct CandidateBrowser {
    std::vector<CandidateRow> rows;  // session creation time, task queue, candidate creation time, storage order
    std::vector<std::string> notes;  // sessions and candidate notes that could not be read
    bool filtered = false;           // produced by filterCandidates (empty text names the filters, not the song)
    CandidateFacets facets() const;
    std::string text() const;
};

// Errors: cand.record, cand.integrity, ws.blob.*, ws.store.*. An unreadable session is reported in notes.
Result<CandidateBrowser> browseCandidates(ws::WorkspaceService& song, SessionService& sessions);
// Pure: rows matching every set filter field, in the same order; notes kept.
CandidateBrowser filterCandidates(const CandidateBrowser& all, const CandidateFilter& filter);

}  // namespace mg::orch
