// MG-3589 T016 / MG-3588 join: see cli_verb_transport.h.
#include "cli_verb_transport.h"

#include <QApplication>
#include <QDir>
#include <QMetaObject>
#include <QThread>

#include <filesystem>

#include "cli_send_preview.h"
#include "midigenesis/qt/paid_work_gate.h"  // MG-4707
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/record_append.h"

namespace mg::gui {

CliRouteVerbTransport::CliRouteVerbTransport(std::shared_ptr<qt::CliStudioRoute> route, QString dataDir, PreviewRunner runner)
    : route_(std::move(route)), dataDir_(std::move(dataDir)), runner_(std::move(runner)) {}

QString CliRouteVerbTransport::label() const { return QString::fromUtf8(qt::kCliRouteLabel) + (route_->program() ? QStringLiteral(" ") + QString::fromStdString(route_->program()->cliVersion) : QString()); }

bool CliRouteVerbTransport::isMock() const { return route_->program() && route_->program()->fake; }

void CliRouteVerbTransport::setProject(const std::string& projectId, const QString& projectDir) {
    std::lock_guard lock(m_);
    projectId_ = projectId;
    projectDir_ = projectDir;
}

void CliRouteVerbTransport::setSongStored(bool stored) {
    std::lock_guard lock(m_);
    songStored_ = stored;
}

ConsentMover CliRouteVerbTransport::consentMover() const {
    if (!route_) return {};
    return {"claude-code " + dataDir_.toStdString(), [route = route_](const std::string& from, const std::string& to) { return route->moveConsent(from, to); }};
}

std::string CliRouteVerbTransport::projectId() const {
    std::lock_guard lock(m_);
    return projectId_.empty() ? std::string("studio-song") : projectId_;
}

QString CliRouteVerbTransport::projectDir() const {
    std::lock_guard lock(m_);
    if (!projectDir_.isEmpty()) return projectDir_;
    const std::string id = projectId_.empty() ? std::string("studio-song") : projectId_;
    return QDir(dataDir_).filePath(QStringLiteral("projects/") + QString::fromStdString(id));
}

VerbSendResult CliRouteVerbTransport::runPreview(const ai::verbs::VerbRequest& request) {
    VerbSendResult out;
    bool newSong = false;  // ruling 488: read with the project, at the start of this send
    {
        std::lock_guard lock(m_);
        newSong = !songStored_;
    }
    if (const auto held = qt::cliAnswerHold(projectDir(), newSong)) {  // MG-4707 FR-002: before the record of rights and the preview
        out.failureCode = held->code;
        out.failureText = held->message;
        return out;
    }
    if (const auto no = ai::privateRefusal(request.content)) {  // MG-4338: before the record of rights and the preview
        out.failureCode = no->code;
        out.failureText = no->message;
        return out;
    }
    if (auto rights = ai::sendrights::checkSend(request.material, request.rights, request.textSha256); !rights.ok()) {
        out.failureCode = rights.error().code;  // MG-3449: before the preview, the guard and any provider call
        out.failureText = rights.error().message;
        return out;
    }
    if (request.material.imported()) {
        // MG-3449: the person's Yes is recorded with this request in the project folder, before the preview opens.
        const std::filesystem::path dir(projectDir().toStdWString());
        if (auto s = ai::sendrights::appendRecord(dir, request.material, *request.rights, label().toStdString(), kWindowRecordWait); !s.ok()) {
            out.failureCode = s.error().code;
            out.failureText = s.error().message;
            return out;
        }
    }
    if (request.lastCheck)  // MG-4805: a Cancel before this window opened, or a song that changed: no preview for a send that cannot go
        if (const Status look = request.lastCheck(); !look.ok()) {
            out.failureCode = look.error().code;
            out.failureText = look.error().message;
            return out;
        }
    // The verb's one user turn, with no system prompt (the transmitted text is the request text byte for byte).
    auto p = route_->prepare(projectId(), projectDir(), ai::verbs::verbName(request.verb), std::string(), request.text,
                             request.content);
    if (!p) {
        out.failureCode = p.error().code;
        out.failureText = p.error().message;
        return out;
    }
    std::optional<qt::CliSendOutcome> o;
    std::string refused, refusedText;
    p.value().lastCheck = request.lastCheck;  // MG-4805
    p.value().answerKeptBesideSongs = newSong;
    {
        // MG-4936: the window has a parent, which may go first and take it along; so it isn't on the stack, and its outcome is
        // read from what it shares.
        dialog_ = new CliSendPreviewDialog(*route_, p.value(), asking_ ? asking_.data() : QApplication::activeWindow());
        const auto shared = dialog_->sharedOutcome();
        dialog_->setLastCheck(request.lastCheck);  // MG-4740
        if (runner_) {
            o = runner_(*dialog_);
        } else {
            QObject::connect(dialog_, &CliSendPreviewDialog::sendFinished, dialog_, &QDialog::accept);
            dialog_->exec();
        }
        if (dialog_) {
            refused = dialog_->refusedCode().toStdString();
            refusedText = dialog_->statusText().toStdString();
            delete dialog_.data();
        }
        if (!runner_) o = *shared;  // a send that had begun is here, however the window went
    }
    if (!o && !refused.empty()) {  // closed after the guard refused Send: the refusal is the outcome; nothing started
        out.failureCode = refused;
        out.failureText = refusedText.substr(std::min(refusedText.size(), refused.size() + 2));
        return out;
    }
    if (!o) {  // closed without sending: nothing started
        out.cancelled = true;
        out.callNote = QObject::tr("The window was closed before Send, so this request was not sent.").toStdString();  // MG-4865
        return out;
    }
    const auto& r = *o;
    if (r.decision.code == "cli.settings.unreadable") (void)route_->load();  // MG-4793: from now on the window shows it as off
    if (r.started) out.callRecordId = "call-" + std::to_string(r.callNumber);
    if (r.started) out.repeatsNote = ai::cliRepeatsSentence(ai::cliRepeatLinesFromJson(r.callRecord["repeats"]));  // MG-4369
    if (r.callRecordLost) {  // MG-4774: said beside the result; the answer stays
        const bool answer = !r.response.text.empty() || !r.keptReply.empty();
        out.repeatsNote += std::string(out.repeatsNote.empty() ? "" : " ") +
                           (answer ? "The answer is here, but the record of this call couldn't be saved." : "The record of this call couldn't be saved.");
    }
    if (route_->program()) out.cliVersion = route_->program()->cliVersion;
    if (!r.started && r.decision.code == qt::kCliStoppedBeforeStart) {  // MG-4805: the person's Stop
        out.cancelled = true;
        out.callNote = QObject::tr("The send was stopped before Claude Code started, so this request was not sent.").toStdString();  // MG-4936
        return out;
    }
    if (!r.started) {
        out.failureCode = r.decision.code.empty() ? std::string("cli.refused") : r.decision.code;
        out.failureText = r.decision.message;
        return out;
    }
    if (r.response.failure.kind == ai::FailureKind::Cancelled || r.response.failure.code == "cancelled" ||
        r.response.failure.code == "cli.cancelled") {
        out.cancelled = true;
        out.requestLeft = true;  // MG-4784: the program ran; whether it had sent by then can't be seen here
        // MG-4260 (reader AA 8): Offline or "Local only" ended it (MG-4104, MG-4279), not the person's Cancel
        if (const auto hold = route_->networkHold(); hold) {
            out.failureCode = "route.cli.stopped_by_settings";
            out.failureText = hold.reason == qt::NetworkHold::LocalOnly ? "the AI connection was set to Local only"
                                                                         : "the AI connection was set to Offline";
        }
        out.reply = r.response.text.empty() ? r.keptReply : r.response.text;  // MG-4260: shown, never used
        out.unusedReply = r.stoppedWithReply;
        out.replyFile = r.replyPath.toStdString();  // MG-4046: a reply that was complete before the stop (MG-4067)
        out.replyFileComplete = !r.replyPath.isEmpty();
        out.replyStoreFailed = !out.reply.empty() && r.replyPath.isEmpty();  // MG-4610 FR-019
        QString note = QObject::tr("Call %1 was started with Claude Code and counts as a call.").arg(r.callNumber);  // MG-4865
        if (r.replyPath.isEmpty() && !r.streamPath.isEmpty())
            note += QLatin1Char(' ') + QObject::tr("What Claude Code had written so far is saved in %1.").arg(QDir::toNativeSeparators(r.streamPath));
        out.callNote = note.toStdString();
        return out;
    }
    out.ok = r.response.ok;
    // MG-4612: no file holds the words of a denied answer, so the panel shows them, as for the Claude API; never used
    out.reply = r.response.isolationDenied ? r.response.refusedText : r.response.text;
    out.replyFile = r.replyPath.toStdString();  // the raw reply (MG-3588 FR-016)
    out.replyFileComplete = !r.replyPath.isEmpty();
    // MG-4610 FR-019: its file could not be written. A denied answer is in no file on purpose (MG-4612).
    out.replyStoreFailed = !out.reply.empty() && r.replyPath.isEmpty() && !r.response.isolationDenied;
    out.stopReasonRaw = r.response.stopReasonRaw;  // MG-4619
    out.stopReasonInferred = r.response.ok && r.response.stopReasonRaw.empty();
    out.modelServed = r.servedModel;
    if (r.servedModel) out.modelAsked = p.value().model;
    if (!r.response.ok) {
        out.failureCode = r.response.failure.code.empty() ? std::string("cli.failed") : r.response.failure.code;
        // MG-1303: an overload names what to do. A usage limit of the subscription has its own words, not those of a bill.
        out.failureText = r.response.failure.kind == ai::FailureKind::Overloaded ? ai::messageWithRemedy(r.response.failure) : r.response.failure.message;
    }
    // MG-4619 FR-004, FR-005: a reply cut at a limit is shown and never used (MG-4260); an empty reply is named as empty, not declined.
    if (r.response.ok && (r.response.stopReason == ai::StopReason::MaxTokens || r.response.stopReason == ai::StopReason::ContextWindowExceeded)) {
        out.ok = false;
        out.failureCode = "route.cli.reply_cut_off";
        // MG-4619 T1 waits for the owner's yes: until then the text is the raw stop reason, as the CLI reported it.
        out.failureText = r.response.stopReasonRaw;
    } else if (!r.response.ok && r.response.failure.code == "cli.empty_reply") {
        // MG-4619 T2 waits for the owner's yes: until then the text stays the stream reader's failure message.
        out.failureCode = "route.cli.reply_empty";
    }
    return out;
}

VerbSendResult CliRouteVerbTransport::send(const ai::verbs::VerbRequest& request) {
    // The preview is a window: it runs on the GUI thread; the panel calls send() from a worker thread and waits.
    if (QThread::currentThread() == qApp->thread()) return runPreview(request);
    VerbSendResult out;
    QMetaObject::invokeMethod(qApp, [this, &request, &out] { out = runPreview(request); }, Qt::BlockingQueuedConnection);
    return out;
}

void CliRouteVerbTransport::cancel() {
    if (QThread::currentThread() == qApp->thread() && dialog_) {
        if (dialog_->sendRuns()) dialog_->pressStop();  // MG-4936: also before Claude Code has started
        else dialog_->reject();
        return;
    }
    route_->cancel();
}

void CliRouteVerbTransport::recordOutcome(const ai::verbs::VerbOutcome& o) {
    // Beside the call record (FR-014): one line per verb outcome, names and codes only.
    std::int64_t number = 0;
    if (o.callRecordId.rfind("call-", 0) == 0) number = std::atoll(o.callRecordId.c_str() + 5);
    Json j = Json::object();
    j["schema"] = "mg.studio_cli_outcome/1";
    j["call_number"] = Json(number);
    j["call_record_id"] = o.callRecordId;
    j["outcome"] = o.kind;
    j["code"] = o.code;
    j["version_id"] = o.versionId;
    j["scope_leak"] = o.code == "regen.outside_scope";
    const QString folder = qt::CliStudioRoute::providerFolder(projectDir());
    QDir().mkpath(folder);
    RecordAppendOptions wait;
    wait.lockWait = std::chrono::seconds(2);  // this runs in the window's own thread
    (void)appendRecordLine(std::filesystem::path(QDir(folder).filePath(QStringLiteral("outcomes.jsonl")).toStdWString()), j.dump(), wait);  // MG-4774
}

void installCliVerbTransport(std::shared_ptr<qt::CliStudioRoute> route, QString dataDir, CliRouteVerbTransport::PreviewRunner runner) {
    std::weak_ptr<qt::CliStudioRoute> weak = route;
    // MG-3655: the "cli" verb route, ahead of the "api" route; chosen but missing or not connected means no transport,
    // never the API in its place.
    VerbRoute r;
    r.chosen = [weak] {
        auto rt = weak.lock();
        return rt && rt->chosenOrUnknown();  // MG-4793: with an unreadable settings file the API does not take its place
    };
    r.transport = [weak, dataDir, runner]() -> std::shared_ptr<VerbTransport> {
        auto rt = weak.lock();
        if (!rt || !rt->state().chosen || !rt->program() || !rt->connected()) return nullptr;  // cached state only, no probe
        return std::make_shared<CliRouteVerbTransport>(rt, dataDir, runner);
    };
    // The probe runs only from the person's click (Prepare send, Create), never from a refresh (reader L6).
    r.probe = [weak] {
        if (auto rt = weak.lock(); rt && rt->state().chosen && !rt->program()) (void)rt->ensureProgram();
    };
    setVerbRoute("cli", std::move(r));
}

}  // namespace mg::gui
