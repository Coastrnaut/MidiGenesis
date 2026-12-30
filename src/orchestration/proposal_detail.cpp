// Proposal detail (MG-455). See include/midigenesis/orchestration/proposal_detail.h.
#include "midigenesis/orchestration/proposal_detail.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/orchestration/role.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/provider_audit.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

bool cleanText(std::string_view s, bool multiline) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            if (c == 0x7f) return false;
            if (c < 0x20 && !(multiline && (c == '\n' || c == '\t'))) return false;
            ++i;
            continue;
        }
        int n = 0;
        if ((c & 0xE0) == 0xC0 && c >= 0xC2) n = 1;
        else if ((c & 0xF0) == 0xE0) n = 2;
        else if ((c & 0xF8) == 0xF0 && c <= 0xF4) n = 3;
        else return false;
        if (i + static_cast<std::size_t>(n) >= s.size()) return false;
        for (int k = 1; k <= n; ++k)
            if ((static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) & 0xC0) != 0x80) return false;
        i += static_cast<std::size_t>(n) + 1;
    }
    return true;
}

const char* kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
std::string pitchName(int p) { return std::string(kNames[((p % 12) + 12) % 12]) + std::to_string(p / 12 - 1); }

Json rationaleJson(const CandidateRationale& r) {
    Json j = Json::object();
    j["schema"] = Json(kCandidateRationaleSchema);
    j["candidate"] = Json(r.candidate);
    j["source"] = Json(rationaleSourceName(r.source));
    j["summary"] = Json(r.summary);
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["track"] = Json(f.track);
        o["bar"] = Json(f.bar);
        o["message"] = Json(f.message);
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

Result<CandidateRationale> rationaleFrom(const Json& j) {
    using R = Result<CandidateRationale>;
    if (!j.isObject() || j["schema"].asString() != kCandidateRationaleSchema || !j["findings"].isArray())
        return R::fail("orch.rationale.record", "not a candidate rationale record");
    CandidateRationale r;
    r.candidate = j["candidate"].asString();
    r.source = j["source"].asString() == "native_engine" ? RationaleSource::NativeEngine : RationaleSource::Result;
    r.summary = j["summary"].asString();
    for (const auto& f : j["findings"].asArray())
        r.findings.push_back({f["track"].asString(), static_cast<int>(f["bar"].asInt(1)), f["message"].asString()});
    return r;
}

Result<std::optional<CandidateRationale>> findRationale(ws::StoreReader& rd, const std::string& subject, const std::string& candidate) {
    using R = Result<std::optional<CandidateRationale>>;
    auto evs = rd.events(kMaxCandidateEventsScanned);
    if (!evs.ok()) return evs.error();
    for (const auto& e : evs.value()) {
        if (e.kind != kCandidateRationaleEvent || e.subject.value_or("") != subject) continue;
        auto p = Json::parse(e.payload);
        if (!p.ok() || p.value()["candidate"].asString() != candidate) continue;
        auto bytes = rd.blobs().get(p.value()["record"].asString(), ws::BlobKind::Candidate);
        if (!bytes.ok()) return bytes.error();
        auto j = Json::parse(bytes.value(), Json::ownTextLimits(ws::kMaxBlobBytes));
        if (!j.ok()) return R::fail("orch.rationale.record", "a rationale record is not JSON");
        auto r = rationaleFrom(j.value());
        if (!r.ok()) return r.error();
        return std::optional<CandidateRationale>(std::move(r).take());
    }
    return std::optional<CandidateRationale>();
}

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.4g", v);
    return buf;
}

}  // namespace

std::string_view rationaleSourceName(RationaleSource s) { return s == RationaleSource::NativeEngine ? "native_engine" : "result"; }
std::string_view changeKindOfNoteName(ChangeKindOfNote k) {
    switch (k) {
        case ChangeKindOfNote::Added: return "added";
        case ChangeKindOfNote::Removed: return "removed";
        case ChangeKindOfNote::Modified: return "modified";
    }
    return "added";
}

Result<CandidateRationale> recordCandidateRationale(ws::WorkspaceService& song, ws::IdGenerator& ids, const CandidateRationale& r, ws::UtcTime at) {
    if (r.summary.size() > kMaxSummaryBytes || !cleanText(r.summary, true))
        return fail("orch.rationale.text", "a summary has at most 2000 bytes of text without control characters");
    if (r.findings.size() > kMaxFindings) return fail("orch.rationale.text", "at most 64 findings");
    for (const auto& f : r.findings)
        if (f.message.empty() || f.message.size() > kMaxFindingBytes || !cleanText(f.message, false) || f.bar < 1 ||
            f.track.size() > kMaxIngestTrackNameBytes || !cleanText(f.track, false))
            return fail("orch.rationale.text", "a finding has a bar >= 1 and one line of at most 500 bytes");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; the summary is not saved");
    auto loaded = loadCandidate(song, r.candidate);
    if (!loaded.ok()) return loaded.error();
    const std::string subject = loaded.value().record.task.str();
    const std::string bytes = rationaleJson(r).dump();
    const std::string hash = ws::contentHash(ws::BlobKind::Candidate, bytes);
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    auto existing = findRationale(*tx.value(), subject, r.candidate);
    if (!existing.ok()) return existing.error();
    if (existing.value()) {
        if (*existing.value() == r) return r;
        return fail("orch.rationale.exists", "this candidate already has a different recorded summary");
    }
    if (auto p = tx.value()->writeBlobs().put(ws::BlobKind::Candidate, bytes); !p.ok()) return p.error();
    Json payload = Json::object();
    payload["schema"] = Json(kCandidateRationaleSchema);
    payload["candidate"] = Json(r.candidate);
    payload["record"] = Json(hash);
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kCandidateRationaleEvent, subject, payload.dump(), at}); !s.ok())
        return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return r;
}

Result<std::optional<CandidateRationale>> candidateRationale(ws::WorkspaceService& song, std::string_view candidateRecordHash) {
    auto loaded = loadCandidate(song, candidateRecordHash);
    if (!loaded.ok()) return loaded.error();
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    return findRationale(*rd.value(), loaded.value().record.task.str(), std::string(candidateRecordHash));
}

namespace {
// Domain refusals are reported on the trace; storage and service failures stop the caller.
bool isRefusal(const std::string& code) {
    return code.rfind("orch.rationale.", 0) == 0 || code == "ws.audit.entry" || code == "ws.audit.linked" || code == "ws.audit.hash" ||
           code == "ws.audit.result" || code == "ws.audit.candidate" || code == "ws.audit.revision";
}
}  // namespace

Result<ProviderResultTrace> traceStoredResult(ws::WorkspaceService& song, ws::IdGenerator& ids, const StoredCandidate& stored,
                                              const IngestResult& result, RationaleSource source, std::optional<std::int64_t> auditSeq,
                                              ws::UtcTime at) {
    ProviderResultTrace t;
    if (!result.summary.empty() || !result.findings.empty()) {
        CandidateRationale r;
        r.candidate = stored.recordHash;
        r.source = source;
        r.summary = result.summary;
        r.findings = result.findings;
        auto rec = recordCandidateRationale(song, ids, r, at);
        if (rec.ok()) t.rationale = rec.value();
        else if (isRefusal(rec.error().code)) t.notes.push_back("rationale not recorded: " + rec.error().code + " " + rec.error().message);
        else return rec.error();
    }
    if (auditSeq) {
        if (song.readOnly()) return Result<ProviderResultTrace>::fail("ws.service.read_only", "the workspace is read-only; the audit row is not linked");
        ws::ResultLink link;
        link.resultHash = stored.recordHash;
        link.revision = stored.record.candidateRevision;
        auto s = ws::ProviderAuditLog(song.store()).link(*auditSeq, link);
        if (s.ok()) {
            t.auditLinked = true;
            t.auditSeq = auditSeq;
        } else if (isRefusal(s.error().code)) {
            t.notes.push_back("audit row " + std::to_string(*auditSeq) + " not linked: " + s.error().code + " " + s.error().message);
        } else {
            return s.error();
        }
    }
    return t;
}

std::string MetricRow::text() const {
    std::string t = id + ": " + (base ? num(*base) : std::string("unknown")) + " -> " + (candidate ? num(*candidate) : std::string("unknown"));
    if (base && candidate) {
        const double d = *candidate - *base;
        t += " (" + std::string(d >= 0 ? "+" : "") + num(d) + ")";
    }
    return t;
}

Result<ProposalDetail> proposalDetail(ws::WorkspaceService& song, std::string_view candidateRecordHash) {
    auto loaded = loadCandidate(song, candidateRecordHash);
    if (!loaded.ok()) return loaded.error();
    const auto& rec = loaded.value().record;
    auto base = song.snapshotAt(rec.baseRevision.str());
    if (!base.ok()) return base.error();
    const Composition& before = base.value().envelope.score;
    const Composition& after = loaded.value().envelope.score;
    ProposalDetail d;
    d.candidate = std::string(candidateRecordHash);
    d.task = rec.task;
    d.role = rec.provenance.role;
    if (const auto* p = findRoleProfile(rec.provenance.role)) d.roleTitle = p->title;
    d.providerProfile = rec.provenance.providerProfile;
    d.model = rec.provenance.model;
    d.mock = rec.provenance.mock;
    if (d.mock) d.source = "scripted test result (mock), not a real model";
    else if (d.providerProfile == "offline") d.source = "native algorithms (offline)";
    else d.source = "provider profile " + d.providerProfile + (d.model.empty() ? "" : ", model label " + d.model);
    d.baseRevision = rec.baseRevision;
    d.baseToken = rec.baseToken;
    d.candidateRevision = rec.candidateRevision;
    d.candidateBranch = rec.candidateBranch;
    d.createdAt = rec.createdAt;
    d.hashesVerified = true;  // loadCandidate verified record, patch and candidate version hashes
    {
        const std::string branch = rec.branch ? rec.branch->str() : std::string("main");
        auto head = song.snapshot(branch);
        d.stale = head.ok() && head.value().token.str() != rec.baseToken;
    }
    auto rat = candidateRationale(song, candidateRecordHash);
    if (!rat.ok()) return rat.error();
    d.rationale = rat.value();

    // Changes by stable id.
    std::map<StableId, std::pair<std::string, Note>> was, now;
    for (const auto& t : before.tracks)
        for (const auto& n : t.notes) was[n.id] = {t.name, n};
    for (const auto& t : after.tracks)
        for (const auto& n : t.notes) now[n.id] = {t.name, n};
    auto barBeat = [&](const Composition& c, Tick t, int& bar, int& beat) {
        const auto bp = c.timeMap.tickToBar(t);
        bar = bp.bar + 1;
        const Tick perBeat = std::max<Tick>(1, c.timeMap.ticksPerBeat(bp.bar));
        beat = static_cast<int>(bp.tickInBar / perBeat) + 1;
    };
    Tick lo = 0, hi = 0;
    bool any = false;
    std::set<std::string> tracks;
    auto span = [&](const std::string& track, const Note& n) {
        if (!any) {
            lo = n.start;
            hi = n.end();
            any = true;
        }
        lo = std::min(lo, n.start);
        hi = std::max(hi, n.end());
        tracks.insert(track);
    };
    // MG-2516: every (track, bar) a changed note sounds in, in the version it belongs to.
    std::set<std::pair<std::string, int>> touched;
    std::set<int> touchedBars;
    auto touch = [&](const Composition& c, const std::string& track, const Note& n) {
        const int first = c.timeMap.tickToBar(n.start).bar + 1;
        const int last = c.timeMap.tickToBar(std::max<Tick>(n.start, n.end() - 1)).bar + 1;
        for (int b = first; b <= last; ++b) {
            touched.insert({track, b});
            touchedBars.insert(b);
        }
    };
    for (const auto& [id, tn] : was) {
        auto it = now.find(id);
        if (it == now.end()) {
            NoteChange c;
            c.kind = ChangeKindOfNote::Removed;
            c.id = id;
            c.track = tn.first;
            c.before = tn.second;
            barBeat(before, tn.second.start, c.bar, c.beat);
            c.text = "removed " + c.track + " note " + std::to_string(id) + " (" + pitchName(tn.second.pitch) + ") at bar " +
                     std::to_string(c.bar) + " beat " + std::to_string(c.beat);
            span(tn.first, tn.second);
            touch(before, tn.first, tn.second);
            d.changes.push_back(std::move(c));
        } else if (!(it->second.second == tn.second) || it->second.first != tn.first) {
            NoteChange c;
            c.kind = ChangeKindOfNote::Modified;
            c.id = id;
            c.track = it->second.first;
            c.before = tn.second;
            c.after = it->second.second;
            barBeat(after, it->second.second.start, c.bar, c.beat);
            std::string what;
            const Note& a = tn.second;
            const Note& b = it->second.second;
            if (a.pitch != b.pitch) what += " pitch " + pitchName(a.pitch) + " -> " + pitchName(b.pitch) + ";";
            if (a.start != b.start) what += " start " + std::to_string(a.start) + " -> " + std::to_string(b.start) + ";";
            if (a.duration != b.duration) what += " length " + std::to_string(a.duration) + " -> " + std::to_string(b.duration) + ";";
            if (a.velocity != b.velocity) what += " velocity " + std::to_string(a.velocity) + " -> " + std::to_string(b.velocity) + ";";
            if (what.empty()) what = " other properties;";
            what.pop_back();
            c.text = "modified " + c.track + " note " + std::to_string(id) + ":" + what + ", bar " + std::to_string(c.bar) + " beat " +
                     std::to_string(c.beat);
            span(tn.first, a);
            span(c.track, b);
            touch(before, tn.first, a);
            touch(after, c.track, b);
            d.changes.push_back(std::move(c));
        }
    }
    for (const auto& [id, tn] : now)
        if (!was.count(id)) {
            NoteChange c;
            c.kind = ChangeKindOfNote::Added;
            c.track = tn.first;
            c.after = tn.second;
            barBeat(after, tn.second.start, c.bar, c.beat);
            c.text = "added " + c.track + " " + pitchName(tn.second.pitch) + " at bar " + std::to_string(c.bar) + " beat " +
                     std::to_string(c.beat) + " (length " + std::to_string(tn.second.duration) + " ticks)";
            span(tn.first, tn.second);
            touch(after, tn.first, tn.second);
            d.changes.push_back(std::move(c));
        }
    if (d.rationale) {  // MG-2516
        const auto& fs = d.rationale->findings;
        for (std::size_t i = 0; i < fs.size(); ++i) {
            SummaryCheck k;
            k.finding = i;
            k.supported = fs[i].track.empty() ? touchedBars.count(fs[i].bar) > 0 : touched.count({fs[i].track, fs[i].bar}) > 0;
            if (!k.supported) {
                k.reason = fs[i].track.empty() ? "no note changed in bar " + std::to_string(fs[i].bar)
                                               : "no note changed on track " + fs[i].track + " in bar " + std::to_string(fs[i].bar);
                ++d.unsupportedFindings;
            }
            d.summaryChecks.push_back(std::move(k));
        }
        d.summarySupported = d.changes.size() > 0 || (d.rationale->summary.empty() && fs.empty());
    }
    if (any) {
        d.changedRegion = true;
        d.fromTick = lo;
        d.toTick = hi;
        d.fromBar = before.timeMap.tickToBar(lo).bar + 1;
        d.toBar = before.timeMap.tickToBar(std::max<Tick>(lo, hi - 1)).bar + 1;
        d.tracks.assign(tracks.begin(), tracks.end());
    }
    d.footprint = rec.evaluation.footprint;
    d.metricsAvailable = rec.evaluation.metricsAvailable;
    if (d.metricsAvailable) {
        std::map<std::string, std::optional<double>> b;
        for (const auto& [id, v] : rec.evaluation.baseMetrics) b[id] = v;
        for (const auto& [id, v] : rec.evaluation.candidateMetrics) d.metrics.push_back({id, b.count(id) ? b[id] : std::nullopt, v});
    }
    {
        auto rd = song.store().read();
        if (!rd.ok()) return rd.error();
        // An audit row is linked once to a stored result blob: the candidate record, its patch or its version content.
        std::vector<ws::ProviderAuditRecord> linked;
        std::set<std::int64_t> seen;
        for (const std::string& h : {std::string(candidateRecordHash), rec.patchHash, rec.candidateHash, rec.resultHash}) {
            auto rows = rd.value()->providerAuditForResult(h);
            if (!rows.ok()) return rows.error();
            for (auto& a : rows.value())
                if (seen.insert(a.seq).second) linked.push_back(std::move(a));
        }
        std::sort(linked.begin(), linked.end(), [](const ws::ProviderAuditRecord& x, const ws::ProviderAuditRecord& y) { return x.seq < y.seq; });
        d.auditRecords = linked;  // MG-471: the same rows as records, reused by provenance badges
        for (const auto& a : linked) {
            std::string line = "audit " + std::to_string(a.seq) + ": " + (a.mock ? "mock " : "") + a.providerKind + " via profile " +
                               a.providerProfile + ", model " + a.model + ", outcome " +
                               (a.outcome == ws::AuditOutcome::Completed ? "completed" : a.outcome == ws::AuditOutcome::Failed ? "failed" : "refused");
            if (a.usageKnown && a.inputTokens && a.outputTokens)
                line += ", tokens reported " + std::to_string(*a.inputTokens) + " in / " + std::to_string(*a.outputTokens) + " out";
            else line += ", tokens unknown";
            if (!a.tools.empty()) {
                line += ", tools";
                for (const auto& t : a.tools) line += " " + t;
            }
            d.audit.push_back(std::move(line));
        }
    }
    return d;
}

std::string ProposalDetail::text() const {
    std::string t;
    t += "Proposal from role " + role + (roleTitle.empty() ? "" : " (" + roleTitle + ")") + ".\n";
    t += "Source: " + source + ". Provider profile: " + providerProfile + "; model label: " + (model.empty() ? std::string("none recorded") : model) + ".\n";
    t += "Prepared against version " + baseRevision.str() + "; candidate version " + candidateRevision.str() + " on draft branch " +
         candidateBranch + ". Stored records verified by their hashes: " + (hashesVerified ? "yes" : "no") + ".\n";
    if (stale) t += "The song changed after this was prepared: it can no longer be approved as is.\n";
    t += std::string(kRationaleHeading) + ":\n";
    if (rationale && !rationale->summary.empty()) {
        t += rationale->summary + "\n";
        for (std::size_t i = 0; i < rationale->findings.size(); ++i) {
            const auto& f = rationale->findings[i];
            t += "- bar " + std::to_string(f.bar) + (f.track.empty() ? "" : " (" + f.track + ")") + ": " + f.message + "\n";
            if (i < summaryChecks.size() && !summaryChecks[i].supported)  // MG-2516
                t += "  (not supported by the changed notes: " + summaryChecks[i].reason + ")\n";
        }
        if (unsupportedFindings > 0)
            t += "Summary check: " + std::to_string(unsupportedFindings) + " of " + std::to_string(rationale->findings.size()) +
                 " finding(s) not supported by the changed notes (this compares the summary with the notes, it does not judge the music).\n";
        if (!summarySupported) t += "(The summary is not supported by the changed notes: no note changed in this result.)\n";
        t += "(" + std::string(kRationaleDisclaimer) + ")\n";
    } else {
        t += "No summary was recorded with this result.\n";
    }
    if (changedRegion)
        t += "Changed region: bars " + std::to_string(fromBar) + "-" + std::to_string(toBar) + " (ticks " + std::to_string(fromTick) + " to " +
             std::to_string(toTick) + "), tracks " + [&] {
                 std::string s;
                 for (std::size_t i = 0; i < tracks.size(); ++i) s += (i ? ", " : "") + tracks[i];
                 return s;
             }() + ".\n";
    else t += "Changed region: no notes changed.\n";
    t += std::to_string(changes.size()) + " note change(s):\n";
    for (const auto& c : changes) t += "- " + c.text + "\n";
    if (!footprint.empty()) {
        t += "Footprint:";
        for (const auto& f : footprint) t += " " + f;
        t += "\n";
    }
    if (metricsAvailable) {
        t += "Symbolic measures, base -> candidate (estimates, not a judgement of quality):\n";
        for (const auto& m : metrics) t += "- " + m.text() + "\n";
    } else {
        t += "Symbolic measures: not available for this result.\n";
    }
    if (audit.empty()) t += "No provider request is linked to this result.\n";
    else
        for (const auto& a : audit) t += a + "\n";
    return t;
}

}  // namespace mg::orch
