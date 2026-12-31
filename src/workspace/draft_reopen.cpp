// MG-1638: the reopened draft's state. See include/midigenesis/workspace/draft_reopen.h.
#include "midigenesis/workspace/draft_reopen.h"

#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/core/private_marks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::ws {

std::string_view draftReopenStateName(DraftReopenState s) {
    switch (s) {
        case DraftReopenState::None: return "none";
        case DraftReopenState::Compiles: return "compiles";
        case DraftReopenState::Broken: return "broken";
        case DraftReopenState::Unreadable: return "unreadable";
    }
    return "none";
}

namespace {

const mgl::Diagnostic* firstError(const std::vector<mgl::Diagnostic>& ds) {
    const mgl::Diagnostic* best = nullptr;
    for (const auto& d : ds) {
        if (d.severity != mgl::Severity::Error) continue;
        if (!best || std::tie(d.location.line, d.location.column) < std::tie(best->location.line, best->location.column)) best = &d;
    }
    return best;
}

// The plan the version was compiled from says the same as the draft: the person has applied it.
bool isAppliedPlan(const mgl::Document& draft, const RevisionEnvelope& version) {
    if (!version.plan) return false;
    mgl::Document own = draft;
    if (hasPrivateMarks(version.score)) own.privateText = false;  // the song's own marks say it, the stored plan does not (MG-4340)
    return mgl::dumpCanonical(own) == mgl::dumpCanonical(*version.plan);
}

DraftReopenReport reportFor(const Snapshot& heard) {
    DraftReopenReport r;
    r.acceptedRevision = heard.revision.id;
    r.acceptedSequence = heard.revision.sequence;
    r.songHeard = " The song you hear is version #" + std::to_string(r.acceptedSequence) + ".";
    return r;
}

// The newest checkpoint of `branch` without its draft; the reader is gone when this returns.
Result<std::optional<CheckpointRecord>> newestRecord(WorkspaceService& service, const BranchId& branch) {
    auto reader = service.store().read();
    if (!reader.ok()) return reader.error();
    return reader.value()->latestCheckpoint(branch);
}

}  // namespace

DraftReopenReport draftReopenFailure(const Snapshot& heard, const Error& why) {
    DraftReopenReport r = reportFor(heard);
    r.state = DraftReopenState::Unreadable;
    r.sentence = "The saved drafts of this branch could not be checked (" + mgl::sanitizeText(why.message, 200) +
                 "). What is stored of them is kept in the song folder." + r.songHeard;
    return r;
}

Result<DraftReopenReport> draftReopenReport(WorkspaceService& service, std::string_view branch, const Snapshot* shown) {
    std::optional<Snapshot> newest;
    if (!shown) {
        auto head = service.snapshot(branch);
        if (!head.ok()) return head.error();
        shown = &newest.emplace(std::move(head).take());
    }
    DraftReopenReport r = reportFor(*shown);
    const auto unreadable = [&r](const CheckpointId& record) {
        r.state = DraftReopenState::Unreadable;
        r.sentence = "A saved draft could not be read and was not restored. It can hold the song text, the brief and the composer "
                     "session. What is stored of it is kept in the song folder (" + record.str() + ")." + r.songHeard;
        return r;
    };
    auto checkpoint = service.latestCheckpoint(branch);
    if (!checkpoint.ok()) {
        if (!isDamageCode(checkpoint.error().code)) return checkpoint.error();
        auto record = newestRecord(service, shown->branch.id);  // the stored bytes are damaged: name where they are
        if (!record.ok()) return record.error();
        if (!record.value()) return checkpoint.error();
        return unreadable(record.value()->id);
    }
    if (!checkpoint.value() || !checkpoint.value()->draft) return r;  // None
    auto bundle = DraftBundle::parse(*checkpoint.value()->draft);
    if (!bundle.ok()) return unreadable(checkpoint.value()->record.id);
    const auto text = bundle->get(kSongTextDraftKey);
    if (!text || text->find_first_not_of(" \t\r\n") == std::string::npos) return r;  // None
    auto parsed = mgl::parseAny(*text);
    if (parsed.document && isAppliedPlan(*parsed.document, shown->envelope)) return r;  // None
    std::vector<mgl::Diagnostic> found = parsed.diagnostics;
    if (parsed.document) {
        const auto compiled = mgl::compile(*parsed.document);
        found.insert(found.end(), compiled.diagnostics.begin(), compiled.diagnostics.end());
    }
    if (const mgl::Diagnostic* e = firstError(found)) {
        r.state = DraftReopenState::Broken;
        if (e->location.known()) {
            r.line = e->location.line;
            r.column = e->location.column;
        }
        r.firstError = mgl::sanitizeText(e->message, 200);
        r.sentence = "An unsaved song-text draft was restored to the editor; it does not compile (" +
                     (r.line ? "line " + std::to_string(*r.line) + ": " : std::string()) + r.firstError + ")." + r.songHeard;
        return r;
    }
    r.state = DraftReopenState::Compiles;
    r.sentence = "An unsaved song-text draft was restored to the editor; it compiles but is not accepted yet." + r.songHeard;
    return r;
}

}  // namespace mg::ws
