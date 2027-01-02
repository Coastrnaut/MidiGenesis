// MG-3588: the studio's opt-in, announced Claude Code CLI route (see the header and
// specs/3588-mg-3588-studio-cli-backend). One send at a time; the guard runs at Send and again immediately before the
// program starts; nothing is resent and nothing else runs in its place.
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/ai/live_call_guard.h"

#include <QCryptographicHash>
#include <atomic>
#include <QCoreApplication>
#include "midigenesis/core/platform.h"
#include "stop_key_child.h"
#include "usage_lock.h"

#include <algorithm>
#include <set>
#include <utility>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QThread>
#include <QElapsedTimer>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimeZone>
#include <QUuid>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/guard_file.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/proof_budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/offline_watch.h"
#include "midigenesis/qt/paid_work_gate.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/private_work_folder.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/studio_profile.h"
#include "midigenesis/workspace/consent_store.h"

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

// MG-4774: for the call and refusal records of a song and the usage log: locked, and never glued to a cut-off line. The log of
// usage starts keeps appendLine: it is written while the login's usage lock is held, which must not wait for another lock.
bool appendSharedLine(const QString& file, const std::string& line, std::chrono::milliseconds wait = std::chrono::seconds(10)) {
    QDir().mkpath(QFileInfo(file).absolutePath());
    RecordAppendOptions options;
    options.lockWait = wait;
    return appendRecordLine(toPath(file), line, options).ok();
}
constexpr std::chrono::seconds kUsageLogWait{2};  // for the lines that are written without the login's usage lock

// MG-4067: a started send that returned no usable reply keeps what arrived in the data folder, under the song's id (local, never
// in the song or the portable archive): a complete reply left unused by Cancel goes into the call's reply file, and the raw stream into
// the call's stream file. The call record names how the reply was kept and the stream file. Nothing is sent again.
// MG-4612 FR-012: an answer that response isolation denied is the one exception. No file holds its words: the call record gets the
// reason, the size, the hash and the usage, and the panel shows the words. Every other failed or stopped send is kept as before.
void keepCliReplyAndStream(CliSendOutcome& out, const ClaudeCodeCliProvider* cli, const Json& cell, const QString& folder) {
    JsonObject rec = out.callRecord.asObject();
    const bool denied = out.response.isolationDenied;
    if (denied) {
        const auto& r = out.response;
        rec["denied_reply"] = Json(JsonObject{
            {"reason", r.failure.message},
            {"bytes", static_cast<std::int64_t>(r.refusedText.size())},
            {"sha256", sha256(r.refusedText)},
            {"input_tokens", r.usage.reported ? Json(r.usage.inputTokens) : Json()},
            {"output_tokens", r.usage.reported ? Json(r.usage.outputTokens) : Json()}});
    }
    if (!denied && cell.isObject() && cell.contains("reply_kept")) rec["reply_kept"] = cell["reply_kept"];
    if (cli && !out.response.ok && !denied) {
        if (!cli->lastKeptReply().empty() && out.replyPath.isEmpty())
            out.replyPath = keepNewCallFile(folder, out.callNumber, QStringLiteral(".txt"), cli->lastKeptReply());
        if (!cli->lastRawStream().empty())
            out.streamPath = keepNewCallFile(folder, out.callNumber, QStringLiteral(".stream.jsonl"), cli->lastRawStream());
    }
    // MG-4373: the names of the files really written, which need not be call-N.
    if (!out.replyPath.isEmpty()) rec["reply_path"] = ("replies/" + QFileInfo(out.replyPath).fileName()).toStdString();
    if (!out.streamPath.isEmpty()) rec["stream_path"] = ("replies/" + QFileInfo(out.streamPath).fileName()).toStdString();
    // MG-4610 FR-019: a whole answer came and no file holds it; without this the record reads like that of a call without an answer.
    if (!denied && out.replyPath.isEmpty() && !(out.response.text.empty() && out.keptReply.empty())) rec["reply_saved"] = Json(false);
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

std::optional<Error> cliAnswerHold(const QString& projectDir, bool answerKeptBesideSongs) {
    if (const auto paused = answerKeptBesideSongs ? paidWorkPause() : paidRequestPause()) return Error{kPersistencePausedCode, *paused};
    if (!answerKeptBesideSongs) return std::nullopt;
    const QString folder = CliStudioRoute::providerFolder(projectDir);
    const QString probe = projectDir.isEmpty() ? QString() : keepNewCallFile(folder, 0, QStringLiteral(".probe"), "probe");
    if (!probe.isEmpty() && QFile::remove(probe)) return std::nullopt;
    // Owner wording (ruling 488, draft).
    return Error{"cli.answer_folder_unwritable", "Not sent: Claude Code's answer could not be kept on this computer (" +
                                                     QDir::toNativeSeparators(QDir(folder).filePath(QStringLiteral("replies"))).toStdString() + " cannot be written)."};
}

CliStudioRoute::CliStudioRoute(QString settingsFile, QString dataDir)
    : settingsFile_(std::move(settingsFile)), dataDir_(std::move(dataDir)),
      consentPlace_(settingsFile_.isEmpty() ? ws::resolveConsentStorePath()  // no settings file: this route keeps no consent
                                            : toPath(QFileInfo(settingsFile_).absolutePath()) / ws::kConsentStoreFileName) {
}

CliStudioRoute::~CliStudioRoute() {
    (void)saveKeptRecord(std::chrono::seconds(2));  // MG-5228: the last try; without it the call is named when the song is opened
}

std::optional<QString> CliStudioRoute::saveKeptRecord(std::chrono::milliseconds wait) {
    const std::unique_lock<std::timed_mutex> lock(recordMutex_, wait);
    if (!lock.owns_lock()) return QString();
    if (!recordFailed_.load()) return std::nullopt;
    if (!appendSharedLine(pendingRecordFile_, pendingRecord_, wait)) return pendingRecordFile_;
    recordFailed_ = false;
    pendingRecordFile_.clear();
    pendingRecord_.clear();
    return std::nullopt;
}

std::int64_t CliStudioRoute::now() const { return clock_ ? clock_() : QDateTime::currentSecsSinceEpoch(); }

QString CliStudioRoute::proofBudgetFile() const { return QDir(dataDir_).filePath(QStringLiteral("proof-budget.jsonl")); }
QString CliStudioRoute::proofCountFile() const {
    return settingsFile_.isEmpty() ? QString() : QFileInfo(settingsFile_).dir().filePath(QStringLiteral("proof-budget-count.jsonl"));
}

QString CliStudioRoute::providerFolder(const QString& projectDir) {
    return QDir(projectDir).filePath(QStringLiteral("provider/claude-cli"));
}

// MG-5228: the start record of a call (contract: specs/5228-mg-5228-claude-code-send-record/data-model.md).
namespace {
constexpr const char* kStartSchema = "mg.studio_cli_start/1";
QString startedFile(const QString& providerFolder) { return QDir(providerFolder).filePath(QStringLiteral("started.jsonl")); }
// Held by the thread that sends, from before the start record to after the call record; the system frees it when the program ends.
std::string runningCallLock(const std::string& id) { return "mg-claude-code-call-" + id; }
std::string startEvent(const char* event, const std::string& id, std::int64_t at) {
    return Json(JsonObject{{"schema", kStartSchema}, {"event", event}, {"id", id}, {"at", isoTime(at)}}).dump();
}
// The starts that a call record names; nullopt when the call records can't be read.
std::optional<std::set<std::string>> endedStarts(const QString& providerFolder) {
    const auto lines = readRecordLines(toPath(QDir(providerFolder).filePath(QStringLiteral("calls.jsonl"))));
    if (!lines.ok()) return std::nullopt;
    std::set<std::string> ended;
    for (const RecordLine& line : lines.value())
        if (const auto j = Json::parse(line.text); j.ok() && j.value()["start_id"].isString()) ended.insert(j.value()["start_id"].asString());
    return ended;
}
void addOpenStarts(const QString& providerFolder, bool newSongsOnly, CliOpenCalls& out) {
    const QString file = startedFile(providerFolder);
    const auto lines = readRecordLines(toPath(file));  // a missing file has no line
    if (!lines.ok()) {
        out.unreadable = true;
        return;
    }
    std::vector<CliOpenCall> open;
    std::set<std::string> settled;
    for (const RecordLine& line : lines.value()) {
        const auto parsed = Json::parse(line.text);
        if (!parsed.ok() || parsed.value()["schema"].asString() != kStartSchema) continue;  // a damaged line costs only itself
        const Json& j = parsed.value();
        if (j["event"].asString() != "start") {
            settled.insert(j["id"].asString());
            continue;
        }
        CliOpenCall c;
        c.startFile = pathToUtf8(toPath(file));
        c.id = j["id"].asString();
        c.verb = j["verb"].asString();
        c.model = j["model"].asString();
        c.at = j["at"].asString();
        c.callNumber = j["call_number"].asInt();
        c.mock = j["mock"].asBool(false);
        c.newSong = j["no_stored_song"].asBool(false);
        if (!newSongsOnly || c.newSong) open.push_back(std::move(c));
    }
    const auto drop = [&open](const std::set<std::string>& ids) {
        open.erase(std::remove_if(open.begin(), open.end(), [&ids](const CliOpenCall& c) { return ids.count(c.id) != 0; }), open.end());
    };
    drop(settled);
    if (open.empty()) return;
    auto ended = endedStarts(providerFolder);
    if (ended) drop(*ended);
    std::set<std::string> running;
    for (const CliOpenCall& c : open)
        if (platform::NamedProcessLock lock(runningCallLock(c.id)); !lock.acquire(false) && !lock.createFailed()) running.insert(c.id);
    drop(running);
    if (open.empty()) return;
    ended = endedStarts(providerFolder);  // a call that ended between the two looks has its record by now
    if (!ended) {
        out.unreadable = true;
        return;
    }
    drop(*ended);
    out.calls.insert(out.calls.end(), open.begin(), open.end());
}
}  // namespace

CliOpenCalls openCliCalls(const QString& dataDir, const std::string& projectId) {
    CliOpenCalls out;
    const QDir projects(QDir(dataDir).filePath(QStringLiteral("projects")));
    const QString own = QString::fromStdString(projectId);
    if (!own.isEmpty()) addOpenStarts(CliStudioRoute::providerFolder(projects.filePath(own)), false, out);
    for (const QString& name : projects.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        if (name != own) addOpenStarts(CliStudioRoute::providerFolder(projects.filePath(name)), true, out);
    std::stable_sort(out.calls.begin(), out.calls.end(), [](const CliOpenCall& a, const CliOpenCall& b) { return a.at < b.at; });
    return out;
}

void cliCallsTold(const CliOpenCalls& read) {
    for (const CliOpenCall& c : read.calls)
        (void)appendSharedLine(QString::fromStdString(c.startFile), startEvent("told", c.id, QDateTime::currentSecsSinceEpoch()), std::chrono::seconds(2));
}

bool cliCallsStoredAs(const QString& dataDir, const std::string& projectId, const std::string& storedSong) {
    const QString file = startedFile(CliStudioRoute::providerFolder(QDir(dataDir).filePath(QStringLiteral("projects/") + QString::fromStdString(projectId))));
    if (projectId.empty() || storedSong.empty() || !QFileInfo::exists(file)) return true;
    return appendSharedLine(file, Json(JsonObject{{"schema", kStartSchema}, {"event", "song_stored"}, {"id", ""}, {"song", storedSong},
                                                  {"at", isoTime(QDateTime::currentSecsSinceEpoch())}}).dump(), std::chrono::seconds(2));
}

std::string cliOpenCallsText(const CliOpenCalls& read, bool onlyOnce) {
    if (read.calls.empty()) return {};
    // Owner wording (MG-5228, draft).
    std::string text = read.calls.size() == 1
                           ? "A Claude Code call without a known end\n"
                             "This call was started, and nothing shows how it ended. The studio may have stopped while it ran. It may have used a part of your "
                             "Claude plan. The studio did not send it again and will not send it again by itself."
                           : "Claude Code calls without a known end\n"
                             "These calls were started, and nothing shows how they ended. The studio may have stopped while they ran. They may have used a part of "
                             "your Claude plan. The studio did not send them again and will not send them again by itself.";
    if (onlyOnce) text += read.calls.size() == 1 ? " It is listed only this once." : " They are listed only this once.";
    text += "\n";
    for (const CliOpenCall& c : read.calls) {
        std::string at = c.at.substr(0, 16);  // to the minute, as in the notice of the Claude API
        if (at.size() == 16) at[10] = ' ';
        text += "\n" + at + " UTC - call " + std::to_string(c.callNumber) + " - " + c.model + (c.verb.empty() ? "" : " - " + c.verb) +
                (c.newSong ? ", in the New song window" : "") + (c.mock ? ", mock" : "");
    }
    return text;
}

namespace {
constexpr const char* kRouteSchema = "mg.studio_cli_route/";  // then the version

// MG-4793: a value of another type is not read as its default: a lost call cap or call count costs money, a lost "withdrawn" a consent.
// Returns the first key whose value this version does not know, or "".
std::string unknownRouteValue(const Json& o) {
    auto is = [&o](const char* key, bool (Json::*type)() const) { return !o.contains(key) || (o[key].*type)(); };
    for (const char* key : {"program_path", "model", "effort", "proof_run"})
        if (!is(key, &Json::isString)) return key;
    if (!is("chosen", &Json::isBool)) return "chosen";
    if (!is("pause_limit_percent", &Json::isNumber)) return "pause_limit_percent";
    if (!is("size_limit_bytes", &Json::isNumber)) return "size_limit_bytes";
    if (!is("personal_call_cap", &Json::isNumber) && !o["personal_call_cap"].isNull()) return "personal_call_cap";
    if (!is("personal_calls_started", &Json::isInt) || o["personal_calls_started"].asInt(0) < 0) return "personal_calls_started";
    if (!parseProofRun(o["proof_run"].asString())) return "proof_run";
    if (!is("consents", &Json::isObject)) return "consents";
    if (!is("settings_log", &Json::isArray)) return "settings_log";
    if (!is("setup_confirmed", &Json::isObject)) return "setup_confirmed";  // MG-1303
    if (o.contains("consents"))
        for (const auto& [pid, c] : o["consents"].asObject())
            if (!c.isObject() || (c.contains("withdrawn") && !c["withdrawn"].isBool()) ||
                (c.contains("after") && (!c["after"].isInt() || c["after"].asInt() < 0)))  // MG-4365
                return "consents";
    return {};
}

// What is wrong in plain words, or "". A key that guards money or says whether the person chose Claude Code must be there: every
// version so far writes them all ("no cap" is null), so a missing one was lost and is not guessed.
std::string wrongRouteValue(const Json& o) {
    for (const char* key : {"chosen", "pause_limit_percent", "personal_call_cap", "personal_calls_started", "proof_run"})
        if (!o.contains(key)) return std::string("the value of ") + key + " is missing";
    const std::string key = unknownRouteValue(o);
    return key.empty() ? key : "this version does not know the value of " + key;
}
}  // namespace

std::optional<Error> CliStudioRoute::readStored(Stored& out) const {
    out.missing = settingsFile_.isEmpty();  // the command line: this route keeps nothing
    if (out.missing) return std::nullopt;
    // MG-4833 (ruling 294): a file that is gone although it was used is no first start.
    const std::filesystem::path file = toPath(settingsFile_);
    guard::Look look = guard::look(file, std::size_t{16} << 20, [this] { return usedBefore(); });
    out.missing = look.state == guard::State::Never;
    if (out.missing) return std::nullopt;
    seen_ = true;
    auto stays = [&](const std::string& wayOut) {
        return Error{"cli.settings.unreadable", "Claude Code stays off: " + guard::sentence(look, file, "its settings file") + ". " + wayOut +
                                                    " To start with new settings, press Start with new settings in AI settings > Claude Code: your "
                                                    "call cap is then gone and the call count starts again. Another MidiGenesis window "
                                                    "that is still open can bring its higher count back."};
    };
    auto unreadable = [&](const std::string& why, const char* wayOut = "Put back a copy of the file if you have one.") {
        look.state = guard::State::Unreadable;
        look.reason = why;
        return stays(std::string("The file was not changed. ") + wayOut);
    };
    if (look.state == guard::State::Gone) return stays("Put it back if you have a copy.");
    if (!look.usable() && look.reason == "it can't be opened")
        return unreadable(look.reason, "Close other programs that may be using it and try again.");
    if (!look.usable()) return unreadable(look.reason);
    auto j = Json::parse(look.text);
    if (!j || !j.value().isObject()) return unreadable("it is damaged");
    const Json& o = j.value();
    const std::string schema = o["schema"].asString(), known = std::string(kRouteSchema) + "1";
    if (schema.rfind(kRouteSchema, 0) == 0 && schema != known)
        return unreadable("a newer version of MidiGenesis wrote it", "Use the newer version, or put back a copy from this version.");
    if (schema != known) return unreadable("it is damaged");
    out.saysOff = o["chosen"].isBool() && !o["chosen"].asBool(true);  // of this version only: what "off" means in a newer one is not known
    if (const std::string wrong = wrongRouteValue(o); !wrong.empty()) return unreadable(wrong);
    CliRouteState& s = out.state;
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
                                              c["wording_sha256"].asString(), c["withdrawn"].asBool(true),  // MG-4793: only a stored "not withdrawn" counts
                                              c["after"].asInt(0)};
    s.setupSha256 = o["setup_confirmed"]["sha256"].asString();  // MG-1303
    s.setupAt = o["setup_confirmed"]["at"].asString();
    if (o["settings_log"].isArray())
        for (const auto& l : o["settings_log"].asArray()) out.log << QString::fromStdString(l.asString());
    if (auto v = validateCliRouteSettings(s.settings); !v) return unreadable(v.error().message);
    return std::nullopt;
}

bool CliStudioRoute::usedBefore() const {
    if (seen_) return true;
    std::error_code decided;
    if (std::filesystem::exists(guard::decisionsFile(toPath(settingsFile_)), decided) || decided) return true;
    const QDir data(dataDir_);
    for (const QString& f : {usageLogFile(), proofBudgetFile()})
        if (QFileInfo(f).size() > 0) return true;
    // The studio's own call records: <data folder>/projects/<song>/provider/claude-cli/calls.jsonl.
    const QFileInfo projects(data.filePath(QStringLiteral("projects")));
    if (!projects.exists()) return false;
    std::error_code ec;
    std::filesystem::directory_iterator it(toPath(projects.filePath()), ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        std::error_code sizeError;
        if (std::filesystem::file_size(it->path() / "provider" / "claude-cli" / "calls.jsonl", sizeError) > 0 && !sizeError) return true;
        if (sizeError && sizeError != std::errc::no_such_file_or_directory && sizeError != std::errc::not_a_directory) return true;
    }
    return bool(ec);  // the folder cannot be listed: it is not known, so not "never"
}

Status CliStudioRoute::startNewSettings() {
    const std::filesystem::path file = toPath(settingsFile_);
    // One decision at a time: a second program looks again and finds the new file.
    std::error_code ec;
    std::filesystem::path canon = std::filesystem::weakly_canonical(file, ec);
    if (ec) canon = file;
    platform::NamedProcessLock lock("mgnewsettings-" + sha256Hex(pathToUtf8(canon)).substr(0, 32));
    if (!lock.acquire(true))
        return Error{"cli.settings.write", "Another program may be starting new Claude Code settings. Nothing was changed; try again."};
    Stored stored;
    const auto e = readStored(stored);
    if (!e) {
        const bool wasProblem = problem_.has_value();
        if (auto r = load(); !r) return r;
        if (!wasProblem) return Unit{};
        return Error{"cli.settings.read_again", "Claude Code's settings can be read again and are shown now. Nothing was changed."};
    }
    const guard::Look look = guard::look(file, std::size_t{16} << 20, [] { return true; });
    // The lines about a chosen proof run stay: they show that a proof budget record was made (MG-4775 asks for them).
    QStringList proofLines;
    for (const auto& raw : QString::fromStdString(look.text).split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (line.contains(QStringLiteral(" proof run ")) && line.startsWith(QLatin1Char('"'))) proofLines << line.section(QLatin1Char('"'), 1, 1);
    }
    const bool there = look.state != guard::State::Gone;
    if (auto r = guard::recordDecision(file, "start_new_settings", Json(JsonObject{{"file_was", there ? "unreadable" : "missing"}}), now()); !r) return r;
    std::string kept;
    if (there) {
        auto aside = guard::keepAside(file);
        if (!aside) return aside.error();
        kept = pathToUtf8(aside.value().filename());
    }
    {
        const std::lock_guard stateLock(stateMutex_);
        problem_.reset();
        problemSaysOff_ = false;
        shownIsOld_ = false;
        state_ = CliRouteState{};
        if (proofLines.isEmpty()) proofLines = settingsLog_.filter(QStringLiteral(" proof run "));  // as this window read them before
        settingsLog_ = proofLines + QStringList{QStringLiteral("%1 new settings started by the person; %2")
                            .arg(QString::fromStdString(isoTime(now())),
                                 there ? QStringLiteral("the old file is kept as %1").arg(QString::fromStdString(kept)) : QStringLiteral("the old file was missing"))};
    }
    if (auto s = write(state_, settingsLog_); !s) {
        (void)load();  // no file now: the route stays off and says so
        return s;
    }
    return Unit{};
}

Status CliStudioRoute::load() {
    Stored stored;
    auto e = readStored(stored);
    const std::lock_guard lock(stateMutex_);
    if (e) {
        problem_ = std::move(e);
        problemSaysOff_ = stored.saysOff;
        shownIsOld_ = true;
        state_.chosen = false;
        return *problem_;
    }
    if (!problem_ && stored.missing) return Unit{};
    problem_.reset();
    // MG-4793: a count never goes down, also when an older copy of the file was put back while this window is open.
    if (!stored.missing) stored.state.personalCallsStarted = std::max(stored.state.personalCallsStarted, state_.personalCallsStarted);
    state_ = std::move(stored.state);
    settingsLog_ = stored.log;
    return Unit{};
}

std::optional<Error> CliStudioRoute::storedNow(Stored& out) const {
    if (auto e = readStored(out)) return e;
    const std::lock_guard lock(stateMutex_);
    if (!out.missing) {
        out.state.personalCallsStarted = std::max(out.state.personalCallsStarted, state_.personalCallsStarted);
        return std::nullopt;
    }
    if (problem_) return problem_;
    out.state = state_;
    out.log = settingsLog_;
    return std::nullopt;
}

Status CliStudioRoute::save() const {
    // MG-4793: a file that cannot be read is never written over. Asked again here for a file that changed after the last look.
    Stored now, mine;
    auto e = readStored(now);
    {
        const std::lock_guard lock(stateMutex_);
        if (problem_) return *problem_;
        mine.state = state_;
        mine.log = settingsLog_;
    }
    if (e) return *e;
    mine.state.personalCallsStarted = std::max(mine.state.personalCallsStarted, now.state.personalCallsStarted);
    return write(mine.state, mine.log);
}

Status CliStudioRoute::write(const CliRouteState& state, const QStringList& settingsLog) const {
    JsonObject consents;
    for (const auto& [pid, c] : state.consents) {
        JsonObject e{{"cli_version", c.cliVersion},
                     {"model", c.model},
                     {"accepted_at", c.acceptedAt},
                     {"wording_sha256", c.wordingSha256},
                     {"withdrawn", c.withdrawn}};
        if (c.after > 0) e["after"] = Json(c.after);  // MG-4365: without a withdrawal the bytes stay as before
        consents[pid] = Json(std::move(e));
    }
    JsonArray log;
    for (const auto& l : settingsLog) log.push_back(Json(l.toStdString()));
    const auto& st = state.settings;
    JsonObject o{{"schema", "mg.studio_cli_route/1"},
                            {"chosen", state.chosen},
                            {"program_path", state.programPath.toStdString()},
                            {"model", st.model},
                            {"effort", st.effort},
                            {"pause_limit_percent", st.pauseLimitPercent},
                            {"personal_call_cap", st.personalCallCap ? Json(*st.personalCallCap) : Json(nullptr)},
                            {"proof_run", proofRunName(st.proofRun)},
                            {"size_limit_bytes", st.sizeLimitBytes},
                            {"personal_calls_started", state.personalCallsStarted},
                            {"consents", Json(std::move(consents))},
                            {"settings_log", Json(std::move(log))}};
    if (!state.setupSha256.empty()) o["setup_confirmed"] = Json(JsonObject{{"sha256", state.setupSha256}, {"at", state.setupAt}});  // MG-1303
    QDir().mkpath(QFileInfo(settingsFile_).absolutePath());
    QSaveFile f(settingsFile_);
    if (!f.open(QIODevice::WriteOnly)) return Error{"cli.settings.write", "the Claude Code route settings cannot be saved"};
    f.write(QByteArray::fromStdString(Json(std::move(o)).dump(2) + "\n"));
    if (!f.commit()) return Error{"cli.settings.write", "the Claude Code route settings cannot be saved"};
    seen_ = true;
    return Unit{};
}

Status CliStudioRoute::choose(bool on) {
    if (auto r = load(); !r) return r;  // MG-4793: the file counts, as it is now; while it can't be read the route is off
    {
        const std::lock_guard lock(stateMutex_);
        shownIsOld_ = false;  // the settings page shows the stored values after this
        state_.chosen = on;
        settingsLog_ << QStringLiteral("%1 backend %2 by the person")
                            .arg(QString::fromStdString(isoTime(now())), on ? QStringLiteral("chosen") : QStringLiteral("turned off"));
    }
    return save();
}

CliSetupSummary CliStudioRoute::setupSummary() const {
    CliSetupSummary s;
    if (!program_) return s;
    s.program = QDir::toNativeSeparators(program_->program);
    s.cliVersion = program_->cliVersion;
    s.workFolder = QDir::toNativeSeparators(program_->workRoot.isEmpty() ? QDir::tempPath() : program_->workRoot);
    CliInvocation inv;
    std::string model;
    {
        const std::lock_guard lock(stateMutex_);
        model = state_.settings.model;
        inv.effort = state_.settings.effort;
    }
    constexpr const char* kNoModel = "claude-model";  // stands for a model that is not chosen yet, shown as <model>
    inv.model = model.empty() ? kNoModel : model;
    inv.systemPrompt = "<rules>";
    inv.support = program_->support;
    inv.support.helpNotAsked = !inv.support.helpRead;  // only shown here; a send checks the flags (MG-4116)
    const CliArgsResult built = buildCliArgs(inv);
    std::string line;
    if (built.args) {
        s.args = built.args->args;
        for (std::string& a : s.args) {
            if (model.empty() && a == kNoModel) a = "<model>";
            line += a.empty() || a.find(' ') != std::string::npos ? " \"" + a + "\"" : " " + a;
        }
    } else {
        line = " (" + built.failure.message + ")";
    }
    s.text = "Program: " + s.program.toStdString() + "\nVersion: " + s.cliVersion + "\nFolder: a new one for each send in " + s.workFolder.toStdString() +
             "\nCommand: claude" + line + "\nInput: <text>";
    s.sha256 = sha256(s.text);
    return s;
}

Status CliStudioRoute::turnOn(const std::string& shownSha256) {
    if (auto r = load(); !r) return r;
    const CliSetupSummary summary = setupSummary();
    if (summary.sha256.empty() || shownSha256 != summary.sha256)
        return Error{"cli.route.setup_not_shown", "Claude Code was not turned on, because what it would start has changed. Read it again and press the button again."};
    {
        const std::lock_guard lock(stateMutex_);
        shownIsOld_ = false;
        const std::string at = isoTime(now());
        state_.chosen = true;
        state_.setupSha256 = summary.sha256;
        state_.setupAt = at;
        settingsLog_ << QStringLiteral("%1 setup summary %2 confirmed by the person").arg(QString::fromStdString(at), QString::fromStdString(summary.sha256))
                     << QStringLiteral("%1 backend chosen by the person").arg(QString::fromStdString(at));
    }
    return save();
}

Status CliStudioRoute::setSettings(const CliRouteSettings& s) {
    if (auto r = load(); !r) return r;
    if (std::exchange(shownIsOld_, false))  // MG-4793: `s` was made from values the person saw while the file could not be read
        return Error{"cli.settings.read_again", "Claude Code's settings can be read again and are shown now. Nothing was changed; check them and press Apply again."};
    if (auto v = validateCliRouteSettings(s); !v) return v.error();
    QStringList changes;
    if (s.personalCallCap != state_.settings.personalCallCap)
        changes << QStringLiteral("%1 personal call cap %2 -> %3")
                            .arg(QString::fromStdString(isoTime(now())),
                                 state_.settings.personalCallCap ? QString::number(*state_.settings.personalCallCap) : QStringLiteral("none"),
                                 s.personalCallCap ? QString::number(*s.personalCallCap) : QStringLiteral("none"));
    if (s.proofRun != ProofRun::None && s.proofRun != state_.settings.proofRun) {
        // Choosing a proof run creates the record once; afterwards a missing record refuses cli.proof.budget_unknown, here
        // too (MG-4775). The settings log tells of a record that was made before the count file existed.
        const bool madeBefore = [this] {
            const std::lock_guard lock(stateMutex_);
            return !settingsLog_.filter(QStringLiteral(" proof run ")).isEmpty();
        }();
        if (auto i = initProofBudget(toPath(proofBudgetFile()), toPath(proofCountFile()), madeBefore); !i)
            return i.error().code == "proof.budget_unreadable" ? Error{"cli.proof.budget_unknown", i.error().message + "; the settings are unchanged"} : i.error();
        changes << QStringLiteral("%1 proof run %2").arg(QString::fromStdString(isoTime(now())),
                                                              QString::fromStdString(proofRunName(s.proofRun)));
    }
    {
        const std::lock_guard lock(stateMutex_);
        state_.settings = s;
        settingsLog_ << changes;
    }
    return save();
}

void CliStudioRoute::setProgram(std::optional<CliProgram> p, std::string whyNone) {
    whyNoProgram_ = whyNone.empty() ? std::string(kCliNotConnectedText) : std::move(whyNone);
    program_ = std::move(p);  // MG-4116: nothing is started here; prepare and send ask the program (confirmProgram)
    if (program_ && !program_->fake && program_->program != state_.programPath && load().ok()) {  // MG-4793: the newest file, not an old copy
        {
            const std::lock_guard lock(stateMutex_);
            state_.programPath = program_->program;
        }
        (void)save();
    }
}

namespace {

// Starts the program for one short question about itself (`--version` or `--help`: no prompt, nothing sent to a model) and
// waits for its end. The answer, or empty with `problem` saying why there is none (and `noFolder` set when it was not started
// because no private folder could be made).
std::string askProgram(const CliProgram& prog, const char* question, int limitMs, std::string& problem, bool* noFolder = nullptr) {
    if (platform::StopKey::endNow()) {
        problem = "was not asked, because you ended the run";
        return {};
    }
    const PrivateWorkFolder folder(prog.workRoot);  // MG-4816: never the studio's own folder, whose path can hold the user name
    if (!folder.valid()) {
        if (noFolder) *noFolder = true;
        problem = "no private working folder could be made (" + folder.problem().toStdString() + ")";
        return {};
    }
    QProcess p;  // after the folder, so the program ends first
    p.setProgram(prog.program);
    p.setArguments(QStringList(prog.prefixArgs) << QString::fromLatin1(question));
    // MG-4369: the same child environment as a send (CLAUDE_CODE_MAX_RETRIES=0 included), the test seam's extraEnv on top;
    // credential names never pass.
    const EnvMap parent = prog.environmentSource ? prog.environmentSource() : processEnvironmentMap();
    QProcessEnvironment env;
    for (const auto& [k, v] : buildCliEnvironment(parent, prog.extraEnv, 0))
        env.insert(QString::fromStdString(k), QString::fromStdString(v));
    p.setProcessEnvironment(env);
    p.setWorkingDirectory(folder.path());
    ChildTree tree(p);  // MG-4848: the first Ctrl+C lets the answer come, the second one ends the program with all it started
    p.start();
    tree.started();
    const auto ended = [&p, limitMs] {
        QElapsedTimer asked;
        asked.start();
        while (!p.waitForFinished(100) && p.state() != QProcess::NotRunning)
            if (asked.elapsed() >= limitMs || platform::StopKey::endNow()) return false;
        return true;
    };
    if (!p.waitForStarted(10000)) {
        problem = "did not start";
    } else if (!ended()) {
        problem = platform::StopKey::endNow() ? std::string("was ended with the run") : "did not end within " + std::to_string(limitMs / 1000) + " s";
    } else if (p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
        problem = "ended with code " + std::to_string(p.exitCode());
    } else {
        const std::string answer = p.readAllStandardOutput().left(1 << 20).toStdString();
        if (answer.find_first_not_of(" \t\r\n") != std::string::npos) return answer;
        problem = "printed nothing";
        return {};
    }
    tree.end();
    p.kill();  // the program started here only
    p.waitForFinished(2000);
    return {};
}

// Claude Code answers "2.1.332 (Claude Code)"; the arm and the records name the version token only. Empty: no answer.
std::string askVersion(const CliProgram& prog, std::string& problem, bool& noFolder) {
    const std::string text = askProgram(prog, "--version", prog.questionMs, problem, &noFolder);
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
    auto found = lookForProgram(givenPath);
    return found.ok() ? std::optional<CliProgram>(found.value()) : std::nullopt;
}

Result<CliProgram> CliStudioRoute::lookForProgram(const QString& givenPath) {
    const auto none = [] { return Result<CliProgram>::fail("cli.not_connected", kCliNotConnectedText); };
    QString path = givenPath.trimmed();
    if (path.isEmpty()) path = QStandardPaths::findExecutable(QStringLiteral("claude"));
    if (path.isEmpty() || !QFileInfo(path).isFile()) return none();
    // MG-3774: the version probe starts the program too; with MG_NO_LIVE_CALLS=1 only a planted stand-in may start
    // (the refusal line is written to standard error).
    if (cliLiveCallRefusal(path)) return none();
    CliProgram prog;
    prog.program = QFileInfo(path).absoluteFilePath();
    std::string problem;
    bool noFolder = false;
    prog.cliVersion = askVersion(prog, problem, noFolder);
    if (noFolder) return Result<CliProgram>::fail("cli.private_folder", "Claude Code was found but not started: " + problem + ". Nothing was sent.");
    if (prog.cliVersion.empty()) return none();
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
    return userFolderIn(sharedPersonDataFolder(), name);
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
    // MG-5149: a missing program (for example mid-update) gets the unreadable reason, not the live-call refusal; nothing is recorded.
    if (cliProgramMissing(prog.program)) return Error{"cli.binary_unreadable", kCliProgramMissingText};
    if (auto live = cliLiveCallRefusal(prog.program)) return live;
    const std::string file = cliBinarySha256(prog.program);  // cached by path, size and time: a file as it was is not read again
    if (file.empty()) return Error{"cli.binary_unreadable", "the Claude Code program file could not be read; nothing was started"};
    bool changed = prog.helpProbed && prog.support.programSha256 != file;
    if (changed || (prog.helpProbed && startsAnotherFile(prog.program))) {
        std::string problem;
        bool noFolder = false;
        const std::string version = askVersion(prog, problem, noFolder);
        if (platform::StopKey::endNow()) return Error{"cli.ended_now", kCliEndedBeforeStart};  // MG-4848: not the program's fault
        if (noFolder) return Error{"cli.private_folder", "Claude Code could not be asked for its version (" + problem + "); nothing was sent"};
        if (version.empty())
            return Error{"cli.version_unreadable", "Claude Code was updated or replaced and its --version gave no answer (" + problem +
                                                       "); nothing was sent"};
        if (!ai::sameCliVersion(version, prog.cliVersion)) {
            prog.cliVersion = version;
            changed = true;
        }
    }
    if (!prog.helpProbed || changed || !prog.support.helpRead) (void)probeHelp(prog);
    if (platform::StopKey::endNow()) return Error{"cli.ended_now", kCliEndedBeforeStart};
    if (auto f = ai::cliFlagsRefusal(prog.support, usesTools)) return Error{f->code, f->message};
    return std::nullopt;
}

bool CliStudioRoute::ensureProgram() {
    if (!state_.chosen) return false;
    if (!program_ && networkHold()) return false;  // MG-4104, MG-4279: looking for the program starts it (--version, --help)
    if (!program_) {
        auto found = lookForProgram(state_.programPath);
        if (found.ok()) setProgram(found.value());
        else setProgram(std::nullopt, found.error().message);
    }
    return program_.has_value();
}

QString CliStudioRoute::announcement() const {
    if (problem_) return QString::fromStdString(problem_->message);  // MG-4793
    if (!state_.chosen) return {};
    if (!program_) return QString::fromStdString(whyNoProgram_);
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

void CliStudioRoute::setConsentPlace(std::filesystem::path consentStoreFile) { consentPlace_ = std::move(consentStoreFile); }

ws::ConsentWithdrawals& CliStudioRoute::withdrawals() const { return *ws::ConsentWithdrawals::at(consentPlace_); }

ws::ConsentSubject CliStudioRoute::subjectOf(const std::string& projectId) { return ws::ConsentSubject::claudeCode("song " + projectId); }

CliRouteState CliStudioRoute::stateNow() const {
    const std::lock_guard lock(stateMutex_);
    return state_;
}

std::int64_t CliStudioRoute::highestNote(const CliRouteState& state) {
    std::int64_t n = 0;
    for (const auto& [pid, c] : state.consents) n = std::max(n, c.after);
    return n;
}

bool CliStudioRoute::stillStands(const CliRouteState& state, const std::string& projectId, const CliConsentEntry& c) const {
    if (c.withdrawn) return false;
    if (const std::lock_guard lock(endedMutex_); ended_.count(projectId) != 0) return false;
    const auto view = withdrawals().read();
    return view.ok() && view.value().standing(subjectOf(projectId), c.after, highestNote(state)) == ws::ConsentStanding::Counts;
}

bool CliStudioRoute::hasConsent(const std::string& projectId) const {
    if (!program_) return false;
    const CliRouteState mine = stateNow();
    const auto counts = [&](const CliRouteState& state) {
        const auto it = state.consents.find(projectId);
        return it != state.consents.end() && consentFitsText(it->second) && ai::sameCliVersion(it->second.cliVersion, program_->cliVersion) &&
               it->second.model == mine.settings.model && stillStands(state, projectId, it->second);
    };
    if (counts(mine)) return true;
    Stored stored;  // MG-4365: another window may have got a new yes and stored it
    return !readStored(stored) && counts(stored.state);
}

Status CliStudioRoute::recordConsent(const std::string& projectId) {
    if (!program_) return Error{"cli.not_connected", whyNoProgram_};
    if (auto r = load(); !r) return r;
    const auto note = withdrawals().noteForNewConsent(highestNote(stateNow()));  // MG-4365: directly before storing; closes a gap first
    if (!note.ok()) return note.error();
    {
        const std::lock_guard lock(stateMutex_);
        state_.consents[projectId] = CliConsentEntry{program_->cliVersion, state_.settings.model, isoTime(now()),
                                                     consentFingerprint(program_->cliVersion, state_.settings.model), false, note.value()};
        const std::lock_guard ended(endedMutex_);
        ended_.erase(projectId);
    }
    auto s = save();
    withdrawals().rememberYes(subjectOf(projectId));  // the yes counts in this window also when the file could not be saved, as before
    return s;
}

Status CliStudioRoute::moveConsent(const std::string& from, const std::string& to) {
    if (from.empty() || to.empty() || from == to) return okStatus();
    const auto loaded = load();
    const CliRouteState state = stateNow();
    const auto old = state.consents.find(from);
    const bool moves = loaded.ok() && old != state.consents.end() && stillStands(state, from, old->second) && state.consents.count(to) == 0;
    {
        const std::lock_guard lock(endedMutex_);
        ended_.insert(from);  // before the file: whether it can be written or not, `from` asks
    }
    if (!loaded.ok()) return loaded;
    if (old == state.consents.end()) return okStatus();
    {
        const std::lock_guard lock(stateMutex_);
        if (moves) {
            state_.consents[to] = old->second;
            state_.consents.erase(from);
        } else {
            state_.consents[from].withdrawn = true;  // kept: its number shows when the record of withdrawals was lost (highestNote)
        }
    }
    const auto saved = save();
    if (!saved.ok() && moves) {
        const std::lock_guard lock(stateMutex_);
        state_.consents.erase(to);  // not stored, so not given
        (state_.consents[from] = old->second).withdrawn = true;
    }
    return saved;
}

int CliStudioRoute::countConsents() const {
    const CliRouteState state = stateNow();
    return static_cast<int>(std::count_if(state.consents.begin(), state.consents.end(),
                                          [&](const auto& e) { return consentFitsText(e.second) && stillStands(state, e.first, e.second); }));
}

Status CliStudioRoute::clearConsents() {
    if (auto r = load(); !r) return r;  // MG-4793: the route is off, so no consent is used
    {
        const std::lock_guard lock(stateMutex_);
        for (auto& [pid, c] : state_.consents) c.withdrawn = true;
        settingsLog_ << QStringLiteral("%1 consent withdrawn for every project").arg(QString::fromStdString(isoTime(now())));
    }
    return save();
}

CliStudioRoute::ConsentWithdrawal CliStudioRoute::withdrawConsents() {
    ConsentWithdrawal r;
    (void)load();  // the consents as the file has them now; clearConsents() reports a file that can't be read
    r.hadConsent = countConsents() > 0 || withdrawals().holdsUnstored();
    const std::int64_t highest = std::max(highestNote(stateNow()), ws::ConsentStoreFile(consentPlace_).highestNote());
    if (auto n = withdrawals().withdraw(ws::Withdrawal::claudeCode("studio"), highest); !n.ok()) r.stored = n.error();
    r.cleared = clearConsents();
    r.stopped = stopForWithdrawal();
    return r;
}

CliStudioRoute::ConsentWithdrawal CliStudioRoute::obeyWithdrawal() {
    ConsentWithdrawal r;
    r.stopped = stopForWithdrawal();
    (void)load();
    const auto all = stateNow().consents;
    // Without an entry to clear the settings file stays as it is.
    if (std::any_of(all.begin(), all.end(), [](const auto& e) { return !e.second.withdrawn; })) r.cleared = clearConsents();
    return r;
}

Status CliStudioRoute::withdrawAllConsent() {
    const auto r = withdrawConsents();
    return r.stored.ok() ? r.cleared : r.stored;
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
    ProviderFailure f = makeFailure(FailureKind::Offline, holdCode(by),
                                    started ? holdChosen(by) + " while Claude Code ran, so the program was stopped before its whole answer came; the "
                                                               "request had been given to it, so it may be charged; what arrived is kept and nothing is resent"
                                            : holdChosen(by) + " before Claude Code started; nothing was sent");
    f.requestLeft = started;  // MG-3020
    return f;
}

namespace {
// MG-4353: as offlineStopped(), for a consent that was taken back.
ProviderFailure withdrawalStopped(bool started) {
    ProviderFailure f = makeFailure(FailureKind::ConsentRequired, "consent.revoked",
                                    started ? "the consent was withdrawn while Claude Code ran, so the program was stopped before its whole answer came; the "
                                              "request had been given to it, so it may be charged; what arrived is kept and nothing is resent"
                                            : "the consent was withdrawn before Claude Code started; nothing was sent");
    f.requestLeft = started;  // MG-3020
    return f;
}
}  // namespace

Result<CliSendPreview> CliStudioRoute::prepare(const std::string& projectId, const QString& projectDir, const std::string& verb,
                                               const std::string& system, const std::string& user, const SongContent& content) {
    if (auto no = privateRefusal(content)) return *no;  // MG-4338: before everything, so also before the preview
    if (auto no = privateTextRefusal({system, user})) return *no;
    if (auto off = offlineRefusal(offline_)) return *off;  // MG-4104: before the preview
    if (auto r = load(); !r) return r.error();  // MG-4793: the settings as the file has them now, repaired or changed
    if (!state_.chosen) return Error{"route.not_chosen", "Claude Code is not the chosen AI; nothing was prepared"};
    if (!program_) return Error{"cli.not_connected", whyNoProgram_};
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
    if (p.proofRun != ProofRun::None) {
        if (auto r = readProofBudget(toPath(proofBudgetFile()), false, toPath(proofCountFile())); r) rows = std::move(r).take();
        else p.proofRecordProblem = r.error().message;
    }
    p.callsLeft = callsLeft(state_.settings, state_.personalCallsStarted, rows);
    if (!p.proofRecordProblem.empty()) p.callsLeft.proof.reset();  // MG-4775: not known, so no number is promised
    p.networkModeChosen = !modeChosen_ || modeChosen_();  // MG-4110
    return p;
}

SendFacts CliStudioRoute::facts(const CliRouteState& state, const CliSendPreview& p, const std::optional<UsageReading>& reading,
                                const std::vector<std::string>& args, const std::vector<std::string>& apiKeyNames) const {
    SendFacts f;
    if (const auto it = state.consents.find(p.projectId); it != state.consents.end() && consentFitsText(it->second))
        // MG-4365: with what the record of withdrawals says now, at Send and again directly before the program starts.
        f.consent = CliConsentRecord{true, !stillStands(state, p.projectId, it->second), it->second.cliVersion, it->second.model};
    f.cliVersion = program_ ? program_->cliVersion : std::string{};
    f.apiKeyVariables = apiKeyNames;
    f.args = args;
    f.userTextBytes = p.bytes;
    f.settings = state.settings;
    f.reading = reading;
    f.lastSendStartedAt = lastSendStartedAt_;
    if (state.settings.proofRun != ProofRun::None) {
        if (auto r = readProofBudget(toPath(proofBudgetFile()), false, toPath(proofCountFile())); r) f.proofRows = std::move(r).take();
        else f.proofRecordProblem = r.error().message;
    }
    f.personalCallsStarted = state.personalCallsStarted;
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
    appendSharedLine(QDir(providerFolder(p.projectDir)).filePath(QStringLiteral("refusals.jsonl")),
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
        d.message = whyNoProgram_;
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
    Stored stored;
    if (const auto e = storedNow(stored)) {  // MG-4793
        GuardDecision d;
        d.code = e->code;
        d.message = e->message;
        return d;
    }
    const EnvMap parent = program_->environmentSource ? program_->environmentSource() : processEnvironmentMap();
    return decideSend(facts(stored.state, p, reading, {}, apiKeyVariables(parent, program_->extraEnv)));
}

void CliStudioRoute::cancel() {
    std::lock_guard lock(m_);
    stopAsked_ = true;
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

bool CliStudioRoute::stopForWithdrawal() {
    std::lock_guard lock(m_);
    auto* chain = dynamic_cast<ProviderChain*>(current_.get());
    auto* cli = chain ? dynamic_cast<ClaudeCodeCliProvider*>(&chain->adapter()) : nullptr;
    if (!cli) return false;
    if (stoppedBy_ == NetworkHold::None) stoppedByWithdrawal_ = true;  // the first stop gives the reason
    cli->stopForOffline();  // an answer that arrived whole stays the result of the send
    return true;
}

CliSendOutcome CliStudioRoute::send(const CliSendPreview& p, const std::optional<UsageReading>& reading) {
    CliSendOutcome out;
    if (sending_.exchange(true)) {
        out.decision.code = "cli.busy";
        out.decision.message = "another Claude Code send is running; nothing was started";
        return out;
    }
    struct Done {
        std::atomic<bool>&stop, &f;
        ~Done() { stop = false, f = false; }
    } done{stopAsked_, sending_};
    const auto stopped = [&] {  // MG-4805: also a Stop while the program was asked about itself
        if (!stopAsked_) return false;
        out.decision = GuardDecision{};
        out.decision.code = kCliStoppedBeforeStart;
        out.decision.message = "you stopped it before Claude Code started; nothing was sent";
        return true;
    };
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
    Stored stored;  // MG-4793: the settings as the file has them now, not as this window read them; read once more before the start
    if (const auto e = storedNow(stored)) {
        out.decision.code = e->code;
        out.decision.message = e->message + " Nothing was started.";
        return out;
    }
    // MG-4707 FR-004: nothing paid starts while the song cannot be saved or the last call record was not written.
    const auto unsaved = saveKeptRecord(std::chrono::seconds(10));
    if (const auto held = cliAnswerHold(p.projectDir, p.answerKeptBesideSongs); held || unsaved) {
        out.decision.code = held ? held->code : std::string(kPersistencePausedCode);
        // Owner wording (MG-4707, draft).
        out.decision.message = held ? held->message
                                    : "Not sent: the last Claude Code call record could not be saved in " +
                                          QDir::toNativeSeparators(QFileInfo(*unsaved).absolutePath()).toStdString() +
                                          ". Every new try saves it first, so Claude Code goes on as soon as that folder can be written to again; no "
                                          "restart is needed.";
        return out;
    }
    const CliRouteSettings settings = stored.state.settings;
    if (!stored.state.chosen || !program_) {
        out.decision.code = stored.state.chosen ? "cli.not_connected" : "route.not_chosen";
        out.decision.message = stored.state.chosen ? whyNoProgram_ : "Claude Code is not the chosen AI; nothing was started";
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
    if (stopped()) return out;
    // 1. At Send.
    {
        const auto names = envNames();
        out.decision = decideSend(facts(stored.state, p, reading, {}, names));
        if (!out.decision.allow) {
            applyDecision(out.decision);
            logRefusal(p, out.decision, {}, names);
            return out;
        }
    }

    // MG-4793: the file may name another model by now; the person agreed to the one in the preview.
    auto anotherModel = [&p](const std::string& model) {
        GuardDecision d;
        if (model == p.model) return d;
        d.code = "cli.preview_mismatch";
        d.message = "the Claude Code model in the settings is not the one the preview showed; nothing was started. Prepare the send again";
        return d;
    };
    if (auto d = anotherModel(settings.model); !d.code.empty()) {
        out.decision = d;
        logRefusal(p, d, {}, envNames());
        return out;
    }

    bool started = false;
    std::int64_t startedAt = 0;
    // MG-5228: this call's own name and its running mark; both windows of a song can tell a running call from one that was cut off.
    const std::string startId = QUuid::createUuid().toString(QUuid::Id128).left(24).toStdString();
    platform::NamedProcessLock running(runningCallLock(startId));
    (void)running.acquire(false);
    const QString startFile = p.projectDir.isEmpty() ? QString() : startedFile(providerFolder(p.projectDir));
    std::vector<std::string> sentArgs;
    std::string authMode;
    ClaudeCodeCliConfig cfg;
    cfg.run.program = prog.program;
    cfg.run.programPrefixArgs = prog.prefixArgs;
    cfg.run.cliVersion = prog.cliVersion;
    cfg.run.workRoot = prog.workRoot;
    cfg.run.timeoutMs = prog.timeoutMs;
    cfg.run.idleTimeoutMs = prog.idleTimeoutMs;
    cfg.run.noOutputMs = prog.noOutputMs;  // MG-4999
    cfg.run.onNoOutput = p.onSilence;
    cfg.run.everySilence = true;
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
        // MG-4805: the last look, before the call is counted: the song and the person's Cancel; Stop is asked once more below. It
        // waits for the window, where settings can change meanwhile, so Offline, the guard and the counter are read after it.
        if (const Status look = p.lastCheck ? p.lastCheck() : okStatus(); !look.ok()) {
            out.decision = GuardDecision{};
            out.decision.code = look.error().code;
            out.decision.message = look.error().message;
            return makeFailure(FailureKind::PolicyRefused, look.error().code, look.error().message);
        }
        if (auto off = offlineRefusal(offline_)) {  // MG-4227: Offline chosen since Send was pressed; nothing starts or counts
            GuardDecision d;
            d.code = off->code;
            d.message = off->message;
            out.decision = d;
            return makeFailure(FailureKind::PolicyRefused, d.code, d.message);
        }
        if (const auto held = cliAnswerHold(p.projectDir, p.answerKeptBesideSongs)) {  // MG-4707 FR-004 (research recheck): the last look asks about saving too
            GuardDecision d;
            d.code = held->code;
            d.message = held->message;
            out.decision = d;
            return makeFailure(FailureKind::PolicyRefused, d.code, d.message);
        }
        Stored latest;
        if (const auto e = storedNow(latest)) {  // MG-4793: the call could not be counted
            GuardDecision u;
            u.code = e->code;
            u.message = e->message + " Nothing was started.";
            out.decision = u;
            return makeFailure(FailureKind::PolicyRefused, u.code, u.message);
        }
        const auto names = envNames();
        GuardDecision d = decideSend(facts(latest.state, p, reading, args, names));
        if (!d.allow) {
            applyDecision(d);
            logRefusal(p, d, auth, names);
            out.decision = d;
            return makeFailure(FailureKind::PolicyRefused, d.code, d.message);
        }
        applyDecision(d);
        if (auto other = anotherModel(latest.state.settings.model); !other.code.empty()) {
            out.decision = other;
            logRefusal(p, other, auth, names);
            return makeFailure(FailureKind::PolicyRefused, other.code, other.message);
        }
        if (stopped()) return makeFailure(FailureKind::PolicyRefused, out.decision.code, out.decision.message);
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
        // MG-4805: the record above can wait for its lock; a Stop meanwhile starts nothing.
        if (stopped()) return makeFailure(FailureKind::PolicyRefused, out.decision.code, out.decision.message);
        const std::int64_t t = now();
        const std::int64_t call = latest.state.personalCallsStarted + 1;
        // MG-5228 FR-005: the start is on disk before the call is counted and started, so a stop of the program leaves a trace of it.
        if (!startFile.isEmpty()) {
            Json start(JsonObject{{"schema", kStartSchema}, {"event", "start"}, {"id", startId}, {"call_number", call}, {"verb", p.verb},
                                  {"model", p.model}, {"cli_version", prog.cliVersion}, {"outbound_sha256", p.outboundSha256},
                                  {"mock", prog.fake}, {"at", isoTime(t)}});
            if (p.answerKeptBesideSongs) start["no_stored_song"] = Json(true);
            if (!appendSharedLine(startFile, start.dump())) {
                GuardDecision u;
                u.code = kPersistencePausedCode;
                // Owner wording (MG-5228, draft).
                u.message = "Not sent: the record of this Claude Code call could not be saved in " +
                            QDir::toNativeSeparators(QFileInfo(startFile).absolutePath()).toStdString() + ". Claude Code was not started.";
                out.decision = u;
                return makeFailure(FailureKind::PolicyRefused, u.code, u.message);
            }
        }
        const auto notStarted = [&] {
            if (!startFile.isEmpty()) (void)appendSharedLine(startFile, startEvent("not_started", startId, now()));
        };
        if (latest.state.settings.proofRun != ProofRun::None && !prog.fake) {
            if (auto w = appendProofBudgetRow(toPath(proofBudgetFile()), ProofBudgetRow{latest.state.settings.proofRun, p.projectId, call, t},
                                                  toPath(proofCountFile())); !w) {
                notStarted();
                GuardDecision u;
                // MG-4775: checked again under the record's lock; another window may have taken the last send since.
                const bool spent = w.error().code == "proof.budget_spent";
                u.code = spent ? "cli.proof.budget_spent" : "cli.proof.budget_unknown";
                u.message = w.error().message;
                if (u.message.find("nothing was started") == std::string::npos) u.message += "; nothing was started";
                out.decision = u;
                logRefusal(p, u, auth, names);
                return makeFailure(FailureKind::PolicyRefused, u.code, u.message);
            }
        }
        latest.state.personalCallsStarted = call;
        {
            const std::lock_guard lock(stateMutex_);
            state_.personalCallsStarted = call;
        }
        if (auto s = write(latest.state, latest.log); !s) {
            // The counter could not be saved: still counted in memory; the attempt goes ahead only when the record of
            // a proof run was written (above). Outside a proof run the personal cap is refused rather than lost.
            notStarted();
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
    cfg.model = QString::fromStdString(settings.model);
    cfg.maxTokens = prog.maxOutputTokens;
    cfg.effort = QString::fromStdString(settings.effort);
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
    o.privacy = routePolicy(settings.sizeLimitBytes);
    ProviderFactory factory;
    // MG-1228 T016: this route builds its own factory, so it gives it the call identity log itself: each start of Claude
    // Code is recorded (sampler values and runtime identity; no prompt, answer, key or path) in <dataDir>/provider-calls.jsonl
    // before it starts; a record that cannot be written starts nothing (identity.write_failed).
    // The data folder may not be there yet (the proof budget makes it only for a proof run); a folder that cannot be made fails the write.
    if (!dataDir_.isEmpty()) (void)QDir().mkpath(dataDir_);
    factory.setCallIdentityLog(std::make_shared<mg::ai::CallIdentityLog>(
        std::filesystem::path(QDir(dataDir_).filePath(QStringLiteral("provider-calls.jsonl")).toStdU16String()), mg::ai::kClaudeCodeLogPlace));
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
        stoppedByWithdrawal_ = false;
    }
    StructuredRequest req;
    req.model = settings.model;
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
    if (!out.response.ok && out.response.failure.code == "cli.cancelled") {
        if (stoppedByWithdrawal_) out.response.failure = withdrawalStopped(started);
        else if (const NetworkHold by = stoppedBy_.load()) out.response.failure = offlineStopped(started, by);
    }
    out.started = started;
    if (!started) {
        if (out.decision.allow && stopped()) return out;  // MG-4805: stopped after the look, while the provider still prepared the start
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
                                         settings.effort, startedAt);
    // Fields known only here: the full flag list (system prompt as a hash) and the auth mode of this start.
    JsonObject rec = out.callRecord.asObject();
    rec["flags"] = Json(recordFlags(sentArgs));
    rec["auth_mode"] = authMode;
    rec["start_id"] = startId;  // MG-5228: closes the start record
    if (out.servedModel) {  // MG-1329: only when another model, or none, was reported
        rec["model_served"] = *out.servedModel;
        rec["model_pinned"] = p.model;
    }
    // The bytes the invoker actually wrote (system prompt argument + blank line + standard input), hashed where they are
    // written, so a record shows when they ever differ from the preview (MG-3592 SC-003; a mismatch is refused).
    rec["sent_sha256"] = transmittedSha;  // the bytes the invoker wrote (stdin plus the --system-prompt value)
    out.callRecord = Json(std::move(rec));
    if (!p.projectDir.isEmpty()) keepCliReplyAndStream(out, dynamic_cast<ClaudeCodeCliProvider*>(&live->adapter()), cell, folder);  // MG-4067
    // MG-4774 FR-013: the send has run, so a record that can't be written is told, and the reply is kept.
    if (!p.projectDir.isEmpty())
        out.callRecordLost = !appendSharedLine(QDir(folder).filePath(QStringLiteral("calls.jsonl")), out.callRecord.dump());
    if (out.callRecordLost) {  // MG-4707 FR-004: it is kept here and holds the next send of this window until it is written
        const std::lock_guard<std::timed_mutex> lock(recordMutex_);
        pendingRecordFile_ = QDir(folder).filePath(QStringLiteral("calls.jsonl"));
        pendingRecord_ = out.callRecord.dump();
        recordFailed_ = true;
    }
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
    return "The usage record " + path.toStdString() + " can't be read (" + why +
           "). Nothing is sent, and the program does not change the file. It may hold a stop. Before you remove it, look at your usage page at Claude: is "
           "extra usage off or unused? Then remove the file. The usage is read once before the next send";
}
// The short write lock of a share folder: released at the end of the scope; only a dead holder's lock is taken over.
class UsageStateLock {
public:
    explicit UsageStateLock(const QString& folder) : lock_(QDir(folder).filePath(QStringLiteral("midigenesis-claude-usage-shared.lock"))) {
        held_ = lock_.tryLock(10 * 1000);
    }
    bool held() const { return held_; }

private:
    UsageLock lock_;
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

bool CliStudioRoute::loginUsedBefore() const {
    if (QFileInfo(usedMark()).isFile()) return true;
    for (const std::string& key : usageEarlierLoginKeys(QString::fromStdString(loginFolderNamed())))  // MG-4944
        if (QFileInfo(usedMarkOf(usageShareFolder(), key)).isFile()) return true;
    if (!QDir(usageShareFolder()).entryList({QFileInfo(usageStatePath()).fileName() + QStringLiteral(".taken-*")}, QDir::Files).isEmpty()) return true;
    if (stateNow().personalCallsStarted > 0) return true;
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
    s.readAnew = loginUsedBefore();
    return s;
}

Error CliStudioRoute::lostRecord() const {
    return Error{ai::kUsageStateMissingCode,
                 "The record of your Claude Code usage is missing (" + usageStatePath().toStdString() +
                     "). It may have held a stop. Nothing is sent until the usage has been read again; figures you type in are not enough. Press Send in the "
                     "send window, or use --auto-usage. If the reading fails, fix what its message names, for example log in to Claude Code again"};
}

std::optional<Error> CliStudioRoute::takeOverOldUsage() const {
    const QString share = usageShareFolder(), from = oldUsageFolder();
    if (share.isEmpty()) {
#if defined(Q_OS_WIN)
        const std::string system = "Windows";
#elif defined(Q_OS_MACOS)
        const std::string system = "macOS";
#else
        const std::string system = "Linux";
#endif
        return Error{ai::kUsageStateUnreadableCode, system + " names no folder for your data, so the usage record can't be read. Nothing is sent"};
    }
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
        return Error{ai::kUsageStateUnreadableCode, "Usage limits saved by an earlier MidiGenesis version could not be copied from " +
                                                        QDir(from).absolutePath().toStdString() + " to " + own.toStdString() + " (" + why +
                                                        "). Nothing is sent"};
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
    // Ruling 332: only a reading made after this takeover ends a limit that came from the old record. When our record holds that limit
    // already (it was taken over before, without the note below), the time of the first takeover stays: a new look never moves it on.
    const auto fromNow = [&](ai::SharedUsage::Limit& merged, const ai::SharedUsage::Limit& mine, const ai::SharedUsage::Limit& theirs) {
        if (theirs.from > 0 && mine.from < theirs.from) merged.from = std::max(merged.from, now());
    };
    const ai::SharedUsage mine = known.state.value_or(ai::SharedUsage{});
    fromNow(m.refused.weekly, mine.refused.weekly, old.state.refused.weekly);
    fromNow(m.refused.fiveHour, mine.refused.fiveHour, old.state.refused.fiveHour);
    // The note of this takeover is opened before anything changes: without it each look would take the same record over again, and a
    // limit without a reset time would never end.
    const auto noNote = [&] { return notStored("the note " + takenFile.toStdString() + " cannot be written"); };
    const std::string noteText = Json(JsonObject{{"schema", Json(std::string("mg.cli_usage_taken/1"))}, {"print", Json(old.print)},
                                                 {"stop_at", Json(stop ? stop->at : std::int64_t{0})},
                                                 {"stop_lane", Json(stop ? stop->lane : std::int64_t{0})}})
                                     .dump() + "\n";
    QSaveFile note(takenFile);
    if (!note.open(QIODevice::WriteOnly) || note.write(noteText.data(), static_cast<qint64>(noteText.size())) != static_cast<qint64>(noteText.size()) ||
        !note.flush())
        return noNote();
    if (old.unreadableExtra && !writeWhole(extraUsageMark(own), "0 0\n")) return notStored("its note of extra usage cannot be written");
    if (!noteUsed()) return notStored("the note that this login had a record cannot be written");
    if (const std::string e = writeShared(own, ai::sharedUsageText(m, key), false, key); !e.empty()) return notStored(e);
    if (!note.commit()) return noNote();  // last: a program that ends before this takes the same record over again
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
                     "The usage record could not be saved: " + own.toStdString() + " (" + why + "). Nothing was started"};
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
    const bool lost = s ? s->readAnew : loginUsedBefore();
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
        return usageHoldsFolder(!ai::noLiveCalls(), sharedPersonDataFolder());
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
QString claudeLoginFolder(const QString& named, [[maybe_unused]] const QString& home) {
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
    UsageLock write(QDir(folder).filePath(QStringLiteral("midigenesis-claude-usage-shared.lock")));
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
    UsageLock write(QDir(usageShareFolder()).filePath(QStringLiteral("midigenesis-claude-usage-shared.lock")));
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
    // Some callers hold the login's usage lock, so this line never waits: when the log is in use, it is added without the lock, on a fresh line.
    if (!appendSharedLine(usageLogFile(), e.dump(), std::chrono::milliseconds(0)))
        (void)platform::appendDurable(toPath(usageLogFile()), "\n" + e.dump() + "\n");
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
        UsageLock write(QDir(usageShareFolder()).filePath(QStringLiteral("midigenesis-claude-usage-shared.lock")));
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
    if (!appendSharedLine(usageLogFile(), e.dump(), kUsageLogWait)) return std::nullopt;
    return r;
}

Result<UsageReading> CliStudioRoute::readUsageFull(std::int64_t notBefore) { return readUsage(std::nullopt, nullptr, false, notBefore); }

Result<UsageReading> CliStudioRoute::readUsage(std::optional<std::int64_t> delivered, const std::atomic<bool>* stop, bool pastLimit,
                                               std::optional<std::int64_t> fullNotBefore) {
    // MG-4439: a person ended this reading. MG-4848: the first Ctrl+C ends a wait, the second one also a question under way.
    const auto stopped = [stop] { return (stop && stop->load()) || platform::StopKey::endNow(); };
    const auto stoppedWait = [&stopped] { return stopped() || platform::StopKey::asked(); };
    const Error stoppedWaiting{"cli.usage.read_stopped", "you stopped the usage reading before Claude Code was started for it"};
    // MG-4439: the send window and a song batch can ask the same route; what a reading keeps in it is not shared between threads.
    std::unique_lock oneRead(usageReads_, std::defer_lock);
    while (!oneRead.try_lock_for(std::chrono::milliseconds(kOfflineWatchMs))) {
        std::optional<Error> end = offlineRefusal(offline_);
        if (!end && stoppedWait()) end = stoppedWaiting;
        if (!end) continue;
        (void)appendSharedLine(usageLogFile(), usageLogEntry(Result<UsageReading>(*end), now(), delivered, {}, std::string(), std::nullopt).dump(), kUsageLogWait);
        return *end;
    }
    std::int64_t at = now();
    const std::int64_t asked = at;
    std::vector<std::string> names;
    std::string rawFile;
    std::optional<int> exitCode;  // MG-3908: logged on the read's line
    lastUsageRawFile_.clear();
    nextUsageReadDue_ = 0;
    Result<UsageReading> r = Error{"cli.usage.reader_failed", whyNoProgram_ == kCliNotConnectedText ? "Claude Code was not found" : whyNoProgram_};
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
                UsageLock write(writeLockPath);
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
                UsageLock write(writeLockPath);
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
                    // MG-4573 (ruling 356): a full reading takes no shared reading without a five-hour figure, nor one read
                    // before the factory's last song ended
                    if (shared && shared->reading && fullNotBefore &&
                        (!shared->reading->fiveHourReported || shared->reading->readAt < *fullNotBefore))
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
            const QString turnPath = QDir(usageShareFolder()).filePath(QStringLiteral("midigenesis-claude-usage.lock"));
            UsageLock turn(turnPath);
            bool waitSaid = false;  // MG-5236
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
                if (stopped() || (waited.elapsed() >= 250 && stoppedWait())) {  // MG-4848: a reading that needn't wait is taken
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
                // MG-5236: Read, the turn is taken; or a reading that another run started and has not ended. Not the hold after a failed one.
                if (!waitSaid && usageWaitNote_ && waited.elapsed() >= 5000) {
                    const bool taken = QFileInfo::exists(turnPath);  // no file: a folder that can't be written, or a reading whose end isn't in the record
                    if ((next == Next::Read && taken) || (shared && shared->openStart)) {
                        waitSaid = true;
                        usageWaitNote_("Waiting for another Claude Code usage reading on this computer to end. No further song is sent meanwhile." +
                                       (taken ? " Lock file: " + QDir::toNativeSeparators(turnPath).toStdString() : std::string()));
                    }
                }
                if (waited.elapsed() >= waitMs) {
                    next = Next::Wait;
                    break;
                }
            }
            // MG-4108 FR-003: before the read its start record is written into the shared file (under the write lock,
            // from the file as it is now); a lane that cannot write it starts nothing.
            if (next == Next::Read && sharing) {
                UsageLock write(writeLockPath);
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
            if (!offlineNow) offlineNow = ai::UsageConsent::refusal();  // MG-4672: also after the wait for the turn
            std::optional<PrivateWorkFolder> folder;  // MG-4816; declared before the program, so removed after its end
            QProcess p;
            ChildTree tree(p);  // MG-4848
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
            if (!badArg && !live && !offlineNow) folder.emplace(program_->workRoot);
            if (folder && folder->valid()) {
                QProcessEnvironment env;
                for (const auto& [k, v] : buildCliEnvironment(parent, program_->extraEnv, 0))
                    env.insert(QString::fromStdString(k), QString::fromStdString(v));
                p.setProcessEnvironment(env);
                QStringList args;
                for (const auto& a : argv) args << QString::fromStdString(a);
                p.setProgram(program_->program);
                p.setArguments(args);
                p.setWorkingDirectory(folder->path());
                p.start();
                tree.started();
                started = p.waitForStarted(10000);
                if (started) p.closeWriteChannel();
            }
            if (badArg) {
                r = *badArg;
            } else if (live) {
                r = *live;
            } else if (offlineNow) {
                r = *offlineNow;
            } else if (!folder->valid()) {
                r = Error{"cli.usage.reader_failed", "no private working folder could be made for Claude Code (" + folder->problem().toStdString() +
                                                         "); it was not started"};
            } else if (!started) {
                r = Error{"cli.usage.reader_failed", "Claude Code could not be started"};
            } else if (!reportCame()) {
                tree.end();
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
            UsageLock write(writeLockPath);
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
                // MG-4573: but a newer event without a five-hour figure never hides the one of this lane's report.
                if (m.reading) {
                    const UsageReading bound = ai::ownReportBeside(r.value(), *m.reading);
                    r = bound;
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
    if (!appendSharedLine(usageLogFile(), entry.dump(), kUsageLogWait)) {
        return Error{"cli.usage.log_unwritable", "the usage reading could not be recorded; sends pause until it can be"};
    }
    return r;
}

}  // namespace mg::qt
