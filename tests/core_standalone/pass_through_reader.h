#pragma once
// A store reader that passes every question on to another reader. A test derives from it and changes only the answer it
// needs (MG-4114, MG-5341).
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

#include "midigenesis/workspace/store.h"

namespace mg::ws {

class PassThroughReader : public StoreReader {
public:
    std::unique_ptr<StoreReader> in;
    Result<std::optional<WorkspaceRecord>> workspace() override { return in->workspace(); }
    Result<std::vector<BranchRecord>> branches() override { return in->branches(); }
    Status whole() override { return in->whole(); }
    Status branchesWhole() override { return in->branchesWhole(); }
    Result<std::optional<RevisionRecord>> revision(const RevisionId& id) override { return in->revision(id); }
    Result<std::optional<CheckpointRecord>> latestCheckpoint(const BranchId& branch) override { return in->latestCheckpoint(branch); }
    Result<std::vector<CheckpointRecord>> draftCheckpoints(const BranchId& branch, std::size_t limit) override { return in->draftCheckpoints(branch, limit); }
    Result<std::uint64_t> maxSequence() override { return in->maxSequence(); }
    Result<std::vector<EventRecord>> events(std::size_t limit) override { return in->events(limit); }
    const BlobStore& blobs() override { return in->blobs(); }
    Result<std::optional<WorkspaceSessionRecord>> session(const SessionId& id) override { return in->session(id); }
    Result<std::optional<TaskRecord>> task(const TaskId& id) override { return in->task(id); }
    Result<std::optional<CandidateRecord>> candidate(const CandidateId& id) override { return in->candidate(id); }
    Result<std::optional<ProposalRecord>> proposal(const ProposalId& id) override { return in->proposal(id); }
    Result<std::vector<DecisionRecord>> decisions(std::size_t limit) override { return in->decisions(limit); }
    Result<std::optional<AttemptRecord>> attempt(const AttemptId& id) override { return in->attempt(id); }
    Result<std::vector<AttemptRecord>> attempts(std::optional<DispatchState> state, std::size_t limit) override { return in->attempts(state, limit); }
    Result<std::optional<CandidateRecord>> candidateForAttempt(const AttemptId& id) override { return in->candidateForAttempt(id); }
    Result<std::vector<ProposalRecord>> proposals(std::optional<ProposalStatus> status, std::size_t limit) override { return in->proposals(status, limit); }
    Result<std::optional<JournalEntry>> journalEntry(const AttemptId& attempt) override { return in->journalEntry(attempt); }
    Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId& session) override { return in->attemptsForSession(session); }
    Result<std::optional<ProviderBudgetRecord>> providerBudget(const BudgetId& id) override { return in->providerBudget(id); }
    Result<std::optional<ProviderBudgetRecord>> sessionBudget(std::string_view sessionLabel) override { return in->sessionBudget(sessionLabel); }
    Result<std::vector<ProviderBudgetRecord>> roleBudgets(const BudgetId& session) override { return in->roleBudgets(session); }
    Result<std::vector<ProviderBudgetRecord>> sessionBudgets() override { return in->sessionBudgets(); }
    Result<std::optional<ProviderAttemptRecord>> providerAttempt(const ProviderAttemptId& id) override { return in->providerAttempt(id); }
    Result<std::vector<ProviderAttemptRecord>> providerAttempts(const BudgetId& session) override { return in->providerAttempts(session); }
    Result<std::vector<ProviderAttemptRecord>> openProviderAttempts() override { return in->openProviderAttempts(); }
    Result<std::optional<ProviderAuditRecord>> providerAudit(std::int64_t seq) override { return in->providerAudit(seq); }
    Result<std::vector<ProviderAuditRecord>> providerAuditEntries(std::size_t limit) override { return in->providerAuditEntries(limit); }
    Result<std::vector<ProviderAuditRecord>> providerAuditForSession(std::string_view sessionLabel) override { return in->providerAuditForSession(sessionLabel); }
    Result<std::vector<ProviderAuditRecord>> providerAuditForResult(std::string_view resultHash) override { return in->providerAuditForResult(resultHash); }
    Result<bool> candidateExists(const CandidateId& id) override { return in->candidateExists(id); }
    Result<std::optional<TranscriptSettingsRecord>> transcriptSettings() override { return in->transcriptSettings(); }
    Result<std::optional<ProviderTranscriptRecord>> transcript(std::int64_t seq) override { return in->transcript(seq); }
    Result<std::optional<TranscriptInfo>> transcriptForAudit(std::int64_t auditSeq) override { return in->transcriptForAudit(auditSeq); }
    Result<std::vector<TranscriptInfo>> transcriptList() override { return in->transcriptList(); }
    Result<std::vector<std::int64_t>> expiredTranscripts(UtcTime now) override { return in->expiredTranscripts(now); }
    Result<std::vector<WorkspaceSessionRecord>> sessions() override { return in->sessions(); }
    Result<std::vector<TaskRecord>> tasks(const SessionId& session) override { return in->tasks(session); }
    Result<std::vector<TaskDependencyRow>> taskDependencies(const SessionId& session) override { return in->taskDependencies(session); }
    Result<std::vector<EventRecord>> eventsFor(std::string_view subject) override { return in->eventsFor(subject); }
};

}  // namespace mg::ws
