// MG-3588: the studio's opt-in, announced Claude Code CLI route (see the header and
// specs/3588-mg-3588-studio-cli-backend). One send at a time; the guard runs at Send and again immediately before the
// program starts; nothing is resent and nothing else runs in its place.
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/ai/live_call_guard.h"

#include <QCryptographicHash>
#include <atomic>
#include <QCoreApplication>
#include <algorithm>
#include <set>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QThread>
#include <QElapsedTimer>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimeZone>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/proof_budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/offline_watch.h"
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

// MG-4067: a started send that returned no usable reply keeps what arrived in the data folder, under the song's id (local, never
// in the song or the portable archive): a complete reply left unused by Cancel goes into the call's reply file, and the raw stream into
// the call's stream file. The call record names how the reply was kept and the stream file. Nothing is sent again.
void keepCliReplyAndStream(CliSendOutcome& out, const ClaudeCodeCliProvider* cli, const Json& cell, const QString& folder) {
    JsonObject rec = out.callRecord.asObject();
    if (cell.isObject() && cell.contains("reply_kept")) rec["reply_kept"] = cell["reply_kept"];
    if (cli && !out.response.ok) {
        if (!cli->lastKeptReply().empty() && out.replyPath.isEmpty())
            out.replyPath = keepNewCallFile(folder, out.callNumber, QStringLiteral(".txt"), cli->lastKeptReply());
        if (!cli->lastRawStream().empty())
            out.streamPath = keepNewCallFile(folder, out.callNumber, QStringLiteral(".stream.jsonl"), cli->lastRawStream());
    }
    // MG-4373: the names of the files really written, which need not be call-N.
    if (!out.replyPath.isEmpty()) rec["reply_path"] = ("replies/" + QFileInfo(out.replyPath).fileName()).toStdString();
    if (!out.streamPath.isEmpty()) rec["stream_path"] = ("replies/" + QFileInfo(out.streamPath).fileName()).toStdString();
    out.callRecord = Json(std::move(rec));
}

}  // namespace

QString keepNewCallFile(const QString& folder, std::int64_t callNumber, const QString& ending, const std::string& bytes) {
    const QDir dir(QDir(folder).filePath(QStringLiteral("replies")));
    QDir().mkpath(dir.path());
    const QByteArray b = QByteArray::fromStdString(bytes);
    for (int n = 1;; ++n) {
        const QString name = n == 1 ? QStringLiteral("call-%1").arg(callNumber) : QStringLiteral("call-%1-%2").arg(callNumber).arg(n);
        QFile f(dir.filePath(name + ending));
        if (!f.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {  // one step: creates the file, or fails when there is one
            if (QFileInfo::exists(f.fileName())) continue;
            return {};  // the folder cannot be written
        }
        const bool whole = f.write(b) == b.size() && f.flush();
        f.close();
        if (whole && f.error() == QFileDevice::NoError) return f.fileName();
        f.remove();  // this call's own incomplete file
        return {};
    }
}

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
    program_ = std::move(p);  // MG-4116: nothing is started here; prepare and send ask the program (confirmProgram)
    if (program_ && !program_->fake && program_->program != state_.programPath) {
        state_.programPath = program_->program;
        (void)save();
    }
}

namespace {

// Starts the program for one short question about itself (`--version` or `--help`: no prompt, nothing sent to a model) and
// waits for its end. The answer, or empty with `problem` saying why there is none.
std::string askProgram(const CliProgram& prog, const char* question, int limitMs, std::string& problem) {
    QProcess p;
    p.setProgram(prog.program);
    p.setArguments(QStringList(prog.prefixArgs) << QString::fromLatin1(question));
    // MG-4369: the same child environment as a send (CLAUDE_CODE_MAX_RETRIES=0 included), the test seam's extraEnv on top;
    // credential names never pass.
    const EnvMap parent = prog.environmentSource ? prog.environmentSource() : processEnvironmentMap();
    QProcessEnvironment env;
    for (const auto& [k, v] : buildCliEnvironment(parent, prog.extraEnv, 0))
        env.insert(QString::fromStdString(k), QString::fromStdString(v));
    p.setProcessEnvironment(env);
    p.start();
    if (!p.waitForStarted(10000)) {
        problem = "did not start";
    } else if (!p.waitForFinished(limitMs)) {
        problem = "did not end within " + std::to_string(limitMs / 1000) + " s";
    } else if (p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
        problem = "ended with code " + std::to_string(p.exitCode());
    } else {
        const std::string answer = p.readAllStandardOutput().left(1 << 20).toStdString();
        if (answer.find_first_not_of(" \t\r\n") != std::string::npos) return answer;
        problem = "printed nothing";
        return {};
    }
    p.kill();  // the program started here only
    p.waitForFinished(2000);
    return {};
}

// Claude Code answers "2.1.332 (Claude Code)"; the arm and the records name the version token only. Empty: no answer.
std::string askVersion(const CliProgram& prog, std::string& problem) {
    const std::string text = askProgram(prog, "--version", prog.questionMs, problem);
    return ai::cliVersionToken(QString::fromStdString(text).trimmed().split(QLatin1Char('\n')).value(0).toStdString());
}

// A script that starts another file (npm installs `claude.cmd`, or a script beginning with "#!"): an update leaves the
// script itself as it was, so only its version tells that the program changed.
bool startsAnotherFile(const QString& program) {
    const QString end = QFileInfo(program).suffix().toLower();
    if (end == QLatin1String("cmd") || end == QLatin1String("bat") || end == QLatin1String("ps1")) return true;
    QFile f(program);
    return f.open(QIODevice::ReadOnly) && f.read(2) == "#!";
}

}  // namespace

std::optional<CliProgram> CliStudioRoute::findProgram(const QString& givenPath) {
    QString path = givenPath.trimmed();
    if (path.isEmpty()) path = QStandardPaths::findExecutable(QStringLiteral("claude"));
    if (path.isEmpty() || !QFileInfo(path).isFile()) return std::nullopt;
    // MG-3774: the version probe starts the program too; with MG_NO_LIVE_CALLS=1 only a planted stand-in may start
    // (the refusal line is written to standard error).
    if (cliLiveCallRefusal(path)) return std::nullopt;
    CliProgram prog;
    prog.program = QFileInfo(path).absoluteFilePath();
    std::string problem;
    prog.cliVersion = askVersion(prog, problem);
    if (prog.cliVersion.empty()) return std::nullopt;
    (void)probeHelp(prog);  // MG-3915: effort support only; an unreadable help leaves it off (the factory then refuses)
    return prog;
}

namespace {

// MG-4858: a folder of ours in the user's own data, with one name for the studio, the command line and the factory (their program
// names differ). Not the temporary folder: a clean-up empties that one, and on some systems every user can write there.
QString userFolderIn(const QString& dataRoot, const char* name) {
    if (dataRoot.isEmpty()) return {};  // no guess: a folder of its own for each start would hide every hold
    return QDir(dataRoot).filePath(QStringLiteral("MidiGenesis/MidiGenesis Studio/") + QLatin1String(name));
}
QString userClaudeFolder(const char* name) {
    return userFolderIn(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation), name);
}
bool makeOwnFolder(const QString& dir) {
    if (QFileInfo(dir).isDir()) return true;
    if (!QDir().mkpath(dir)) return false;
#ifndef _WIN32
    (void)QFile::setPermissions(dir, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);  // this user only
#endif
    return true;
}

// MG-4116: the stored help of this program file: <store>/<sha256 of the file>-<sha256 of the version text>.txt.
QString storedHelpPath(const CliProgram& prog) {
    if (prog.fake && prog.helpStoreDir.isEmpty()) return {};  // the stand-in uses a store only when a test names one
    if (prog.support.programSha256.empty()) return {};
    const QString dir = prog.helpStoreDir.isEmpty()
                            ? userClaudeFolder("claude-help")  // MG-4858 (MG-4693): never the temporary folder, where another program could plant a text
                            : prog.helpStoreDir;
    if (dir.isEmpty()) return {};
    const QByteArray version = QCryptographicHash::hash(QByteArray::fromStdString(prog.cliVersion), QCryptographicHash::Sha256).toHex();
    return QDir(dir).filePath(QString::fromStdString(prog.support.programSha256) + QLatin1Char('-') + QString::fromLatin1(version) + QStringLiteral(".txt"));
}

}  // namespace

bool CliStudioRoute::probeHelp(CliProgram& prog) {
    prog.helpRead = false;
    prog.support.effort = false;
    prog.support.effortLevels.clear();
    prog.support.helpRead = false;
    prog.support.missingRequired.clear();
    prog.support.helpProblem.clear();
    prog.support.programSha256 = cliBinarySha256(prog.program);  // taken before the help is read: a later change is seen
    prog.helpProbed = true;
    if (prog.program.isEmpty() || cliLiveCallRefusal(prog.program)) return false;
    // MG-4116 (lead ruling 2026-12-23): an unreadable help is read once more; if it still cannot be read, the help stored
    // from the last full read of this program file confirms the flags. With neither, the paths refuse naming each needed
    // flag (cliFlagsRefusal); an unreadable help alone refuses nothing here.
    std::string problem;
    std::string help = askProgram(prog, "--help", prog.questionMs, problem);
    if (help.empty()) help = askProgram(prog, "--help", prog.questionMs, problem);
    const QString stored = storedHelpPath(prog);
    if (!help.empty()) {
        if (!stored.isEmpty() && makeOwnFolder(QFileInfo(stored).absolutePath())) {
            QSaveFile out(stored);
            if (out.open(QIODevice::WriteOnly)) {
                out.write(QByteArray::fromStdString(help));
                (void)out.commit();  // a help that cannot be stored is still used now
            }
        }
    } else if (!stored.isEmpty()) {
        QFile in(stored);
        if (in.open(QIODevice::ReadOnly)) help = in.read(1 << 20).toStdString();
        if (help.find_first_not_of(" \t\r\n") == std::string::npos) help.clear();
    }
    if (help.empty()) {
        prog.support.helpProblem = problem;
        return false;
    }
    const ai::CliFlagReport report = ai::checkCliHelp(help, prog.fake);
    prog.helpRead = true;
    prog.support.helpRead = true;
    prog.support.missingRequired = report.missingRequired;
    prog.support.effort = report.mayPass("--effort");
    if (prog.support.effort) prog.support.effortLevels = ai::cliEffortLevels(help);
    return true;
}

std::optional<Error> CliStudioRoute::confirmProgram(CliProgram& prog, bool usesTools) {
    if (auto live = cliLiveCallRefusal(prog.program)) return live;
    const std::string file = cliBinarySha256(prog.program);  // cached by path, size and time: a file as it was is not read again
    if (file.empty()) return Error{"cli.binary_unreadable", "the Claude Code program file could not be read; nothing was started"};
    bool changed = prog.helpProbed && prog.support.programSha256 != file;
    if (changed || (prog.helpProbed && startsAnotherFile(prog.program))) {
        std::string problem;
        const std::string version = askVersion(prog, problem);
        if (version.empty())
            return Error{"cli.version_unreadable", "Claude Code was updated or replaced and its --version gave no answer (" + problem +
                                                       "); nothing was sent"};
        if (!ai::sameCliVersion(version, prog.cliVersion)) {
            prog.cliVersion = version;
            changed = true;
        }
    }
    if (!prog.helpProbed || changed || !prog.support.helpRead) (void)probeHelp(prog);
    if (auto f = ai::cliFlagsRefusal(prog.support, usesTools)) return Error{f->code, f->message};
    return std::nullopt;
}

bool CliStudioRoute::ensureProgram() {
    if (!state_.chosen) return false;
    if (!program_ && networkHold()) return false;  // MG-4104, MG-4279: looking for the program starts it (--version, --help)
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
               "Claude Code's sign-in. %3")
        .arg(cliVersion, model, QString::fromUtf8(kAnswersKeptText));
}

namespace {
std::string consentFingerprint(const std::string& cliVersion, const std::string& model) {
    return sha256(CliStudioRoute::consentWording(QString::fromStdString(cliVersion), QString::fromStdString(model)).toStdString());
}
// MG-4374: a stored consent counts only for the text that the studio shows today. The version and model of the entry are part of
// that text, and are compared with those of the program elsewhere.
bool consentFitsText(const CliConsentEntry& c) {
    return c.wordingSha256 == consentFingerprint(c.cliVersion, c.model);
}
}  // namespace

bool CliStudioRoute::hasConsent(const std::string& projectId) const {
    auto it = state_.consents.find(projectId);
    if (it == state_.consents.end() || it->second.withdrawn || !consentFitsText(it->second) || !program_) return false;
    return ai::sameCliVersion(it->second.cliVersion, program_->cliVersion) && it->second.model == state_.settings.model;
}

Status CliStudioRoute::recordConsent(const std::string& projectId) {
    if (!program_) return Error{"cli.not_connected", kCliNotConnectedText};
    state_.consents[projectId] = CliConsentEntry{program_->cliVersion, state_.settings.model, isoTime(now()),
                                                 consentFingerprint(program_->cliVersion, state_.settings.model), false};
    return save();
}

Status CliStudioRoute::withdrawAllConsent() {
    for (auto& [pid, c] : state_.consents) c.withdrawn = true;
    settingsLog_ << QStringLiteral("%1 consent withdrawn for every project").arg(QString::fromStdString(isoTime(now())));
    return save();
}

namespace {

// MG-4279: the code of a mode that keeps Claude Code from running, and how a stop by it is told.
const char* holdCode(NetworkHold by) { return by.reason == NetworkHold::LocalOnly ? "net.local_only" : "net.offline"; }
std::string holdChosen(NetworkHold by) {
    if (by.reason == NetworkHold::ModeLost) return networkModeLostText().toStdString();  // MG-4379
    return by.reason == NetworkHold::LocalOnly ? "the network mode Local only was chosen (Claude Code sends to Anthropic)"
                                               : "networking was turned off (or its settings could no longer be read)";
}

}  // namespace

std::optional<Error> offlineRefusal(const NetworkCheck& check) {
    const NetworkHold by = check ? check() : NetworkHold();
    if (!by) return std::nullopt;
    if (by.reason == NetworkHold::ModeLost)
        return Error{holdCode(by), networkModeLostText().toStdString() + "; Claude Code was not started and nothing was sent"};
    const std::string why = by.reason == NetworkHold::LocalOnly
                                ? "the network mode is Local only and Claude Code sends to Anthropic"
                                : "networking is off (offline mode)";
    return Error{holdCode(by), why + ", so Claude Code was not started and nothing was sent; to use it choose "
                                     "Approved remote in Models > Network mode"};  // MG-4110: host and LAN edits store no mode
}

NetworkHold networkHoldFrom(QSettings& s) {
    if (networkModeLost(s)) return NetworkHold::ModeLost;
    if (!networkModeStored(s)) return NetworkHold::None;
    switch (loadNetworkSettings(s).mode) {
        case NetworkMode::ApprovedRemote: return NetworkHold::None;
        case NetworkMode::LocalOnly: return NetworkHold::LocalOnly;
        case NetworkMode::Offline: break;
    }
    return NetworkHold::Offline;
}

ProviderFailure offlineStopped(bool started, NetworkHold by) {
    return makeFailure(FailureKind::Offline, holdCode(by),
                       started ? holdChosen(by) + " while Claude Code ran, so the program was stopped before its whole answer came; the "
                                                  "request had been given to it, so it may be charged; what arrived is kept and nothing is resent"
                               : holdChosen(by) + " before Claude Code started; nothing was sent");
}

Result<CliSendPreview> CliStudioRoute::prepare(const std::string& projectId, const QString& projectDir, const std::string& verb,
                                               const std::string& system, const std::string& user, const SongContent& content) {
    if (auto no = privateRefusal(content)) return *no;  // MG-4338: before everything, so also before the preview
    if (auto no = privateTextRefusal({system, user})) return *no;
    if (auto off = offlineRefusal(offline_)) return *off;  // MG-4104: before the preview
    if (!state_.chosen) return Error{"route.not_chosen", "Claude Code is not the chosen AI; nothing was prepared"};
    if (!program_) return Error{"cli.not_connected", kCliNotConnectedText};
    // MG-4116: before the preview (so before consent), a needed flag the help does not confirm refuses the send. A program
    // updated since the last look is asked again here, so the preview and the consent name the version that will run.
    if (auto f = confirmProgram(*program_, false)) return *f;
    // No model id is built into the product (the CLI needs a full id, never an alias): the person enters it once.
    if (state_.settings.model.empty())
        return Error{"cli.model_missing", "enter the Claude Code model id (a full id starting with claude-) in AI settings > Claude Code; nothing was prepared"};
    CliSendPreview p;
    p.projectId = projectId;
    p.projectDir = projectDir;
    p.verb = verb;
    p.content = content;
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
    if (it != state_.consents.end() && consentFitsText(it->second))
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
    // MG-3929 amendment 001: the login's stored extra-usage hold counts whatever the source of the figures.
    if (auto hold = storedUsageHold()) {
        GuardDecision d;
        d.code = hold->code;
        d.message = hold->message;
        d.setsSessionStop = hold->code == "cli.usage.extra_usage";
        return d;
    }
    const EnvMap parent = program_->environmentSource ? program_->environmentSource() : processEnvironmentMap();
    return decideSend(facts(p, reading, {}, apiKeyVariables(parent, program_->extraEnv)));
}

void CliStudioRoute::cancel() {
    std::lock_guard lock(m_);
    if (current_) current_->cancel();
}

void CliStudioRoute::stopForOffline(NetworkHold by) {
    std::lock_guard lock(m_);
    auto* chain = dynamic_cast<ProviderChain*>(current_.get());
    auto* cli = chain ? dynamic_cast<ClaudeCodeCliProvider*>(&chain->adapter()) : nullptr;
    if (!cli || !by) return;
    auto none = NetworkHold::None;
    (void)stoppedBy_.compare_exchange_strong(none, by.reason);  // the first stop names the mode
    cli->stopForOffline();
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
    if (const auto no = privateRefusal(p.content)) {  // MG-4338: a mark set after the preview counts
        out.decision.code = no->code;
        out.decision.message = no->message;
        return out;
    }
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
    CliProgram prog = *program_;  // a copy: send runs beside the window, which reads program_
    auto envNames = [&prog] {
        const EnvMap parent = prog.environmentSource ? prog.environmentSource() : processEnvironmentMap();
        return apiKeyVariables(parent, prog.extraEnv);
    };
    if (auto hold = storedUsageHold()) {  // MG-3929 amendment 001: typed figures never get past it
        out.decision.code = hold->code;
        out.decision.message = hold->message;
        out.decision.setsSessionStop = hold->code == "cli.usage.extra_usage";
        applyDecision(out.decision);
        logRefusal(p, out.decision, "", envNames());
        return out;
    }
    // MG-4116: again at Send. The check belongs to the program file: one updated after the preview is asked again, and a new
    // version is never sent to on a preview and a consent that name the old one.
    auto unconfirmed = confirmProgram(prog, false);
    if (!unconfirmed && !ai::sameCliVersion(prog.cliVersion, p.cliVersion))
        unconfirmed = Error{"cli.version_changed", "Claude Code is now version " + prog.cliVersion + " but the preview shows version " +
                                                       p.cliVersion + "; nothing was sent. Prepare the send again to see it with the new version"};
    if (unconfirmed) {
        out.decision.code = unconfirmed->code;
        out.decision.message = unconfirmed->message;
        logRefusal(p, out.decision, {}, envNames());
        return out;
    }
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
        if (auto off = offlineRefusal(offline_)) {  // MG-4227: Offline chosen since Send was pressed; nothing starts or counts
            GuardDecision d;
            d.code = off->code;
            d.message = off->message;
            out.decision = d;
            return makeFailure(FailureKind::PolicyRefused, d.code, d.message);
        }
        const auto names = envNames();
        GuardDecision d = decideSend(facts(p, reading, args, names));
        if (!d.allow) {
            applyDecision(d);
            logRefusal(p, d, auth, names);
            out.decision = d;
            return makeFailure(FailureKind::PolicyRefused, d.code, d.message);
        }
        applyDecision(d);
        if (auto no = recordStart()) {  // MG-4858: the hold again, and from the first call on there is a record, so a lost one is seen
            GuardDecision u;
            u.code = no->code;
            u.message = no->message;
            u.setsSessionStop = no->code == "cli.usage.extra_usage";
            applyDecision(u);
            out.decision = u;
            logRefusal(p, u, auth, names);
            return makeFailure(FailureKind::PolicyRefused, u.code, u.message);
        }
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
    cfg.keepOtherModel = true;  // MG-1329 FR-012
    cfg.cliVersion = prog.cliVersion;

    // MG-4036 send-rights: checked-by src/gui/cli_verb_transport.cpp: the verb transport asks per send (MG-3449) before this route.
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
        stoppedBy_ = NetworkHold::None;
    }
    StructuredRequest req;
    req.model = state_.settings.model;
    req.system = p.system;
    req.turns = {ChatTurn{"user", p.user, {}, {}}};
    req.maxTokens = prog.maxOutputTokens;
    req.content = p.content;
    {
        // MG-4227: another window may store Offline, or the settings may become unreadable, while Claude Code runs; nobody
        // tells this window, so the check is read about every 250 ms.
        OfflineWatch watch(offline_, [this](NetworkHold by) { stopForOffline(by); });
        out.response = live->send(req);
    }
    {
        std::lock_guard lock(m_);
        current_.reset();
    }
    // An answer that arrived whole is paid for and stays the result; only a send that Offline really stopped reports it.
    if (const NetworkHold by = stoppedBy_.load(); by && !out.response.ok && out.response.failure.code == "cli.cancelled")
        out.response.failure = offlineStopped(started, by);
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
        out.keptReply = cli->lastKeptReply();
        out.stoppedWithReply = !out.keptReply.empty();
        if (out.response.ok && cli->lastStreamModel() != p.model) out.servedModel = cli->lastStreamModel();
    }
    const std::string replySha = out.response.text.empty() ? std::string{} : sha256(out.response.text);
    const QString folder = providerFolder(p.projectDir);
    if (!p.projectDir.isEmpty() && !out.response.text.empty())
        out.replyPath = keepNewCallFile(folder, out.callNumber, QStringLiteral(".txt"), out.response.text);
    UsageReading r = reading ? *reading : UsageReading{};
    // MG-4619 FR-006: a reply cut at a limit is recorded as cut off (the verb route refuses it); the stop reason goes beside it.
    const bool cutReply = out.response.ok && (out.response.stopReason == mg::ai::StopReason::MaxTokens || out.response.stopReason == mg::ai::StopReason::ContextWindowExceeded);
    const std::string failureCode = cutReply ? std::string("route.cli.reply_cut_off") : out.response.ok ? std::string{} : out.response.failure.code;
    out.callRecord = studioCliCallRecord(p, out.callNumber, r, cell, replySha, failureCode,
                                         state_.settings.effort, startedAt);
    // Fields known only here: the full flag list (system prompt as a hash) and the auth mode of this start.
    JsonObject rec = out.callRecord.asObject();
    rec["flags"] = Json(recordFlags(sentArgs));
    rec["auth_mode"] = authMode;
    if (out.servedModel) {  // MG-1329: only when another model, or none, was reported
        rec["model_served"] = *out.servedModel;
        rec["model_pinned"] = p.model;
    }
    // The bytes the invoker actually wrote (system prompt argument + blank line + standard input), hashed where they are
    // written, so a record shows when they ever differ from the preview (MG-3592 SC-003; a mismatch is refused).
    rec["sent_sha256"] = transmittedSha;  // the bytes the invoker wrote (stdin plus the --system-prompt value)
    out.callRecord = Json(std::move(rec));
    if (!p.projectDir.isEmpty()) keepCliReplyAndStream(out, dynamic_cast<ClaudeCodeCliProvider*>(&live->adapter()), cell, folder);  // MG-4067
    if (!p.projectDir.isEmpty()) appendLine(QDir(folder).filePath(QStringLiteral("calls.jsonl")), out.callRecord.dump());
    // MG-3929 amendment 001 (FR-014a): every studio reply that started, finished or stopped, gives its rate-limit events
    // to the login's shared reading; extra usage there holds the next send. Only after the reply and its record are
    // saved, so waiting for the share lock never delays or endangers a paid answer.
    if (auto* cli = dynamic_cast<ClaudeCodeCliProvider*>(&live->adapter()); cli && !cli->lastRawStream().empty())
        (void)shareReplyReading(cli->lastRawStream());
    return out;
}

Json studioCliCallRecord(const CliSendPreview& p, std::int64_t callNumber, const UsageReading& reading, const Json& cell,
                         const std::string& replySha256, const std::string& failureCode, const std::string& effort,
                         std::int64_t startedAt) {
    Json usage(JsonObject{{"five_hour_percent", reading.fiveHourReported ? Json(reading.fiveHourPercent) : Json()},
                          {"weekly_percent", reading.weeklyReported ? Json(reading.weeklyPercent) : Json()},
                          {"read_at", isoTime(reading.readAt)},
                          {"age_seconds", startedAt - reading.readAt},
                          {"source", reading.source}});
    if (!reading.fiveHourReported) usage["five_hour_reported"] = Json(false);  // MG-3769: a weekly-only report
    if (!reading.weeklyReported) usage["weekly_reported"] = Json(false);       // MG-3910
    Json rec(JsonObject{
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
        {"stop_reason", cell["stream"]["stop_reason"].asString()},  // MG-4619: "" when Claude Code reported none
        {"stop_reason_inferred", cell["stream"]["stop_reason_inferred"].asBool(false)},
        {"mock", cell["mock"].asBool(false)},
        {"argv_sha256", cell["argv_sha256"].asString()},
        {"binary_sha256", cell["binary_sha256"].asString()},
        {"stdout_sha256", cell["stdout_sha256"].asString()},
    });
    // MG-4369: Claude Code's own repeats (absent when the call was not measured) and what a network fault had brought back
    if (cell["repeats"].isObject()) rec["repeats"] = cell["repeats"];
    if (cell["stream"]["network"].isObject()) rec["network"] = cell["stream"]["network"];
    return rec;
}

QString CliStudioRoute::usageLogFile() const { return QDir(dataDir_).filePath(QStringLiteral("usage-log.jsonl")); }

namespace {
// MG-3929: the shared reading file and its text; missing or unreadable is "none". On Windows the file is opened with
// FILE_SHARE_DELETE (QFile opens without it), so a reader holding it never makes the writer's replacement fail.
std::optional<std::string> readSmallFile(const QString& path) {
#ifdef _WIN32
    const HANDLE h = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ,
                                 FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                 FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return std::nullopt;
    std::string out(64 * 1024, '\0');
    DWORD got = 0;
    const BOOL ok = ReadFile(h, out.data(), static_cast<DWORD>(out.size()), &got, nullptr);
    CloseHandle(h);
    if (!ok) return std::nullopt;
    out.resize(got);
    return out;
#else
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return std::nullopt;
    const QByteArray b = f.read(64 * 1024);
    return b.toStdString();
#endif
}
// The marker beside the shared file: while it exists the file's reading is not used (a write could not replace it, so
// it may hold an older reading); its counters, start record and folder stop still count. MG-4108: it has no age limit;
// the next write that replaces the file (every read first writes its start record) removes it, and a lane that cannot
// write the start record starts nothing, so the marker never lets a read start without a record.
QString invalidMarker(const QString& path) { return path + QStringLiteral(".invalid"); }
bool sharedTrusted(const QString& path) { return !QFileInfo::exists(invalidMarker(path)); }
// MG-4198/MG-4108 (reader's check of 2026-12-22): a folder stop or extra usage that the state file could not take is
// written beside it, in its own small file ("<at> <lane>"), and every lane of the login reads it with the state. The stop
// file is removed only when a person clears the stop; the extra-usage file counts for kUsageExtraUsageHoldSeconds.
QString stopMark(const QString& path) { return path + QStringLiteral(".stop"); }
QString extraUsageMark(const QString& path) { return path + QStringLiteral(".extra-usage"); }
std::optional<mg::ai::SharedUsage::Stop> readMark(const QString& file);
// `holdSeconds` > 0: a mark older than that (by its own time, against `at`) or one that cannot be read is replaced by a
// fresh one (MG-4198, reader's check of 2026-12-22: an expired extra-usage mark held no lane and was never renewed). A
// mark still in force stays (the first one counts). false: the fresh mark could not be written.
bool writeMark(const QString& file, std::int64_t at, std::int64_t lane, std::int64_t holdSeconds = 0) {
    if (QFileInfo(file).isFile()) {
        if (holdSeconds <= 0) return true;  // the first one stays
        const auto old = readMark(file);
        if (old && old->at > 0 && at - old->at <= holdSeconds) return true;
    }
    QSaveFile f(file);
    const QByteArray b = QByteArray::number(static_cast<qlonglong>(at)) + ' ' + QByteArray::number(static_cast<qlonglong>(lane)) + '\n';
    return f.open(QIODevice::WriteOnly) && f.write(b) == b.size() && f.commit();
}
std::optional<mg::ai::SharedUsage::Stop> readMark(const QString& file) {
    if (!QFileInfo(file).isFile()) return std::nullopt;
    mg::ai::SharedUsage::Stop s;
    QFile f(file);
    if (f.open(QIODevice::ReadOnly)) {
        const QList<QByteArray> w = f.readAll().simplified().split(' ');
        s.at = w.value(0).toLongLong();
        s.lane = w.value(1).toLongLong();
    }
    return s;  // a mark that cannot be read still counts (time 0)
}
// MG-4858: refused limits that the record does not hold yet (a full disk, a locked record), for every route of this program.
struct UnstoredLimits {
    std::mutex m;
    std::map<QString, mg::ai::SharedUsage::Refused> of;  // by state file
};
UnstoredLimits& unstored() {
    static UnstoredLimits u;
    return u;
}
bool anyLimit(const mg::ai::SharedUsage::Refused& r) { return r.weekly.from > 0 || r.fiveHour.from > 0; }
void addTo(mg::ai::SharedUsage::Refused& to, const mg::ai::SharedUsage::Refused& more) {
    mg::ai::SharedUsage s;
    s.refused = to;
    mg::ai::addRefusedLimits(s, more);
    to = s.refused;
}
mg::ai::SharedUsage::Refused unstoredLimits(const QString& path) {
    UnstoredLimits& u = unstored();
    std::lock_guard lock(u.m);
    const auto it = u.of.find(path);
    return it == u.of.end() ? mg::ai::SharedUsage::Refused{} : it->second;
}
// After a write of the record: `left` is what is still unstored. A limit that another thread added since `seen` stays.
void settleUnstored(const QString& path, const mg::ai::SharedUsage::Refused& seen, const mg::ai::SharedUsage::Refused& left) {
    UnstoredLimits& u = unstored();
    std::lock_guard lock(u.m);
    const auto same = [](const mg::ai::SharedUsage::Limit& a, const mg::ai::SharedUsage::Limit& b) { return a.from == b.from && a.until == b.until; };
    mg::ai::SharedUsage::Refused& r = u.of[path];
    if (same(r.weekly, seen.weekly) && same(r.fiveHour, seen.fiveHour)) r = left;
    else addTo(r, left);
    if (!anyLimit(r)) u.of.erase(path);
}
// The marks beside the state file and the limits not stored yet, applied to what the state says (nothing when there are none).
void applyMarks(std::optional<mg::ai::SharedUsage>& s, const QString& path, std::int64_t now) {
    if (const auto limits = unstoredLimits(path); anyLimit(limits)) {
        if (!s) s = mg::ai::SharedUsage{};
        mg::ai::addRefusedLimits(*s, limits);
    }
    const auto stop = readMark(stopMark(path));
    auto extra = readMark(extraUsageMark(path));
    if (extra && extra->at > 0 && now - extra->at > mg::ai::kUsageExtraUsageHoldSeconds) extra.reset();
    if (!stop && !extra) return;
    if (!s) s = mg::ai::SharedUsage{};
    if (stop && !s->modelReplyStop) s->modelReplyStop = *stop;
    if (extra && s->extraUsageAt == 0) {
        s->extraUsageAt = extra->at > 0 ? extra->at : now;
        if (extra->at <= 0)
            s->extraUsageNote = "a note that this login is using extra usage stands in " + extraUsageMark(path).toStdString() +
                                ", but its time cannot be read, so it counts for as long as the file is there; a person can look at "
                                "the file and remove it once the login no longer uses extra usage";
    }
}
// The login's shared file as it is now (nullopt: none, damaged, another schema or login).
std::optional<mg::ai::SharedUsage> readShared(const QString& path, const std::string& key, std::int64_t at, int holdSeconds) {
    std::optional<mg::ai::SharedUsage> s;
    if (auto t = readSmallFile(path)) s = mg::ai::parseSharedUsage(*t, key, at, holdSeconds);
    if (s && !sharedTrusted(path)) s->reading.reset();
    return s;
}
// MG-4198: what a state file is for this login. Unreadable: it exists but cannot be opened, is damaged, has another
// schema or names no login; such a file is read again for up to 2 s (a replacement may be under way) before it counts.
enum class StateKind { Missing, Own, OtherLogin, Unreadable };
StateKind classifyState(const QString& path, const std::string& key, std::string* why) {
    QElapsedTimer t;
    t.start();
    for (;;) {
        if (!QFileInfo::exists(path)) return StateKind::Missing;
        const auto text = readSmallFile(path);
        if (text) {
            auto j = Json::parse(*text);
            const bool schemaOk = j.ok() && j.value().isObject() &&
                                  (j.value()["schema"].asString() == mg::ai::kUsageSharedSchema ||
                                   j.value()["schema"].asString() == mg::ai::kUsageSharedSchemaV2);
            const std::string login = schemaOk ? j.value()["login_sha256"].asString() : std::string();
            if (schemaOk && login == key &&
                mg::ai::parseSharedUsage(*text, key, static_cast<std::int64_t>(QDateTime::currentSecsSinceEpoch()), 0))
                return StateKind::Own;
            if (schemaOk && !login.empty() && login != key) {
                *why = "another login is named in it";
                return StateKind::OtherLogin;
            }
            *why = !j.ok() || !j.value().isObject() ? "it is damaged" : !schemaOk ? "it has another schema" : "no login is named in it";
        } else {
            *why = "it cannot be opened";
        }
        if (t.elapsed() >= 2000) return StateKind::Unreadable;
        QThread::msleep(50);
    }
}
// MG-4198 (reader's check of 2026-12-22): the login's file as it is now, where "none" means the file is really missing. A
// file that exists but cannot be read as this login's record (locked, damaged, half written) after the 2 s of retries is
// unknown: the caller starts nothing and writes nothing, so a failure count or a folder stop in it is never lost.
struct SharedRead {
    std::optional<mg::ai::SharedUsage> state;
    bool unknown = false;
    std::string why;
};
SharedRead readSharedKnown(const QString& path, const std::string& key, std::int64_t at, int holdSeconds) {
    SharedRead r;
    r.state = readShared(path, key, at, holdSeconds);
    if (r.state || !QFileInfo::exists(path)) return r;
    switch (classifyState(path, key, &r.why)) {
        case StateKind::Missing: return r;
        case StateKind::Own:
            if ((r.state = readShared(path, key, at, holdSeconds))) return r;
            r.why = "it changed while it was being read";
            break;
        default: break;
    }
    r.unknown = true;
    return r;
}
std::string unreadableStateText(const QString& path, const std::string& why) {
    return "the usage state file " + path.toStdString() + " cannot be read as this login's usage state (" + why +
           "), so no usage read was started and nothing is sent; the program never changes the file. It may hold a stop that only you may "
           "clear, or a hold because of extra usage, and both go with the file. So look at your usage page at Claude before you remove it: "
           "if extra usage is off or unused, remove the file, and the next step reads the usage once before anything is sent. While the file "
           "cannot be read, `midigenesis_ws factory usage --clear-suspected` does not work";
}
// The short write lock of a share folder: released at the end of the scope; only a dead holder's lock is taken over.
class UsageStateLock {
public:
    explicit UsageStateLock(const QString& folder) : lock_(QDir(folder).filePath(QStringLiteral("midigenesis-claude-usage-shared.lock"))) {
        lock_.setStaleLockTime(0);
        held_ = lock_.tryLock(10 * 1000);
    }
    bool held() const { return held_; }

private:
    QLockFile lock_;
    bool held_ = false;
};
// Replaces the shared file in one step (a reader never sees half a file), retrying for at most 2 s while another
// process holds it (the caller holds the write lock). Empty on success, else the last error. markOnFailure (a write of
// a reading): when every try fails the marker is written, so no lane uses the older reading the file still holds. The
// file itself is never removed (MG-4108: it holds the failure count and the folder stop).
std::string writeShared(const QString& path, const std::string& text, bool markOnFailure, const std::string& key) {
    // MG-4198: a login's state file that exists but cannot be read as its record is never replaced (FR-005).
    std::string why;
    if (const StateKind k = classifyState(path, key, &why); k == StateKind::Unreadable || k == StateKind::OtherLogin)
        return "the usage state file cannot be read as this login's (" + why + "), so it was left as it is";
    QString error;
    QElapsedTimer t;
    t.start();
    for (;;) {
        QSaveFile f(path);
        if (f.open(QIODevice::WriteOnly) && f.write(text.data(), static_cast<qint64>(text.size())) == static_cast<qint64>(text.size()) &&
            f.commit()) {
            QFile::remove(invalidMarker(path));
            return std::string();
        }
        error = f.errorString();
        if (t.elapsed() >= 2000) break;
        QThread::msleep(20);
    }
    if (markOnFailure) {
        QFile m(invalidMarker(path));
        if (m.open(QIODevice::WriteOnly)) m.write(QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toUtf8());
    }
    return (error.isEmpty() ? QStringLiteral("the shared file could not be replaced") : error).toStdString();
}

// ---- MG-4858: the record that earlier versions kept in the temporary folder; only read here, never written, renamed or removed ----
struct OldUsage {
    mg::ai::SharedUsage state;
    std::string print;             // sha256 of the record and its notes; empty: there is none of this login
    bool unreadableExtra = false;  // a note of extra usage whose time cannot be read: it holds for as long as it is there
    QString file;                  // `why` is about this file
    std::string why;               // not empty: it cannot be read, so what it holds is unknown
};
// On Linux and macOS the temporary folder can be shared by all users, and the default login's file name is the same for each.
bool ofThisUser(const QString& file) {
#ifdef _WIN32
    return QFileInfo::exists(file);
#else
    return QFileInfo::exists(file) && QFileInfo(file).ownerId() == ::geteuid();
#endif
}
OldUsage readOldUsage(const QString& folder, const std::string& key, std::int64_t at, int holdSeconds, bool ownThere) {
    OldUsage o;
    const QString record = QDir(folder).filePath(QString::fromStdString(mg::ai::usageStateFileName(key)));
    o.file = record;
    std::string all;
    if (ofThisUser(record)) {
        SharedRead r = readSharedKnown(record, key, at, holdSeconds);
        const auto text = readSmallFile(record);
        if (r.unknown || (!text && QFileInfo::exists(record))) {
            o.why = r.unknown ? r.why : std::string("it cannot be opened");
            return o;
        }
        if (r.state) o.state = std::move(*r.state);
        all = "record\n" + text.value_or(std::string());
    } else {  // before MG-4198: one record for the folder, which counts only for the login it names
        const QString v3 = QDir(folder).filePath(QString::fromLatin1(mg::ai::kUsageSharedFileNameV3));
        std::string why;
        const StateKind kind = ofThisUser(v3) ? classifyState(v3, key, &why) : StateKind::Missing;
        if (kind == StateKind::Own) {
            const auto text = readSmallFile(v3);
            auto s = readShared(v3, key, at, holdSeconds);
            if (!text || !s) {
                o.file = v3;
                o.why = "it changed while it was being read";
                return o;
            }
            o.state = std::move(*s);
            all = "v3\n" + *text;
        } else if (kind == StateKind::Unreadable && !ownThere) {
            o.file = v3;
            o.why = why;
            return o;
        }
    }
    if (const auto stop = ofThisUser(stopMark(record)) ? readMark(stopMark(record)) : std::nullopt) {
        if (!o.state.modelReplyStop) o.state.modelReplyStop = *stop;
        all += "\nstop " + std::to_string(stop->at) + " " + std::to_string(stop->lane);
    }
    if (const auto extra = ofThisUser(extraUsageMark(record)) ? readMark(extraUsageMark(record)) : std::nullopt) {
        if (extra->at <= 0) o.unreadableExtra = true;
        else if (at - extra->at <= mg::ai::kUsageExtraUsageHoldSeconds) o.state.extraUsageAt = std::max(o.state.extraUsageAt, extra->at);
        all += "\nextra " + std::to_string(extra->at);
    }
    if (!all.empty()) o.print = sha256(all);
    return o;
}
// What was taken over from one old folder (schema mg.cli_usage_taken/1).
struct TakenOver {
    std::string print;
    std::int64_t stopAt = 0, stopLane = 0;
};
std::optional<TakenOver> readTaken(const QString& file) {
    const auto text = readSmallFile(file);
    if (!text) return std::nullopt;
    const auto j = Json::parse(*text);
    if (!j.ok() || !j.value().isObject()) return std::nullopt;  // the old record is then taken over once more
    return TakenOver{j.value()["print"].asString(), j.value()["stop_at"].asInt(0), j.value()["stop_lane"].asInt(0)};
}
bool writeWhole(const QString& file, const std::string& text) {
    QSaveFile f(file);
    return f.open(QIODevice::WriteOnly) && f.write(text.data(), static_cast<qint64>(text.size())) == static_cast<qint64>(text.size()) && f.commit();
}
}  // namespace

QString CliStudioRoute::oldUsageFolder() const {
    if (!shareDir_.isEmpty()) return oldShareDir_;
    if (program_ && program_->fake)
        return qEnvironmentVariable("MG_TEST_USAGE_SHARE_DIR").isEmpty() ? QString() : qEnvironmentVariable("MG_TEST_USAGE_OLD_DIR");
    return ai::noLiveCalls() ? QString() : QDir::tempPath();
}

// Beside the folder, so that it outlives an emptied folder.
static QString usedMarkOf(const QString& folder, const std::string& key) {
    return QDir::cleanPath(folder) + QStringLiteral("-used-") + QString::fromStdString(key.substr(0, 16));
}
QString CliStudioRoute::usedMark() const { return usedMarkOf(usageShareFolder(), usageLoginKeyNow()); }

bool CliStudioRoute::noteUsed() const {
    // The temporary folder itself is the place only while no live call is allowed; nothing is noted beside it.
    if (QDir::cleanPath(usageShareFolder()) == QDir::cleanPath(QDir::tempPath())) return true;
    const QString mark = usedMark();
    if (QFileInfo(mark).isFile()) return true;
    (void)makeShareFolder();
    return writeWhole(mark, isoTime(now()) + "\n");
}

Error CliStudioRoute::unreadableState(const QString& file, const std::string& why) const {
    std::string text = unreadableStateText(file, why);
    if (!noteUsed())  // without the note a removed file would look like a login that never sent anything
        text += ". Do not remove it yet: the note " + usedMark().toStdString() + " cannot be written, and without it the usage is not read first";
    return Error{ai::kUsageStateUnreadableCode, text};
}

bool CliStudioRoute::usedBefore() const {
    if (QFileInfo(usedMark()).isFile()) return true;
    for (const std::string& key : usageEarlierLoginKeys(QString::fromStdString(loginFolderNamed())))  // MG-4944
        if (QFileInfo(usedMarkOf(usageShareFolder(), key)).isFile()) return true;
    if (!QDir(usageShareFolder()).entryList({QFileInfo(usageStatePath()).fileName() + QStringLiteral(".taken-*")}, QDir::Files).isEmpty()) return true;
    if (state_.personalCallsStarted > 0) return true;
    if (dataDir_.isEmpty() || !QFileInfo::exists(usageLogFile())) return false;
    QFile log(usageLogFile());
    if (!log.open(QIODevice::ReadOnly)) return true;  // it can't be told
    if (log.size() > (1 << 20)) log.seek(log.size() - (1 << 20));
    for (const QByteArray& line : log.readAll().split('\n')) {
        if (!line.contains("\"ok\"")) continue;
        const auto j = Json::parse(line.toStdString());
        if (j.ok() && j.value().isObject() && j.value()["ok"].asBool(false)) return true;
    }
    return false;
}

ai::SharedUsage CliStudioRoute::newRecord() const {
    ai::SharedUsage s;
    s.readAnew = usedBefore();
    return s;
}

Error CliStudioRoute::lostRecord() const {
    return Error{ai::kUsageStateMissingCode,
                 "the record of your Claude Code usage is missing (" + usageStatePath().toStdString() +
                     "), although Claude Code was used before. A hold may have been in it. Nothing is sent until the usage was read again; figures you "
                     "type in are not enough. Press Send in the send window to read it, or run the batch with --auto-usage. If that reading keeps "
                     "failing, there is no way around it: put right what its message names (for example, sign in to Claude Code again) and read again"};
}

std::optional<Error> CliStudioRoute::takeOverOldUsage() const {
    const QString share = usageShareFolder(), from = oldUsageFolder();
    if (share.isEmpty())
        return Error{ai::kUsageStateUnreadableCode, "the system names no folder for your own data, so the usage holds cannot be looked up; no usage read "
                                                    "was started and nothing is sent"};
    const bool elsewhere = !from.isEmpty() && QDir::cleanPath(from) != QDir::cleanPath(share);
    if (elsewhere)
        if (auto refused = takeOver(from, usageLoginKeyNow())) return refused;
    for (const std::string& key : usageEarlierLoginKeys(QString::fromStdString(loginFolderNamed()))) {  // MG-4944
        if (elsewhere)
            if (auto refused = takeOver(from, key)) return refused;
        if (auto refused = takeOver(share, key)) return refused;
    }
    return std::nullopt;
}

std::optional<Error> CliStudioRoute::takeOver(const QString& from, const std::string& fromKey) const {
    const std::string key = usageLoginKeyNow();
    const QString own = usageStatePath();
    const std::string place = QDir::cleanPath(from).toStdString() + (fromKey == key ? std::string() : "|" + fromKey);
    const QString takenFile = own + QStringLiteral(".taken-") + QString::fromStdString(sha256(place).substr(0, 8));
    // Noted first: when that folder is emptied, the usage is read before the next send.
    const bool same = QDir::cleanPath(from) == QDir::cleanPath(usageShareFolder());  // its oldest record is prepareOwnState's
    const auto unreadable = [this](const OldUsage& o) { return unreadableState(o.file, o.why + "; it is the usage record of an earlier MidiGenesis version"); };
    {
        const bool ownThere = QFileInfo::exists(own);
        const OldUsage old = readOldUsage(from, fromKey, now(), holdSeconds_, ownThere || same);
        if (!old.why.empty()) return unreadable(old);
        if (old.print.empty()) return std::nullopt;
        const auto taken = readTaken(takenFile);
        if (ownThere && taken && taken->print == old.print) return std::nullopt;
    }
    const auto notStored = [&](const std::string& why) {
        return Error{ai::kUsageStateUnreadableCode, "the usage holds of an earlier MidiGenesis version could not be taken over from " +
                                                        QDir(from).absolutePath().toStdString() + " into " + own.toStdString() + " (" + why +
                                                        "), so no usage read was started and nothing is sent"};
    };
    if (!makeShareFolder()) return notStored("the folder cannot be made");
    if (auto refused = prepareOwnState()) return refused;
    const UsageStateLock write(usageShareFolder());
    if (!write.held()) return notStored("another program is writing it, or the folder cannot be written");
    // Read again under the lock: another lane may have taken it over meanwhile.
    SharedRead known = readSharedKnown(own, key, now(), holdSeconds_);
    if (known.unknown) return unreadableState(own, known.why);
    OldUsage old = readOldUsage(from, fromKey, now(), holdSeconds_, known.state.has_value() || same);
    if (!old.why.empty()) return unreadable(old);
    const auto taken = readTaken(takenFile);
    if (old.print.empty() || (known.state && taken && taken->print == old.print)) return std::nullopt;
    const auto stop = old.state.modelReplyStop;
    // A stop that was taken over before and is no longer in our record was cleared by a person.
    if (known.state && taken && stop && taken->stopAt == stop->at && taken->stopLane == stop->lane) old.state.modelReplyStop.reset();
    // Our own record is gone, not merely not made yet: what it held beyond the old one is lost.
    const bool lost = !known.state && (taken || QFileInfo(usedMark()).isFile());
    ai::SharedUsage m = ai::stricterUsage(known.state.value_or(ai::SharedUsage{}), old.state);
    m.readAnew = m.readAnew || lost;
    // Ruling 332: only a reading made after this takeover ends a limit that came from the old record.
    if (old.state.refused.weekly.from > 0) m.refused.weekly.from = std::max(m.refused.weekly.from, now());
    if (old.state.refused.fiveHour.from > 0) m.refused.fiveHour.from = std::max(m.refused.fiveHour.from, now());
    if (old.unreadableExtra && !writeWhole(extraUsageMark(own), "0 0\n")) return notStored("its note of extra usage cannot be written");
    if (!noteUsed()) return notStored("the note that this login had a record cannot be written");
    if (const std::string e = writeShared(own, ai::sharedUsageText(m, key), false, key); !e.empty()) return notStored(e);
    // Last: without this note the next look takes the same record over again; a refused limit then needs a reading made after that look.
    (void)writeWhole(takenFile, Json(JsonObject{{"schema", Json(std::string("mg.cli_usage_taken/1"))}, {"print", Json(old.print)},
                                                {"stop_at", Json(stop ? stop->at : std::int64_t{0})},
                                                {"stop_lane", Json(stop ? stop->lane : std::int64_t{0})}})
                                        .dump() + "\n");
    logReadStart(m, "the record of an earlier version taken over");
    return std::nullopt;
}

bool CliStudioRoute::makeShareFolder() const {
    // A folder that a test names is left as it is; the stand-in's default is the temporary folder.
    if (!shareDir_.isEmpty() || (program_ && program_->fake)) return true;
    return makeOwnFolder(usageShareFolder());
}

std::optional<Error> CliStudioRoute::recordStart() const {
    if (!usageSharing()) return std::nullopt;
    if (auto hold = storedUsageHold()) return hold;
    if (auto refused = prepareUsageState()) return refused;
    const QString own = usageStatePath();
    const auto notRecorded = [&](const std::string& why) {
        return Error{ai::kUsageStartUnwritableCode,
                     "the record of this login's usage holds could not be kept: " + own.toStdString() + " (" + why + "), so nothing was started"};
    };
    const UsageStateLock write(usageShareFolder());
    if (!write.held()) return notRecorded("another program is writing it, or its folder cannot be written");
    // Asked again under the lock: another program may have written a hold, or the record may have gone, since the look above.
    if (auto hold = holdInRecord()) return hold;
    // The used mark first: a program that ends between the two leaves "used, no record", never "never used".
    const bool first = !QFileInfo(usedMark()).isFile();
    if (!noteUsed()) return notRecorded("the note " + usedMark().toStdString() + " cannot be written");
    if (QFileInfo::exists(own)) return std::nullopt;
    const std::string e = writeShared(own, ai::sharedUsageText(ai::SharedUsage{}, usageLoginKeyNow()), false, usageLoginKeyNow());
    if (e.empty()) return std::nullopt;
    if (first) (void)QFile::remove(usedMark());  // nothing was started, so this login is as unused as before
    return notRecorded(e);
}

std::optional<Error> CliStudioRoute::storedUsageHold() const {
    if (!usageSharing()) return std::nullopt;
    if (auto refused = takeOverOldUsage()) return refused;  // MG-4858: at the first look, before the temporary folder is cleaned
    // Times ahead of this clock are written back once, as a usage read does, so that they run out.
    const auto ahead = [&]() -> std::optional<ai::SharedUsage> {
        auto s = readShared(usageStatePath(), usageLoginKeyNow(), now(), holdSeconds_);
        return s && !s->clamped.empty() ? s : std::nullopt;
    };
    if (ahead()) {
        const UsageStateLock write(usageShareFolder());
        if (write.held())
            if (const auto s = ahead())
                if (const std::string e = writeShared(usageStatePath(), ai::sharedUsageText(*s, usageLoginKeyNow()), false, usageLoginKeyNow()); !e.empty())
                    logShareWriteFailure(e, now());
    }
    return holdInRecord();
}

std::optional<Error> CliStudioRoute::holdInRecord() const {
    const QString own = usageStatePath();
    const std::string key = usageLoginKeyNow();
    std::optional<ai::SharedUsage> s;
    // MG-4198 FR-003, FR-004: without a state file of its own the login goes by what the previous program noted for it. Only
    // looked at here; the next usage read takes the file over.
    if (!QFileInfo::exists(own)) {
        const QString old = QDir(usageShareFolder()).filePath(QString::fromLatin1(ai::kUsageSharedFileNameV3));
        std::string why;
        StateKind kind = classifyState(old, key, &why);
        if (kind == StateKind::Own && !(s = readShared(old, key, now(), holdSeconds_))) {
            kind = StateKind::Unreadable;
            why = "it changed while it was being read";
        }
        if (kind == StateKind::Unreadable)
            return unreadableState(old, why + "; it is the previous program's usage state, and this login has no state file of its own yet");
    }
    // Read after the previous file, so a takeover by another lane meanwhile is seen. Unknown is never "no hold" (FR-005).
    SharedRead known = readSharedKnown(own, key, now(), holdSeconds_);
    if (known.unknown) return unreadableState(own, known.why);
    if (known.state) s = std::move(known.state);
    // MG-4858 (ruling 294): a missing record is "no hold" only for a login that never had one.
    const bool lost = s ? s->readAnew : usedBefore();
    applyMarks(s, own, now());  // MG-4198 FR-010: a note beside the state file holds these sends too
    if (s && s->extraUsageAt <= 0)
        if (auto refused = ai::refusedLimit(*s, now())) return refused;
    if (!s || s->extraUsageAt <= 0) return lost ? std::optional<Error>(lostRecord()) : std::nullopt;
    if (!s->extraUsageNote.empty())
        return Error{"cli.usage.extra_usage", "further sends could cost money: " + s->extraUsageNote +
                                                  ". Figures typed in do not end the hold; nothing was started"};
    return Error{"cli.usage.extra_usage",
                 "Claude Code reported at " + ai::usageTimeText(s->extraUsageAt) +
                     " that this login is using extra usage, so further sends could cost money; Claude Code sends of this "
                     "login are held until " + ai::usageTimeText(s->extraUsageAt + ai::kUsageExtraUsageHoldSeconds) +
                     " (24 hours after it was reported). Figures typed in do not end the hold; nothing was started"};
}

QString CliStudioRoute::usageHoldsFolder(bool liveCallsAllowed, const QString& dataRoot) {
    return liveCallsAllowed ? userFolderIn(dataRoot, "claude-usage") : QDir::tempPath();
}

QString CliStudioRoute::usageShareFolder() const {
    if (!shareDir_.isEmpty()) return shareDir_;
    // Test seams for the planted stand-in only: MG_TEST_USAGE_SHARE_DIR (lock and shared reading) and
    // MG_TEST_USAGE_LOCK_DIR (lock only, no sharing). The real program refuses to read while either is set.
    // MG-4858: the holds lie in the user's own data. While no live call is allowed (every test) the real program can't start, and
    // the person's record is not touched.
    if (!(program_ && program_->fake))
        return usageHoldsFolder(!ai::noLiveCalls(), QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation));
    const QString env = qEnvironmentVariable("MG_TEST_USAGE_SHARE_DIR");
    if (!env.isEmpty()) return env;
    const QString lockOnly = qEnvironmentVariable("MG_TEST_USAGE_LOCK_DIR");
    return lockOnly.isEmpty() ? QDir::tempPath() : lockOnly;
}

// MG-3929: the real program always shares; a planted stand-in shares only when a test names the folder, so planted
// runs never see each other's readings.
bool CliStudioRoute::usageSharing() const {
    return !(program_ && program_->fake) || !shareDir_.isEmpty() || !qEnvironmentVariable("MG_TEST_USAGE_SHARE_DIR").isEmpty();
}

// MG-3929: the test folders never apply to the real program; it refuses to read (so a run sends nothing) while either
// is set, so a test seam can never move the real program off the machine-wide lock.
std::optional<Error> CliStudioRoute::testFolderRefusal() const {
    if (!program_ || program_->fake) return std::nullopt;
    for (const char* name : {"MG_TEST_USAGE_LOCK_DIR", "MG_TEST_USAGE_SHARE_DIR", "MG_TEST_USAGE_OLD_DIR"})
        if (!qEnvironmentVariable(name).isEmpty())
            return Error{"cli.usage.test_folder_set", std::string(name) + " is set; it is for tests with the planted stand-in only, "
                                                      "so the real Claude Code usage read was not started and nothing is sent"};
    return std::nullopt;
}

// MG-4944: one text for every spelling of a settings folder.
static QString oneCase(const QString& path) {
#ifdef _WIN32
    return path.toLower();
#else
    return path;  // two folders can differ in letter case only
#endif
}
QString claudeLoginFolder(const QString& named, const QString& home) {
    if (named.isEmpty()) return QString();
    const auto real = [](const QString& path) {
        const QFileInfo f(QDir::cleanPath(QFileInfo(QDir::fromNativeSeparators(path)).absoluteFilePath()));
        const QString target = f.canonicalFilePath();  // empty while the folder does not exist
        return oneCase(target.isEmpty() ? f.filePath() : target);
    };
    const QString folder = real(named);
#ifndef __APPLE__  // there it is not known whether both use one sign-in
    if (folder == real(home + QStringLiteral("/.claude"))) return QString();
#endif
    return folder;
}
std::vector<std::string> usageEarlierLoginKeys(const QString& named, const QString& home) {
    const QString login = claudeLoginFolder(named, home);
    QString text = named;
#ifndef __APPLE__
    if (login.isEmpty() && named.isEmpty()) text = home + QStringLiteral("/.claude");
#endif
    if (text.isEmpty()) return {};
    const QFileInfo folder(QDir::cleanPath(QFileInfo(QDir::fromNativeSeparators(text)).absoluteFilePath()));
    std::set<std::string> keys;
    for (QString path : {text, folder.filePath(), folder.canonicalFilePath(), oneCase(folder.filePath())}) {
        while (path.size() > 1 && (path.endsWith(QLatin1Char('/')) || path.endsWith(QDir::separator()))) path.chop(1);
        if (path.isEmpty()) continue;
        for (const QString& spelling : {path, QDir::fromNativeSeparators(path), QDir::toNativeSeparators(path)})
            for (const QString& end : {QString(), QStringLiteral("/"), QString(QDir::separator())}) keys.insert(ai::usageLoginKey((spelling + end).toStdString()));
    }
    keys.insert(ai::usageLoginKey(text.toStdString()));
    keys.erase(ai::usageLoginKey(login.toStdString()));
    return {keys.begin(), keys.end()};
}

std::string CliStudioRoute::usageLoginKeyNow() const { return ai::usageLoginKey(claudeLoginFolder(QString::fromStdString(loginFolderNamed())).toStdString()); }

std::string CliStudioRoute::loginFolderNamed() const {
    // MG-4108: with no program (the clearing command) the key is the one a program with no extra settings would get.
    const EnvMap parent = program_ && program_->environmentSource ? program_->environmentSource() : processEnvironmentMap();
    const EnvMap env = buildCliEnvironment(parent, program_ ? program_->extraEnv : EnvMap{}, 0);
    const auto it = env.find("CLAUDE_CONFIG_DIR");
    return it == env.end() ? std::string() : it->second;
}

// MG-4198: the login's own state file in the share folder.
QString CliStudioRoute::usageStatePath() const {
    return QDir(usageShareFolder()).filePath(QString::fromStdString(ai::usageStateFileName(usageLoginKeyNow())));
}

// MG-4198: the login's own state file must be readable, or missing; with none, the MG-4108 file is taken over (once, under
// the write lock) when it names this login, ignored when it names another, and a reason to start nothing when it cannot
// be read or names no login. The v3 file is never written, renamed or removed. nullopt: go on.
std::optional<Error> CliStudioRoute::prepareOwnState() const {
    const QString folder = usageShareFolder();
    const std::string key = usageLoginKeyNow();
    const QString own = usageStatePath();
    std::string why;
    switch (classifyState(own, key, &why)) {
        case StateKind::Own: return std::nullopt;
        case StateKind::Missing: break;
        default: return unreadableState(own, why);
    }
    const QString old = QDir(folder).filePath(QString::fromLatin1(ai::kUsageSharedFileNameV3));
    switch (classifyState(old, key, &why)) {
        case StateKind::Missing:
        case StateKind::OtherLogin: return std::nullopt;
        case StateKind::Unreadable:
            return unreadableState(old, why + "; it is the previous program's usage state, and this login has no state file of its own yet");
        case StateKind::Own: break;
    }
    QLockFile write(QDir(folder).filePath(QStringLiteral("midigenesis-claude-usage-shared.lock")));
    write.setStaleLockTime(0);
    (void)write.tryLock(10 * 1000);
    if (QFileInfo::exists(own)) {  // another lane took it over meanwhile
        if (classifyState(own, key, &why) == StateKind::Own) return std::nullopt;
        return Error{ai::kUsageStateUnreadableCode, unreadableStateText(own, why)};
    }
    const auto text = readSmallFile(old);
    if (!text || !ai::parseSharedUsage(*text, key, now(), holdSeconds_))
        return Error{ai::kUsageStateUnreadableCode, unreadableStateText(old, "it changed while it was being taken over")};
    if (const std::string e = writeShared(own, *text, false, key); !e.empty())
        return Error{ai::kUsageStateUnreadableCode, "the usage state of this login could not be taken over from " + old.toStdString() +
                                                        " into " + own.toStdString() + " (" + e +
                                                        "), so no usage read was started and nothing is sent"};
    if (!sharedTrusted(old)) {  // the old file's reading was not to be used; neither is its copy's
        QFile m(invalidMarker(own));
        if (m.open(QIODevice::WriteOnly)) m.write(QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toUtf8());
    }
    logReadStart(readShared(own, key, now(), holdSeconds_), std::string("state taken over from ") + ai::kUsageSharedFileNameV3);
    return std::nullopt;
}

std::optional<Error> CliStudioRoute::prepareUsageState() const {
    (void)makeShareFolder();  // a folder that can't be made shows at the first write, which names the file
    if (auto refused = takeOverOldUsage()) return refused;
    return prepareOwnState();
}

int CliStudioRoute::nextLaneId() {
    static std::atomic<int> n{0};
    return ++n;
}

// MG-3929: one line per usage read started, in the share folder beside the turn lock: the process, the route (lane),
// the time in ms and what it saw (no reading, the failed-read number, what this run is charged up to, no hold). It
// holds no report text, figure or account data; it is restarted once it passes 1 MiB.
void CliStudioRoute::logReadStart(const std::optional<ai::SharedUsage>& seen, const std::string& reason) const {
    const QString path = QDir(usageShareFolder()).filePath(QStringLiteral("midigenesis-claude-usage-starts.jsonl"));
    if (QFileInfo(path).size() > (1 << 20)) QFile::remove(path);
    Json e(JsonObject{{"schema", Json(std::string("mg.cli_usage_read_start/1"))},
                      {"at_ms", Json(static_cast<std::int64_t>(QDateTime::currentMSecsSinceEpoch()))},
                      {"clock", Json(now())},
                      {"pid", Json(static_cast<std::int64_t>(QCoreApplication::applicationPid()))},
                      {"login", Json(usageLoginKeyNow().substr(0, 16))},  // MG-4198: the hash only
                      {"lane", Json(static_cast<std::int64_t>(laneId_))},
                      {"reason", Json(reason)},
                      {"n", Json(seen && seen->openStart ? seen->openStart->n : std::int64_t{0})},
                      {"failed_reads", Json(seen ? seen->failedReads : std::int64_t{0})},
                      {"counted", Json(chargedFailures_)}});
    (void)appendLine(path, e.dump());
}

void CliStudioRoute::beginUsageRun() {
    chargedFailures_ = 0;
    if (!usageSharing() || usageShareFolder().isEmpty()) return;
    (void)prepareUsageState();  // MG-4198: a takeover first, so the login's counts carry over (readUsage refuses otherwise)
    const QString path = usageStatePath();
    if (auto s = readShared(path, usageLoginKeyNow(), now(), holdSeconds_)) chargedFailures_ = s->failedReads;
}

// MG-4108 FR-012: removes only the folder stop of this login, under the write lock; the counters stay. Starts and sends
// nothing. Ok(true) when a stop was removed, Ok(false) when none was set.
Result<bool> CliStudioRoute::clearSuspectedStop() {
    if (auto refused = prepareUsageState()) return *refused;  // MG-4198 FR-007: nothing is cleared in an unreadable file
    const QString path = usageStatePath();
    const std::string key = usageLoginKeyNow();
    QLockFile write(QDir(usageShareFolder()).filePath(QStringLiteral("midigenesis-claude-usage-shared.lock")));
    write.setStaleLockTime(0);
    (void)write.tryLock(10 * 1000);
    // The file can have become unreadable since the first look, with a stop in it: then nothing is cleared, here or beside it.
    const SharedRead known = readSharedKnown(path, key, now(), holdSeconds_);
    if (known.unknown) return Error{ai::kUsageStateUnreadableCode, unreadableStateText(path, known.why) + "; no stop was cleared"};
    auto cur = known.state;
    const bool marked = QFileInfo::exists(stopMark(path));
    if (marked && !QFile::remove(stopMark(path)))
        return Error{ai::kUsageStartUnwritableCode, "the folder stop could not be removed: " + stopMark(path).toStdString()};
    if (marked) logReadStart(cur, "folder stop beside the state file cleared by a person");
    if (!cur || !cur->modelReplyStop) return marked;
    cur->modelReplyStop.reset();
    if (const std::string e = writeShared(path, ai::sharedUsageText(*cur, key), false, key); !e.empty())
        return Error{ai::kUsageStartUnwritableCode, "the folder stop could not be removed from " + path.toStdString() + " (" + e + ")"};
    logReadStart(cur, "folder stop cleared by a person (" + ai::usageFailuresText(*cur) + " stay counted)");
    return true;
}

// MG-3929: a write of the shared file that failed after its retries: one usage-log line with the error (no figure).
void CliStudioRoute::logShareWriteFailure(const std::string& error, std::int64_t at) const {
    if (dataDir_.isEmpty()) return;  // a route that only looks at the holds has no log of its own
    Json e(JsonObject{{"schema", Json(std::string("mg.cli_usage_share_write_failed/1"))}, {"at", Json(at)},
                      {"error", Json(error)}, {"shared_file_trusted", Json(sharedTrusted(usageStatePath()))}});
    (void)appendLine(usageLogFile(), e.dump());
}

bool CliStudioRoute::rememberRefusedLimits(const std::string& rawStream) const {
    ai::SharedUsage s;
    if (const auto got = ai::readingFromStream(rawStream)) s.refused = ai::refusedInReply(*got, now());
    if (!anyLimit(s.refused)) {  // named only in Claude Code's own words
        const ai::CliLimit l = ai::cliLimitOfReply(rawStream);
        if (l.source == "text" && (l.kind == "weekly" || l.kind == "session")) ai::noteRefusedLimit(s, l.kind == "weekly", now(), l.resetsAt);
    }
    if (!anyLimit(s.refused)) return false;
    UnstoredLimits& u = unstored();
    std::lock_guard lock(u.m);
    addTo(u.of[usageStatePath()], s.refused);
    return true;
}

void CliStudioRoute::storeRefusedLimits() {
    if (auto refused = prepareUsageState()) return logShareWriteFailure(refused->message, now());
    const std::string key = usageLoginKeyNow();
    const QString path = usageStatePath();
    std::string error;
    {
        const UsageStateLock write(usageShareFolder());
        const SharedRead known = readSharedKnown(path, key, now(), holdSeconds_);
        if (!write.held()) {
            error = "another program is writing the usage state file";
        } else if (known.unknown) {
            error = known.why;
        } else {
            std::optional<ai::SharedUsage> s = known.state ? *known.state : newRecord();
            const auto seen = unstoredLimits(path);
            applyMarks(s, path, now());
            error = writeShared(path, ai::sharedUsageText(*s, key), true, key);
            if (error.empty()) {
                noteUsed();
                settleUnstored(path, seen, {});
            }
        }
    }
    if (!error.empty()) logShareWriteFailure("a refused limit could not be stored; this program goes on holding its sends (" + error + ")", now());
}

void CliStudioRoute::keepRefusedLimits(const std::string& rawStream) {
    if (usageSharing() && !usageShareFolder().isEmpty() && rememberRefusedLimits(rawStream)) storeRefusedLimits();
}

std::optional<UsageReading> CliStudioRoute::shareReplyReading(const std::string& rawStream) {
    if (!usageSharing() || usageShareFolder().isEmpty()) return std::nullopt;  // no folder: nothing was sent either
    const bool limits = rememberRefusedLimits(rawStream);  // MG-4858: first, so no way out below loses them
    const auto got = ai::readingFromStream(rawStream);
    if (!got) {  // no parseable rate-limit event changes nothing else
        if (limits) storeRefusedLimits();
        return std::nullopt;
    }
    // MG-3929 FR-009/FR-014: an unknown status gives no reading and drops the shared one (a normal read follows);
    // extra usage (isUsingOverage) is written to the shared file and holds every run of the login.
    if (!got->reading && !got->unknownStatus && !got->usingOverage && !limits) return std::nullopt;
    // MG-4198 (reader's check of 2026-12-22): extra usage that the state file cannot take now is written beside it, so
    // every lane of the login is held; this lane is held by its own reply in any case.
    const auto extraUsageBeside = [&]() -> std::optional<UsageReading> {
        if (!got->usingOverage) return std::nullopt;
        const std::int64_t when = got->eventAt > 0 ? got->eventAt : now();
        if (!writeMark(extraUsageMark(usageStatePath()), when, laneId_, ai::kUsageExtraUsageHoldSeconds))
            logShareWriteFailure("extra usage could not be written beside the usage state file either: " +
                                     extraUsageMark(usageStatePath()).toStdString(), now());
        UsageReading x = got->reading.value_or(UsageReading{});
        x.usingOverage = true;
        if (x.readAt <= 0) x.readAt = when;
        if (x.source.empty()) x.source = ai::kUsageStreamSource;
        if (!got->reading) x.fiveHourReported = x.weeklyReported = false;
        return x;
    };
    if (auto refused = prepareUsageState()) {  // MG-4198 FR-009: never written into an unreadable state file
        logShareWriteFailure(refused->message, now());
        return extraUsageBeside();
    }
    const std::int64_t at = now();
    const std::string key = usageLoginKeyNow();
    // Only the short write lock, never the readers' turn (a usage read can hold that for minutes).
    const QString path = usageStatePath();
    ai::SharedUsage merged;
    std::string writeError;
    {
        QLockFile write(QDir(usageShareFolder()).filePath(QStringLiteral("midigenesis-claude-usage-shared.lock")));
        write.setStaleLockTime(0);
        (void)write.tryLock(10 * 1000);
        const SharedRead known = readSharedKnown(path, key, at, holdSeconds_);
        if (known.unknown) {  // MG-4198: locked or damaged right now; the state is left as it is
            logShareWriteFailure("the usage state file could not be read for a reply's reading (" + known.why + ")", at);
            return extraUsageBeside();
        }
        std::optional<ai::SharedUsage> old = known.state ? *known.state : newRecord();
        const auto seen = unstoredLimits(path);
        applyMarks(old, path, at);  // a note beside the file binds this lane too, whatever its own reply says
        if (got->reading) {
            merged = ai::mergeSharedReading(old, *got->reading, got->status);
            merged.readAnew = false;  // MG-4858: figures of this login's own reply
        } else {
            merged = old.value_or(ai::SharedUsage{});
            if (got->unknownStatus) {
                merged.reading.reset();
                merged.status.clear();
            }
        }
        if (got->usingOverage && (merged.extraUsageAt == 0 || !merged.extraUsageNote.empty())) {
            merged.extraUsageAt = got->eventAt > 0 ? got->eventAt : at;  // the reply's own time, not that of an unreadable note
            merged.extraUsageNote.clear();
        }
        // A limit refused in this reply holds the login's shared reading too, also without a figure. MG-4858: not one that a newer
        // reading has shown to be over.
        const bool week = got->weeklyRejected && merged.refused.weekly.holds(at);
        const bool five = got->fiveHourRejected && merged.refused.fiveHour.holds(at);
        if (week || five) {
            if (!merged.reading) {
                UsageReading f;
                f.readAt = got->eventAt > 0 ? got->eventAt : at;
                f.source = ai::kUsageStreamSource;
                f.fiveHourReported = f.weeklyReported = false;  // MG-3910 FR-015: the reply named the limit, no figure
                merged.reading = f;
            }
            UsageReading& u = *merged.reading;
            if (week && !u.weeklyRejected) {
                u.weeklyRejected = true;
                u.resetsAt = got->weeklyResetsAt;
            }
            if (five) {
                u.fiveHourRejected = true;
                u.fiveHourResetsAt = got->fiveHourResetsAt;
                if (!u.weeklyRejected) u.resetsAt = got->fiveHourResetsAt;
            }
        }
        writeError = writeShared(path, ai::sharedUsageText(merged, key), true, key);
        settleUnstored(path, seen, writeError.empty() ? ai::SharedUsage::Refused{} : merged.refused);
        if (writeError.empty()) noteUsed();
    }
    if (!writeError.empty()) {
        // Not shared: this lane may still settle on its own reply's figure; the other lanes read afresh.
        logShareWriteFailure(writeError, at);
        if (got->reading) merged.reading = *got->reading;
        if (got->usingOverage) (void)extraUsageBeside();  // the other lanes are held too
    }
    if (merged.extraUsageAt > 0) {  // never overruled by a percentage
        UsageReading x = merged.reading.value_or(UsageReading{});
        x.usingOverage = true;
        x.extraUsageNote = merged.extraUsageNote;
        if (x.readAt <= 0) x.readAt = merged.extraUsageAt;
        if (x.source.empty()) x.source = ai::kUsageStreamSource;
        if (!merged.reading) x.fiveHourReported = x.weeklyReported = false;
        merged.reading = x;
    }
    if (!merged.reading) return std::nullopt;
    UsageReading r = *merged.reading;  // the newest by source time (this reply's, or a newer one another run wrote)
    r.shared = !got->reading || r.source != got->reading->source || r.readAt != got->reading->readAt ||
               r.weeklyPercent != got->reading->weeklyPercent || r.weeklyReported != got->reading->weeklyReported;
    Json e = usageLogEntry(Result<UsageReading>(r), at, std::nullopt, {}, std::string(), std::nullopt);
    e["source"] = Json(r.source);
    e["source_read_at"] = Json(r.readAt);
    e["source_documented"] = Json(false);
    e["shared"] = Json(r.shared);
    e["from_reply"] = Json(true);
    if (r.usingOverage) e["extra_usage"] = Json(true);  // FR-014
    if (!appendLine(usageLogFile(), e.dump())) return std::nullopt;
    return r;
}

Result<UsageReading> CliStudioRoute::readUsage(std::optional<std::int64_t> delivered, const std::atomic<bool>* stop, bool pastLimit) {
    const auto stopped = [stop] { return stop && stop->load(); };  // MG-4439: a person ended this reading
    const Error stoppedWaiting{"cli.usage.read_stopped", "you stopped the usage reading before Claude Code was started for it"};
    // MG-4439: the send window and a song batch can ask the same route; what a reading keeps in it is not shared between threads.
    std::unique_lock oneRead(usageReads_, std::defer_lock);
    while (!oneRead.try_lock_for(std::chrono::milliseconds(kOfflineWatchMs))) {
        std::optional<Error> end = offlineRefusal(offline_);
        if (!end && stopped()) end = stoppedWaiting;
        if (!end) continue;
        (void)appendLine(usageLogFile(), usageLogEntry(Result<UsageReading>(*end), now(), delivered, {}, std::string(), std::nullopt).dump());
        return *end;
    }
    std::int64_t at = now();
    const std::int64_t asked = at;
    std::vector<std::string> names;
    std::string rawFile;
    std::optional<int> exitCode;  // MG-3908: logged on the read's line
    lastUsageRawFile_.clear();
    nextUsageReadDue_ = 0;
    Result<UsageReading> r = Error{"cli.usage.reader_failed", "Claude Code was not found"};
    std::optional<UsageReading> sharedUse;  // MG-3929
    bool folderStopSeen = false;            // MG-4108: paused by the folder stop, not by a read of this lane
    NetworkHold offlineStop;                // MG-4227: the mode that ended a reading that had started
    bool personStop = false;                // MG-4439: a person ended a reading that had started
    // MG-3908 FR-003: with no program a set API-key variable is still named, so the line says api_key_set, not subscription.
    if (!program_) names = apiKeyVariables(noProgramEnv_ ? noProgramEnv_() : processEnvironmentMap(), EnvMap{});
    if (auto off = offlineRefusal(offline_)) {
        r = *off;  // MG-4104: reading the usage starts Claude Code (`-p /usage`); while Offline nothing is started
    } else if (program_) {
        const EnvMap parent = program_->environmentSource ? program_->environmentSource() : processEnvironmentMap();
        names = apiKeyVariables(parent, program_->extraEnv);
        if (selfStop_) {  // MG-4108: this run stopped itself (its folder stop could not be written)
            r = *selfStop_;
            folderStopSeen = true;
        } else if (!names.empty()) {
            r = Error{"cli.usage.api_key_set", "an API-key variable is set, so Claude Code would not use the subscription; nothing was started"};
        } else if (auto refused = testFolderRefusal()) {
            r = *refused;
        } else {
            // MG-3773: reads on one machine take turns, so two runs asking at once do not clash; a holder that ended
            // frees the lock (stale time 0: only a dead holder's lock is taken over).
            // MG-3929: while a run waits (at most the read limit plus the failure hold plus 30 s, kUsageLockWaitSeconds
            // at the defaults) it looks at the login's
            // shared file every 250 ms and takes a valid reading (at most 300 s from its source time) the moment another
            // run writes it. A failure recorded by a read of this login holds every run from reading for the hold
            // (60 s); each run returns one recorded failure once (one of its tries) and then waits for the hold to end.
            // A run reads only while it holds the turn, and never after its wait ran out.
            const std::string key = usageLoginKeyNow();
            const QString sharePath = usageStatePath();
            const bool sharing = usageSharing();
            std::optional<ai::SharedUsage> shared;
            // MG-4108: the read limit of this route (the time a start record may stay open) in seconds.
            const std::int64_t readLimit = static_cast<std::int64_t>(usageTimeoutMs_) / 1000;
            const QString writeLockPath = QDir(usageShareFolder()).filePath(QStringLiteral("midigenesis-claude-usage-shared.lock"));
            std::optional<Error> stopNow;  // MG-4108: a pause decided on the way (folder stop, folder limit, unwritable record)
            // MG-4108 (reader's check of 2026-12-22): a folder stop that the state file cannot take is written beside it,
            // where every lane of the login reads it; only if that fails too does this run stop alone (and say so).
            // `failures`: the number of failed reads in a row (AC-5).
            const auto stopElsewhere = [&](const std::string& e, const std::string& failures) -> std::string {
                const QString mark = stopMark(sharePath);
                if (writeMark(mark, now(), laneId_))
                    return "the folder stop could not be written into " + sharePath.toStdString() + " (" + e + "), so it was written into " +
                           mark.toStdString() + ", which every run of this login reads: every usage read of this login is stopped "
                           "until a person clears it (" + failures + "). A person can check usage-log.jsonl for the possible "
                           "send, then run "
                           "`midigenesis_ws factory usage --clear-suspected`";
                const std::string why = "this run has stopped its usage reads, but the stop could not be written into " +
                                        sharePath.toStdString() + " (" + e + ") or into " + mark.toStdString() +
                                        ", so other runs of this login in the folder may go on reading until a person acts (" + failures +
                                        "). "
                                        "A person can stop the other runs, make the file and its folder writable, check "
                                        "usage-log.jsonl for the possible send and start this run again";
                selfStop_ = Error{ai::kUsageModelReplySuspectedCode,
                                  "an earlier usage read of this run answered with text that looks like a model reply; " + why};
                return why;
            };
            enum class Next { Use, Failed, Read, Wait, Pause };
            // MG-4108 FR-004: a start record with no end after the read limit + 30 s is one failure, counted once by the
            // lane that finds it, under the write lock (empty on success, else the write error).
            const auto countDead = [&]() -> std::string {
                QLockFile write(writeLockPath);
                write.setStaleLockTime(0);
                (void)write.tryLock(10 * 1000);
                auto cur = readShared(sharePath, key, now(), holdSeconds_);
                if (!cur || !cur->openStart ||
                    ai::decideUsageStep(cur, cur->failedReads, now(), readLimit) != ai::UsageStep::CountDead)
                    return std::string();  // another lane counted it, or its lane ended
                const ai::SharedUsage::Start dead = *cur->openStart;
                ai::SharedUsage m = *cur;
                m.openStart.reset();
                ai::recordFailedUsageRead(m, dead.at + readLimit,
                                          "usage read " + std::to_string(dead.n) + " (lane " + std::to_string(dead.lane) + ", process " +
                                              std::to_string(dead.pid) + ") started at " + ai::usageTimeText(dead.at) +
                                              " had no end after the read limit");
                const std::string e = writeShared(sharePath, ai::sharedUsageText(m, key), false, key);
                if (e.empty()) logReadStart(m, "start record " + std::to_string(dead.n) + " counted as a failure (no end after the read limit)");
                return e;
            };
            // MG-4108 (research check of 9cf024f13f): times further ahead than this clock were set to it when read; write
            // the file back once under the write lock, so a shortened due time really runs out, and log it.
            const auto writeBackClamped = [&]() {
                QLockFile write(writeLockPath);
                write.setStaleLockTime(0);
                (void)write.tryLock(10 * 1000);
                auto cur = readShared(sharePath, key, now(), holdSeconds_);
                if (!cur || cur->clamped.empty()) return;
                std::string names;
                for (const auto& n : cur->clamped) names += (names.empty() ? "" : ", ") + n;
                if (const std::string e = writeShared(sharePath, ai::sharedUsageText(*cur, key), false, key); e.empty())
                    logReadStart(cur, "times ahead of this clock set to now and written back: " + names);
                else
                    logShareWriteFailure(e, now());
            };
            const auto look = [&]() {
                for (int recount = 0;; ++recount) {
                    // MG-4198: the login's own state (taken over from the MG-4108 file if needed); a file that cannot be
                    // read is never taken for "no stop".
                    if (sharing) {
                        if (auto refused = prepareUsageState()) {
                            stopNow = *refused;
                            return Next::Pause;
                        }
                    }
                    at = now();
                    shared.reset();
                    if (sharing) {
                        SharedRead now_ = readSharedKnown(sharePath, key, at, holdSeconds_);
                        if (now_.unknown) {
                            stopNow = Error{ai::kUsageStateUnreadableCode, unreadableStateText(sharePath, now_.why)};
                            return Next::Pause;
                        }
                        shared = now_.state;
                        applyMarks(shared, sharePath, at);
                        if (shared) ai::dropFiguresBeforeLimits(*shared, at);
                        if (pastLimit && shared && shared->reading && shared->reading->readAt <= asked && ai::refusedLimit(*shared, at))
                            shared->reading.reset();
                    }
                    if (shared && !shared->clamped.empty()) writeBackClamped();
                    if (chargedFailures_ < 0) chargedFailures_ = shared ? shared->failedReads : 0;  // this run's start
                    // MG-3929 FR-002 (lead, 2026-12-22): a shared reading not newer than this route's last studio send
                    // counts as none, so a normal read follows (holds, limits and stops as they are). Only send() sets
                    // the time, so the factory command line, which never sends through this route, is unchanged.
                    if (shared && shared->reading && lastSendStartedAt_ && shared->reading->readAt <= *lastSendStartedAt_)  // amendment 001 FR-002a
                        shared->reading.reset();
                    // Every failed read since this run's start (or its last reading, or the login's last good read) costs
                    // it one try, whether or not it looked during that failure's hold (MG-3929).
                    switch (ai::decideUsageStep(shared, chargedFailures_, at, readLimit)) {
                        case ai::UsageStep::Use: return Next::Use;
                        case ai::UsageStep::Charge: return Next::Failed;
                        case ai::UsageStep::Wait: return Next::Wait;  // a read is running, or the 60 s hold
                        case ai::UsageStep::Read: return Next::Read;
                        case ai::UsageStep::Stopped:
                            stopNow = Error{ai::kUsageModelReplySuspectedCode, ai::usageFolderStopText(*shared)};
                            return Next::Pause;
                        case ai::UsageStep::FolderLimit:
                            stopNow = Error{ai::kUsageFolderLimitCode, ai::usageFolderLimitText(*shared, at)};
                            nextUsageReadDue_ = shared->nextReadDue;
                            return Next::Pause;
                        case ai::UsageStep::CountDead:
                            if (const std::string e = countDead(); !e.empty() || recount > 3) {
                                stopNow = Error{ai::kUsageStartUnwritableCode,
                                                "a usage read of this login started and never ended, and that could not be recorded in " +
                                                    sharePath.toStdString() + " (" + (e.empty() ? std::string("it kept changing") : e) +
                                                    "); nothing was started. A person can make the folder writable" + ai::usageOrTypeIt(*shared)};
                                return Next::Pause;
                            }
                            break;  // counted: decide again
                    }
                }
            };
            QLockFile turn(QDir(usageShareFolder()).filePath(QStringLiteral("midigenesis-claude-usage.lock")));
            turn.setStaleLockTime(0);
            const qint64 waitMs = static_cast<qint64>(usageTimeoutMs_) + (static_cast<qint64>(holdSeconds_) + 30) * 1000;
            QElapsedTimer waited;
            waited.start();
            Next next = Next::Wait;
            for (;;) {
                if (auto offNow = offlineRefusal(offline_)) {  // MG-4227: Offline ends the wait for a turn; nothing starts
                    stopNow = *offNow;
                    next = Next::Pause;
                    break;
                }
                if (stopped()) {
                    stopNow = stoppedWaiting;
                    next = Next::Pause;
                    break;
                }
                next = look();
                if (next == Next::Read) {
                    if (turn.tryLock(250)) {
                        next = look();  // the last holder may have written just before it let go
                        if (next != Next::Wait) break;
                        turn.unlock();
                    }
                } else if (next == Next::Wait) {
                    QThread::msleep(250);
                } else {
                    break;
                }
                if (waited.elapsed() >= waitMs) {
                    next = Next::Wait;
                    break;
                }
            }
            // MG-4108 FR-003: before the read its start record is written into the shared file (under the write lock,
            // from the file as it is now); a lane that cannot write it starts nothing.
            if (next == Next::Read && sharing) {
                QLockFile write(writeLockPath);
                write.setStaleLockTime(0);
                (void)write.tryLock(10 * 1000);
                SharedRead now_ = readSharedKnown(sharePath, key, now(), holdSeconds_);
                ai::SharedUsage m = now_.state ? *now_.state : newRecord();
                m.startSeq += 1;
                m.openStart = ai::SharedUsage::Start{m.startSeq, now(), laneId_, static_cast<std::int64_t>(QCoreApplication::applicationPid())};
                if (now_.unknown) {
                    stopNow = Error{ai::kUsageStateUnreadableCode, unreadableStateText(sharePath, now_.why)};
                    next = Next::Pause;
                } else if (const std::string e = writeShared(sharePath, ai::sharedUsageText(m, key), false, key); !e.empty()) {
                    stopNow = Error{ai::kUsageStartUnwritableCode,
                                    "the start record of a usage read could not be written into " + sharePath.toStdString() + " (" + e +
                                        "), so no usage read was started (" + ai::usageFailuresText(m) +
                                        "). A person can make the shared file and its folder writable" + ai::usageOrTypeIt(m)};
                    next = Next::Pause;
                } else {
                    noteUsed();
                    shared = m;
                }
            }
            if (next == Next::Use) {
                // MG-3929 FR-014: extra usage recorded for this login stops every run; no percentage overrules it.
                UsageReading u = shared->reading.value_or(UsageReading{});
                if (shared->extraUsageAt > 0) {
                    u.usingOverage = true;
                    u.extraUsageNote = shared->extraUsageNote;
                    if (!shared->reading) {
                        u.readAt = shared->extraUsageAt;
                        u.source = ai::kUsageStreamSource;
                        u.fiveHourReported = u.weeklyReported = false;
                        u.shared = true;
                    }
                }
                sharedUse = u;
                r = *sharedUse;
                chargedFailures_ = shared->failedReads;  // a reading: later failures count from here
            } else if (next == Next::Pause) {
                r = *stopNow;
                if (stopNow->code == ai::kUsageModelReplySuspectedCode) folderStopSeen = true;
            } else if (next == Next::Failed) {
                chargedFailures_ = std::max(chargedFailures_, shared->failedReadsAtSuccess) + 1;
                r = Error{"cli.usage.reader_failed",
                          "a usage read of this login failed (" + std::to_string(shared->failedReads - chargedFailures_ + 1) +
                              " not yet counted by this run" +
                              (shared->failedAt > 0 ? ", " + std::to_string(at - shared->failedAt) + " s ago: " + shared->failureReason
                                                    : std::string()) +
                              "), so this run counts it as one of its tries and starts no read; " + ai::usageFailuresText(*shared)};
            } else if (next == Next::Wait) {
                r = Error{"cli.usage.reader_failed", "waited " + std::to_string(waited.elapsed() / 1000) +
                                                         " s for another usage read of this login; no read was started" +
                                                         (shared ? "; " + ai::usageFailuresText(*shared) : std::string())};
            } else {
            if (sharing) logReadStart(shared, "no valid shared reading, every failure counted, no hold, no folder limit");
            // MG-3774 AC-3: the full argument list (prefix arguments included) holds -p once, followed by exactly
            // /usage; it is given to the program as a list (QProcess: no shell, no command string built here).
            std::vector<std::string> argv;
            for (const auto& a : program_->prefixArgs) argv.push_back(a.toStdString());
            for (const auto& a : usageReportArgs()) argv.push_back(a);
            const std::optional<Error> badArg = checkUsageReportArgs(argv);
            // MG-3774 AC-1: with MG_NO_LIVE_CALLS=1 only a planted stand-in may start.
            const std::optional<Error> live = badArg ? std::nullopt : cliLiveCallRefusal(program_->program);
            // MG-4227: the last look before the program starts (the start record was waited for).
            std::optional<Error> offlineNow = offlineRefusal(offline_);
            if (!offlineNow && stopped()) offlineNow = stoppedWaiting;
            QProcess p;
            bool started = false;
            // MG-4227: waits for the report; Offline (also stored by another window) ends the wait. True: the program ended.
            const auto reportCame = [&] {
                QElapsedTimer running;
                running.start();
                while (p.state() != QProcess::NotRunning) {
                    const qint64 left = usageTimeoutMs_ - running.elapsed();
                    if (left <= 0) return false;
                    if (p.waitForFinished(static_cast<int>(std::min<qint64>(left, kOfflineWatchMs)))) break;
                    // waitForFinished(0): a report that came while the check was read is kept.
                    const NetworkHold by = p.state() != QProcess::NotRunning ? networkHold() : NetworkHold();
                    if ((by || stopped()) && !p.waitForFinished(0)) {
                        offlineStop = by;
                        personStop = !by;
                        return false;
                    }
                }
                return true;
            };
            if (!badArg && !live && !offlineNow) {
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
            } else if (offlineNow) {
                r = *offlineNow;
            } else if (!started) {
                r = Error{"cli.usage.reader_failed", "Claude Code could not be started"};
            } else if (!reportCame()) {
                p.kill();  // never left running (FR-011)
                p.waitForFinished(5000);
                if (offlineStop) r = Error{holdCode(offlineStop), holdChosen(offlineStop) + " while Claude Code read the usage, so the program was "
                                                                  "stopped; that reading may be charged, although a usage report normally is "
                                                                  "not; nothing is read again"};
                else if (personStop) r = Error{"cli.usage.read_stopped", "you stopped the usage reading; it may be charged, although a usage "
                                                                        "report normally is not"};
                else r = Error{"cli.usage.reader_failed",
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
            // MG-3929: only a real read writes the shared file: a reading (newest by source time wins), or a report
            // without figures (its time and reason, never a figure).
            QLockFile write(writeLockPath);
            write.setStaleLockTime(0);
            if (sharing) (void)write.tryLock(10 * 1000);
            // MG-4108: the read's end closes its start record (if the write is lost, the open record later counts as a
            // failure, and no lane uses a reading older than it).
            // MG-4108 (research check of 9cf024f13f): the file as it is now (now(), never the time the read began: a read
            // may take minutes, and a note written meanwhile must not look "in the future" and be dropped).
            SharedRead end = sharing ? readSharedKnown(sharePath, key, now(), holdSeconds_) : SharedRead{};
            // A stop or extra usage written beside the file while this read ran binds this lane too (and goes into the file).
            const auto unstoredSeen = unstoredLimits(sharePath);
            if (sharing && !end.unknown) {
                if (!end.state) end.state = newRecord();  // MG-4858: a mark never hides that the record was lost
                applyMarks(end.state, sharePath, now());
            }
            if (!sharing) {
            } else if (end.unknown) {
                // MG-4198: the state cannot be read now, so this read is neither used nor counted, and the file is left
                // as it is (its failure count and folder stop may be in it). A suspected model reply still stops the folder.
                logShareWriteFailure("the usage state file could not be read at the end of a usage read (" + end.why + ")", at);
                const bool suspected = started && !r.ok() && r.error().code == ai::kUsageModelReplySuspectedCode;
                r = Error{suspected ? ai::kUsageModelReplySuspectedCode : ai::kUsageStateUnreadableCode,
                          (suspected ? r.error().message + "; " : std::string()) + unreadableStateText(sharePath, end.why) +
                              "; the usage read that had started was not used or counted" +
                              (suspected ? "; " + stopElsewhere("it could not be read", ai::usageFailuresText(shared.value_or(ai::SharedUsage{})) +
                                                                                            ", before this read")
                                         : std::string())};
            } else if (r.ok()) {
                const std::optional<ai::SharedUsage> cur = end.state;
                ai::SharedUsage m = ai::mergeSharedReading(cur, r.value(), std::string());
                m.failedAt = 0;
                m.failureReason.clear();
                m.failedReadsAtSuccess = m.failedReads;  // a good read: every run counts later failures from here
                m.nextReadDue = 0;                       // and the folder limit starts again from zero (FR-002)
                m.openStart.reset();
                m.readAnew = false;  // MG-4858
                chargedFailures_ = m.failedReads;
                const std::string e = writeShared(sharePath, ai::sharedUsageText(m, key), true, key);
                if (!e.empty()) logShareWriteFailure(e, at);
                settleUnstored(sharePath, unstoredSeen, e.empty() ? ai::SharedUsage::Refused{} : m.refused);
                // A newer reading written by another lane during this read (a rejection, say) and extra usage recorded
                // meanwhile bind this lane too: it sends only on what the file now says.
                const bool ownRejected = r.value().weeklyRejected || r.value().fiveHourRejected;
                if (m.reading && (m.reading->readAt > r.value().readAt ||
                                  (!ownRejected && (m.reading->weeklyRejected || m.reading->fiveHourRejected)))) {
                    UsageReading newer = *m.reading;
                    newer.shared = true;
                    r = newer;
                }
                if (m.extraUsageAt > 0) {
                    UsageReading u = r.value();
                    u.usingOverage = true;
                    u.extraUsageNote = m.extraUsageNote;
                    r = u;
                }
            } else {
                // Every failed read that started (no answer in time, an exit code, no figures, a suspected model
                // reply) holds the login; it is this run's own try, so it is not returned to this run a second time.
                // MG-4108: from the eighth in a row no read starts for 30 minutes; a suspected model reply stops the
                // whole folder until a person clears it. A read that never started, or that Offline (MG-4227) or a person (MG-4439)
                // stopped (no failure of the login), only closes its record.
                ai::SharedUsage m = end.state ? *end.state : newRecord();
                m.openStart.reset();
                const bool failedRead = started && !offlineStop && !personStop;
                if (failedRead) {
                    ai::recordFailedUsageRead(m, now(), r.error().message);
                    chargedFailures_ = m.failedReads;  // this run's own try
                    if (r.error().code == ai::kUsageModelReplySuspectedCode && !m.modelReplyStop)
                        m.modelReplyStop = ai::SharedUsage::Stop{now(), laneId_};
                }
                const std::string e = writeShared(sharePath, ai::sharedUsageText(m, key), false, key);
                if (!e.empty()) logShareWriteFailure(e, at);
                if (failedRead && m.modelReplyStop && !e.empty()) {
                    r = Error{r.error().code, r.error().message + "; " + stopElsewhere(e, ai::usageFailuresText(m))};
                } else if (failedRead) {
                    if (m.modelReplyStop)
                        r = Error{r.error().code, r.error().message + "; " + ai::usageFolderStopText(m)};
                    else if (ai::usageFailuresInRow(m) >= ai::kUsageFolderLimitFailures) {
                        r = Error{r.error().code, r.error().message + "; " + ai::usageFolderLimitText(m, now())};
                        nextUsageReadDue_ = m.nextReadDue;
                    }
                    else
                        r = Error{r.error().code, r.error().message + "; " + ai::usageFailuresText(m)};
                }
            }
            }
        }
    }
    lastUsageRawFile_ = rawFile;
    Json entry = usageLogEntry(r, at, delivered, names, rawFile, exitCode);
    if (offlineStop || personStop) entry["possible_send"] = Json(true);  // MG-4227: it had started, so the person counts it
    if (folderStopSeen) {  // MG-4108: no read started, so no possible send of this lane (the stop's own read counted it)
        entry["possible_send"] = Json(false);
        entry["folder_stop"] = Json(true);
    }
    if (sharedUse) {  // MG-3929: a shared use is its own line, with the source and its read time
        entry["shared"] = Json(true);
        entry["source"] = Json(sharedUse->source);
        entry["source_read_at"] = Json(sharedUse->readAt);
        if (sharedUse->source == ai::kUsageStreamSource) entry["source_documented"] = Json(false);
    }
    if (!appendLine(usageLogFile(), entry.dump())) {
        return Error{"cli.usage.log_unwritable", "the usage reading could not be recorded; sends pause until it can be"};
    }
    return r;
}

}  // namespace mg::qt
