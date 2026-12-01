#pragma once
// Candidate annotations (MG-503). Contract: specs/503-mg-503-candidate-annotations/contracts/candidate-annotations.md.
// The person's own notes about a stored candidate (MG-363): a note (<= 2000 bytes), a favourite flag and up to 16 tags.
// Each save is a new numbered version stored in the song workspace in one transaction (the canonical annotation as a
// brief blob mg.candidate.annotation/1 plus one candidate.annotation event, subject = the candidate's task); the latest
// version per candidate wins and an empty one means cleared. Saving content equal to the latest version stores nothing.
// Annotations never change any song version, branch, lock, candidate record or music, task, decision or proposal; they
// survive reopening; they are never part of a role context or provider payload (a person may include a note explicitly
// in a revision request, MG-505). Clearing keeps earlier versions in the song's history (kAnnotationHistoryNotice).
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kAnnotationSchema = "mg.candidate.annotation/1";
inline constexpr const char* kAnnotationEventSchema = "mg.candidate.annotation.event/1";
inline constexpr const char* kAnnotationEvent = "candidate.annotation";
inline constexpr std::size_t kMaxAnnotationNoteBytes = 2000;
inline constexpr std::size_t kMaxAnnotationTags = 16;
inline constexpr std::size_t kMaxAnnotationTagChars = 32;
inline constexpr const char* kAnnotationHistoryNotice =
    "Earlier versions of this annotation stay in the song's history and in backups or exports made before.";

// Shared rule for person-written text (MG-503..MG-505): at most maxBytes; no control characters (tab, CR and LF allowed
// when allowLines); no key-shaped text ("sk-" followed by 8 or more key characters). Error: `code` with the reason.
Status validatePersonText(std::string_view text, std::size_t maxBytes, bool allowLines, const std::string& code);

struct AnnotationContent {
    std::string note;
    bool favorite = false;
    std::vector<std::string> tags;
    bool empty() const { return note.empty() && !favorite && tags.empty(); }
    bool operator==(const AnnotationContent&) const = default;
};
// Trims tags, lower-cases them, removes duplicates and sorts them. Errors: orch.annotation.note, orch.annotation.tag,
// orch.annotation.tags (more than 16).
Result<AnnotationContent> normalizeAnnotation(const AnnotationContent& content);

struct CandidateAnnotation {
    std::string candidate;  // MG-363 record hash
    ws::TaskId task;
    AnnotationContent content;
    int version = 0;
    ws::UtcTime at;
    std::string event;  // event id
    std::string hash;   // blob hash of the canonical annotation
    bool created = false;
};

// Errors: orch.annotation.not_permitted (not the person), ws.service.read_only, normalize errors, cand.*, ws.store.*.
Result<CandidateAnnotation> saveCandidateAnnotation(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view candidateRecordHash,
                                                    const AnnotationContent& content, const TaskActor& actor, ws::UtcTime at);
// Saves empty content (cleared).
Result<CandidateAnnotation> clearCandidateAnnotation(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view candidateRecordHash,
                                                     const TaskActor& actor, ws::UtcTime at);
// Latest version, if any. Errors: orch.annotation.record (damaged), cand.*, ws.store.*.
Result<std::optional<CandidateAnnotation>> candidateAnnotation(ws::WorkspaceService& song, std::string_view candidateRecordHash);
// Every version, oldest first.
Result<std::vector<CandidateAnnotation>> annotationHistory(ws::WorkspaceService& song, std::string_view candidateRecordHash);
// Latest non-empty annotation per candidate of the task, in candidate storage order.
Result<std::vector<CandidateAnnotation>> taskAnnotations(ws::WorkspaceService& song, const ws::TaskId& task);
// Candidates (record hashes, storage order) whose latest annotation has the tag (normalized) / is a favourite.
Result<std::vector<std::string>> candidatesWithTag(ws::WorkspaceService& song, const ws::TaskId& task, std::string_view tag);
Result<std::vector<std::string>> favoriteCandidates(ws::WorkspaceService& song, const ws::TaskId& task);

}  // namespace mg::orch
