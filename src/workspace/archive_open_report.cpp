// Archive-open report (MG-2535 part 1). See include/midigenesis/workspace/archive_open_report.h.
#include "midigenesis/workspace/archive_open_report.h"

#include <algorithm>

#include "midigenesis/core/project.h"

namespace mg::ws {

std::string_view archiveTranscriptPolicyName(ArchiveTranscriptPolicy p) {
    return p == ArchiveTranscriptPolicy::Excluded ? "excluded" : "carried";
}

ArchiveTranscriptPolicy archiveTranscriptPolicy(const BackupManifest& manifest) {
    for (auto table : workspaceExportExclusions())
        if (std::find(manifest.excluded.begin(), manifest.excluded.end(), table) == manifest.excluded.end())
            return ArchiveTranscriptPolicy::Carried;
    return ArchiveTranscriptPolicy::Excluded;
}

bool exchangeRecordsLeftOut(const BackupManifest& manifest) {
    return std::find(manifest.excluded.begin(), manifest.excluded.end(), kExchangeRecordsExclusion) != manifest.excluded.end();
}

Result<ArchiveOpenReport> buildArchiveOpenReport(StoreReader& reader, ArchiveTranscriptPolicy policy, TranscriptCipher* cipher) {
    ArchiveOpenReport rep;
    rep.policy = policy;
    auto rows = reader.providerAuditEntries(static_cast<std::size_t>(-1));
    if (!rows.ok()) return rows.error();
    rep.exchanges = rows->size();
    for (const ProviderAuditRecord& row : rows.value()) {
        if (row.resultHash && !reader.blobs().contains(*row.resultHash)) rep.musicLost.push_back(row.seq);
        if (!row.candidate && !row.revision) rep.noCandidateOrApproval.push_back(row.seq);
        else if (!row.revision) ++rep.candidateNoApproval;

        auto info = reader.transcriptForAudit(row.seq);
        if (!info.ok()) return info.error();
        if (!info.value()) {
            (policy == ArchiveTranscriptPolicy::Excluded ? rep.transcriptsExcluded : rep.transcriptsNeverRecorded).push_back(row.seq);
            continue;
        }
        bool readable = false;
        if (cipher != nullptr && info.value()->scheme == cipher->scheme()) {
            auto rec = reader.transcript(info.value()->seq);
            if (!rec.ok()) return rec.error();
            if (rec.value() && sha256Hex(rec.value()->ciphertext) == rec.value()->info.cipherSha256) {
                auto plain = cipher->unprotect(rec.value()->ciphertext);
                readable = plain.ok() && plain.value().compare(0, kTranscriptMagic.size(), kTranscriptMagic) == 0;
            }
        }
        if (!readable) rep.transcriptsProtected.push_back(row.seq);
    }
    return rep;
}

namespace {

std::string seqList(const std::vector<std::int64_t>& seqs) {
    std::string out;
    const std::size_t n = std::min(seqs.size(), kArchiveOpenReportListed);
    for (std::size_t i = 0; i < n; ++i) out += (i ? ", " : "") + std::to_string(seqs[i]);
    if (seqs.size() > n) out += ", and " + std::to_string(seqs.size() - n) + " more";
    return out;
}

std::string exchangesLine(const std::string& head, const std::vector<std::int64_t>& seqs) {
    if (seqs.empty()) return head + ": none";
    return head + ": " + std::to_string(seqs.size()) + (seqs.size() == 1 ? " exchange" : " exchanges") + " (sequence numbers " +
           seqList(seqs) + ")";
}

Json seqJson(const std::vector<std::int64_t>& seqs) {
    Json a = Json::array();
    for (std::size_t i = 0; i < std::min(seqs.size(), kArchiveOpenReportListed); ++i) a.push(Json(seqs[i]));
    return a;
}

}  // namespace

std::vector<std::string> archiveOpenReportLines(const ArchiveOpenReport& r) {
    std::vector<std::string> lines;
    lines.push_back(exchangesLine("music lost", r.musicLost));
    if (r.transcriptsUnavailable() == 0) {
        lines.emplace_back("transcripts unavailable: none");
    } else {
        std::string reasons;
        auto add = [&](const char* name, std::size_t n) {
            if (n == 0) return;
            reasons += (reasons.empty() ? "" : ", ") + std::string(name) + ": " + std::to_string(n);
        };
        add("excluded by the archive", r.transcriptsExcluded.size());
        add("protected, cannot be opened here", r.transcriptsProtected.size());
        add("never recorded", r.transcriptsNeverRecorded.size());
        lines.push_back("transcripts unavailable: " + std::to_string(r.transcriptsUnavailable()) + " (" + reasons + ")");
    }
    lines.push_back(exchangesLine("no candidate or approval followed", r.noCandidateOrApproval));
    if (r.exchangeRecordsLeftOut) lines.emplace_back("records of AI exchanges: left out by the archive");
    return lines;
}

Json archiveOpenReportJson(const ArchiveOpenReport& r) {
    Json j = Json::object();
    j["exchanges"] = Json(static_cast<std::uint64_t>(r.exchanges));
    j["transcript_policy"] = Json(archiveTranscriptPolicyName(r.policy));
    Json lost = Json::object();
    lost["count"] = Json(static_cast<std::uint64_t>(r.musicLost.size()));
    lost["sequence"] = seqJson(r.musicLost);
    j["music_lost"] = lost;
    Json tr = Json::object();
    tr["count"] = Json(static_cast<std::uint64_t>(r.transcriptsUnavailable()));
    tr["excluded_by_archive"] = Json(static_cast<std::uint64_t>(r.transcriptsExcluded.size()));
    tr["protected_not_openable_here"] = Json(static_cast<std::uint64_t>(r.transcriptsProtected.size()));
    tr["never_recorded"] = Json(static_cast<std::uint64_t>(r.transcriptsNeverRecorded.size()));
    std::vector<std::int64_t> all = r.transcriptsExcluded;
    all.insert(all.end(), r.transcriptsProtected.begin(), r.transcriptsProtected.end());
    all.insert(all.end(), r.transcriptsNeverRecorded.begin(), r.transcriptsNeverRecorded.end());
    std::sort(all.begin(), all.end());
    tr["sequence"] = seqJson(all);
    j["transcripts_unavailable"] = tr;
    Json none = Json::object();
    none["count"] = Json(static_cast<std::uint64_t>(r.noCandidateOrApproval.size()));
    none["candidate_no_approval"] = Json(static_cast<std::uint64_t>(r.candidateNoApproval));
    none["sequence"] = seqJson(r.noCandidateOrApproval);
    j["no_candidate_or_approval"] = none;
    if (r.exchangeRecordsLeftOut) j["exchange_records"] = Json(std::string("excluded"));
    return j;
}

}  // namespace mg::ws
