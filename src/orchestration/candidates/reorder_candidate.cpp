// MG-1453: section reorder as a candidate (include/midigenesis/orchestration/reorder_candidate.h).
#include "midigenesis/orchestration/reorder_candidate.h"

#include <algorithm>
#include <sstream>

#include "midigenesis/analysis/metamorphic_relations.h"
#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/orchestration/reimport_candidate.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

namespace {

using R = Result<ReorderCandidate>;

std::string joined(const std::vector<int>& v) {
    std::string s;
    for (int x : v) s += (s.empty() ? "" : ",") + std::to_string(x);
    return s;
}

bool isPermutationOf(const std::vector<int>& p, std::size_t n) {
    if (p.size() != n) return false;
    std::vector<bool> seen(n, false);
    for (int x : p) {
        if (x < 0 || static_cast<std::size_t>(x) >= n || seen[static_cast<std::size_t>(x)]) return false;
        seen[static_cast<std::size_t>(x)] = true;
    }
    return true;
}

std::optional<std::vector<int>> parseList(const std::string& text, const std::string& key) {
    const std::string tag = key + "=";
    const auto at = text.find(tag);
    if (at == std::string::npos) return std::nullopt;
    std::vector<int> out;
    std::stringstream in(text.substr(at + tag.size(), text.find(' ', at) == std::string::npos ? std::string::npos : text.find(' ', at) - at - tag.size()));
    std::string part;
    while (std::getline(in, part, ',')) {
        if (part.empty() || part.find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
        out.push_back(std::stoi(part));
    }
    return out;
}

R reorderFrom(ws::WorkspaceService& song, const ws::Snapshot& from, const std::vector<int>& perm, const ws::Actor& person) {
    const Composition& base = from.envelope.score;
    const std::size_t n = base.sections.size();
    if (!isPermutationOf(perm, n))
        return R::fail("cand.reorder.permutation", "the order must name each of the " + std::to_string(n) + " sections exactly once");
    bool identity = true;
    for (std::size_t i = 0; i < n; ++i) identity = identity && perm[i] == static_cast<int>(i);
    if (identity) return R::fail("cand.reorder.identity", "the sections are already in this order; nothing was stored");
    const auto& env = from.envelope;
    if (env.plan && env.plan->sections.size() != n)
        return R::fail("cand.reorder.plan", "the plan has " + std::to_string(env.plan->sections.size()) + " sections and the song " +
                                                std::to_string(n) + "; nothing was stored");
    ReorderCandidate out;
    out.permutation = perm;
    out.inverse = analysis::mr::invertPermutation(perm);
    Composition work = base;
    std::vector<int> cur(n);
    for (std::size_t i = 0; i < n; ++i) cur[i] = static_cast<int>(i);
    for (std::size_t i = 0; i < n; ++i) {
        const auto j = static_cast<std::size_t>(std::find(cur.begin(), cur.end(), perm[i]) - cur.begin());
        if (j == i) continue;
        arrange::SectionEditRequest r;
        r.op = arrange::SectionOp::Move;
        r.section = j;
        r.value = static_cast<int>(i);
        auto moved = arrange::previewSectionEdit(work, r);
        if (!moved.ok()) return moved.error();
        if (out.sectionsBefore.empty()) out.sectionsBefore = moved.value().summary.sectionsBefore;
        for (const auto& note : moved.value().summary.notices)
            if (std::find(out.notices.begin(), out.notices.end(), note) == out.notices.end()) out.notices.push_back(note);
        out.sectionsAfter = moved.value().summary.sectionsAfter;
        work = std::move(moved).take().result;
        const int v = cur[j];
        cur.erase(cur.begin() + static_cast<std::ptrdiff_t>(j));
        cur.insert(cur.begin() + static_cast<std::ptrdiff_t>(i), v);
    }
    ws::RevisionEnvelope next = env;
    next.score = std::move(work);
    next.locks = lockSummaryOf(next.score);
    if (env.plan) {
        next.plan = analysis::mr::permuteDocumentSections(*env.plan, perm);
        out.plan = "permuted";
    } else {
        out.plan = "no plan";
    }
    ws::ChangeRequest q;
    q.branch = from.branch.id.str();
    q.baseToken = from.token.str();
    q.proposed = std::move(next);
    q.kind = ws::ChangeKind::ManualEdit;
    q.reason = "reorder sections";
    q.scope = out.scopeText();
    // Every check of the commit first, on the version it starts from, so a refusal stores nothing (no empty branch).
    if (auto staged = song.stage(q, person); !staged.ok()) return staged.error();
    auto branches = song.branches();
    if (!branches.ok()) return branches.error();
    out.branch = freeDraftBranchName(branches.value(), std::string(kReorderBranchStem) + "1");
    auto branch = song.createBranch(out.branch, ws::BranchKind::Draft, from.revision.id.str(), person);
    if (!branch.ok()) return branch.error();
    q.branch = branch->id.str();
    auto done = song.commit(q, person);
    if (!done.ok()) return done.error();
    out.revision = done->revision;
    return out;
}

}  // namespace

std::string ReorderCandidate::scopeText() const { return "reorder sections perm=" + joined(permutation) + " inverse=" + joined(inverse); }

R reorderSectionsCandidate(ws::WorkspaceService& song, const ReorderRequest& request, const ws::Actor& person) {
    auto head = song.snapshot("main");
    if (!head.ok()) return head.error();
    return reorderFrom(song, head.value(), request.permutation, person);
}

R inverseReorderCandidate(ws::WorkspaceService& song, std::string_view branch, const ws::Actor& person) {
    auto head = song.snapshot(branch);
    if (!head.ok()) return head.error();
    const std::string& scope = head->revision.scope;
    auto inverse = scope.rfind("reorder sections ", 0) == 0 ? parseList(scope, "inverse") : std::nullopt;
    if (!inverse) return R::fail("cand.reorder.not_candidate", "the head of '" + std::string(branch) + "' records no section reorder");
    return reorderFrom(song, head.value(), *inverse, person);
}

}  // namespace mg::orch
