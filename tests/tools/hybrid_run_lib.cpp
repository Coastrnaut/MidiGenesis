// MG-128 hybrid composition harness (see hybrid_run_lib.h).
#include "hybrid_run_lib.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSettings>
#include <QTemporaryDir>
#include <algorithm>
#include <atomic>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/structure_adherence.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/theory/theory.h"

namespace mghybrid {

namespace {

// MG-482: the harness obtains its provider chains from the shared factory like every studio path.
mg::qt::ProviderFactory& hybridFactory() {
    static mg::qt::ProviderFactory f;
    return f;
}

using mg::Result;
using mg::Status;

QString q(const std::string& s) { return QString::fromStdString(s); }

QString sha256(const QByteArray& b) { return QString::fromLatin1(QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex()); }

const std::vector<std::string>& selectedMetrics() {
    static const std::vector<std::string> ids = {"harmony.scale_alignment",          "rhythm.meter_coherence",  "melody.motif_recurrence",
                                                 "arrangement.instrumentation_coverage", "longform.energy_arc_fit", "longform.form_balance"};
    return ids;
}

QString keyName(const mg::KeySignature& k) { return q(mg::theory::spellPitchClass(k.tonic, false) + " " + k.scale); }

QString describeConstraints(const mg::ai::ConstraintSet& c) {
    QStringList parts;
    if (c.genre) parts << "genre=" + q(*c.genre);
    if (c.tempo) parts << "tempo=" + QString::number(*c.tempo);
    if (c.key) parts << "key=" + keyName(*c.key);
    if (c.durationSeconds) parts << "duration_s=" + QString::number(*c.durationSeconds);
    if (c.meter) parts << QString("meter=%1/%2").arg(c.meter->first).arg(c.meter->second);
    if (c.mood) parts << "mood=" + q(*c.mood);
    QStringList roles;
    for (auto r : c.instruments) roles << q(mg::roleName(r));
    if (!roles.isEmpty()) parts << "instruments=" + roles.join('+');
    for (const auto& x : c.conflicts) parts << "conflict:" + q(x);
    return parts.join("; ");
}

// Records every structured-plan send: payload preview hash (MG-179), wall time, usage and finish reason. The
// answer content is hashed, never stored; reasoning text never reaches this layer (the adapter ignores it).
class RecordingProvider : public mg::ai::ModelProvider {
public:
    RecordingProvider(mg::ai::ModelProvider& inner, mg::qt::LlmEndpointConfig cfg, mg::ai::PrivacyPolicy policy)
        : inner_(inner), cfg_(std::move(cfg)), policy_(std::move(policy)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override {
        AttemptRecord a;
        a.index = static_cast<int>(sends.size()) + 1;
        const auto pv = mg::qt::previewCompatiblePayload(cfg_, req, policy_);
        a.payloadSha256 = sha256(pv.body);
        a.payloadBytes = pv.body.size();
        a.redactions = pv.report.total();
        QElapsedTimer t;
        t.start();
        auto r = inner_.send(req);
        a.wallMs = t.elapsed();
        a.ok = r.ok;
        a.responseModel = q(r.model);
        a.finishReason = q(r.stopReasonRaw);
        a.stopReason = q(mg::ai::stopReasonName(r.stopReason));
        a.usageReported = r.usage.reported;
        a.promptTokens = r.usage.inputTokens;
        a.completionTokens = r.usage.outputTokens;
        a.reasoningTokens = r.usage.reasoningTokens;
        if (!r.ok) a.failure = q(mg::ai::describeFailure(r.failure));
        if (r.ok) {
            const QByteArray content = QByteArray::fromStdString(r.text);
            a.contentSha256 = sha256(content);
            a.contentBytes = content.size();
        }
        sends.push_back(a);
        return r;
    }
    std::vector<AttemptRecord> sends;

private:
    mg::ai::ModelProvider& inner_;
    mg::qt::LlmEndpointConfig cfg_;
    mg::ai::PrivacyPolicy policy_;
};

Status writeBytes(const QString& path, const QByteArray& bytes) {
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return Status::fail("hybrid.io", "cannot write " + QFileInfo(path).fileName().toStdString());
    f.write(bytes);
    if (!f.commit()) return Status::fail("hybrid.io", "cannot commit " + QFileInfo(path).fileName().toStdString());
    return mg::okStatus();
}

// Composes a plan with the offline engine and measures conformance.
ArmResult composeArmImpl(const QString& arm, const mg::ai::SongPlan& plan, const Brief& b, const QString& runDir) {
    ArmResult a;
    a.arm = arm;
    a.planSource = q(plan.provenance);
    const std::string planJson = mg::ai::planToJson(plan).dump();
    a.planJson = q(planJson);
    a.planSha256 = q(mg::sha256Hex(planJson));
    const auto req = mg::ai::requestFromPlan(plan, b.seed);
    QElapsedTimer t;
    t.start();
    auto comp = mg::gen::composeSong(req);
    if (!comp) {
        a.composeMs = t.elapsed();
        a.error = q(comp.error().code + ": " + comp.error().message);
        return a;
    }
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(comp.value()));
    a.composeMs = t.elapsed();
    a.midiFile = b.id + "-" + arm + ".mid";
    a.midiSha256 = q(mg::sha256Hex(bytes));
    a.midiBytes = static_cast<qint64>(bytes.size());
    if (!runDir.isEmpty()) {
        auto st = writeBytes(QDir(runDir).filePath(a.midiFile), QByteArray(reinterpret_cast<const char*>(bytes.data()), static_cast<qsizetype>(bytes.size())));
        if (!st) a.error = q(st.error().message);
        auto ps = writeBytes(QDir(runDir).filePath(b.id + "-" + arm + "-plan.json"), QByteArray::fromStdString(mg::ai::planToJson(plan).dump(2)));
        if (!ps && a.error.isEmpty()) a.error = q(ps.error().message);
    }
    const mg::Composition& c = comp.value();
    a.tempo = c.timeMap.bpmAt(0);
    a.key = keyName(c.key);
    const auto m = c.timeMap.meterAtBar(0);
    a.meter = QString("%1/%2").arg(m.numerator).arg(m.denominator);
    a.bars = c.totalBars();
    a.durationSeconds = c.timeMap.tickToSeconds(c.endTick());
    QStringList form;
    for (const auto& s : c.sections) form << QString("%1:%2:%3").arg(q(s.label), q(s.type)).arg(s.bars);
    a.form = form.join(',');
    a.tracks = static_cast<int>(c.tracks.size());
    for (const auto& tr : c.tracks) {
        a.notes += static_cast<int>(tr.notes.size());
        a.notesByRole[q(mg::roleName(tr.role))] += static_cast<int>(tr.notes.size());
    }
    const auto pa = mg::analysis::promptAdherence(mg::ai::compilePrompt(b.text.toStdString()), c);
    a.promptAdherence = pa.score;
    a.promptHardViolations = pa.hardViolations;
    for (const auto& i : pa.items)
        a.promptItems << QString("%1 requested=%2 actual=%3 %4 %5")
                             .arg(q(i.constraint), q(i.requested), q(i.actual), QString(i.hard ? "hard" : "soft"), QString(i.satisfied ? "ok" : "violated"));
    auto sa = mg::analysis::evaluateStructureAdherence(mg::analysis::structureRequestFromPlan(plan), c);
    if (sa) {
        a.structureAdherence = sa.value().score;
        a.structureHardViolations = sa.value().hardViolations;
        a.structureSoftViolations = sa.value().softViolations;
    } else {
        a.structureAdherence = -1;
    }
    const auto metrics = mg::analysis::computeMetrics(c);
    for (const auto& id : selectedMetrics())
        if (auto r = mg::analysis::findMetric(metrics, id); r && !r->unknown) a.metrics[q(id)] = r->value;
    return a;
}

// ---- JSON helpers ----
QJsonArray strings(const QStringList& l) { return QJsonArray::fromStringList(l); }
QStringList stringList(const QJsonValue& v) {
    QStringList out;
    for (const auto& x : v.toArray()) out << x.toString();
    return out;
}

QJsonObject attemptJson(const AttemptRecord& a) {
    return QJsonObject{{"index", a.index},
                       {"wall_ms", a.wallMs},
                       {"ok", a.ok},
                       {"response_model", a.responseModel},
                       {"finish_reason", a.finishReason},
                       {"stop_reason", a.stopReason},
                       {"usage_reported", a.usageReported},
                       {"prompt_tokens", a.promptTokens},
                       {"completion_tokens", a.completionTokens},
                       {"reasoning_tokens", a.reasoningTokens},
                       {"failure", a.failure},
                       {"content_sha256", a.contentSha256},
                       {"content_bytes", a.contentBytes},
                       {"payload_preview_sha256", a.payloadSha256},
                       {"payload_bytes", a.payloadBytes},
                       {"redactions", a.redactions}};
}
AttemptRecord attemptFrom(const QJsonObject& o) {
    AttemptRecord a;
    a.index = o["index"].toInt();
    a.wallMs = o["wall_ms"].toInteger();
    a.ok = o["ok"].toBool();
    a.responseModel = o["response_model"].toString();
    a.finishReason = o["finish_reason"].toString();
    a.stopReason = o["stop_reason"].toString();
    a.usageReported = o["usage_reported"].toBool();
    a.promptTokens = o["prompt_tokens"].toInteger();
    a.completionTokens = o["completion_tokens"].toInteger();
    a.reasoningTokens = o["reasoning_tokens"].toInteger();
    a.failure = o["failure"].toString();
    a.contentSha256 = o["content_sha256"].toString();
    a.contentBytes = o["content_bytes"].toInteger();
    a.payloadSha256 = o["payload_preview_sha256"].toString();
    a.payloadBytes = o["payload_bytes"].toInteger();
    a.redactions = o["redactions"].toInt();
    return a;
}

QJsonObject armJson(const ArmResult& a) {
    QJsonObject byRole, metrics;
    for (const auto& [k, v] : a.notesByRole) byRole[k] = v;
    for (const auto& [k, v] : a.metrics) metrics[k] = v;
    return QJsonObject{{"arm", a.arm},
                       {"accepted", a.accepted},
                       {"plan_source", a.planSource},
                       {"note", a.note},
                       {"plan", QJsonDocument::fromJson(a.planJson.toUtf8()).object()},
                       {"plan_sha256", a.planSha256},
                       {"midi_file", a.midiFile},
                       {"midi_sha256", a.midiSha256},
                       {"midi_bytes", a.midiBytes},
                       {"compose_ms", a.composeMs},
                       {"error", a.error},
                       {"tempo", a.tempo},
                       {"key", a.key},
                       {"meter", a.meter},
                       {"bars", a.bars},
                       {"duration_seconds", a.durationSeconds},
                       {"form", a.form},
                       {"tracks", a.tracks},
                       {"notes", a.notes},
                       {"notes_by_role", byRole},
                       {"prompt_adherence", a.promptAdherence},
                       {"prompt_hard_violations", a.promptHardViolations},
                       {"prompt_items", strings(a.promptItems)},
                       {"structure_adherence", a.structureAdherence},
                       {"structure_hard_violations", a.structureHardViolations},
                       {"structure_soft_violations", a.structureSoftViolations},
                       {"metrics", metrics}};
}
ArmResult armFrom(const QJsonObject& o) {
    ArmResult a;
    a.arm = o["arm"].toString();
    a.accepted = o["accepted"].toBool();
    a.planSource = o["plan_source"].toString();
    a.note = o["note"].toString();
    // The plan is stored as an object; its canonical text is recomputed through the core parser.
    const auto plan = mg::ai::planFromJson(mg::Json::parse(QJsonDocument(o["plan"].toObject()).toJson(QJsonDocument::Compact).toStdString()).value());
    a.planJson = plan ? q(mg::ai::planToJson(plan.value()).dump()) : QString();
    a.planSha256 = o["plan_sha256"].toString();
    a.midiFile = o["midi_file"].toString();
    a.midiSha256 = o["midi_sha256"].toString();
    a.midiBytes = o["midi_bytes"].toInteger();
    a.composeMs = o["compose_ms"].toInteger();
    a.error = o["error"].toString();
    a.tempo = o["tempo"].toDouble();
    a.key = o["key"].toString();
    a.meter = o["meter"].toString();
    a.bars = o["bars"].toInt();
    a.durationSeconds = o["duration_seconds"].toDouble();
    a.form = o["form"].toString();
    a.tracks = o["tracks"].toInt();
    a.notes = o["notes"].toInt();
    const auto byRole = o["notes_by_role"].toObject();
    for (auto it = byRole.begin(); it != byRole.end(); ++it) a.notesByRole[it.key()] = it.value().toInt();
    a.promptAdherence = o["prompt_adherence"].toDouble();
    a.promptHardViolations = o["prompt_hard_violations"].toBool();
    a.promptItems = stringList(o["prompt_items"]);
    a.structureAdherence = o["structure_adherence"].toDouble();
    a.structureHardViolations = o["structure_hard_violations"].toInt();
    a.structureSoftViolations = o["structure_soft_violations"].toInt();
    const auto metrics = o["metrics"].toObject();
    for (auto it = metrics.begin(); it != metrics.end(); ++it) a.metrics[it.key()] = it.value().toDouble();
    return a;
}

QString fmt(double v, int prec = 2) { return QString::number(v, 'f', prec); }

}  // namespace

std::vector<Brief> fixedBriefs() {
    return {{"calm-piano-d-major", "calm piano piece in D major, 2 minutes", 128001},
            {"energetic-synthwave-128", "energetic synthwave track, 128 bpm", 128002},
            {"melancholic-ambient-a-minor", "melancholic ambient piece in A minor", 128003}};
}

QJsonObject toJson(const Evidence& e) {
    QJsonArray runs;
    for (const auto& r : e.runs) {
        QJsonArray sends;
        for (const auto& a : r.sends) sends.append(attemptJson(a));
        runs.append(QJsonObject{{"brief_id", r.briefId},
                                {"brief", r.brief},
                                {"seed", QString::number(r.seed)},
                                {"parsed_constraints", r.parsedConstraints},
                                {"request_wall_ms", r.requestWallMs},
                                {"attempts", r.attempts},
                                {"repair_needed", r.repairNeeded},
                                {"attempt_failures", strings(r.attemptFailures)},
                                {"outcome", r.outcome},
                                {"fallback_reason", r.fallbackReason},
                                {"sends", sends},
                                {"llm", armJson(r.llm)},
                                {"baseline", armJson(r.baseline)}});
    }
    return QJsonObject{{"format_version", e.formatVersion},
                       {"feature", "MG-128"},
                       {"timestamp_utc", e.timestampUtc},
                       {"revision", e.revision},
                       {"endpoint", e.endpoint},
                       {"network_mode", e.networkMode},
                       {"requires_consent", e.requiresConsent},
                       {"capabilities", e.capabilities},
                       {"model", e.model},
                       {"model_listed", e.modelListed},
                       {"listing", QJsonObject{{"ok", e.listingOk},
                                               {"failure", e.listingFailure},
                                               {"elapsed_ms", e.listingMs},
                                               {"models", strings(e.listedModels)},
                                               {"chat_models", strings(e.listedChatModels)}}},
                       {"settings", QJsonObject{{"max_output_tokens", e.maxOutputTokens},
                                                {"timeout_ms", e.timeoutMs},
                                                {"temperature", e.temperature},
                                                {"top_p", e.topP},
                                                {"context_tokens", e.contextTokens}}},
                       {"status", e.status},
                       {"blocked_reason", e.blockedReason},
                       {"reasoning_text_stored", false},
                       {"runs", runs}};
}

Result<Evidence> evidenceFromJson(const QJsonObject& o) {
    if (o["feature"].toString() != "MG-128") return Result<Evidence>::fail("hybrid.parse", "not an MG-128 evidence document");
    if (o["format_version"].toInt() != kEvidenceFormatVersion) return Result<Evidence>::fail("hybrid.parse", "unsupported evidence format version");
    const QString status = o["status"].toString();
    if (status != "completed" && status != "blocked") return Result<Evidence>::fail("hybrid.parse", "unknown status");
    Evidence e;
    e.timestampUtc = o["timestamp_utc"].toString();
    e.revision = o["revision"].toString();
    e.endpoint = o["endpoint"].toString();
    e.networkMode = o["network_mode"].toString();
    e.requiresConsent = o["requires_consent"].toBool();
    e.capabilities = o["capabilities"].toString();
    e.model = o["model"].toString();
    e.modelListed = o["model_listed"].toBool();
    const auto l = o["listing"].toObject();
    e.listingOk = l["ok"].toBool();
    e.listingFailure = l["failure"].toString();
    e.listingMs = l["elapsed_ms"].toInteger();
    e.listedModels = stringList(l["models"]);
    e.listedChatModels = stringList(l["chat_models"]);
    const auto s = o["settings"].toObject();
    e.maxOutputTokens = s["max_output_tokens"].toInt();
    e.timeoutMs = s["timeout_ms"].toInt();
    e.temperature = s["temperature"].toDouble();
    e.topP = s["top_p"].toDouble();
    e.contextTokens = s["context_tokens"].toInt();
    e.status = status;
    e.blockedReason = o["blocked_reason"].toString();
    for (const auto& v : o["runs"].toArray()) {
        const auto r = v.toObject();
        RunRecord rr;
        rr.briefId = r["brief_id"].toString();
        rr.brief = r["brief"].toString();
        bool ok = false;
        rr.seed = r["seed"].toString().toULongLong(&ok);
        if (!ok || rr.briefId.isEmpty()) return Result<Evidence>::fail("hybrid.parse", "run without brief id or seed");
        rr.parsedConstraints = r["parsed_constraints"].toString();
        rr.requestWallMs = r["request_wall_ms"].toInteger();
        rr.attempts = r["attempts"].toInt();
        rr.repairNeeded = r["repair_needed"].toBool();
        rr.attemptFailures = stringList(r["attempt_failures"]);
        rr.outcome = r["outcome"].toString();
        rr.fallbackReason = r["fallback_reason"].toString();
        for (const auto& a : r["sends"].toArray()) rr.sends.push_back(attemptFrom(a.toObject()));
        rr.llm = armFrom(r["llm"].toObject());
        rr.baseline = armFrom(r["baseline"].toObject());
        e.runs.push_back(std::move(rr));
    }
    return e;
}

QString summaryMarkdown(const Evidence& e) {
    QStringList md;
    md << "# MG-128 hybrid composition run" << ""
       << "- Timestamp (UTC): " + e.timestampUtc << "- Source revision: " + e.revision
       << "- Endpoint: " + e.endpoint + " (network mode " + e.networkMode + ", consent required: " + (e.requiresConsent ? "yes" : "no") + ")"
       << "- Model (exactly as listed): `" + e.model + "` (listed: " + (e.modelListed ? "yes" : "no") + ")"
       << "- Listing (GET /v1/models, " + QString::number(e.listingMs) + " ms): " + (e.listingOk ? "`" + e.listedModels.join("`, `") + "`" : "failed: " + e.listingFailure)
       << "- Settings: max output tokens " + QString::number(e.maxOutputTokens) + ", timeout " + QString::number(e.timeoutMs) + " ms, temperature " +
              fmt(e.temperature) + ", top_p " + fmt(e.topP)
       << "- Status: " + e.status + (e.blockedReason.isEmpty() ? QString() : " (" + e.blockedReason + ")")
       << "- Reasoning text stored: no (only reasoning token counts)" << "";
    if (!e.runs.empty()) {
        md << "## Plan requests" << ""
           << "| Brief | Outcome | Attempts | Request ms | Prompt tok | Completion tok | Reasoning tok | Finish | Plan SHA-256 | MIDI SHA-256 |"
           << "|---|---|---|---|---|---|---|---|---|---|";
        for (const auto& r : e.runs) {
            qint64 pt = 0, ct = 0, rt = 0;
            QStringList fin;
            for (const auto& a : r.sends) {
                pt += a.promptTokens;
                ct += a.completionTokens;
                rt += a.reasoningTokens;
                fin << (a.ok ? a.finishReason : "error");
            }
            md << QString("| %1 | %2 | %3 | %4 | %5 | %6 | %7 | %8 | `%9` | `%10` |")
                      .arg(r.briefId, r.outcome + (r.fallbackReason.isEmpty() ? QString() : ": " + r.fallbackReason))
                      .arg(r.attempts)
                      .arg(r.requestWallMs)
                      .arg(pt)
                      .arg(ct)
                      .arg(rt)
                      .arg(fin.join('/'), r.llm.planSha256.left(16), r.llm.midiSha256.left(16));
        }
        md << "" << "## Metric conformance (LLM arm vs algorithmic baseline; no quality claim)" << ""
           << "| Brief | Arm | Tempo | Key | Meter | Bars | Duration s | Tracks | Notes | Prompt adherence | Structure adherence | Compose ms |"
           << "|---|---|---|---|---|---|---|---|---|---|---|---|";
        for (const auto& r : e.runs)
            for (const ArmResult* a : {&r.llm, &r.baseline})
                md << QString("| %1 | %2 | %3 | %4 | %5 | %6 | %7 | %8 | %9 | %10 | %11 | %12 |")
                          .arg(r.briefId, a->arm + (a->arm == "llm" && !a->accepted ? " (fallback)" : ""), fmt(a->tempo, 1), a->key, a->meter)
                          .arg(a->bars)
                          .arg(fmt(a->durationSeconds, 1))
                          .arg(a->tracks)
                          .arg(a->notes)
                          .arg(fmt(a->promptAdherence) + (a->promptHardViolations ? " (hard violation)" : ""), fmt(a->structureAdherence))
                          .arg(a->composeMs);
        md << "" << "Prompt adherence is MG-084 against the constraints compiled from the brief; structure adherence is MG-271 "
                   "against each arm's own plan. Both are conformance metrics, not judgements of musical quality.";
    }
    return md.join('\n') + '\n';
}

Status writeEvidence(const Evidence& e, const QString& dir) {
    auto st = writeBytes(QDir(dir).filePath("evidence.json"), QJsonDocument(toJson(e)).toJson(QJsonDocument::Indented));
    if (!st) return st;
    return writeBytes(QDir(dir).filePath("summary.md"), summaryMarkdown(e).toUtf8());
}

Result<RunOutput> runHybrid(const HybridConfig& cfg, const QString& outRoot) {
    using R = Result<RunOutput>;
    // Loopback only: anything else is refused before any request is built.
    if (auto u = mg::qt::validateLoopbackUrl(cfg.endpoint); !u) return R::fail("hybrid.endpoint", "only a loopback endpoint is allowed: " + u.error().message);
    if (cfg.model.trimmed().isEmpty()) return R::fail("hybrid.model", "an explicit model id is required");
    if (cfg.briefs.empty()) return R::fail("hybrid.briefs", "no briefs");

    RunOutput out;
    Evidence& e = out.evidence;
    const QDateTime now = QDateTime::currentDateTimeUtc();
    e.timestampUtc = now.toString(Qt::ISODate);
    e.revision = cfg.revision;
    e.endpoint = cfg.endpoint;
    e.model = cfg.model.trimmed();
    out.runDir = QDir(outRoot).filePath(now.toString("yyyyMMdd'T'HHmmss'Z'"));
    if (!QDir().mkpath(out.runDir)) return R::fail("hybrid.io", "cannot create the run directory");

    // MG-139/170: local-only network mode; a loopback endpoint needs no consent (MG-171).
    mg::qt::NetworkSettings net;
    net.mode = mg::qt::NetworkMode::LocalOnly;
    e.networkMode = mg::qt::networkModeName(net.mode);

    // (a) model discovery through the guarded transport (MG-178), using the LM Studio preset at this endpoint.
    auto preset = mg::qt::lmStudioPreset();
    preset.baseUrl = cfg.endpoint;
    auto listCfg = mg::qt::configFromPreset(preset);
    listCfg.network = net;
    std::atomic<bool> cancel{false};
    const auto listing = mg::qt::listCompatibleModels(listCfg, cancel);
    e.listingOk = listing.ok;
    e.listingMs = listing.elapsedMs;
    if (!listing.ok) e.listingFailure = q(mg::ai::describeFailure(listing.failure));
    for (const auto& m : listing.models) e.listedModels << m;
    for (const auto& m : listing.chatModels) e.listedChatModels << m;
    e.modelListed = e.listedChatModels.contains(e.model);

    // (b) provider settings (MG-172/178), persisted and reloaded through the settings path, then the adapter config.
    mg::qt::ProviderSettings ps;
    ps.provider = mg::qt::ProviderChoice::LocalCompatible;
    ps.localModel = e.model;
    ps.localEndpoint = cfg.endpoint;
    ps.limits.maxOutputTokens = cfg.maxOutputTokens;
    ps.limits.timeoutSeconds = std::min(cfg.timeoutSeconds, 600);
    ps.local.timeoutSeconds = cfg.timeoutSeconds;
    QStringList settingsProblems;
    if (auto v = mg::qt::validateModelId(ps.localModel); !v) settingsProblems << q(v.error().code);
    if (auto v = mg::qt::validateLimits(ps.limits); !v) settingsProblems << q(v.error().code);
    if (auto v = mg::qt::validateLocalModelSettings(ps.local, ps.limits.maxOutputTokens); !v) settingsProblems << q(v.error().code);
    QTemporaryDir settingsDir;
    mg::qt::ProviderSettings loaded = ps;
    if (settingsDir.isValid()) {
        QSettings s(settingsDir.filePath("provider.ini"), QSettings::IniFormat);
        mg::qt::saveProviderSettings(s, ps);
        s.sync();
        loaded = mg::qt::loadProviderSettings(s);
    }
    const auto llmCfg = mg::qt::localConfigFrom(loaded, net, mg::qt::ConsentCheck{});
    if (auto v = mg::qt::validateEndpointConfig(llmCfg); !v) settingsProblems << q(v.error().code);
    e.maxOutputTokens = llmCfg.maxTokens;
    e.timeoutMs = llmCfg.timeoutMs;
    e.temperature = llmCfg.temperature;
    e.topP = llmCfg.topP;
    e.contextTokens = llmCfg.contextTokens;
    // MG-482: the chain comes from the shared factory (validation -> audit -> privacy -> budget -> adapter). A
    // non-loopback endpoint needs consent, which this harness never gives: the factory refuses it.
    const auto policy = mg::qt::defaultPrivacyPolicy();
    auto chainOptions = [&llmCfg, &policy] {
        mg::qt::ProviderChainOptions o;
        o.entry = mg::qt::ProviderEntryPoint::HybridRunTool;
        o.local = llmCfg;
        o.privacy = policy;
        return o;
    };
    {
        auto probe = hybridFactory().build(chainOptions());
        mg::ai::ProviderCapabilities caps = mg::ai::localCompatibleCapabilities(!mg::qt::endpointIsLoopback(llmCfg.baseUrl));
        caps.maxOutputTokens = llmCfg.maxTokens > 0 ? llmCfg.maxTokens : 0;
        caps.toolUse = llmCfg.supportsTools;
        caps.structuredOutput = llmCfg.supportsStructuredOutput;
        if (probe) caps = probe.value()->capabilities();
        e.requiresConsent = caps.requiresConsent;
        e.capabilities = mg::qt::describeCapabilities(caps);
    }

    if (!listing.ok) {
        e.status = "blocked";
        e.blockedReason = "the local server could not be listed: " + e.listingFailure;
    } else if (!e.modelListed) {
        e.status = "blocked";
        e.blockedReason = "the model is not listed as a chat model by the server";
    } else if (!settingsProblems.isEmpty()) {
        e.status = "blocked";
        e.blockedReason = "invalid provider settings: " + settingsProblems.join(", ");
    } else if (e.requiresConsent) {
        e.status = "blocked";
        e.blockedReason = "the endpoint would require consent; only loopback endpoints are used";
    } else {
        e.status = "completed";
    }
    if (e.status == "blocked") {
        if (auto st = writeEvidence(e, out.runDir); !st) return st.error();
        return out;
    }

    mg::ai::StructuredOptions opts;
    opts.maxAttempts = cfg.maxAttempts;
    for (const auto& b : cfg.briefs) {
        RunRecord r;
        r.briefId = b.id;
        r.brief = b.text;
        r.seed = b.seed;
        r.parsedConstraints = describeConstraints(mg::ai::compilePrompt(b.text.toStdString()));

        // (c) structured plan via the app path: privacy filter -> local adapter, bounded repair, offline fallback.
        auto built = hybridFactory().build(chainOptions());
        if (!built) return built.error();
        built.value()->stateContent(mg::ai::SongContent::noSong());  // the brief of the run
        RecordingProvider rec(*built.value(), llmCfg, policy);
        mg::ai::FallbackReport rep;
        QElapsedTimer t;
        t.start();
        auto plan = mg::ai::planWithStructuredFallback(&rec, b.text.toStdString(), b.seed, &rep, opts);
        r.requestWallMs = t.elapsed();
        r.sends = rec.sends;
        r.attempts = rep.retries.attempts;
        r.repairNeeded = rep.retries.attempts > 1;
        for (const auto& f : rep.retries.failures) r.attemptFailures << q(f);
        if (!plan) {
            r.outcome = "cancelled";
            r.fallbackReason = q(plan.error().code + ": " + plan.error().message);
        } else {
            r.outcome = rep.usedProvider ? "accepted" : "fallback";
            if (!rep.usedProvider) r.fallbackReason = q(rep.note);
            r.llm = composeArm("llm", plan.value(), b, out.runDir);
            r.llm.accepted = rep.usedProvider;
            r.llm.note = q(rep.note);
        }
        // Algorithmic baseline: the offline planner for the same brief and seed (no provider).
        mg::ai::FallbackReport baseRep;
        auto basePlan = mg::ai::planWithStructuredFallback(nullptr, b.text.toStdString(), b.seed, &baseRep, opts);
        if (basePlan) {
            r.baseline = composeArm("baseline", basePlan.value(), b, out.runDir);
            r.baseline.note = q(baseRep.note);
        } else {
            r.baseline.arm = "baseline";
            r.baseline.error = q(basePlan.error().code + ": " + basePlan.error().message);
        }
        e.runs.push_back(std::move(r));
        // Evidence is rewritten after every brief so an interrupted run still leaves its completed part.
        if (auto st = writeEvidence(e, out.runDir); !st) return st.error();
    }
    return out;
}

ArmResult composeArm(const QString& arm, const mg::ai::SongPlan& plan, const Brief& b, const QString& runDir) { return composeArmImpl(arm, plan, b, runDir); }
QJsonObject armToJson(const ArmResult& a) { return armJson(a); }
QString parsedConstraintsFor(const QString& brief) { return describeConstraints(mg::ai::compilePrompt(brief.toStdString())); }

}  // namespace mghybrid
