// Diverse candidate archive (MG-2012). See include/midigenesis/orchestration/candidate_archive.h.
#include "midigenesis/orchestration/candidate_archive.h"

#include <cmath>
#include <cstdio>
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

namespace {
std::string fixed(double v, int digits) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*f", digits, v);
    return buf;
}
}  // namespace

std::vector<ArchiveViewRow> describeDiverseArchive(const DiverseArchive& archive, const std::vector<std::string>& recordHashes) {
    std::vector<ArchiveViewRow> rows;
    auto placeOf = [&](const std::string& hash) {
        for (std::size_t i = 0; i < archive.members.size(); ++i)
            if (archive.members[i].recordHash == hash) return static_cast<int>(i) + 1;
        return 0;
    };
    for (const auto& hash : recordHashes) {
        ArchiveViewRow row;
        row.recordHash = hash;
        if (const int place = placeOf(hash); place > 0) {
            const auto i = static_cast<std::size_t>(place - 1);
            const ArchiveMember& m = archive.members[i];
            row.kept = true;
            row.place = place;
            row.branch = m.branch;
            row.revision = m.revision;
            if (i < archive.similarity.size())
                for (std::size_t j = 0; j < archive.similarity[i].size(); ++j)
                    if (j != i && (!row.highest || archive.similarity[i][j] > *row.highest)) row.highest = archive.similarity[i][j];
            row.text = "place " + std::to_string(place) + ", kept, branch " + m.branch + ", version " + m.revision +
                       ", highest similarity to another member " + (row.highest ? fixed(*row.highest, 3) : std::string("none (only member)"));
        } else {
            const ArchiveLeftOut* out = nullptr;
            for (const auto& l : archive.leftOut)
                if (l.recordHash == hash) out = &l;
            if (!out) continue;  // not part of this archive
            row.reason = out->reason;
            if (out->reason == "similar") {
                row.likePlace = placeOf(out->like);
                row.similarity = out->similarity;
                row.text = "left out (similar): too like place " + std::to_string(row.likePlace) + " (similarity " + fixed(out->similarity, 3) + ")";
            } else if (out->reason == "not_draft") {
                row.text = "left out (not_draft): not a draft branch";
            } else {
                row.text = "left out (" + out->reason + "): its branch no longer holds the record's version";
            }
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

Result<ws::Snapshot> openArchiveMember(ws::WorkspaceService& service, const DiverseArchive& archive, std::string_view recordHash) {
    for (const auto& m : archive.members) {
        if (m.recordHash != recordHash) continue;
        auto snap = service.snapshot(m.branch);
        if (!snap.ok()) return snap.error();
        if (snap.value().revision.id.str() != m.revision || snap.value().revision.envelopeHash != m.contentHash)
            return Error{"archive.moved", "the draft branch " + m.branch + " has moved on since the archive was chosen; choose again"};
        return snap;
    }
    return Error{"archive.member", "only kept members of the archive open as a draft"};
}

}  // namespace mg::orch
