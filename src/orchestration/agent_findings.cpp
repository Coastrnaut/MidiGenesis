// Agent findings view (MG-472). See include/midigenesis/orchestration/agent_findings.h.
#include "midigenesis/orchestration/agent_findings.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

// One line of valid UTF-8 without control characters.
bool cleanLine(std::string_view s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            if (c < 0x20 || c == 0x7f) return false;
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

bool unit(double v) { return std::isfinite(v) && v >= 0.0 && v <= 1.0; }

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.4g", v);
    return buf;
}

Status validateFinding(const CriticFinding& f) {
    if (f.bar < 1 || f.bars < 1) return fail("orch.findings.record", "a finding needs a first bar and a bar count of at least 1");
    if (!unit(f.severity) || !unit(f.confidence)) return fail("orch.findings.record", "severity and confidence are between 0 and 1");
    if (!std::isfinite(f.value) || !std::isfinite(f.typical) || !std::isfinite(f.deviation))
        return fail("orch.findings.record", "measured values must be finite numbers");
    for (const std::string* s : {&f.text, &f.suggestion})
        if (s->size() > kMaxFindingTextBytes || !cleanLine(*s))
            return fail("orch.findings.record", "explanations and suggestions are one line of at most 500 bytes");
    for (const std::string* s : {&f.metric, &f.kind, &f.track, &f.id, &f.suggestedRole})
        if (s->size() > 128 || !cleanLine(*s)) return fail("orch.findings.record", "names are one line of at most 128 bytes");
    if (f.noteIds.size() > 32) return fail("orch.findings.record", "a finding cites at most 32 notes");
    return okStatus();
}

Json reportJson(const ws::TaskId& task, const std::string& role, const CriticReport& r) {
    Json j = Json::object();
    j["schema"] = Json(kCriticFindingsSchema);
    j["task"] = Json(task.str());
    j["role"] = Json(role);
    j["basis"] = Json(r.basis);
    Json ms = Json::array();
    for (const auto& m : r.metrics) ms.push(Json(m));
    j["metrics"] = ms;
    Json us = Json::array();
    for (const auto& u : r.unknowns) {
        Json o = Json::object();
        o["metric"] = Json(u.metric);
        o["reason"] = Json(u.reason);
        us.push(o);
    }
    j["unknowns"] = us;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["id"] = Json(f.id);
        o["metric"] = Json(f.metric);
        o["kind"] = Json(f.kind);
        o["bar"] = Json(f.bar);
        o["bars"] = Json(f.bars);
        o["track"] = Json(f.track);
        o["value"] = Json(f.value);
        o["typical"] = Json(f.typical);
        o["deviation"] = Json(f.deviation);
        o["severity"] = Json(f.severity);
        o["confidence"] = Json(f.confidence);
        Json ns = Json::array();
        for (StableId n : f.noteIds) ns.push(Json(static_cast<std::int64_t>(n)));
        o["noteIds"] = ns;
        o["locked"] = Json(f.locked);
        o["suggestedRole"] = Json(f.suggestedRole);
        o["text"] = Json(f.text);
        o["suggestion"] = Json(f.suggestion);
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

int sourceOrder(FindingSource s) {
    switch (s) {
        case FindingSource::Critic: return 0;
        case FindingSource::CritiqueRound: return 1;
        case FindingSource::Result: return 2;
    }
    return 3;
}

std::string shortHash(const std::string& h) { return h.substr(0, std::min<std::size_t>(12, h.size())); }

}  // namespace

std::string_view findingSourceName(FindingSource s) {
    switch (s) {
        case FindingSource::Critic: return "critic";
        case FindingSource::Result: return "result";
        case FindingSource::CritiqueRound: return "critique_round";
    }
    return "critic";
}

std::string_view severityLevelName(SeverityLevel l) {
    switch (l) {
        case SeverityLevel::High: return "high";
        case SeverityLevel::Medium: return "medium";
        case SeverityLevel::Low: return "low";
        case SeverityLevel::NotRecorded: return "not recorded";
    }
    return "not recorded";
}

SeverityLevel severityLevelOf(std::optional<double> s) {
    if (!s) return SeverityLevel::NotRecorded;
    if (*s >= kHighSeverity) return SeverityLevel::High;
    if (*s >= kMediumSeverity) return SeverityLevel::Medium;
    return SeverityLevel::Low;
}

Result<std::size_t> recordCriticFindings(ws::WorkspaceService& song, ws::IdGenerator& ids, const ws::TaskId& task, const CriticReport& report,
                                         ws::UtcTime at) {
    if (report.findings.size() > kMaxCriticFindings) return fail("orch.findings.record", "a critic report holds at most 64 findings");
    for (const auto& f : report.findings)
        if (auto s = validateFinding(f); !s.ok()) return s.error();
    if (report.basis.size() > 2000 || report.metrics.size() > 256 || report.unknowns.size() > 256)
        return fail("orch.findings.record", "the report's basis, metrics or unknowns are too large");
    if (report.findings.empty()) return std::size_t{0};
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; the findings are not saved");
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto row = w.task(task);
    if (!row.ok()) return row.error();
    if (!row.value()) return fail("orch.findings.task", "no durable task " + task.str());
    const std::string bytes = reportJson(task, row.value()->role, report).dump();
    const std::string hash = ws::contentHash(ws::BlobKind::Diagnostic, bytes);
    auto evs = w.eventsFor(task.str());
    if (!evs.ok()) return evs.error();
    for (const auto& e : evs.value()) {
        if (e.kind != kCriticFindingsEvent) continue;
        auto p = Json::parse(e.payload);
        if (p.ok() && p.value()["record"].asString() == hash) return std::size_t{0};
    }
    if (auto p = w.writeBlobs().put(ws::BlobKind::Diagnostic, bytes); !p.ok()) return p.error();
    Json payload = Json::object();
    payload["schema"] = Json(kCriticFindingsSchema);
    payload["record"] = Json(hash);
    payload["findings"] = Json(static_cast<std::int64_t>(report.findings.size()));
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kCriticFindingsEvent, task.str(), payload.dump(), at}); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return std::size_t{1};
}

std::string NavigationTarget::text() const {
    if (!located) return "not located in the song";  // MG-2672
    if (wholeSong) return (track.empty() ? std::string("all tracks") : track) + ", whole song";  // MG-2243
    std::string t = (track.empty() ? std::string("all tracks") : track) + ", bars " + std::to_string(fromBar) + "-" + std::to_string(toBar);
    if (!inSong) t += " (outside the song)";
    else if (!sections.empty()) {
        t += " (";
        for (std::size_t i = 0; i < sections.size(); ++i) t += (i ? ", " : "") + sections[i];
        t += ")";
    }
    if (!notes.empty()) {
        t += ", notes";
        for (StableId n : notes) t += " " + std::to_string(n);
    }
    if (!missingNotes.empty()) {
        t += ", no longer present:";
        for (StableId n : missingNotes) t += " " + std::to_string(n);
    }
    return t;
}

NavigationTarget resolveTarget(const Composition& score, const std::string& track, int bar, int bars, const std::vector<StableId>& notes) {
    NavigationTarget t;
    t.track = track;
    t.fromBar = std::max(1, bar);
    t.toBar = t.fromBar + std::max(1, bars) - 1;
    t.fromTick = score.timeMap.barToTick(t.fromBar - 1);
    t.toTick = score.timeMap.barToTick(t.toBar);
    int length = 0;
    for (const auto& s : score.sections) {
        const int from = s.startBar + 1, to = s.startBar + s.bars;
        length = std::max(length, to);
        if (s.bars > 0 && from <= t.toBar && to >= t.fromBar) t.sections.push_back(s.label);
    }
    std::set<StableId> present;
    Tick end = 0;
    for (const auto& tr : score.tracks)
        for (const auto& n : tr.notes) {
            present.insert(n.id);
            end = std::max(end, n.end());
        }
    if (end > 0) length = std::max(length, score.timeMap.tickToBar(end - 1).bar + 1);
    t.inSong = t.fromBar <= length;
    if (!t.inSong) t.sections.clear();
    for (StableId n : notes) (present.count(n) ? t.notes : t.missingNotes).push_back(n);
    t.wholeSong = length >= 1 && notes.empty() && t.fromBar == 1 && t.toBar >= length;  // MG-2243
    return t;
}

std::vector<std::string> metricCaveats(std::string_view metric) {
    const auto* spec = analysis::findMetricSpec(std::string(metric));
    if (!spec) return {kUnregisteredMetricCaveat};
    std::vector<std::string> c;
    c.push_back("What a higher value means: " + spec->direction);
    c.push_back(spec->kind == analysis::MetricKind::Descriptor ? "Kind: descriptor - a neutral measurement of a property."
                : spec->kind == analysis::MetricKind::Guard
                    ? "Kind: guard - a check against the plan or a harmonic convention; a low value warns of a likely problem, not a quality score."
                    : "Kind: conformance - high values follow a conventional stylistic preference, not a judgement of taste.");
    c.push_back("Advisory range of the normalized value: " + num(spec->targetLow) + " to " + num(spec->targetHigh) + " (genre-neutral, advisory only).");
    if (!spec->unknownWhen.empty()) c.push_back("Unknown when: " + spec->unknownWhen);
    c.push_back(kMeasurementBasis);
    return c;
}

std::string AgentFinding::where() const { return target.text(); }

std::string AgentFinding::sourceText() const {
    std::string place = target.located ? "bars " + std::to_string(target.fromBar) + "-" + std::to_string(target.toBar)
                                       : std::string("not located in the song");  // MG-2672
    if (target.located && !target.sections.empty()) {
        place += " (";
        for (std::size_t i = 0; i < target.sections.size(); ++i) place += (i ? ", " : "") + target.sections[i];
        place += ")";
    }
    if (metric.empty() || !value) return "Source: no measured value was recorded; " + place + ".";
    return "Source: " + metric + " measured " + num(*value) + (typical ? ", typical " + num(*typical) : std::string()) + ", " + place + ".";
}

std::string AgentFinding::supportText() const {
    std::string conf;
    if (confidence) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.3g", *confidence);
        conf = std::string("confidence ") + buf;
    }
    std::string notes;
    if (!noteIds.empty())
        notes = std::to_string(target.notes.size()) + " of " + std::to_string(noteIds.size()) + " cited notes present";
    if (conf.empty() && notes.empty()) return "support not recorded";
    if (conf.empty()) return "confidence not recorded; " + notes;
    return conf + "; " + (notes.empty() ? std::string("no notes cited") : notes);
}

std::string AgentFinding::text() const {
    std::string t = severity ? std::string(severityLevelName(level)) + " severity (" + num(*severity) + ")" : std::string("severity not recorded");
    t += ", support: " + supportText();  // MG-2243
    t += " - " + role + " (" + std::string(findingSourceName(source)) + ", task " + taskKey + ") - " + where() + ": " + explanation;
    if (value && typical) {
        t += " [" + metric + " measured " + num(*value) + " against a typical " + num(*typical);
        if (deviation) t += ", deviation " + num(*deviation);
        t += "]";
    }
    if (locked) t += " The material is locked.";
    if (!suggestion.empty()) t += " Suggestion (advisory): " + suggestion;
    return t;
}

std::string FindingsView::text() const {
    std::string t = "Findings of session " + session.str() + " on branch " + branch + ": " + std::to_string(findings.size()) + "\n";
    if (findings.empty()) t += "No findings were recorded for this session.\n";
    for (const auto& f : findings) t += "- " + f.text() + "\n";
    for (const auto& n : notes) t += "Note: " + n + "\n";
    return t;
}

Result<FindingsView> buildFindingsView(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session) {
    auto sv = sessions.load(session);
    if (!sv.ok()) return sv.error();
    const auto& v = sv.value();
    auto head = song.snapshot(v.record.branch.str());
    if (!head.ok()) return head.error();
    const Composition& score = head.value().envelope.score;
    FindingsView out;
    out.session = session;
    out.branch = head.value().branch.name;
    out.revision = head.value().revision.id.str();  // MG-2526
    out.token = head.value().token.str();
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto& r = *rd.value();
    for (const auto& task : v.tasks) {
        auto evs = r.eventsFor(task.record.id.str());
        if (!evs.ok()) return evs.error();
        auto base = [&](FindingSource src, const ws::EventRecord& e) {
            AgentFinding f;
            f.source = src;
            f.task = task.record.id;
            f.taskKey = task.key;
            f.role = task.record.role;
            f.at = e.createdAt;
            return f;
        };
        auto note = [&](const std::string& what, const Error& err) {
            out.notes.push_back("task " + task.key + ": " + what + " could not be read (" + err.code + ")");
        };
        for (const auto& e : evs.value()) {
            if (e.kind == kCriticFindingsEvent) {
                auto p = Json::parse(e.payload);
                if (!p.ok()) {
                    note("a critic findings event", p.error());
                    continue;
                }
                const std::string hash = p.value()["record"].asString();
                auto bytes = r.blobs().get(hash, ws::BlobKind::Diagnostic);
                if (!bytes.ok()) {
                    note("critic findings record " + shortHash(hash), bytes.error());
                    continue;
                }
                auto j = Json::parse(bytes.value());
                if (!j.ok() || j.value()["schema"].asString() != kCriticFindingsSchema || !j.value()["findings"].isArray()) {
                    note("critic findings record " + shortHash(hash), Error{"orch.findings.record", "malformed"});
                    continue;
                }
                for (const auto& x : j.value()["findings"].asArray()) {
                    AgentFinding f = base(FindingSource::Critic, e);
                    f.record = hash;
                    f.metric = x["metric"].asString();
                    f.kind = x["kind"].asString();
                    f.bar = static_cast<int>(x["bar"].asInt(1));
                    f.bars = static_cast<int>(x["bars"].asInt(1));
                    f.track = x["track"].asString();
                    if (x["value"].isNumber()) f.value = x["value"].asDouble();
                    if (x["typical"].isNumber()) f.typical = x["typical"].asDouble();
                    if (x["deviation"].isNumber()) f.deviation = x["deviation"].asDouble();
                    if (x["severity"].isNumber()) f.severity = x["severity"].asDouble();
                    if (x["confidence"].isNumber()) f.confidence = x["confidence"].asDouble();
                    for (const auto& n : x["noteIds"].asArray()) f.noteIds.push_back(static_cast<StableId>(n.asInt()));
                    f.locked = x["locked"].isBool() && x["locked"].asBool();
                    f.explanation = x["text"].asString();
                    f.suggestion = x["suggestion"].asString();
                    out.findings.push_back(std::move(f));
                }
            } else if (e.kind == kCandidateRationaleEvent) {
                auto p = Json::parse(e.payload);
                if (!p.ok()) {
                    note("a rationale event", p.error());
                    continue;
                }
                const std::string hash = p.value()["record"].asString();
                auto bytes = r.blobs().get(hash, ws::BlobKind::Candidate);
                if (!bytes.ok()) {
                    note("rationale record " + shortHash(hash), bytes.error());
                    continue;
                }
                auto j = Json::parse(bytes.value(), Json::ownTextLimits(ws::kMaxBlobBytes));
                if (!j.ok() || j.value()["schema"].asString() != kCandidateRationaleSchema || !j.value()["findings"].isArray()) {
                    note("rationale record " + shortHash(hash), Error{"orch.rationale.record", "malformed"});
                    continue;
                }
                for (const auto& x : j.value()["findings"].asArray()) {
                    AgentFinding f = base(FindingSource::Result, e);
                    f.record = hash;
                    f.kind = "stated";
                    f.candidate = j.value()["candidate"].asString();
                    f.track = x["track"].asString();
                    f.bar = static_cast<int>(x["bar"].asInt(1));
                    f.bars = 1;
                    f.explanation = x["message"].asString();
                    out.findings.push_back(std::move(f));
                }
            } else if (e.kind == kCritiqueRoundEvent) {
                auto p = Json::parse(e.payload);
                if (!p.ok()) {
                    note("a critique round record", p.error());
                    continue;
                }
                auto round = critiqueRoundFromJson(p.value());
                if (!round.ok()) {
                    note("a critique round record", round.error());
                    continue;
                }
                const auto& c = round.value().citation;
                AgentFinding f = base(FindingSource::CritiqueRound, e);
                f.record = e.id.str();
                f.metric = c.metric;
                f.kind = c.kind;
                f.track = c.track;
                f.bar = c.bar;
                f.bars = c.bars;
                f.located = c.located;
                f.value = c.value;
                f.typical = c.typical;
                f.deviation = c.deviation;
                f.explanation = "Critique round " + std::to_string(round.value().round) + " of loop " + round.value().loop + " targeted " + c.metric +
                                " (" + c.kind + " slice); the round was " + (round.value().kept ? "kept" : "rolled back") +
                                (round.value().reason.empty() ? std::string() : ": " + round.value().reason) + "." +
                                (c.located ? std::string() : " (not located in the song)");
                out.findings.push_back(std::move(f));
            }
        }
    }
    for (auto& f : out.findings) {
        f.level = severityLevelOf(f.severity);
        f.caveats = f.metric.empty() ? std::vector<std::string>{kStatedFindingCaveat} : metricCaveats(f.metric);
        if (f.located) {
            f.target = resolveTarget(score, f.track, f.bar, f.bars, f.noteIds);
        } else {  // MG-2672: nothing to resolve
            f.target = NavigationTarget{};
            f.target.track = f.track;
            f.target.inSong = false;
            f.target.located = false;
        }
        f.target.revision = out.revision;
    }
    std::stable_sort(out.findings.begin(), out.findings.end(), [](const AgentFinding& a, const AgentFinding& b) {
        if (a.severity.has_value() != b.severity.has_value()) return a.severity.has_value();
        if (a.severity && b.severity && *a.severity != *b.severity) return *a.severity > *b.severity;
        if (a.bar != b.bar) return a.bar < b.bar;
        if (a.track != b.track) return a.track < b.track;
        return sourceOrder(a.source) < sourceOrder(b.source);
    });
    return out;
}

Result<NavigationTarget> resolveFindingAt(ws::WorkspaceService& song, std::string_view revision, const AgentFinding& finding) {
    auto snap = song.snapshotAt(revision);
    if (!snap.ok()) return snap.error();
    NavigationTarget t = resolveTarget(snap.value().envelope.score, finding.track, finding.bar, finding.bars, finding.noteIds);
    t.revision = snap.value().revision.id.str();
    return t;
}

Result<bool> findingsViewStale(ws::WorkspaceService& song, const FindingsView& view) {
    auto head = song.snapshot(view.branch);
    if (!head.ok()) return head.error();
    return head.value().token.str() != view.token;
}

// ---- MG-2990: recorded anchor and fix status ----

namespace {
// How the texts name a version: the last eight characters of its id. The first ones hold the time and are the same for weeks.
std::string revisionMark(const std::string& id) { return id.size() > 8 ? id.substr(id.size() - 8) : id; }
}  // namespace

std::string anchorText(const AgentFinding& f) {
    const NavigationTarget& t = f.target;
    const std::string track = f.track.empty() ? std::string("all tracks") : f.track;
    std::string out;
    if (t.wholeSong) out = track + ", whole song";
    else {
        const int from = std::max(1, f.bar), to = from + std::max(1, f.bars) - 1;
        out = track + (from == to ? ", bar " + std::to_string(from) : ", bars " + std::to_string(from) + "-" + std::to_string(to));
    }
    return out + " (recorded at revision " + revisionMark(t.revision) + ")";
}

std::string_view fixKindName(FixKind k) {
    switch (k) {
        case FixKind::Present: return "present";
        case FixKind::PartlyRemoved: return "partly_removed";
        case FixKind::Removed: return "removed";
        case FixKind::CannotTell: break;
    }
    return "cannot_tell";
}

std::string FixStatus::text() const {
    std::string out = anchor + ": ";
    if (kind == FixKind::Present) return out + "fact present";
    if (kind == FixKind::CannotTell) return out + "cannot tell: " + reason;
    out += kind == FixKind::Removed ? "fact removed " : "fact partly removed ";
    for (std::size_t i = 0; i < removals.size(); ++i) {
        const Removal& r = removals[i];
        std::string ids;
        for (StableId n : r.notes) ids += (ids.empty() ? "" : ", ") + std::to_string(n);
        out += (i ? "; " : "") + std::string(r.beyondCap ? "by or before revision " : "at revision ") + revisionMark(r.revision) + ": cited note" +
               (r.notes.size() == 1 ? " " : "s ") + ids + " no longer present";
    }
    if (kind == FixKind::PartlyRemoved) out += " (" + std::to_string(present) + " of " + std::to_string(cited) + " still present)";
    return out;
}

namespace {
constexpr std::size_t kFixWalkCap = 500;

bool hasNote(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) return true;
    return false;
}
}  // namespace

Result<std::vector<FixStatus>> findingFixStatus(ws::WorkspaceService& song, const FindingsView& view) {
    std::vector<FixStatus> out;
    auto head = song.history(view.branch, 1);
    if (!head.ok()) return head.error();
    if (head.value().empty()) return Error{"orch.findings.branch", "the branch has no version"};
    const std::string headId = head.value().front().record.id.str();
    // The first-parent line from the head back to the recorded revision (newest first), at most the cap.
    std::vector<std::string> line;
    bool onLine = false, capped = false;
    bool recordedReadable = !view.revision.empty() && song.snapshotAt(view.revision).ok();
    if (recordedReadable) {
        auto walk = song.historyFrom(view.branch, headId, kFixWalkCap);
        if (!walk.ok()) return walk.error();
        for (const auto& r : walk.value()) {
            if (r.record.id.str() == view.revision) {
                onLine = true;
                break;
            }
            line.push_back(r.record.id.str());
        }
        capped = !onLine && walk.value().size() == kFixWalkCap;
    }
    std::optional<Composition> headSong;
    {
        auto snap = song.snapshotAt(headId);
        if (!snap.ok()) return snap.error();
        headSong = snap.value().envelope.score;
    }
    std::map<std::string, Composition> songs;  // revision -> score, read once each
    auto songAt = [&](const std::string& rev) -> Result<const Composition*> {
        auto it = songs.find(rev);
        if (it == songs.end()) {
            auto snap = song.snapshotAt(rev);
            if (!snap.ok()) return snap.error();
            it = songs.emplace(rev, snap.value().envelope.score).first;
        }
        return &it->second;
    };
    for (const AgentFinding& f : view.findings) {
        FixStatus st;
        st.anchor = anchorText(f);
        if (f.noteIds.empty()) {
            st.reason = "no cited notes";
        } else if (!recordedReadable) {
            st.reason = "recorded revision not available";
        } else if (!onLine && !capped) {
            st.reason = "recorded revision not on this branch";
        } else {
            auto rec = songAt(view.revision);
            if (!rec.ok()) return rec.error();
            std::vector<StableId> cited;
            for (StableId n : f.noteIds)
                if (hasNote(*rec.value(), n)) cited.push_back(n);
            if (cited.empty()) {
                st.reason = "no cited note was present at the recorded revision";
            } else {
                st.cited = cited.size();
                std::vector<StableId> gone;
                for (StableId n : cited)
                    if (hasNote(*headSong, n)) ++st.present;
                    else gone.push_back(n);
                if (gone.empty()) {
                    st.kind = FixKind::Present;
                } else {
                    st.kind = st.present == 0 ? FixKind::Removed : FixKind::PartlyRemoved;
                    st.removedNotes = gone;
                    // For each note, back from the head to the newest version that still holds it: the version after that
                    // one removed it. `line` is newest first.
                    std::map<std::size_t, FixStatus::Removal> byVersion;  // index in `line` (line.size(): beyond the cap)
                    for (StableId n : gone) {
                        std::size_t at = 0;
                        bool held = false;
                        for (std::size_t i = 1; i < line.size() && !held; ++i) {
                            auto c = songAt(line[i]);
                            if (!c.ok()) return c.error();
                            held = hasNote(*c.value(), n);
                            if (!held) at = i;
                        }
                        const bool beyond = capped && !held;
                        FixStatus::Removal& r = byVersion[beyond ? line.size() : at];
                        r.revision = beyond ? headId : line[at];
                        r.beyondCap = beyond;
                        r.notes.push_back(n);
                    }
                    for (auto it = byVersion.rbegin(); it != byVersion.rend(); ++it) st.removals.push_back(std::move(it->second));
                    st.removedAt = st.removals.front().revision;
                    st.beyondCap = st.removals.front().beyondCap;
                }
            }
        }
        out.push_back(std::move(st));
    }
    return out;
}

}  // namespace mg::orch
