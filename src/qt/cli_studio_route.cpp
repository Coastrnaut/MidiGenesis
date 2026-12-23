// MG-3588: the studio's opt-in, announced Claude Code CLI route (see the header and
// specs/3588-mg-3588-studio-cli-backend). One send at a time; the guard runs at Send and again immediately before the
// program starts; nothing is resent and nothing else runs in its place.
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/ai/live_call_guard.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimeZone>

#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/proof_budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/provider_factory.h"

namespace mg::qt {

using namespace mg::ai;

namespace {
// MG-3592 SC-003: the privacy policy of the route's sends. The usual redaction applies, but no turn is cut below the
// route's own size limit (an over-limit request is refused in prepare, never cut), so the preview, made with the same
// policy, is byte for byte what the program receives.
mg::ai::PrivacyPolicy routePolicy(std::int64_t sizeLimitBytes) {
    mg::ai::PrivacyPolicy p = defaultPrivacyPolicy();
    p.maxTurnChars = std::max<std::size_t>(p.maxTurnChars, static_cast<std::size_t>(std::max<std::int64_t>(sizeLimitBytes, 0)));
    return p;
}


std::string sha256(const std::string& s) {
    return QCryptographicHash::hash(QByteArray(s.data(), static_cast<qsizetype>(s.size())), QCryptographicHash::Sha256)
        .toHex()
        .toStdString();
}

std::string isoTime(std::int64_t secs) {
    return QDateTime::fromSecsSinceEpoch(secs, QTimeZone::UTC).toString(Qt::ISODate).toStdString();
}

std::filesystem::path toPath(const QString& s) {
#if defined(_WIN32)
    return std::filesystem::path(s.toStdWString());
#else
    return std::filesystem::path(s.toStdString());
#endif
}

// The flag list for the record: every argument, except that the value after --system-prompt is replaced by its hash
// (the prompt text is outbound content, recorded only as a hash).
JsonArray recordFlags(const std::vector<std::string>& args) {
    JsonArray out;
    for (std::size_t i = 0; i < args.size(); ++i) {
        out.push_back(Json(args[i]));
        if (args[i] == "--system-prompt" && i + 1 < args.size()) {
            out.push_back(Json("sha256:" + sha256(args[i + 1])));
            ++i;
        }
    }
    return out;
}

bool appendLine(const QString& file, const std::string& line) {
    QDir().mkpath(QFileInfo(file).absolutePath());
    QFile f(file);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Append)) return false;
    const QByteArray b = QByteArray::fromStdString(line + "\n");
    const bool ok = f.write(b) == b.size() && f.flush();
    f.close();
    return ok;
}

// MG-4067: a started send that returned no usable reply keeps what arrived in the song's provider folder (local, never in
// the portable archive): a complete reply left unused by Cancel goes into the call's reply file, and the raw stream into
// the call's stream file. The call record names how the reply was kept and the stream file. Nothing is sent again.
bool writeProviderFile(const QString& path, const std::string& bytes) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QByteArray::fromStdString(bytes));
    return f.commit();
}
void keepCliReplyAndStream(CliSendOutcome& out, const ClaudeCodeCliProvider* cli, const Json& cell, const QString& folder) {
    JsonObject rec = out.callRecord.asObject();
    if (cell.isObject() && cell.contains("reply_kept")) rec["reply_kept"] = cell["reply_kept"];
    if (cli && !out.response.ok) {
        const QString base = QStringLiteral("replies/call-%1").arg(out.callNumber);
        if (!cli->lastKeptReply().empty() && out.replyPath.isEmpty()) {
            const QString path = QDir(folder).filePath(base + QStringLiteral(".txt"));
            if (writeProviderFile(path, cli->lastKeptReply())) out.replyPath = path;
        }
        if (!cli->lastRawStream().empty()) {
            const QString path = QDir(folder).filePath(base + QStringLiteral(".stream.jsonl"));
            if (writeProviderFile(path, cli->lastRawStream())) {
                out.streamPath = path;
                rec["stream_path"] = (base + QStringLiteral(".stream.jsonl")).toStdString();
            }
        }
    }
    out.callRecord = Json(std::move(rec));
}

}  // namespace

CliStudioRoute::CliStudioRoute(QString settingsFile, QString dataDir)
    : settingsFile_(std::move(settingsFile)), dataDir_(std::move(dataDir)) {
}

CliStudioRoute::~CliStudioRoute() = default;

std::int64_t CliStudioRoute::now() const { return clock_ ? clock_() : QDateTime::currentSecsSinceEpoch(); }

QString CliStudioRoute::proofBudgetFile() const { return QDir(dataDir_).filePath(QStringLiteral("proof-budget.jsonl")); }

QString CliStudioRoute::providerFolder(const QString& projectDir) {
    return QDir(projectDir).filePath(QStringLiteral("provider/claude-cli"));
}

Status CliStudioRoute::load() {
    QFile f(settingsFile_);
    if (!f.exists()) return Unit{};
    if (!f.open(QIODevice::ReadOnly)) return Error{"cli.settings.unreadable", "the Claude Code route settings cannot be read"};
    auto j = Json::parse(f.readAll().toStdString());
    if (!j || !j.value().isObject() || j.value()["schema"].asString() != "mg.studio_cli_route/1")
        return Error{"cli.settings.unreadable", "the Claude Code route settings do not read"};
    const Json& o = j.value();
    CliRouteState s;
    s.chosen = o["chosen"].asBool(false);
    s.programPath = QString::fromStdString(o["program_path"].asString());
    s.settings.model = o["model"].asString("");
    s.settings.effort = o["effort"].asString();
    s.settings.pauseLimitPercent = o["pause_limit_percent"].asDouble(kCliDefaultPauseLimitPercent);
    if (o["personal_call_cap"].isNumber()) s.settings.personalCallCap = static_cast<int>(o["personal_call_cap"].asInt());
    const auto proof = parseProofRun(o["proof_run"].asString("none"));
    s.settings.proofRun = proof ? *proof : ProofRun::None;
    s.settings.sizeLimitBytes = o["size_limit_bytes"].asInt(kCliMaxRequestBytes);
    s.personalCallsStarted = o["personal_calls_started"].asInt(0);
    if (o["consents"].isObject())
        for (const auto& [pid, c] : o["consents"].asObject())
            s.consents[pid] = CliConsentEntry{c["cli_version"].asString(), c["model"].asString(), c["accepted_at"].asString(),
                                              c["wording_sha256"].asString(), c["withdrawn"].asBool(false)};
    if (o["settings_log"].isArray())
        for (const auto& l : o["settings_log"].asArray()) settingsLog_ << QString::fromStdString(l.asString());
    if (auto v = validateCliRouteSettings(s.settings); !v) return v.error();
    state_ = std::move(s);
    return Unit{};
}

Status CliStudioRoute::save() const {
    JsonObject consents;
    for (const auto& [pid, c] : state_.consents)
        consents[pid] = Json(JsonObject{{"cli_version", c.cliVersion},
                                        {"model", c.model},
                                        {"accepted_at", c.acceptedAt},
                                        {"wording_sha256", c.wordingSha256},
                                        {"withdrawn", c.withdrawn}});
    JsonArray log;
    for (const auto& l : settingsLog_) log.push_back(Json(l.toStdString()));
    const auto& st = state_.settings;
    const Json o(JsonObject{{"schema", "mg.studio_cli_route/1"},
                            {"chosen", state_.chosen},
                            {"program_path", state_.programPath.toStdString()},
                            {"model", st.model},
                            {"effort", st.effort},
                            {"pause_limit_percent", st.pauseLimitPercent},
                            {"personal_call_cap", st.personalCallCap ? Json(*st.personalCallCap) : Json(nullptr)},
                            {"proof_run", proofRunName(st.proofRun)},
                            {"size_limit_bytes", st.sizeLimitBytes},
                            {"personal_calls_started", state_.personalCallsStarted},
                            {"consents", Json(std::move(consents))},
                            {"settings_log", Json(std::move(log))}});
    QDir().mkpath(QFileInfo(settingsFile_).absolutePath());
    QSaveFile f(settingsFile_);
    if (!f.open(QIODevice::WriteOnly)) return Error{"cli.settings.write", "the Claude Code route settings cannot be saved"};
    f.write(QByteArray::fromStdString(o.dump(2) + "\n"));
    if (!f.commit()) return Error{"cli.settings.write", "the Claude Code route settings cannot be saved"};
    return Unit{};
}

Status CliStudioRoute::choose(bool on) {
    state_.chosen = on;
    settingsLog_ << QStringLiteral("%1 backend %2 by the person")
                        .arg(QString::fromStdString(isoTime(now())), on ? QStringLiteral("chosen") : QStringLiteral("turned off"));
    return save();
}

Status CliStudioRoute::setSettings(const CliRouteSettings& s) {
    if (auto v = validateCliRouteSettings(s); !v) return v.error();
    if (s.personalCallCap != state_.settings.personalCallCap)
        settingsLog_ << QStringLiteral("%1 personal call cap %2 -> %3")
                            .arg(QString::fromStdString(isoTime(now())),
                                 state_.settings.personalCallCap ? QString::number(*state_.settings.personalCallCap) : QStringLiteral("none"),
                                 s.personalCallCap ? QString::number(*s.personalCallCap) : QStringLiteral("none"));
    if (s.proofRun != ProofRun::None && s.proofRun != state_.settings.proofRun) {
        // Choosing a proof run creates the record once; afterwards a missing record refuses cli.proof.budget_unknown.
        if (auto i = initProofBudget(toPath(proofBudgetFile())); !i) return i.error();
        settingsLog_ << QStringLiteral("%1 proof run %2").arg(QString::fromStdString(isoTime(now())),
                                                              QString::fromStdString(proofRunName(s.proofRun)));
    }
    state_.settings = s;
    return save();
}

void CliStudioRoute::setProgram(std::optional<CliProgram> p) {
    program_ = std::move(p);
    if (program_ && !program_->fake && program_->program != state_.programPath) {
        state_.programPath = program_->program;
        (void)save();
    }
}

std::optional<CliProgram> CliStudioRoute::findProgram(const QString& givenPath) {
    QString path = givenPath.trimmed();
    if (path.isEmpty()) path = QStandardPaths::findExecutable(QStringLiteral("claude"));
    if (path.isEmpty() || !QFileInfo(path).isFile()) return std::nullopt;
    // MG-3774: the version probe starts the program too; with MG_NO_LIVE_CALLS=1 only a planted stand-in may start
    // (the refusal line is written to standard error).
    if (cliLiveCallRefusal(path)) return std::nullopt;
    QProcess p;
    p.setProgram(path);
    p.setArguments({QStringLiteral("--version")});
    p.start();
    if (!p.waitForStarted(10000) || !p.waitForFinished(20000) || p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
        p.kill();
        p.waitForFinished(2000);
        return std::nullopt;
    }
    // Claude Code answers "2.1.332 (Claude Code)"; the arm and the records name the version token only.
    const std::string version =
        ai::cliVersionToken(QString::fromUtf8(p.readAllStandardOutput()).trimmed().split(QLatin1Char('\n')).value(0).toStdString());
    if (version.empty()) return std::nullopt;
    CliProgram prog;
    prog.program = QFileInfo(path).absoluteFilePath();
    prog.cliVersion = version;
    (void)probeHelp(prog);  // MG-3915: effort support only; an unreadable help leaves it off (the factory then refuses)
    return prog;
}

bool CliStudioRoute::probeHelp(CliProgram& prog) {
    prog.helpRead = false;
    prog.support.effort = false;
    prog.support.effortLevels.clear();
    if (prog.program.isEmpty() || cliLiveCallRefusal(prog.program)) return false;
    QProcess p;
    p.setProgram(prog.program);
    p.setArguments(QStringList(prog.prefixArgs) << QStringLiteral("--help"));
    if (!prog.extraEnv.empty()) {  // the fake's replay settings (test seam); credential names never pass
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        for (const auto& [k, v] : prog.extraEnv)
            if (!ai::isCredentialVariable(k)) env.insert(QString::fromStdString(k), QString::fromStdString(v));
        p.setProcessEnvironment(env);
    }
    p.start();
    if (!p.waitForStarted(10000) || !p.waitForFinished(20000) || p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
        p.kill();
        p.waitForFinished(2000);
        return false;
    }
    const std::string help = p.readAllStandardOutput().left(1 << 20).toStdString();
    if (help.find_first_not_of(" \t\r\n") == std::string::npos) return false;
    const ai::CliFlagReport report = ai::checkCliHelp(help, prog.fake);
    prog.helpRead = true;
    prog.support.effort = report.mayPass("--effort");
    if (prog.support.effort) prog.support.effortLevels = ai::cliEffortLevels(help);
    return true;
}

bool CliStudioRoute::ensureProgram() {
    if (!state_.chosen) return false;
    if (!program_ && offlineChosen()) return false;  // MG-4104: looking for the program starts it (--version, --help)
    if (!program_) setProgram(findProgram(state_.programPath));
    return program_.has_value();
}

QString CliStudioRoute::announcement() const {
    if (!state_.chosen) return {};
    if (!program_) return QString::fromUtf8(kCliNotConnectedText);
    return QStringLiteral("%1 %2").arg(QString::fromUtf8(kCliRouteLabel), QString::fromStdString(program_->cliVersion)).trimmed();
}

QString CliStudioRoute::consentWording(const QString& cliVersion, const QString& model) {
    return QStringLiteral(
               "Use Claude Code (subscription), version %1, model %2, for this project. Each send runs Claude Code on your "
               "Claude subscription: the text shown in the send preview (the instructions and your song text) leaves this "
               "computer. Before every send you see that text, your five-hour and weekly usage and the calls left. The usage "
               "guard pauses at your five-hour limit (95% unless you set it lower) and stops at 100% of the week. Nothing is "
               "sent without your Send, nothing is resent, and no other AI is used in its place. MidiGenesis never reads "
               "Claude Code's sign-in.")
        .arg(cliVersion, model);
}

bool CliStudioRoute::hasConsent(const std::string& projectId) const {
    auto it = state_.consents.find(projectId);
    if (it == state_.consents.end() || it->second.withdrawn || !program_) return false;
    return ai::sameCliVersion(it->second.cliVersion, program_->cliVersion) && it->second.model == state_.settings.model;
}

Status CliStudioRoute::recordConsent(const std::string& projectId) {
    if (!program_) return Error{"cli.not_connected", kCliNotConnectedText};
    const QString wording = consentWording(QString::fromStdString(program_->cliVersion), QString::fromStdString(state_.settings.model));
    state_.consents[projectId] = CliConsentEntry{program_->cliVersion, state_.settings.model, isoTime(now()),
                                                 sha256(wording.toStdString()), false};
    return save();
}

Status CliStudioRoute::withdrawAllConsent() {
    for (auto& [pid, c] : state_.consents) c.withdrawn = true;
    settingsLog_ << QStringLiteral("%1 consent withdrawn for every project").arg(QString::fromStdString(isoTime(now())));
    return save();
}

std::optional<Error> offlineRefusal(const std::function<bool()>& offline) {
    if (!offline || !offline()) return std::nullopt;
    return Error{"net.offline",
                 "networking is off (offline mode), so Claude Code was not started and nothing was sent; to use it again choose "
                 "Local only or Approved remote in Models > Network mode"};  // MG-4110: host and LAN edits store no mode
}

Result<CliSendPreview> CliStudioRoute::prepare(const std::string& projectId, const QString& projectDir, const std::string& verb,
                                               const std::string& system, const std::string& user) const {
    if (auto off = offlineRefusal(offline_)) return *off;  // MG-4104: before the preview
    if (!state_.chosen) return Error{"route.not_chosen", "Claude Code is not the chosen AI; nothing was prepared"};
    if (!program_) return Error{"cli.not_connected", kCliNotConnectedText};
    // No model id is built into the product (the CLI needs a full id, never an alias): the person enters it once.
    if (state_.settings.model.empty())
        return Error{"cli.model_missing", "enter the Claude Code model id (a full id starting with claude-) in AI settings > Claude Code; nothing was prepared"};
    CliSendPreview p;
    p.projectId = projectId;
    p.projectDir = projectDir;
    p.verb = verb;
    const auto rawBytes = static_cast<std::int64_t>(system.size() + user.size());
    if (rawBytes > state_.settings.sizeLimitBytes)
        return Error{"cli.request_too_large", "the request has " + std::to_string(rawBytes) + " bytes, over the limit of " +
                                                  std::to_string(state_.settings.sizeLimitBytes) + "; nothing was prepared"};
    {  // the preview shows the text after the send's own privacy filter: exactly what is transmitted
        StructuredRequest r;
        r.system = system;
        r.turns = {ChatTurn{"user", user, {}, {}}};
        const auto clean = sanitizeRequest(std::move(r), routePolicy(state_.settings.sizeLimitBytes), nullptr);
        p.system = clean.system;
        p.user = clean.turns.empty() ? std::string() : clean.turns.front().text;
    }
    p.bytes = static_cast<std::int64_t>(p.system.size() + p.user.size());
    if (p.bytes > state_.settings.sizeLimitBytes)
        return Error{"cli.request_too_large", "the request has " + std::to_string(p.bytes) + " bytes, over the limit of " +
                                                  std::to_string(state_.settings.sizeLimitBytes) + "; nothing was prepared"};
    p.outboundSha256 = sha256(p.transmittedText());
    p.model = state_.settings.model;
    p.cliVersion = program_->cliVersion;
    p.proofRun = state_.settings.proofRun;
    std::vector<ProofBudgetRow> rows;
    if (p.proofRun != ProofRun::None)
        if (auto r = readProofBudget(toPath(proofBudgetFile()), false); r) rows = std::move(r).take();
    p.callsLeft = callsLeft(state_.settings, state_.personalCallsStarted, rows);
    p.networkModeChosen = !modeChosen_ || modeChosen_();  // MG-4110
    return p;
}

SendFacts CliStudioRoute::facts(const CliSendPreview& p, const std::optional<UsageReading>& reading,
                                const std::vector<std::string>& args, const std::vector<std::string>& apiKeyNames) const {
    SendFacts f;
    auto it = state_.consents.find(p.projectId);
    if (it != state_.consents.end())
        f.consent = CliConsentRecord{true, it->second.withdrawn, it->second.cliVersion, it->second.model};
    f.cliVersion = program_ ? program_->cliVersion : std::string{};
    f.apiKeyVariables = apiKeyNames;
    f.args = args;
    f.userTextBytes = p.bytes;
    f.settings = state_.settings;
    f.reading = reading;
    f.lastSendStartedAt = lastSendStartedAt_;
    if (state_.settings.proofRun != ProofRun::None) {
        if (auto r = readProofBudget(toPath(proofBudgetFile()), false); r) f.proofRows = std::move(r).take();
    }
    f.personalCallsStarted = state_.personalCallsStarted;
    f.now = now();
    f.sessionStopped = sessionStopped_;
    return f;
}

void CliStudioRoute::applyDecision(const GuardDecision& d) {
    if (d.setsSessionStop) sessionStopped_ = true;
    if (d.clearsSessionStop) sessionStopped_ = false;
}

void CliStudioRoute::logRefusal(const CliSendPreview& p, const GuardDecision& d, const std::string& authMode,
                                const std::vector<std::string>& names) const {
    if (p.projectDir.isEmpty()) return;
    JsonArray vars;
    for (const auto& n : names) vars.push_back(Json(n));
    appendLine(QDir(providerFolder(p.projectDir)).filePath(QStringLiteral("refusals.jsonl")),
               Json(JsonObject{{"schema", "mg.studio_cli_refusal/1"},
                               {"at", isoTime(now())},
                               {"code", d.code},
                               {"auth_mode", authMode.empty() ? std::string("not checked") : authMode},
                               {"api_key_variables", Json(std::move(vars))},
                               {"verb", p.verb}})
                   .dump());
}

void CliStudioRoute::recordRefusal(const CliSendPreview& p, const GuardDecision& d) {
    if (d.allow) return;
    applyDecision(d);  // GUI thread, as send()'s own refusals
    std::vector<std::string> names;
    if (program_) {
        const EnvMap parent = program_->environmentSource ? program_->environmentSource() : processEnvironmentMap();
        names = apiKeyVariables(parent, program_->extraEnv);
    }
    logRefusal(p, d, {}, names);
}

GuardDecision CliStudioRoute::check(const CliSendPreview& p, const std::optional<UsageReading>& reading) const {
    if (!program_) {
        GuardDecision d;
        d.code = "cli.not_connected";
        d.message = kCliNotConnectedText;
        return d;
    }
    const EnvMap parent = program_->environmentSource ? program_->environmentSource() : processEnvironmentMap();
    return decideSend(facts(p, reading, {}, apiKeyVariables(parent, program_->extraEnv)));
}

void CliStudioRoute::cancel() {
    std::lock_guard lock(m_);
    if (current_) current_->cancel();
}

CliSendOutcome CliStudioRoute::send(const CliSendPreview& p, const std::optional<UsageReading>& reading) {
    CliSendOutcome out;
    if (sending_.exchange(true)) {
        out.decision.code = "cli.busy";
        out.decision.message = "another Claude Code send is running; nothing was started";
        return out;
    }
    struct Done {
        std::atomic<bool>& f;
        ~Done() { f = false; }
    } done{sending_};
    if (auto off = offlineRefusal(offline_)) {  // MG-4104: a preview made before Offline was chosen starts nothing
        out.decision.code = off->code;
        out.decision.message = off->message;
        return out;
    }
    if (!state_.chosen || !program_) {
        out.decision.code = state_.chosen ? "cli.not_connected" : "route.not_chosen";
        out.decision.message = state_.chosen ? kCliNotConnectedText : "Claude Code is not the chosen AI; nothing was started";
        return out;
    }
    const CliProgram prog = *program_;
    auto envNames = [&prog] {
        const EnvMap parent = prog.environmentSource ? prog.environmentSource() : processEnvironmentMap();
        return apiKeyVariables(parent, prog.extraEnv);
    };
    // 1. At Send.
    {
        const auto names = envNames();
        out.decision = decideSend(facts(p, reading, {}, names));
        if (!out.decision.allow) {
            applyDecision(out.decision);
            logRefusal(p, out.decision, {}, names);
            return out;
        }
    }

    bool started = false;
    std::int64_t startedAt = 0;
    std::vector<std::string> sentArgs;
    std::string authMode;
    ClaudeCodeCliConfig cfg;
    cfg.run.program = prog.program;
    cfg.run.programPrefixArgs = prog.prefixArgs;
    cfg.run.cliVersion = prog.cliVersion;
    cfg.run.workRoot = prog.workRoot;
    cfg.run.timeoutMs = prog.timeoutMs;
    cfg.run.idleTimeoutMs = prog.idleTimeoutMs;
    cfg.run.extraEnv = prog.extraEnv;
    cfg.run.environmentSource = prog.environmentSource;
    // 2. Immediately before the start: the guard again, then the proof budget row and the counter (written first, so
    //    a started send always counts, even after a crash).
    std::string transmittedSha;
    cfg.run.checkTransmitted = [&](const std::string& transmitted) -> ProviderFailure {
        transmittedSha = sha256(transmitted);
        if (transmittedSha == p.outboundSha256) return ProviderFailure{};
        GuardDecision d;
        d.code = "cli.preview_mismatch";
        d.message = "the text about to be sent differs from the text the preview showed; nothing was started";
        out.decision = d;
        logRefusal(p, d, {}, envNames());
        return makeFailure(FailureKind::PolicyRefused, d.code, d.message);
    };
    cfg.run.beforeStart = [&](const std::vector<std::string>& args, const std::string& auth) -> ProviderFailure {
        const auto names = envNames();
        GuardDecision d = decideSend(facts(p, reading, args, names));
        if (!d.allow) {
            applyDecision(d);
            logRefusal(p, d, auth, names);
            out.decision = d;
            return makeFailure(FailureKind::PolicyRefused, d.code, d.message);
        }
        applyDecision(d);
        const std::int64_t t = now();
        const std::int64_t call = state_.personalCallsStarted + 1;
        if (state_.settings.proofRun != ProofRun::None && !prog.fake) {
            if (auto w = appendProofBudgetRow(toPath(proofBudgetFile()), ProofBudgetRow{state_.settings.proofRun, p.projectId, call, t}); !w) {
                GuardDecision u;
                u.code = "cli.proof.budget_unknown";
                u.message = "the proof budget record could not be written; nothing was started";
                out.decision = u;
                logRefusal(p, u, auth, names);
                return makeFailure(FailureKind::PolicyRefused, u.code, u.message);
            }
        }
        state_.personalCallsStarted = call;
        if (auto s = save(); !s) {
            // The counter could not be saved: still counted in memory; the attempt goes ahead only when the record of
            // a proof run was written (above). Outside a proof run the personal cap is refused rather than lost.
            GuardDecision u;
            u.code = "cli.settings.write";
            u.message = "the call counter could not be saved; nothing was started";
            out.decision = u;
            return makeFailure(FailureKind::PolicyRefused, u.code, u.message);
        }
        lastSendStartedAt_ = t;
        startedAt = t;
        out.callNumber = call;
        out.decision = d;
        sentArgs = args;
        authMode = auth;
        started = true;
        ++programStarts_;
        return ProviderFailure{};
    };
    cfg.model = QString::fromStdString(state_.settings.model);
    cfg.maxTokens = prog.maxOutputTokens;
    cfg.effort = QString::fromStdString(state_.settings.effort);
    cfg.support = prog.support;
    const std::string pid = p.projectId;
    cfg.consent = [this, pid] { return hasConsent(pid); };
    cfg.fake = prog.fake;
    cfg.cliVersion = prog.cliVersion;

    ProviderChainOptions o;
    o.entry = ProviderEntryPoint::StudioClaudeCli;
    o.claudeCli = cfg;
    o.privacy = routePolicy(state_.settings.sizeLimitBytes);
    ProviderFactory factory;
    auto chain = factory.build(std::move(o));
    if (!chain) {
        out.decision = GuardDecision{};
        out.decision.code = chain.error().code;
        out.decision.message = chain.error().message;
        return out;
    }
    std::shared_ptr<ProviderChain> live(std::move(chain).take());
    {
        std::lock_guard lock(m_);
        current_ = live;
    }
    StructuredRequest req;
    req.model = state_.settings.model;
    req.system = p.system;
    req.turns = {ChatTurn{"user", p.user, {}, {}}};
    req.maxTokens = prog.maxOutputTokens;
    out.response = live->send(req);
    {
        std::lock_guard lock(m_);
        current_.reset();
    }
    out.started = started;
    if (!started) {
        if (out.decision.allow) {  // refused inside the provider (consent, preflight, flags) before the start
            out.decision.allow = false;
            out.decision.code = out.response.failure.code;
            out.decision.message = out.response.failure.message;
            logRefusal(p, out.decision, authMode, envNames());
        }
        return out;
    }
    Json cell;
    if (auto* cli = dynamic_cast<ClaudeCodeCliProvider*>(&live->adapter())) {
        cell = cli->lastCellRecord();
        out.stoppedWithReply = !cli->lastKeptReply().empty();
    }
    const std::string replySha = out.response.text.empty() ? std::string{} : sha256(out.response.text);
    const QString folder = providerFolder(p.projectDir);
    if (!p.projectDir.isEmpty()) {
        if (!out.response.text.empty()) {
            out.replyPath = QDir(folder).filePath(QStringLiteral("replies/call-%1.txt").arg(out.callNumber));
            QDir().mkpath(QFileInfo(out.replyPath).absolutePath());
            QSaveFile rf(out.replyPath);
            if (rf.open(QIODevice::WriteOnly)) {
                rf.write(QByteArray::fromStdString(out.response.text));
                if (!rf.commit()) out.replyPath.clear();
            } else {
                out.replyPath.clear();
            }
        }
    }
    UsageReading r = reading ? *reading : UsageReading{};
    out.callRecord = studioCliCallRecord(p, out.callNumber, r, cell, replySha, out.response.ok ? std::string{} : out.response.failure.code,
                                         state_.settings.effort, startedAt);
    // Fields known only here: the full flag list (system prompt as a hash) and the auth mode of this start.
    JsonObject rec = out.callRecord.asObject();
    rec["flags"] = Json(recordFlags(sentArgs));
    rec["auth_mode"] = authMode;
    // The bytes the invoker actually wrote (system prompt argument + blank line + standard input), hashed where they are
    // written, so a record shows when they ever differ from the preview (MG-3592 SC-003; a mismatch is refused).
    rec["sent_sha256"] = transmittedSha;  // the bytes the invoker wrote (stdin plus the --system-prompt value)
    out.callRecord = Json(std::move(rec));
    if (!p.projectDir.isEmpty()) keepCliReplyAndStream(out, dynamic_cast<ClaudeCodeCliProvider*>(&live->adapter()), cell, folder);  // MG-4067
    if (!p.projectDir.isEmpty()) appendLine(QDir(folder).filePath(QStringLiteral("calls.jsonl")), out.callRecord.dump());
    return out;
}

Json studioCliCallRecord(const CliSendPreview& p, std::int64_t callNumber, const UsageReading& reading, const Json& cell,
                         const std::string& replySha256, const std::string& failureCode, const std::string& effort,
                         std::int64_t startedAt) {
    Json usage(JsonObject{{"five_hour_percent", reading.fiveHourReported ? Json(reading.fiveHourPercent) : Json()},
                          {"weekly_percent", reading.weeklyPercent},
                          {"read_at", isoTime(reading.readAt)},
                          {"age_seconds", startedAt - reading.readAt},
                          {"source", reading.source}});
    if (!reading.fiveHourReported) usage["five_hour_reported"] = Json(false);  // MG-3769: a weekly-only report
    return Json(JsonObject{
        {"schema", "mg.studio_cli_call/1"},
        {"call_number", callNumber},
        {"project_id", p.projectId},
        {"verb", p.verb},
        {"proof_run", proofRunName(p.proofRun)},
        {"cli_version", p.cliVersion},
        {"flags", Json::array()},
        {"auth_mode", cell["auth_mode"].asString()},
        {"model", p.model},
        {"effort", effort},
        {"usage", usage},
        {"outbound_sha256", p.outboundSha256},
        {"outbound_bytes", p.bytes},
        {"reply_sha256", replySha256},
        {"started_at", isoTime(startedAt)},
        {"run_end", cell["run_end"].asString()},
        {"failure_code", failureCode},
        {"mock", cell["mock"].asBool(false)},
        {"argv_sha256", cell["argv_sha256"].asString()},
        {"binary_sha256", cell["binary_sha256"].asString()},
        {"stdout_sha256", cell["stdout_sha256"].asString()},
    });
}

QString CliStudioRoute::usageLogFile() const { return QDir(dataDir_).filePath(QStringLiteral("usage-log.jsonl")); }

Result<UsageReading> CliStudioRoute::readUsage(std::optional<std::int64_t> delivered) {
    const std::int64_t at = now();
    std::vector<std::string> names;
    std::string rawFile;
    std::optional<int> exitCode;  // MG-3908: logged on the read's line
    lastUsageRawFile_.clear();
    Result<UsageReading> r = Error{"cli.usage.reader_failed", "Claude Code was not found"};
    if (auto off = offlineRefusal(offline_)) {
        r = *off;  // MG-4104: reading the usage starts Claude Code (`-p /usage`); while Offline nothing is started
    } else if (program_) {
        const EnvMap parent = program_->environmentSource ? program_->environmentSource() : processEnvironmentMap();
        names = apiKeyVariables(parent, program_->extraEnv);
        if (!names.empty()) {
            r = Error{"cli.usage.api_key_set", "an API-key variable is set, so Claude Code would not use the subscription; nothing was started"};
        } else {
            // MG-3773: reads on one machine take turns, so two runs asking at once do not clash; a holder that ended
            // frees the lock (stale time 0: only a dead holder's lock is taken over). Past 120 s it reads anyway.
            QLockFile turn(QDir(QDir::tempPath()).filePath(QStringLiteral("midigenesis-claude-usage.lock")));
            turn.setStaleLockTime(0);
            (void)turn.tryLock(120 * 1000);
            // MG-3774 AC-3: the full argument list (prefix arguments included) holds -p once, followed by exactly
            // /usage; it is given to the program as a list (QProcess: no shell, no command string built here).
            std::vector<std::string> argv;
            for (const auto& a : program_->prefixArgs) argv.push_back(a.toStdString());
            for (const auto& a : usageReportArgs()) argv.push_back(a);
            const std::optional<Error> badArg = checkUsageReportArgs(argv);
            // MG-3774 AC-1: with MG_NO_LIVE_CALLS=1 only a planted stand-in may start.
            const std::optional<Error> live = badArg ? std::nullopt : cliLiveCallRefusal(program_->program);
            QProcess p;
            bool started = false;
            if (!badArg && !live) {
                QProcessEnvironment env;
                for (const auto& [k, v] : buildCliEnvironment(parent, program_->extraEnv, 0))
                    env.insert(QString::fromStdString(k), QString::fromStdString(v));
                p.setProcessEnvironment(env);
                QStringList args;
                for (const auto& a : argv) args << QString::fromStdString(a);
                p.setProgram(program_->program);
                p.setArguments(args);
                p.start();
                started = p.waitForStarted(10000);
                if (started) p.closeWriteChannel();
            }
            if (badArg) {
                r = *badArg;
            } else if (live) {
                r = *live;
            } else if (!started) {
                r = Error{"cli.usage.reader_failed", "Claude Code could not be started"};
            } else if (!p.waitForFinished(usageTimeoutMs_)) {
                p.kill();  // never left running (FR-011)
                p.waitForFinished(5000);
                r = Error{"cli.usage.reader_failed",
                          "Claude Code's usage report gave no answer within " + std::to_string(usageTimeoutMs_ / 1000) + " seconds"};
            } else if (p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
                r = Error{"cli.usage.reader_failed", "the usage command failed (exit " + std::to_string(p.exitCode()) + ")"};
            } else {
                const std::string report = p.readAllStandardOutput().toStdString();
                r = parseUsageReport(report, at);  // the text itself is not kept, unless asked (MG-3773)
                if (!r.ok() && keepRawUsage_) {
                    const std::string base = ai::usageRawFileName(at);
                    std::string name = base;
                    for (int n = 2; QFileInfo::exists(QDir(dataDir_).filePath(QString::fromStdString(name))) && n < 1000; ++n)
                        name = base.substr(0, base.size() - 4) + "-" + std::to_string(n) + ".txt";
                    QSaveFile f(QDir(dataDir_).filePath(QString::fromStdString(name)));
                    const std::string masked = ai::maskUsageReport(report);
                    if (f.open(QIODevice::WriteOnly) && f.write(masked.data(), static_cast<qint64>(masked.size())) ==
                                                                static_cast<qint64>(masked.size()) && f.commit())
                        rawFile = name;
                }
            }
            // MG-3908: the exit code of a run that ended normally (a time-out kill or no start leaves it null).
            if (started && p.state() == QProcess::NotRunning && p.exitStatus() == QProcess::NormalExit) exitCode = p.exitCode();
        }
    }
    lastUsageRawFile_ = rawFile;
    if (!appendLine(usageLogFile(), usageLogEntry(r, at, delivered, names, rawFile, exitCode).dump())) {
        return Error{"cli.usage.log_unwritable", "the usage reading could not be recorded; sends pause until it can be"};
    }
    return r;
}

}  // namespace mg::qt
