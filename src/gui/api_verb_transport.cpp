// MG-3655: the Claude API verb transport. See api_verb_transport.h.
#include "api_verb_transport.h"

#include <QApplication>
#include <QMessageBox>
#include <QMetaObject>
#include <QThread>

#include <algorithm>
#include <filesystem>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace mg::gui {

ApiRouteVerbTransport::ApiRouteVerbTransport(std::shared_ptr<ai::apiroute::ApiVerbRoute> route, ConsentRunner runner, CurrentRoute current)
    : route_(std::move(route)), runner_(std::move(runner)), current_(std::move(current)) {}

QString ApiRouteVerbTransport::label() const {
    const auto& o = route_->options();
    QString l = QStringLiteral("Claude API %1 (key %2)").arg(QString::fromStdString(o.model), QString::fromStdString(o.keyLabel));
    if (route_->isMock()) l += QStringLiteral(" mock");
    return l;
}

bool ApiRouteVerbTransport::isMock() const { return route_->isMock(); }
bool ApiRouteVerbTransport::replaced() const { return route_->retired() && !route_->stopping(); }

bool ApiRouteVerbTransport::keptInSongRecord() const {
    const auto& layers = route_->options().chainLayers;
    return std::find(layers.begin(), layers.end(), "persistent_audit") != layers.end();
}

void ApiRouteVerbTransport::setProject(const std::string& projectId, const QString& projectDir) {
    (void)projectDir;  // the route keeps its records in its own data folder, per project
    std::lock_guard<std::mutex> l(m_);
    projectId_ = projectId;
}

std::string ApiRouteVerbTransport::projectId() const {
    std::lock_guard<std::mutex> l(m_);
    return projectId_.empty() ? std::string("studio-song") : projectId_;
}

bool askApiConsentBox(const ai::apiroute::Preview& p, const QString& songName) {
    const QString text = QString::fromStdString(ai::apiroute::consentText(p, songName.toStdString()));  // MG-4437: the text the consent is compared with
    return QMessageBox::question(nullptr, QObject::tr("Claude API for this song"), text, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) ==
           QMessageBox::Yes;
}

bool ApiRouteVerbTransport::askConsent(const ai::apiroute::Preview& p) {
    const QString song = QString::fromStdString(projectId());
    return runner_ ? runner_(p, song) : askApiConsentBox(p, song);
}

VerbSendResult ApiRouteVerbTransport::send(const ai::verbs::VerbRequest& request) {
    VerbSendResult out;
    if (current_) {  // MG-4106: the settings may have changed since the preview the person confirmed
        bool same = false;
        const auto check = [this, &same] { same = current_() == route_; };
        if (!qApp || QThread::currentThread() == qApp->thread()) check();
        else QMetaObject::invokeMethod(qApp, check, Qt::BlockingQueuedConnection);
        if (!same) {
            route_->refuseNewSends();  // MG-4260: a send of another window on the same session goes on
            out.failureCode = "route.api.retired";
            out.failureText = "the AI settings or the open song changed after this preview was made; nothing was sent; prepare the change again";
            return out;
        }
    }
    const std::string project = projectId();
    if (const auto no = ai::privateRefusal(request.content)) {  // MG-4338: before every question, record and cost
        out.failureCode = no->code;
        out.failureText = no->message;
        return out;
    }
    if (auto rights = ai::sendrights::checkSend(request.material, request.rights, request.textSha256); !rights.ok()) {
        out.failureCode = rights.error().code;  // MG-3449: before consent, the journal and any provider call
        out.failureText = rights.error().message;
        return out;
    }
    if (!route_->stopped()) {
        // MG-4314: asked first, so a text that is too long leaves no consent question, rights record or call record behind.
        if (const auto refusal = route_->refusalBeforeSend(request.text)) {
            out.failureCode = refusal->code;
            out.failureText = refusal->message;
            return out;
        }
    }
    ai::apiroute::Payer payer;  // MG-4337: the account whose consent is checked here is the only one that may pay below
    const bool checked = !route_->stopped();
    if (checked) {
        const auto now = route_->payerNow();
        if (!now.ok()) {
            out.failureCode = now.error().code;
            out.failureText = now.error().message;
            return out;
        }
        payer = now.value();
    }
    if (checked && !route_->consentCovers(project, payer)) {
        auto pv = route_->preview(request.text);
        if (!pv.ok()) {
            out.failureCode = pv.error().code;
            out.failureText = pv.error().message;
            return out;
        }
        ai::apiroute::Preview question = pv.value();
        if (payer) question.accountName = payer->name;  // shown in the question, stored nowhere
        bool allowed = false;
        if (!qApp || QThread::currentThread() == qApp->thread()) allowed = askConsent(question);
        else QMetaObject::invokeMethod(qApp, [this, &allowed, &question] { allowed = askConsent(question); }, Qt::BlockingQueuedConnection);
        if (!allowed) {
            out.failureCode = "route.api.consent_declined";
            out.failureText = "the Claude API was not allowed for this song; nothing was sent";
            return out;
        }
        if (auto s = route_->grantConsent(project, payer); !s.ok()) {
            out.failureCode = s.error().code;
            // MG-4365: a record of withdrawals that can't be read says so; a yes would not count then.
            out.failureText = s.error().code.rfind("ws.consent.", 0) == 0 ? s.error().message + "; nothing was sent"
                                                                          : std::string("the consent could not be saved; nothing was sent");
            return out;
        }
        if (const auto changed = route_->payerProblem(payer)) {  // while the question was open; the yes stays for the named account
            out.failureCode = changed->code;
            out.failureText = changed->message;
            return out;
        }
    }
    if (request.material.imported() && !route_->stopped()) {
        // MG-3449: the person's Yes is recorded with this request, beside the route's call records, before the send.
        const std::filesystem::path dir = route_->options().folder / "projects" / ai::apiroute::projectKey(project);
        if (auto s = ai::sendrights::appendRecord(dir, request.material, *request.rights, label().toStdString()); !s.ok()) {
            out.failureCode = s.error().code;
            out.failureText = s.error().message;
            return out;
        }
    }
    const ai::apiroute::SendOutcome o = checked ? route_->send(project, request.text, request.content, payer) : route_->send(project, request.text, request.content);
    out.callRecordId = o.callRecordId;
    out.cancelled = o.cancelled;
    out.ok = o.ok;
    out.reply = o.reply;
    out.recordedExchange = o.recordedExchange;
    if ((!o.ok && !o.cancelled) || o.failureCode == "route.api.stopped_by_settings") {  // MG-4260: a setting stopped it
        out.failureCode = o.failureCode;
        out.failureText = o.failureText;
    }
    return out;
}

void ApiRouteVerbTransport::cancel() { route_->cancel(); }

void ApiRouteVerbTransport::recordOutcome(const ai::verbs::VerbOutcome& o) {
    // Beside the call records (FR-014 of MG-3589): one line per verb outcome, names and codes only.
    Json j = Json::object();
    j["schema"] = "mg.studio_api_outcome/1";
    j["call_record_id"] = o.callRecordId;
    j["outcome"] = o.kind;
    j["code"] = o.code;
    j["version_id"] = o.versionId;
    j["arm"] = route_->armLabel();
    const std::filesystem::path dir = route_->options().folder / "projects" / ai::apiroute::projectKey(projectId());
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    (void)platform::appendDurable(dir / "outcomes.jsonl", j.dump() + "\n");
}

void installApiVerbTransport(std::function<bool()> chosen, std::function<std::shared_ptr<ai::apiroute::ApiVerbRoute>()> route,
                             std::function<void()> probe, ApiRouteVerbTransport::ConsentRunner runner) {
    VerbRoute r;
    r.chosen = std::move(chosen);
    r.transport = [route, runner]() -> std::shared_ptr<VerbTransport> {
        auto rt = route ? route() : nullptr;
        if (!rt) return nullptr;
        return std::make_shared<ApiRouteVerbTransport>(rt, runner, route);
    };
    r.probe = std::move(probe);
    setVerbRoute("api", std::move(r));
}

}  // namespace mg::gui
