// Durable critique-revision loop (MG-374). Contract: specs/374-mg-374-critique-revision-loop/contracts/durable-critique.md.
#include "midigenesis/orchestration/durable_critique.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/candidate_note_diff.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::orch {

namespace {

bool validLoopId(const std::string& s) {
    if (s.empty() || s.size() > 48) return false;
    auto lowerOrDigit = [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); };
    if (!lowerOrDigit(s[0])) return false;
    return std::all_of(s.begin(), s.end(), [&](char c) { return lowerOrDigit(c) || c == '_' || c == '-'; });
}

std::string stopName(IterationStop s) { return iterationStopName(s); }

Json citationToJson(const CritiqueCitation& c) {
    Json j = Json::object();
    j["tool"] = c.tool;
    j["metric"] = c.metric;
    j["kind"] = c.kind;
    j["track"] = c.track;
    if (c.located) {
        j["bar"] = c.bar;
        j["bars"] = c.bars;
    } else {
        j["located"] = false;  // MG-2672: no bar for a round whose target was not found
    }
    j["value"] = c.value;
    j["typical"] = c.typical;
    j["deviation"] = c.deviation;
    return j;
}

CritiqueCitation citationFromJson(const Json& j) {
    CritiqueCitation c;
    c.tool = j["tool"].asString();
    c.metric = j["metric"].asString();
    c.kind = j["kind"].asString();
    c.track = j["track"].asString();
    c.located = j["located"].asBool(true);  // MG-2672: absent in older records = located
    if (c.located) {
        c.bar = static_cast<int>(j["bar"].asInt(1));
        c.bars = static_cast<int>(j["bars"].asInt(1));
    }
    c.value = j["value"].asDouble();
    c.typical = j["typical"].asDouble();
    c.deviation = j["deviation"].asDouble();
    return c;
}

Json optionalString(const std::optional<std::string>& s) { return s ? Json(*s) : Json(); }
std::optional<std::string> optionalFrom(const Json& j) {
    if (j.isString()) return j.asString();
    return std::nullopt;
}

Result<CritiqueLoopState> readState(ws::WorkspaceService& service, const ws::TaskId& task, const std::string& loop) {
    using R = Result<CritiqueLoopState>;
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto events = rd.value()->eventsFor(task.str());
    if (!events.ok()) return events.error();
    CritiqueLoopState st;
    for (const auto& e : events.value()) {
        if (e.kind != kCritiqueRoundEvent && e.kind != kCritiqueStoppedEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok()) return R::fail("orch.critique.record", "a critique record is not valid JSON");
        if (j.value()["loop"].asString() != loop) continue;
        if (e.kind == kCritiqueRoundEvent) {
            auto r = critiqueRoundFromJson(j.value());
            if (!r.ok()) return r.error();
            st.rounds.push_back(std::move(r).take());
        } else {
            auto s = critiqueStopFromJson(j.value());
            if (!s.ok()) return s.error();
            st.stop = std::move(s).take();
        }
    }
    std::sort(st.rounds.begin(), st.rounds.end(), [](const auto& a, const auto& b) { return a.round < b.round; });
    for (std::size_t i = 0; i < st.rounds.size(); ++i)
        if (st.rounds[i].round != static_cast<int>(i) + 1) return R::fail("orch.critique.record", "critique rounds are not numbered 1..n");
    return st;
}

Status appendRecord(ws::WorkspaceService& service, const ws::TaskId& task, const char* kind, const Json& payload,
                    const std::optional<std::string>& patchBytes, std::string* patchHash) {
    auto evt = ws::processIdGenerator().next<ws::IdKind::Event>();
    if (!evt.ok()) return evt.error();
    auto tx = service.store().write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    Json p = payload;
    if (patchBytes) {
        auto put = w.writeBlobs().put(ws::BlobKind::Patch, *patchBytes);
        if (!put.ok()) return put.error();
        *patchHash = put.value().ref.hash;
        p["patch_hash"] = *patchHash;
    }
    if (auto s = w.appendEvent(ws::EventRecord{evt.value(), kind, task.str(), p.dump(), ws::utcNow()}); !s.ok()) return s;
    return w.commit();
}

const CriticFinding* findFinding(const CriticReport& report, const std::string& id) {
    for (const auto& f : report.findings)
        if (f.id == id) return &f;
    return nullptr;
}

CritiqueCitation citationOf(const CriticFinding& f) {
    return CritiqueCitation{"critic", f.metric, f.kind, f.track, f.bar, f.bars, f.value, f.typical, f.deviation};
}

// MG-2301: the notes of an exception's bars (MG-5404: an early first note counts in the bar it opens), per track id, in a canonical order.
std::vector<std::pair<StableId, std::vector<Note>>> notesInBars(const Composition& c, const CritiqueException& e) {
    const Tick from = c.timeMap.barToTick(e.bar - 1), to = c.timeMap.barToTick(e.bar - 1 + e.bars);
    const OwnedBars bars = ownedBars(c, from, to);
    std::vector<std::pair<StableId, std::vector<Note>>> out;
    for (const auto& t : c.tracks) {
        std::vector<Note> in;
        for (const auto& n : t.notes)
            if (bars.contains(n)) in.push_back(n);
        std::sort(in.begin(), in.end(), [](const Note& a, const Note& b) { return a.id < b.id; });
        if (!in.empty()) out.emplace_back(t.id, std::move(in));
    }
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    return out;
}

// The first exception whose bars differ between `base` and `after`, or nullptr.
const CritiqueException* changedException(const Composition& base, const Composition& after, const std::vector<CritiqueException>& ex) {
    for (const auto& e : ex)
        if (notesInBars(base, e) != notesInBars(after, e)) return &e;
    return nullptr;
}

std::optional<std::string> validateExceptions(const std::vector<CritiqueException>& ex, int totalBars) {
    if (ex.size() > kMaxCritiqueExceptions) return "at most 16 intentional exceptions";
    for (const auto& e : ex) {
        if (e.bar < 1 || e.bars < 1) return "an intentional exception needs a first bar >= 1 and at least 1 bar";
        if (e.bar - 1 + e.bars > totalBars) return "intentional exception bars " + std::to_string(e.bar) + "-" + std::to_string(e.bar + e.bars - 1) +
                                                   " lie past the song's " + std::to_string(totalBars) + " bars";
        if (e.reason.empty() || e.reason.size() > 200) return "an intentional exception needs a reason of 1..200 bytes";
    }
    return std::nullopt;
}

// MG-4274: a round writes bars again with the engine of the plan; what the edit says about them replaces what `list` said. The
// plan may rename a repeated section, so the section's name comes from the song.
void takeEngineSwaps(std::vector<gen::EngineSwap>* list, const mgl::Transaction& tx, const mgl::TxReceipt& receipt, const Composition& score) {
    if (!list) return;
    std::vector<gen::EngineSwap> fresh = receipt.engineSwaps;
    for (gen::EngineSwap& s : fresh)
        for (const Section& sec : score.sections)
            if (s.fromBar > sec.startBar && s.fromBar <= sec.startBar + sec.bars) s.section = sec.label;
    for (const mgl::TxOp& op : tx.ops)  // the revision specialist always names bars, never a section
        if (op.kind == mgl::TxOpKind::RegeneratePhrase && op.from && op.to) gen::writeOverEngineSwaps(*list, op.track, *op.from, *op.to, fresh);
}

// MG-2725: the round's note changes (MG-498) between the version before it and the version it evaluated.
RoundNoteDiff roundNoteDiff(const Composition& before, const Composition& after) {
    RoundNoteDiff d;
    auto nd = diffNotes(before, after);
    if (!nd.ok()) return d;
    d.added = static_cast<int>(nd.value().added);
    d.removed = static_cast<int>(nd.value().removed);
    d.modified = static_cast<int>(nd.value().changed);
    for (const auto& c : nd.value().changes) {
        if (d.changes.size() >= kRoundNoteChangesMax) {
            d.cut = true;
            break;
        }
        RoundNoteChange rc;
        rc.kind = c.kind == roll::ChangeKind::Added ? "added" : c.kind == roll::ChangeKind::Removed ? "removed" : "modified";
        rc.track = c.track.substr(0, 64);
        rc.bar = c.bar;
        rc.beat = c.beat;
        for (auto f : c.fields) rc.fields.emplace_back(noteFieldName(f));
        auto side = [](const roll::NoteItem& n) { return RoundNoteChange::Side{n.start, n.duration, n.velocity, n.pitch}; };
        if (c.before) rc.before = side(*c.before);
        if (c.after) rc.after = side(*c.after);
        d.changes.push_back(std::move(rc));
    }
    return d;
}

std::string midiHash(const Composition& c) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    return sha256Hex(std::string(bytes.begin(), bytes.end()));
}

}  // namespace

// SHA-256 of the exported MIDI before and after; a failed export is recorded as orch.critique.render.
RoundRenderedChange roundRenderedChange(const Composition& before, const Composition& after, const MidiFingerprint& fingerprint) {
    RoundRenderedChange r;
    try {
        r.beforeHash = fingerprint ? fingerprint(before) : midiHash(before);
        r.afterHash = fingerprint ? fingerprint(after) : midiHash(after);
        r.changed = r.beforeHash != r.afterHash;
    } catch (...) {
        r = RoundRenderedChange{};
        r.error = "orch.critique.render";
    }
    return r;
}

namespace {

Json sideJson(const RoundNoteChange::Side& s) {
    Json j = Json::object();
    j["pitch"] = s.pitch;
    j["start"] = static_cast<std::int64_t>(s.start);
    j["duration"] = static_cast<std::int64_t>(s.duration);
    j["velocity"] = s.velocity;
    return j;
}
std::optional<RoundNoteChange::Side> sideFrom(const Json& j) {
    if (!j.isObject()) return std::nullopt;
    return RoundNoteChange::Side{j["start"].asInt(), j["duration"].asInt(), static_cast<int>(j["velocity"].asInt()), static_cast<int>(j["pitch"].asInt())};
}

}  // namespace

Json critiqueRoundToJson(const CritiqueRoundRecord& r) {
    Json j = Json::object();
    j["schema"] = kCritiqueRoundSchema;
    j["loop"] = r.loop;
    j["round"] = r.round;
    j["seed"] = static_cast<std::int64_t>(r.seed);
    j["base_token"] = r.baseToken;
    j["kept"] = r.kept;
    j["reason"] = r.reason;
    j["finding_id"] = r.findingId;
    j["citation"] = citationToJson(r.citation);
    j["load_before"] = r.loadBefore;
    j["load_after"] = r.loadAfter;
    j["findings_before"] = static_cast<std::int64_t>(r.findingsBefore);
    j["findings_after"] = static_cast<std::int64_t>(r.findingsAfter);
    j["deviation_before"] = r.deviationBefore;
    j["deviation_after"] = r.deviationAfter;
    Json od = Json::object();
    for (const auto& [k, v] : r.objectiveDelta) od[k] = v;
    j["objective_delta"] = od;
    j["notes_added"] = r.notesAdded;
    j["notes_removed"] = r.notesRemoved;
    j["notes_modified"] = r.notesModified;
    j["patch_hash"] = r.patchHash;
    j["revision_after"] = r.revisionAfter;
    j["candidate_branch"] = optionalString(r.candidateBranch);
    j["candidate_revision"] = optionalString(r.candidateRevision);
    j["candidate_hash"] = optionalString(r.candidateHash);
    if (r.reclassifiedTotal > 0) {  // MG-2707: absent when no bar was reclassified (records stay byte-identical)
        Json list = Json::array();
        for (const auto& b : r.reclassified) {
            Json e = Json::object();
            e["metric"] = b.metric;
            e["bar"] = b.bar;
            e["value"] = b.value;
            e["reference_before"] = b.referenceBefore;
            e["reference_after"] = b.referenceAfter;
            e["flagged_before"] = b.flaggedBefore;
            e["flagged_after"] = b.flaggedAfter;
            e["explanation"] = b.explanation;
            list.push(e);
        }
        j["reclassified"] = list;
        j["reclassified_total"] = static_cast<std::int64_t>(r.reclassifiedTotal);
    }
    if (!r.exceptions.empty()) {  // MG-2301: only when there are any, so older records stay byte-identical
        Json ex = Json::array();
        for (const auto& e : r.exceptions) {
            Json o = Json::object();
            o["bar"] = e.bar;
            o["bars"] = e.bars;
            o["reason"] = e.reason;
            ex.push(o);
        }
        j["exceptions"] = ex;
    }
    // MG-2725: only when present, so MG-374-era records stay byte-identical.
    if (r.revisionCount) j["revision_count"] = *r.revisionCount;
    if (r.noteDiff) {
        Json nd = Json::object();
        nd["added"] = r.noteDiff->added;
        nd["removed"] = r.noteDiff->removed;
        nd["modified"] = r.noteDiff->modified;
        nd["cut"] = r.noteDiff->cut;
        Json ch = Json::array();
        for (const auto& c : r.noteDiff->changes) {
            Json o = Json::object();
            o["kind"] = c.kind;
            o["track"] = c.track;
            o["bar"] = c.bar;
            o["beat"] = c.beat;
            if (c.kind == "modified") {
                Json f = Json::array();
                for (const auto& x : c.fields) f.push(x);
                o["fields"] = f;
            }
            if (c.before) o["before"] = sideJson(*c.before);
            if (c.after) o["after"] = sideJson(*c.after);
            ch.push(o);
        }
        nd["changes"] = ch;
        j["note_diff"] = nd;
    }
    if (r.renderedChange) {
        Json rc = Json::object();
        rc["before_sha256"] = r.renderedChange->beforeHash;
        rc["after_sha256"] = r.renderedChange->afterHash;
        rc["changed"] = r.renderedChange->changed;
        rc["error"] = r.renderedChange->error;
        j["rendered_change"] = rc;
    }
    j["basis"] = kMeasurementBasis;
    j["aesthetic_judgement"] = false;
    return j;
}

Result<CritiqueRoundRecord> critiqueRoundFromJson(const Json& j) {
    if (!j.isObject() || j["schema"].asString() != kCritiqueRoundSchema || j["aesthetic_judgement"].asBool(true))
        return Result<CritiqueRoundRecord>::fail("orch.critique.record", "not an mg.critique.round/1 record");
    CritiqueRoundRecord r;
    r.loop = j["loop"].asString();
    r.round = static_cast<int>(j["round"].asInt());
    r.seed = static_cast<std::uint64_t>(j["seed"].asInt());
    r.baseToken = j["base_token"].asString();
    r.kept = j["kept"].asBool();
    r.reason = j["reason"].asString();
    r.findingId = j["finding_id"].asString();
    r.citation = citationFromJson(j["citation"]);
    r.loadBefore = j["load_before"].asDouble();
    r.loadAfter = j["load_after"].asDouble();
    r.findingsBefore = static_cast<std::size_t>(j["findings_before"].asInt());
    r.findingsAfter = static_cast<std::size_t>(j["findings_after"].asInt());
    r.deviationBefore = j["deviation_before"].asDouble();
    r.deviationAfter = j["deviation_after"].asDouble();
    if (j["objective_delta"].isObject())
        for (const auto& [k, v] : j["objective_delta"].asObject()) r.objectiveDelta[k] = v.asDouble();
    r.notesAdded = static_cast<int>(j["notes_added"].asInt());
    r.notesRemoved = static_cast<int>(j["notes_removed"].asInt());
    r.notesModified = static_cast<int>(j["notes_modified"].asInt());
    r.patchHash = j["patch_hash"].asString();
    r.revisionAfter = j["revision_after"].asString();
    r.candidateBranch = optionalFrom(j["candidate_branch"]);
    r.candidateRevision = optionalFrom(j["candidate_revision"]);
    r.candidateHash = optionalFrom(j["candidate_hash"]);
    if (j["reclassified"].isArray())  // MG-2707; older records have no list
        for (const auto& e : j["reclassified"].asArray())
            r.reclassified.push_back({e["metric"].asString(), static_cast<int>(e["bar"].asInt()), e["value"].asDouble(), e["reference_before"].asDouble(),
                                      e["reference_after"].asDouble(), e["flagged_before"].asBool(), e["flagged_after"].asBool(),
                                      e["explanation"].asString()});
    r.reclassifiedTotal = static_cast<std::size_t>(j["reclassified_total"].asInt(0));
    if (j["exceptions"].isArray())
        for (const auto& e : j["exceptions"].asArray())
            r.exceptions.push_back(CritiqueException{static_cast<int>(e["bar"].asInt()), static_cast<int>(e["bars"].asInt()), e["reason"].asString()});
    if (j["revision_count"].isInt()) r.revisionCount = static_cast<int>(j["revision_count"].asInt());
    if (j["note_diff"].isObject()) {
        const Json& nd = j["note_diff"];
        RoundNoteDiff d;
        d.added = static_cast<int>(nd["added"].asInt());
        d.removed = static_cast<int>(nd["removed"].asInt());
        d.modified = static_cast<int>(nd["modified"].asInt());
        d.cut = nd["cut"].asBool();
        if (nd["changes"].isArray())
            for (const auto& o : nd["changes"].asArray()) {
                RoundNoteChange c;
                c.kind = o["kind"].asString();
                c.track = o["track"].asString();
                c.bar = static_cast<int>(o["bar"].asInt());
                c.beat = static_cast<int>(o["beat"].asInt());
                if (o["fields"].isArray())
                    for (const auto& f : o["fields"].asArray()) c.fields.push_back(f.asString());
                c.before = sideFrom(o["before"]);
                c.after = sideFrom(o["after"]);
                d.changes.push_back(std::move(c));
            }
        r.noteDiff = std::move(d);
    }
    if (j["rendered_change"].isObject()) {
        const Json& rc = j["rendered_change"];
        r.renderedChange = RoundRenderedChange{rc["before_sha256"].asString(), rc["after_sha256"].asString(), rc["changed"].asBool(), rc["error"].asString()};
    }
    return r;
}

Json critiqueStopToJson(const CritiqueStopRecord& s) {
    Json j = Json::object();
    j["schema"] = kCritiqueStoppedSchema;
    j["loop"] = s.loop;
    j["stop"] = s.stop;
    j["detail"] = s.detail;
    j["rounds"] = s.rounds;
    j["kept"] = s.kept;
    j["final_load"] = s.finalLoad;
    j["final_findings"] = static_cast<std::int64_t>(s.finalFindings);
    j["base_token"] = s.baseToken;
    j["basis"] = kMeasurementBasis;
    j["aesthetic_judgement"] = false;
    return j;
}

Result<CritiqueStopRecord> critiqueStopFromJson(const Json& j) {
    if (!j.isObject() || j["schema"].asString() != kCritiqueStoppedSchema || j["aesthetic_judgement"].asBool(true))
        return Result<CritiqueStopRecord>::fail("orch.critique.record", "not an mg.critique.stopped/1 record");
    CritiqueStopRecord s;
    s.loop = j["loop"].asString();
    s.stop = j["stop"].asString();
    s.detail = j["detail"].asString();
    s.rounds = static_cast<int>(j["rounds"].asInt());
    s.kept = static_cast<int>(j["kept"].asInt());
    s.finalLoad = j["final_load"].asDouble();
    s.finalFindings = static_cast<std::size_t>(j["final_findings"].asInt());
    s.baseToken = j["base_token"].asString();
    return s;
}

DurableCritiqueLoop::DurableCritiqueLoop(ws::WorkspaceService& service) : service_(&service) {}

Result<CritiqueLoopState> DurableCritiqueLoop::state(const ws::TaskId& task, const std::string& loop) { return readState(*service_, task, loop); }

Result<CritiqueLoopState> DurableCritiqueLoop::run(const CritiqueLoopConfig& config, int maxNewRounds, const std::atomic<bool>* cancel) {
    using R = Result<CritiqueLoopState>;
    if (!validLoopId(config.loop)) return R::fail("orch.critique.loop", "loop id must be [a-z0-9][a-z0-9_-]{0,47}");
    if (auto bad = validateIterationOptions(config.options)) return R::fail("orch.critique.options", *bad);
    if (config.options.provider) return R::fail("orch.critique.options", "the durable loop runs offline; provider commentary is not part of it");
    if (service_->store().readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (auto bad = validateExceptions(config.exceptions, config.base.envelope.score.totalBars())) return R::fail("orch.critique.options", *bad);
    auto st = readState(*service_, config.task, config.loop);
    if (!st.ok()) return st.error();
    if (!st.value().rounds.empty() && st.value().rounds.front().exceptions != config.exceptions)
        return R::fail("orch.critique.options", "loop " + config.loop + " was recorded with other intentional exceptions");
    const std::string baseToken = config.base.token.str();
    for (const auto& r : st.value().rounds)
        if (r.baseToken != baseToken) return R::fail("orch.critique.base", "loop " + config.loop + " was recorded on another base version");
    if (st.value().stop) {
        if (st.value().stop->baseToken != baseToken) return R::fail("orch.critique.base", "loop " + config.loop + " was recorded on another base version");
        return st;
    }
    auto head = service_->snapshot(config.base.branch.name);
    if (!head.ok()) return head.error();
    if (head.value().token.str() != baseToken)
        return R::fail("orch.critique.stale", "the base branch moved since the loop started; start a new loop on the current version");

    const std::vector<IntentConstraint> constraints = config.base.envelope.constraints;
    mgl::Project current;
    current.plan = config.plan ? *config.plan : (config.base.envelope.plan ? *config.base.envelope.plan : mgl::Document{});
    current.score = config.base.envelope.score;
    // Event-sourced rebuild: replay the kept transactions on the base.
    int stagnant = 0;
    for (const auto& r : st.value().rounds) {
        if (!r.kept) {
            ++stagnant;
            continue;
        }
        stagnant = 0;
        auto rd = service_->store().read();
        if (!rd.ok()) return rd.error();
        auto bytes = rd.value()->blobs().get(r.patchHash, ws::BlobKind::Patch);
        if (!bytes.ok()) return bytes.error();
        auto loaded = mgl::loadRecordedTransactionJson(bytes.value());
        if (!loaded.ok()) return R::fail("orch.critique.replay", "round " + std::to_string(r.round) + " patch does not load");
        auto tx = *loaded.transaction;
        tx.baseRevision = mgl::revisionOf(current);
        const auto receipt = mgl::applyTransaction(current, tx);
        if (!receipt.ok || mgl::revisionOf(current) != r.revisionAfter)
            return R::fail("orch.critique.replay", "round " + std::to_string(r.round) + " does not reproduce its recorded version");
        takeEngineSwaps(config.engineSwaps, tx, receipt, current.score);
    }

    auto measureNow = [&](const mgl::Project& p) {
        CriticInput in;
        in.score = p.score;
        in.constraints = constraints;
        return critique(in, config.options.critic);
    };
    auto writeStop = [&](const std::string& stop, const std::string& detail, int rounds, int kept) -> Status {
        const CriticReport rep = measureNow(current);
        CritiqueStopRecord s{config.loop, stop, detail, rounds, kept, findingLoad(rep), rep.findings.size(), baseToken};
        return appendRecord(*service_, config.task, kCritiqueStoppedEvent, critiqueStopToJson(s), std::nullopt, nullptr);
    };
    int round = static_cast<int>(st.value().rounds.size());
    int kept = static_cast<int>(std::count_if(st.value().rounds.begin(), st.value().rounds.end(), [](const auto& r) { return r.kept; }));
    for (int n = 0; n < maxNewRounds; ++n) {
        const int r = round + 1;
        if (r > config.options.maxRounds) {
            if (auto s = writeStop(stopName(IterationStop::MaxRounds), std::to_string(config.options.maxRounds) + " round(s) run", round, kept); !s.ok())
                return s.error();
            break;
        }
        if (config.cancelRequested && config.cancelRequested()) {  // MG-3028
            if (auto s = writeStop(stopName(IterationStop::Cancelled), "cancelled before round " + std::to_string(r), round, kept); !s.ok()) return s.error();
            break;
        }
        IterationOptions step = config.options;
        step.maxRounds = 1;
        step.patience = 1;
        step.seed = config.options.seed + static_cast<std::uint64_t>(r);
        const Snapshot snap = buildSnapshot(current, constraints, config.base.revision.sequence, 0);
        const IterationResult res = iterateCritique(snap, step, cancel);
        if (!res.ok()) return R::fail("orch.critique.options", res.error);
        if (res.rounds.empty()) {
            if (auto s = writeStop(stopName(res.stop), res.stopDetail, round, kept); !s.ok()) return s.error();
            break;
        }
        const IterationRound& ir = res.rounds.front();
        CritiqueRoundRecord rec;
        rec.loop = config.loop;
        rec.round = r;
        rec.seed = step.seed;
        rec.baseToken = baseToken;
        rec.kept = ir.accepted;
        rec.reason = ir.reason;
        rec.findingId = ir.findingId;
        const CriticReport before = measureNow(current);
        rec.citation = roundCitation(before, ir.findingId, ir.metric, ir.track);
        rec.loadBefore = ir.before.load;
        rec.loadAfter = ir.after.load;
        rec.findingsBefore = ir.before.findings;
        rec.findingsAfter = ir.after.findings;
        rec.deviationBefore = ir.deviationBefore;
        rec.deviationAfter = ir.deviationAfter;
        for (const auto& [k, v] : ir.objectiveAfter) {
            auto it = ir.objectiveBefore.find(k);
            rec.objectiveDelta[k] = v - (it == ir.objectiveBefore.end() ? 0.0 : it->second);
        }
        rec.notesAdded = ir.notesAdded;
        rec.notesRemoved = ir.notesRemoved;
        rec.notesModified = ir.notesModified;
        {  // MG-2707: bars the round reclassified without changing them (the version it measured, kept or not)
            mgl::Project measured = current;
            auto tx = ir.transaction;
            tx.baseRevision = mgl::revisionOf(measured);
            if (mgl::applyTransaction(measured, tx).ok && mgl::revisionOf(measured) == ir.after.revision) {
                auto bars = reclassifiedBars(current.score, measured.score);
                rec.reclassifiedTotal = bars.size();
                if (bars.size() > kMaxReclassifiedBars) bars.resize(kMaxReclassifiedBars);
                rec.reclassified = std::move(bars);
            }
        }
        rec.exceptions = config.exceptions;
        std::optional<mgl::Project> next;
        mgl::TxReceipt written;
        if (ir.accepted) {
            next = current;
            auto tx = ir.transaction;
            tx.baseRevision = mgl::revisionOf(*next);
            written = mgl::applyTransaction(*next, tx);
            if (!written.ok || mgl::revisionOf(*next) != ir.after.revision)
                return R::fail("orch.critique.replay", "round " + std::to_string(r) + " does not reproduce its measured version");
            // MG-2301: a revision that touches an intentional exception bar is not kept.
            if (const CritiqueException* e = changedException(config.base.envelope.score, next->score, config.exceptions)) {
                rec.kept = false;
                rec.reason = "keeps intentional exception bars " + std::to_string(e->bar) + "-" + std::to_string(e->bar + e->bars - 1) + " (" +
                             e->reason + "); " + rec.reason;
                next.reset();
            }
        }
        // MG-2725: the version this round evaluated (kept: the next version; rolled back: the base with the round's
        // transaction applied, or the base itself when it does not apply), compared with the version before it.
        {
            mgl::Project evaluated = current;
            if (next) {
                evaluated = *next;
            } else {
                auto tx = ir.transaction;
                tx.baseRevision = mgl::revisionOf(evaluated);
                if (!mgl::applyTransaction(evaluated, tx).ok) evaluated = current;
            }
            rec.revisionCount = kept + (next ? 1 : 0);
            rec.noteDiff = roundNoteDiff(current.score, evaluated.score);
            rec.renderedChange = roundRenderedChange(current.score, evaluated.score);
        }
        if (next) {
            takeEngineSwaps(config.engineSwaps, ir.transaction, written, next->score);
            // The kept version as a candidate on its own draft branch, found again when already stored (no duplicate).
            auto env = ws::envelopeWithScore(config.base.envelope, next->score, "critique round " + std::to_string(r));
            if (!env.ok()) return env.error();
            const std::string hash = ws::envelopeHash(env.value());
            const std::string stem = "critique/" + config.loop + "/r" + std::to_string(r);
            const std::string expectedName = stem + "-" + std::to_string(config.base.revision.sequence);
            auto existing = service_->snapshot(expectedName);
            if (existing.ok() && existing.value().revision.envelopeHash == hash) {
                rec.candidateBranch = expectedName;
                rec.candidateRevision = existing.value().revision.id.str();
                rec.candidateHash = hash;
            } else {
                auto saved = ws::saveCandidate(*service_, config.base, stem, env.value(), "revision_specialist",
                                               "critique round " + std::to_string(r) + " (measured symbolic delta, not a quality judgement)");
                if (!saved.ok()) return saved.error();
                rec.candidateBranch = saved.value().branch;
                rec.candidateRevision = saved.value().revision.str();
                rec.candidateHash = saved.value().hash;
            }
            current = std::move(*next);
            ++kept;
            stagnant = 0;
        } else {
            ++stagnant;
        }
        rec.revisionAfter = mgl::revisionOf(current);
        const std::string patchBytes = mgl::transactionToJson(ir.transaction).dump();
        if (auto s = appendRecord(*service_, config.task, kCritiqueRoundEvent, critiqueRoundToJson(rec), patchBytes, &rec.patchHash); !s.ok())
            return s.error();
        round = r;
        if (stagnant >= config.options.patience) {
            if (auto s = writeStop(stopName(IterationStop::Stagnation), std::to_string(stagnant) + " consecutive rejected round(s)", round, kept);
                !s.ok())
                return s.error();
            break;
        }
    }
    return readState(*service_, config.task, config.loop);
}

// ---------------- citations ----------------

CritiqueCitation roundCitation(const CriticReport& before, const std::string& findingId, const std::string& metric, const std::string& track) {
    const CriticFinding* found = findFinding(before, findingId);
    if (found && found->bar >= 1 && found->bars >= 1) return citationOf(*found);
    // MG-2672: the target is not in the measured critique (or has no bar): the record carries no bar
    CritiqueCitation c = found ? citationOf(*found) : CritiqueCitation{"critic", metric, "", track};
    c.located = false;
    c.bar = 1;
    c.bars = 1;
    return c;
}

Status verifyFindingCitation(const Composition& score, const CritiqueCitation& c, const std::vector<IntentConstraint>& constraints,
                             const CriticOptions& options) {
    if (!c.located) return Status::fail("orch.critique.citation", "the citation is not located");  // MG-2672
    CriticInput in;
    in.score = score;
    in.constraints = constraints;
    const CriticReport rep = critique(in, options);
    for (const auto& f : rep.findings) {
        if (f.metric != c.metric || f.kind != c.kind || f.track != c.track || f.bar != c.bar || f.bars != c.bars) continue;
        if (f.value != c.value) return Status::fail("orch.critique.citation", "value " + std::to_string(c.value) + " is not the measured value");
        if (f.typical != c.typical) return Status::fail("orch.critique.citation", "typical value does not match the measurement");
        if (f.deviation != c.deviation) return Status::fail("orch.critique.citation", "deviation does not match the measurement");
        return okStatus();
    }
    return Status::fail("orch.critique.citation", "no measured finding for metric " + c.metric + " at bar " + std::to_string(c.bar));
}

Status verifyToolCitation(const Composition& score, const CritiqueCitation& c) {
    if (!c.located) return Status::fail("orch.critique.citation", "the citation is not located");  // MG-2672
    auto loc = analysis::localizeMetric(score, c.metric);
    if (!loc.ok()) return Status::fail("orch.critique.citation", "metric " + c.metric + " cannot be localized");
    for (const auto& s : loc.value().slices) {
        if (analysis::sliceKindName(s.kind) != c.kind || s.startBar != c.bar || s.endBar - s.startBar != c.bars) continue;
        if (c.kind == "track" && s.label != c.track) continue;
        if (s.unknown) return Status::fail("orch.critique.citation", "the cited slice is unknown");
        if (s.value != c.value) return Status::fail("orch.critique.citation", "value does not match the localized measurement");
        if (s.deviation != c.deviation) return Status::fail("orch.critique.citation", "deviation does not match the localized measurement");
        return okStatus();
    }
    return Status::fail("orch.critique.citation", "no slice of kind " + c.kind + " at bar " + std::to_string(c.bar));
}

// ---------------- evaluation tools ----------------

namespace {

Json stringParamSchema(const char* name, const char* description) {
    auto p = Json::parse(std::string(R"({"type":"object","properties":{")") + name + R"(":{"type":"string","description":")" + description +
                         R"("}},"required":[")" + name + R"("],"additionalProperties":false})");
    return p.ok() ? p.value() : Json::object();
}

Json basisFields(Json j) {
    j["aesthetic_judgement"] = false;
    j["basis"] = kMeasurementBasis;
    return j;
}

ai::ToolOutcome okJson(const Json& j) { return ai::ToolOutcome{true, j.dump()}; }
ai::ToolOutcome refuse(const std::string& message) { return ai::ToolOutcome{false, message}; }

const analysis::MetricValue* findValue(const std::vector<analysis::MetricValue>& v, const std::string& id) {
    for (const auto& x : v)
        if (x.id == id) return &x;
    return nullptr;
}

}  // namespace

std::vector<ai::ClientTool> critiqueClientTools(const CritiqueToolContext& context) {
    std::vector<ai::ClientTool> tools;
    tools.push_back(ai::ClientTool{
        {"evaluate_metrics", "Measure the symbolic metrics of one family on the current version (read only).",
         stringParamSchema("family", "metric family, e.g. pitch"), true},
        [context](const Json& in) {
            if (!context.current) return refuse("no current version");
            const std::string family = in["family"].asString();
            Json items = Json::array();
            for (const auto& v : analysis::computeSymbolicMetrics(*context.current)) {
                const auto* spec = analysis::findMetricSpec(v.id);
                if (!spec || spec->family != family) continue;
                Json e = Json::object();
                e["id"] = v.id;
                if (!v.unknown && std::isfinite(v.value)) e["value"] = v.value;
                e["unknown"] = v.unknown;
                e["confidence"] = std::isfinite(v.confidence) ? v.confidence : 0.0;
                items.push(e);
            }
            Json j = Json::object();
            j["family"] = family;
            j["metrics"] = items;
            return okJson(basisFields(j));
        }});
    tools.push_back(ai::ClientTool{
        {"evaluate_diagnose", "Localize one symbolic metric to bars, tracks and phrases of the current version (read only).",
         stringParamSchema("metric", "registered symbolic metric id"), true},
        [context](const Json& in) {
            if (!context.current) return refuse("no current version");
            auto loc = analysis::localizeMetric(*context.current, in["metric"].asString());
            if (!loc.ok()) return refuse(loc.error().code);
            // The known slices with the largest |deviation| (at most 10), each marked when MG-272 flags it.
            const auto& slices = loc.value().slices;
            std::vector<std::size_t> order;
            for (std::size_t i = 0; i < slices.size(); ++i)
                if (!slices[i].unknown) order.push_back(i);
            std::stable_sort(order.begin(), order.end(),
                             [&](std::size_t a, std::size_t b) { return std::abs(slices[a].deviation) > std::abs(slices[b].deviation); });
            Json out = Json::array();
            for (std::size_t k = 0; k < order.size() && k < 10; ++k) {
                const auto& sl = slices[order[k]];
                bool isFlagged = false;
                for (const auto& f : loc.value().flagged) isFlagged = isFlagged || f.slice == order[k];
                Json e = Json::object();
                e["kind"] = analysis::sliceKindName(sl.kind);
                e["label"] = sl.label;
                e["start_bar"] = sl.startBar;
                e["bars"] = sl.endBar - sl.startBar;
                e["value"] = sl.value;
                e["deviation"] = sl.deviation;
                e["flagged"] = isFlagged;
                out.push(e);
            }
            Json j = Json::object();
            j["metric"] = loc.value().metricId;
            j["slices"] = out;
            return okJson(basisFields(j));
        }});
    tools.push_back(ai::ClientTool{
        {"evaluate_compare", "Compare one symbolic metric between the previous and the current version (read only).",
         stringParamSchema("metric", "registered symbolic metric id"), true},
        [context](const Json& in) {
            if (!context.current || !context.previous) return refuse("no previous version to compare with");
            const std::string id = in["metric"].asString();
            const auto a = analysis::computeSymbolicMetrics(*context.previous);
            const auto b = analysis::computeSymbolicMetrics(*context.current);
            const auto* va = findValue(a, id);
            const auto* vb = findValue(b, id);
            if (!va || !vb) return refuse("unknown metric " + id);
            Json j = Json::object();
            j["metric"] = id;
            if (!va->unknown) j["previous"] = va->value;
            if (!vb->unknown) j["current"] = vb->value;
            if (!va->unknown && !vb->unknown) j["delta"] = vb->value - va->value;
            j["sample"] = analysis::comparisonSampleToJson(analysis::singleSampleStatement(2));  // MG-2630
            return okJson(basisFields(j));
        }});
    return tools;
}

}  // namespace mg::orch
