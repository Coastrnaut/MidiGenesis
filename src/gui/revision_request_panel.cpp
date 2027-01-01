// MG-505 revision request panel.
#include "revision_request_panel.h"

#include <memory>
#include <mutex>
#include <optional>
#include <set>

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureWatcher>

#include "accessible_naming.h"
#include "private_line.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/orchestration/role_model_change.h"
#include "midigenesis/qt/payload.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
ws::UtcTime now() { return ws::UtcTime{QDateTime::currentMSecsSinceEpoch()}; }

// MG-4956: the requests whose answer this program still awaits. The entry goes with its last holder: the worker, or the
// open panel that has to store the outcome.
class RunningRequest {
public:
    explicit RunningRequest(std::string id) : id_(std::move(id)) {
        std::lock_guard lock(mutex());
        ids().insert(id_);
    }
    ~RunningRequest() {
        std::lock_guard lock(mutex());
        ids().erase(id_);
    }
    RunningRequest(const RunningRequest&) = delete;
    RunningRequest& operator=(const RunningRequest&) = delete;
    static bool has(const std::string& id) {
        std::lock_guard lock(mutex());
        return ids().count(id) > 0;
    }

private:
    static std::mutex& mutex() {
        static std::mutex m;
        return m;
    }
    static std::set<std::string>& ids() {
        static std::set<std::string> s;
        return s;
    }
    std::string id_;
};

// What one send leaves behind; shared by the worker and the panel.
struct SendResult {
    Result<orch::RevisionReply> reply = Error{"orch.revision.sender", "no reply"};
    std::optional<orch::RevisionRequestView> stored;  // set when the worker stored the outcome
    std::shared_ptr<RunningRequest> running;
};
}  // namespace

RevisionRequestPanel::RevisionRequestPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("revisionRequestPanel");
    setAccessibleName(tr("Revision request"));
    ack_ = [this](const QString& question) {
        return QMessageBox::question(this, tr("Send again"), question, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    };
    auto* root = new QVBoxLayout(this);
    parentLabel_ = new QLabel(this);
    parentLabel_->setObjectName("revisionRequestParent");
    parentLabel_->setAccessibleDescription(tr("Candidate to revise"));
    parentLabel_->setWordWrap(true);
    root->addWidget(parentLabel_);
    auto* form = new QFormLayout();
    text_ = new QLineEdit(this);
    text_->setObjectName("revisionRequestText");
    text_->setAccessibleName(tr("What to change"));
    form->addRow(tr("&What to change"), text_);
    auto* bars = new QHBoxLayout();
    fromBar_ = new QSpinBox(this);
    fromBar_->setObjectName("revisionRequestFromBar");
    fromBar_->setAccessibleName(tr("First bar of the region"));
    fromBar_->setRange(1, orch::kMaxInstructionBar);
    toBar_ = new QSpinBox(this);
    toBar_->setObjectName("revisionRequestToBar");
    toBar_->setAccessibleName(tr("Last bar of the region, inclusive"));
    toBar_->setRange(1, orch::kMaxInstructionBar);
    bars->addWidget(fromBar_);
    bars->addWidget(new QLabel(tr("to"), this));
    bars->addWidget(toBar_);
    form->addRow(tr("&Bars"), bars);
    tracks_ = new QLineEdit(this);
    tracks_->setObjectName("revisionRequestTracks");
    tracks_->setAccessibleName(tr("Tracks, separated by commas; empty means every track"));
    form->addRow(tr("Trac&ks"), tracks_);
    route_ = new QComboBox(this);
    route_->setObjectName("revisionRequestRoute");
    route_->setAccessibleName(tr("How to revise"));
    route_->addItem(tr("Typed edit, applied offline now"), int(orch::RevisionRoute::Offline));
    route_->addItem(tr("Request in words to a provider"), int(orch::RevisionRoute::Provider));
    form->addRow(tr("H&ow"), route_);
    auto* edit = new QHBoxLayout();
    editKind_ = new QComboBox(this);
    editKind_->setObjectName("revisionRequestEditKind");
    editKind_->setAccessibleName(tr("Kind of typed change"));
    editKind_->addItem(tr("Transpose (semitones)"), int(orch::NativeCorrectionKind::Transpose));
    editKind_->addItem(tr("Change velocity (steps)"), int(orch::NativeCorrectionKind::Velocity));
    editKind_->addItem(tr("Remove notes"), int(orch::NativeCorrectionKind::Remove));
    editKind_->addItem(tr("Change length (percent)"), int(orch::NativeCorrectionKind::Lengthen));
    amount_ = new QSpinBox(this);
    amount_->setObjectName("revisionRequestAmount");
    amount_->setAccessibleName(tr("Amount of the typed change"));
    amount_->setRange(-300, 300);
    amount_->setValue(2);
    edit->addWidget(editKind_, 1);
    edit->addWidget(amount_);
    form->addRow(tr("Ed&it"), edit);
    profile_ = new QLineEdit(this);
    profile_->setObjectName("revisionRequestProfile");
    profile_->setAccessibleName(tr("Provider profile for a request in words"));
    form->addRow(tr("&Provider profile"), profile_);
    model_ = new QLineEdit(this);
    model_->setObjectName("revisionRequestModel");
    model_->setAccessibleName(tr("Model label shown with the result"));
    form->addRow(tr("&Model"), model_);
    includeNote_ = new QCheckBox(tr("Include my &note about this candidate"), this);
    includeNote_->setObjectName("revisionRequestIncludeNote");
    includeNote_->setAccessibleName(tr("Include your annotation note in what is sent"));
    includeReasons_ = new QCheckBox(tr("Include my preference &reasons"), this);
    includeReasons_->setObjectName("revisionRequestIncludeReasons");
    includeReasons_->setAccessibleName(tr("Include your preference reasons about this candidate in what is sent"));
    form->addRow(QString(), includeNote_);
    form->addRow(QString(), includeReasons_);
    root->addLayout(form);
    modelChange_ = new QLabel(this);
    modelChange_->setObjectName("revisionRequestModelChange");
    modelChange_->setAccessibleName(tr("Role model change"));
    modelChange_->setTextFormat(Qt::PlainText);
    modelChange_->setWordWrap(true);
    root->addWidget(modelChange_);
    preview_ = new QPlainTextEdit(this);
    preview_->setObjectName("revisionRequestPreview");
    preview_->setAccessibleName(tr("Exact text a provider would receive, with size and fingerprint"));
    preview_->setReadOnly(true);
    root->addWidget(preview_, 1);
    root->addWidget(new PrivateLine(song_->privateMarksSource(), this));  // MG-4341
    submit_ = new QPushButton(tr("Save and &apply or send"), this);
    submit_->setObjectName("revisionRequestSubmit");
    submit_->setAccessibleName(tr("Save the request, then apply it offline or send it; the original candidate stays unchanged"));
    root->addWidget(submit_);
    requests_ = new QListWidget(this);
    requests_->setObjectName("revisionRequestList");
    requests_->setAccessibleName(tr("Revision requests of this task and their state"));
    root->addWidget(requests_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("revisionRequestStatus");
    status_->setAccessibleDescription(tr("Revision request status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(submit_, &QPushButton::clicked, this, [this] { submit(); });
    for (auto* cb : {includeNote_, includeReasons_}) connect(cb, &QCheckBox::toggled, this, [this] { previewText(); });
    exposeLabelTextTree(this);
    parentLabel_->setText(tr("No candidate selected."));
}

void RevisionRequestPanel::setSender(Sender sender) { sender_ = std::move(sender); }
void RevisionRequestPanel::setStoreOpener(std::function<StoreOpener()> opener) { storeOpener_ = std::move(opener); }
void RevisionRequestPanel::setConsentCheck(ConsentCheck check) { consent_ = std::move(check); }
void RevisionRequestPanel::setChargeAcknowledgement(ChargeAcknowledgement ack) { ack_ = std::move(ack); }

bool RevisionRequestPanel::setCandidate(const QString& recordHash) {
    auto l = orch::loadCandidate(*song_, recordHash.toStdString());
    if (!l.ok()) {
        have_ = false;
        parentLabel_->setText(tr("The candidate could not be read: %1").arg(q(l.error().message)));
        return false;
    }
    have_ = true;
    parent_ = recordHash;
    task_ = l.value().record.task;
    parentLabel_->setText(tr("Revising candidate %1 of role %2. The result becomes a new candidate; this one stays unchanged.")
                              .arg(recordHash.left(12), q(l.value().record.provenance.role)));
    refreshList();
    return true;
}

void RevisionRequestPanel::setText(const QString& text) { text_->setText(text); }
void RevisionRequestPanel::setBars(int fromBar, int toBar) {
    fromBar_->setValue(fromBar);
    toBar_->setValue(toBar);
}
void RevisionRequestPanel::setTracks(const QStringList& names) { tracks_->setText(names.join(", ")); }
void RevisionRequestPanel::setOfflineEdit(orch::NativeCorrectionKind kind, int amount) {
    route_->setCurrentIndex(0);
    editKind_->setCurrentIndex(std::max(0, editKind_->findData(int(kind))));
    amount_->setValue(amount);
}
void RevisionRequestPanel::setProvider(const QString& profile, const QString& model, bool mock) {
    route_->setCurrentIndex(1);
    profile_->setText(profile);
    model_->setText(model);
    mock_ = mock;
}
void RevisionRequestPanel::setInclude(bool annotation, bool preferenceReasons) {
    includeNote_->setChecked(annotation);
    includeReasons_->setChecked(preferenceReasons);
}

orch::RevisionRequestSpec RevisionRequestPanel::spec() const {
    orch::RevisionRequestSpec s;
    s.parent = parent_.toStdString();
    s.text = text_->text().trimmed().toStdString();
    s.fromBar = fromBar_->value();
    s.toBar = toBar_->value();
    for (const auto& t : tracks_->text().split(',', Qt::SkipEmptyParts))
        if (!t.trimmed().isEmpty()) s.tracks.push_back(t.trimmed().toStdString());
    s.route = static_cast<orch::RevisionRoute>(route_->currentData().toInt());
    if (s.route == orch::RevisionRoute::Offline) {
        s.typedEdit = orch::NativeCorrection{static_cast<orch::NativeCorrectionKind>(editKind_->currentData().toInt()), amount_->value()};
    } else {
        s.providerProfile = profile_->text().trimmed().toStdString();
        s.model = model_->text().trimmed().toStdString();
        s.mock = mock_;
    }
    s.includeAnnotation = includeNote_->isChecked();
    s.includePreferenceReasons = includeReasons_->isChecked();
    return s;
}

QString RevisionRequestPanel::modelChangeText() const { return modelChange_->text(); }

QString RevisionRequestPanel::modelChangeLine(const QString& candidate, const QString& profile, const QString& model, bool mock) const {
    if (candidate.isEmpty()) return {};
    auto detail = orch::proposalDetail(*song_, candidate.toStdString());
    if (!detail.ok()) return {};  // unreadable: no line and no gate (the core offers no comparison)
    const auto& d = detail.value();
    const orch::ModelSide madeBy{d.providerProfile, d.model, d.mock};
    const orch::ModelSide goesTo{profile.toStdString(), model.toStdString(), mock};
    const auto change = orch::roleModelChange(d.role, madeBy, goesTo);
    return change ? q(change->text) : QString();
}

bool RevisionRequestPanel::modelChangeGate(const QString& candidate, const QString& profile, const QString& model, bool mock, const QString& shown) {
    const QString line = modelChangeLine(candidate, profile, model, mock);
    if (line.isEmpty() || line == shown) return true;
    modelChange_->setText(line);
    auto detail = orch::proposalDetail(*song_, candidate.toStdString());
    const QString role = detail.ok() ? q(detail.value().role) : QString();
    status_->setText(tr("Not sent yet: the model for role %1 changed. Check the line above, then send again.").arg(role));
    return false;
}

QString RevisionRequestPanel::previewText() {
    const bool provider = static_cast<orch::RevisionRoute>(route_->currentData().toInt()) == orch::RevisionRoute::Provider;
    modelChange_->setText(provider && have_ ? modelChangeLine(parent_, profile_->text().trimmed(), model_->text().trimmed(), mock_) : QString());
    if (!have_) {
        preview_->setPlainText(tr("Select a candidate first."));
        return preview_->toPlainText();
    }
    auto p = orch::previewRevisionPayload(*song_, spec());
    if (!p.ok()) {
        preview_->setPlainText(tr("Nothing to preview: %1").arg(q(p.error().message)));
        return preview_->toPlainText();
    }
    // MG-5320 FR-008: the box shows what a provider would get, after the masking step that every send passes.
    auto parent = orch::loadCandidate(*song_, parent_.toStdString());
    if (!parent.ok()) {
        preview_->setPlainText(tr("Nothing to preview: %1").arg(q(parent.error().message)));
        return preview_->toPlainText();
    }
    ai::StructuredRequest request;
    request.songTracks = ai::songTrackAliases(parent.value().envelope.score);
    request.turns = {{"user", p.value().bytes, {}, {}}};
    const std::string sent = ai::sanitizeRequest(std::move(request), qt::defaultPrivacyPolicy()).turns.front().text;
    QString t = q(p.value().scopeText) + "\n" + tr("Size %1 bytes, fingerprint %2.").arg(sent.size()).arg(q(sha256Hex(sent)));
    t += "\n" + (p.value().included.empty() ? tr("Your notes and preference reasons are not included.")
                                            : tr("Included because you ticked it: %1.").arg(q(p.value().included.size() == 2 ? "note and preference reasons"
                                                                                                                              : p.value().included.front())));
    t += "\n\n" + q(sent);
    preview_->setPlainText(t);
    return t;
}

bool RevisionRequestPanel::submit() {
    if (!have_) {
        status_->setText(tr("Select a candidate first."));
        return false;
    }
    const auto s = spec();
    if (s.route == orch::RevisionRoute::Provider && !sender_) {
        status_->setText(tr("Not saved: no provider is set up for revisions here. Use a typed edit offline."));
        return false;
    }
    // MG-3945: the line must have been on screen when the send was asked for, before this send's own refresh.
    if (s.route == orch::RevisionRoute::Provider && !modelChangeGate(parent_, q(s.providerProfile), q(s.model), s.mock, modelChange_->text()))
        return false;
    previewText();
    auto saved = orch::saveRevisionRequest(*song_, ws::processIdGenerator(), s, orch::TaskActor::user(), now());
    if (!saved.ok()) {
        status_->setText(tr("Not saved: %1").arg(q(saved.error().message)));
        return false;
    }
    if (s.route == orch::RevisionRoute::Offline) {
        auto r = orch::applyOfflineRevision(*song_, ws::processIdGenerator(), saved.value().id, orch::TaskActor::user(), now());
        refreshList();
        if (!r.ok()) {
            status_->setText(tr("The request is saved, but nothing was stored: %1").arg(q(r.error().message)));
            return false;
        }
        status_->setText(q(r.value().stateText()));
        if (r.value().state != orch::RevisionState::Stored) return false;
        lastChild_ = q(r.value().child);
        return true;
    }
    return send(q(saved.value().id), false);
}

bool RevisionRequestPanel::resend(const QString& requestId) {
    if (RunningRequest::has(requestId.toStdString())) {  // MG-4956: before any question
        status_->setText(tr("A request is being sent; wait for its outcome."));
        return false;
    }
    auto v = orch::loadRevisionRequest(*song_, requestId.toStdString());
    if (!v.ok()) {
        status_->setText(tr("Not sent: %1").arg(q(v.error().message)));
        return false;
    }
    if (v.value().route == orch::RevisionRoute::Provider &&
        !modelChangeGate(q(v.value().parent), q(v.value().providerProfile), q(v.value().model), v.value().mock, modelChange_->text()))
        return false;
    bool ack = false;
    if (v.value().state == orch::RevisionState::Uncertain) {
        ack = ack_ && ack_(tr("This request was sent before and its outcome is unknown. It may have been received and charged. Send it again?"));
        if (!ack) {
            status_->setText(tr("Not sent again."));
            return false;
        }
    }
    return send(requestId, ack);
}

bool RevisionRequestPanel::send(const QString& requestId, bool acknowledge) {
    if (busy_) {
        status_->setText(tr("A request is being sent; wait for its outcome."));
        return false;
    }
    const QString payload = preview_->toPlainText();
    const bool consent = consent_ && consent_(profile_->text().trimmed(), payload);
    auto d = orch::beginRevisionDispatch(*song_, ws::processIdGenerator(), requestId.toStdString(), consent, acknowledge, orch::TaskActor::user(), now());
    if (!d.ok()) {
        refreshList();
        status_->setText(tr("The request is saved; nothing was sent: %1").arg(q(d.error().message)));
        return false;
    }
    // The send is recorded. The provider call runs on a worker thread, which also stores the outcome (MG-4956); without a
    // store of its own, or when storing failed, this panel stores it.
    busy_ = true;
    submit_->setEnabled(false);
    refreshList();
    status_->setText(tr("Sending... The request is recorded as sent; its outcome will be stored when it arrives."));
    auto dispatch = std::make_shared<orch::RevisionDispatch>(d.value());
    auto result = std::make_shared<SendResult>();
    result->running = std::make_shared<RunningRequest>(d.value().request);
    auto sender = sender_;
    const StoreOpener open = storeOpener_ ? storeOpener_() : StoreOpener{};
    auto* watcher = new QFutureWatcher<void>(this);
    connect(watcher, &QFutureWatcher<void>::finished, this, [this, watcher, dispatch, result] {
        watcher->deleteLater();
        busy_ = false;
        submit_->setEnabled(true);
        auto r = result->stored ? Result<orch::RevisionRequestView>(*result->stored)
                                : orch::finishRevisionDispatch(*song_, ws::processIdGenerator(), *dispatch, result->reply, now());
        result->running.reset();
        refreshList();
        if (!r.ok()) {
            status_->setText(tr("The reply could not be stored: %1. The request shows as sent with an unknown outcome.").arg(q(r.error().message)));
            emit revisionFinished(false);
            return;
        }
        status_->setText(q(r.value().stateText()));
        const bool stored = r.value().state == orch::RevisionState::Stored;
        if (stored) lastChild_ = q(r.value().child);
        emit revisionFinished(stored);
    });
    // The worker touches neither this panel nor its song: both may be gone when the answer arrives.
    watcher->setFuture(QtConcurrent::run([sender, dispatch, result, open] {
        try {
            result->reply = sender(*dispatch);
        } catch (const std::exception& e) {
            result->reply = Result<orch::RevisionReply>(Error{"orch.revision.sender", e.what()});
        }
        if (!open) return;
        try {
            auto store = open();
            if (!store.ok() || !store.value()) return;
            auto song = ws::WorkspaceService::open(*store.value());
            if (!song.ok()) return;
            auto r = orch::finishRevisionDispatch(song.value(), ws::processIdGenerator(), *dispatch, result->reply, now());
            if (r.ok()) result->stored = r.value();
        } catch (const std::exception&) {  // not stored here: the panel, when it is open, stores the reply
        }
    }));
    return true;
}

void RevisionRequestPanel::refreshList() {
    requests_->clear();
    if (!have_) return;
    auto all = orch::revisionRequests(*song_, task_);
    if (!all.ok()) {
        requests_->addItem(tr("Requests could not be read: %1").arg(q(all.error().message)));
        return;
    }
    for (const auto& r : all.value())
        requests_->addItem(tr("[%1, %2] %3 - %4").arg(q(std::string(orch::revisionRouteName(r.route))), q(std::string(orch::revisionStateName(r.state))),
                                                    q(r.text), q(r.stateText())));
    if (all.value().empty()) requests_->addItem(tr("No revision requests for this task yet."));
}

QStringList RevisionRequestPanel::requestLines() const {
    QStringList out;
    for (int i = 0; i < requests_->count(); ++i) out << requests_->item(i)->text();
    return out;
}

QString RevisionRequestPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
