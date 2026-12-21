// Diverse candidate archive (MG-2012). See include/midigenesis/orchestration/candidate_archive.h.
#include "midigenesis/orchestration/candidate_archive.h"

#include <cmath>
#include <utility>

#include "midigenesis/analysis/diversity.h"
#include "midigenesis/orchestration/candidate_store.h"

namespace mg::orch {

namespace {

double similarityOf(const analysis::InvariantFingerprint& a, const analysis::InvariantFingerprint& b) {
    if (a.empty() || b.empty()) return a.empty() && b.empty() ? 1.0 : 0.0;
    return analysis::compareFingerprints(a, b).similarity;
}

}  // namespace

Result<DiverseArchive> chooseDiverseArchive(ws::WorkspaceService& service, const std::vector<std::string>& recordHashes,
                                            const DiverseArchiveOptions& options) {
    if (!std::isfinite(options.threshold) || options.threshold < 0.0 || options.threshold > 1.0)
        return Error{"archive.options", "the similarity threshold must be a number from 0 to 1"};
    if (options.unitSteps < 1) return Error{"archive.options", "the fingerprint unit must be at least one step"};
    DiverseArchive out;
    out.threshold = options.threshold;
    std::vector<analysis::InvariantFingerprint> kept;
    for (const auto& hash : recordHashes) {
        auto loaded = loadCandidate(service, hash);
        if (!loaded.ok()) return loaded.error();
        const CandidateRecord& rec = loaded.value().record;
        auto opened = service.snapshot(rec.candidateBranch);
        if (!opened.ok()) return opened.error();
        const ws::Snapshot& snap = opened.value();
        if (snap.branch.kind != ws::BranchKind::Draft) {
            out.leftOut.push_back({hash, "not_draft", "", 0.0});
            continue;
        }
        if (snap.revision.id != rec.candidateRevision || snap.revision.envelopeHash != rec.candidateHash) {
            out.leftOut.push_back({hash, "content", "", 0.0});
            continue;
        }
        auto print = analysis::invariantFingerprint(snap.envelope.score, options.unitSteps);
        std::vector<double> row;
        std::size_t closest = 0;
        double worst = -1.0;
        for (std::size_t i = 0; i < kept.size(); ++i) {
            row.push_back(similarityOf(print, kept[i]));
            if (row.back() > worst) { worst = row.back(); closest = i; }
        }
        if (worst >= options.threshold) {
            out.leftOut.push_back({hash, "similar", out.members[closest].recordHash, worst});
            continue;
        }
        for (std::size_t i = 0; i < row.size(); ++i) out.similarity[i].push_back(row[i]);
        row.push_back(1.0);
        out.similarity.push_back(std::move(row));
        out.members.push_back({hash, snap.branch.name, snap.revision.id.str(), snap.revision.envelopeHash});
        kept.push_back(std::move(print));
    }
    return out;
}

}  // namespace mg::orch
