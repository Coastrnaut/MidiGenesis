// MG-594 contextual AI action dialog. See context_action_dialog.h.
#include "context_action_dialog.h"
#include "accessible_alerts.h"
#include "private_line.h"

#include <algorithm>
#include <filesystem>

#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QSaveFile>
#include <QScopeGuard>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/qt/studio_profile.h"

namespace mg::gui {

using namespace mg::orch;

namespace {
// MG-4443: the one action window that asks a model now. A second action would have to end before the first could go on.
QPointer<ContextActionDialog> askingWindow;
constexpr int kReadFirstMs = 1000;  // MG-4844: Create stays off for this time after the window has named another model
}  // namespace

ContextActionDialog::ContextActionDialog(ws::WorkspaceService& song, QString branch, ContextActionRequest request, ContextProviderInfo provider,
                                         QWidget* parent)
    : QDialog(parent), song_(&song), branch_(std::move(branch)), base_(std::move(request)), provider_(std::move(provider)) {
    setObjectName(QStringLiteral("contextActionDialog"));
    const QString title = QString::fromStdString(contextActionLabel(base_.action, base_.target));
    setWindowTitle(tr("AI action: %1").arg(title));
    setAccessibleName(windowTitle());
    auto* lay = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    lay->addLayout(form);

    target_ = new QLabel(this);
    target_->setObjectName(QStringLiteral("contextActionTarget"));
    target_->setWordWrap(true);
    form->addRow(tr("Target:"), target_);

    count_ = new QSpinBox(this);
    count_->setObjectName(QStringLiteral("contextActionCount"));
    count_->setRange(1, kMaxContextAlternatives);
    count_->setValue(base_.action == ContextActionKind::Vary ? std::max(1, base_.count) : 1);
    count_->setEnabled(base_.action == ContextActionKind::Vary);
    count_->setAccessibleName(tr("Number of alternatives"));
    form->addRow(tr("&Alternatives:"), count_);

    seed_ = new QSpinBox(this);
    seed_->setObjectName(QStringLiteral("contextActionSeed"));
    seed_->setRange(0, 2147483647);
    seed_->setValue(static_cast<int>(base_.seed % 2147483647u));
    seed_->setAccessibleName(tr("Seed"));
    form->addRow(tr("S&eed:"), seed_);

    editKind_ = new QComboBox(this);
    editKind_->setObjectName(QStringLiteral("contextActionEditKind"));
    editKind_->addItem(tr("Transpose (semitones)"), int(NativeCorrectionKind::Transpose));
    editKind_->addItem(tr("Velocity (steps)"), int(NativeCorrectionKind::Velocity));
    editKind_->addItem(tr("Remove"), int(NativeCorrectionKind::Remove));
    editKind_->addItem(tr("Lengthen (percent)"), int(NativeCorrectionKind::Lengthen));
    editKind_->setAccessibleName(tr("Typed edit"));
    amount_ = new QSpinBox(this);
    amount_->setObjectName(QStringLiteral("contextActionAmount"));
    amount_->setRange(-400, 400);
    amount_->setValue(base_.edit ? base_.edit->amount : 2);
    amount_->setAccessibleName(tr("Edit amount"));
    if (base_.edit) editKind_->setCurrentIndex(editKind_->findData(int(base_.edit->kind)));
    const bool revise = base_.action == ContextActionKind::Revise;
    editKind_->setEnabled(revise);
    amount_->setEnabled(revise);
    form->addRow(tr("&Typed edit:"), editKind_);
    form->addRow(tr("A&mount:"), amount_);

    words_ = new QPlainTextEdit(this);
    words_->setObjectName(QStringLiteral("contextActionWords"));
    words_->setPlainText(QString::fromStdString(base_.text));
    words_->setTabChangesFocus(true);
    words_->setMaximumHeight(70);
    words_->setAccessibleName(tr("What you want, in words"));
    form->addRow(tr("&Words:"), words_);

    // MG-2582: steering of a regeneration, each choice compared with the notes there now. Items in the order of the core's enums.
    auto choice = [&](QComboBox* box, const QString& label, const QString& accessible, const QStringList& items, int current) {
        box->addItems(items);
        box->setCurrentIndex(current);
        box->setAccessibleName(accessible);
        box->setEnabled(!revise);
        form->addRow(label, box);
    };
    density_ = new QComboBox(this);
    density_->setObjectName(QStringLiteral("contextActionDensity"));
    choice(density_, tr("&Density:"), tr("Density"), {tr("Free"), tr("Sparser"), tr("Same"), tr("Denser")}, int(base_.steering.density));
    register_ = new QComboBox(this);
    register_->setObjectName(QStringLiteral("contextActionRegister"));
    choice(register_, tr("Re&gister:"), tr("Register"), {tr("Free"), tr("Lower"), tr("Same"), tr("Higher")}, int(base_.steering.reg));
    contour_ = new QComboBox(this);
    contour_->setObjectName(QStringLiteral("contextActionContour"));
    choice(contour_, tr("Conto&ur:"), tr("Contour"), {tr("Free"), tr("Same"), tr("Rising"), tr("Falling"), tr("Arch")}, int(base_.steering.contour));

    route_ = new QComboBox(this);
    route_->setObjectName(QStringLiteral("contextActionRoute"));
    route_->addItem(tr("Offline engine (no model)"), int(ContextRoute::Offline));
    route_->addItem(providerLabel(), int(ContextRoute::Provider));
    route_->setCurrentIndex(base_.route == ContextRoute::Provider ? 1 : 0);
    route_->setAccessibleName(tr("Route"));
    form->addRow(tr("&Route:"), route_);
    routeNote_ = new QLabel(this);
    routeNote_->setObjectName(QStringLiteral("contextActionRouteNote"));
    routeNote_->setAccessibleName(tr("About the route"));
    routeNote_->setWordWrap(true);
    lay->addWidget(routeNote_);
    const auto showNote = [this] {
        routeNote_->setText(provider_.note);
        routeNote_->setVisible(!provider_.note.isEmpty() && route_->currentData().toInt() == int(ContextRoute::Provider));
    };
    showNote();
    connect(route_, &QComboBox::currentIndexChanged, this, showNote);
    connect(this, &ContextActionDialog::providerShown, this, showNote);

    previewBox_ = new QPlainTextEdit(this);
    previewBox_->setObjectName(QStringLiteral("contextActionPreview"));
    previewBox_->setReadOnly(true);
    previewBox_->setAccessibleName(tr("Preview"));
    lay->addWidget(previewBox_, 1);

    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("contextActionStatus"));
    status_->setWordWrap(true);
    status_->setAccessibleName(tr("Status"));
    lay->addWidget(status_);

    answerRow_ = new QWidget(this);  // MG-4448
    auto* answers = new QVBoxLayout(answerRow_);
    answers->setContentsMargins(0, 0, 0, 0);
    answerBox_ = new QPlainTextEdit(answerRow_);
    answerBox_->setObjectName(QStringLiteral("contextActionAnswer"));
    answerBox_->setReadOnly(true);
    answerBox_->setTabChangesFocus(true);
    answerBox_->setMaximumHeight(120);
    answerBox_->setAccessibleName(tr("The AI's answer that is not stored"));
    answers->addWidget(answerBox_);
    answerNote_ = new QLabel(answerRow_);
    answerNote_->setObjectName(QStringLiteral("contextActionAnswerNote"));
    answerNote_->setTextFormat(Qt::PlainText);
    answerNote_->setWordWrap(true);
    answers->addWidget(answerNote_);
    auto* answerButtons = new QHBoxLayout;
    answers->addLayout(answerButtons);
    const auto answerButton = [&](const QString& text, const char* name) {
        auto* b = new QPushButton(text, answerRow_);
        b->setObjectName(QString::fromUtf8(name));
        b->setAutoDefault(false);
        answerButtons->addWidget(b);
        return b;
    };
    storeAnswer_ = answerButton(tr("&Store the answer"), "contextActionStoreAnswer");
    connect(storeAnswer_, &QPushButton::clicked, this, [this] {
        const bool stored = storeAnswer();
        announce(this, stored ? AlertLevel::Polite : AlertLevel::Assertive, status_->text());  // MG-4866
    });
    copyAnswer_ = answerButton(tr("Cop&y the answer"), "contextActionCopyAnswer");
    connect(copyAnswer_, &QPushButton::clicked, this,
            [this] { QGuiApplication::clipboard()->setText(answerBox_->toPlainText()); });
    saveAnswer_ = answerButton(tr("Save to &file..."), "contextActionSaveAnswer");
    connect(saveAnswer_, &QPushButton::clicked, this, &ContextActionDialog::saveAnswerToFile);
    answerButtons->addStretch(1);
    auto* createOff = new QLabel(tr("Store or discard the answer first."), answerRow_);  // why Create candidate is off
    createOff->setObjectName(QStringLiteral("contextActionCreateOff"));
    answerButtons->addWidget(createOff);
    answerRow_->hide();
    lay->addWidget(answerRow_);

    lay->addWidget(new PrivateLine(song_->privateMarksSource(), this));  // MG-4341
    progressRow_ = new QWidget(this);  // MG-4443: shown while a model is asked
    auto* row = new QHBoxLayout(progressRow_);
    row->setContentsMargins(0, 0, 0, 0);
    progress_ = new QProgressBar(progressRow_);
    progress_->setObjectName(QStringLiteral("contextActionProgress"));
    progress_->setAccessibleName(tr("Alternatives that have ended"));
    progress_->setFormat(tr("%v of %m"));
    row->addWidget(progress_, 1);
    elapsed_ = new QLabel(progressRow_);
    elapsed_->setObjectName(QStringLiteral("contextActionElapsed"));
    elapsed_->setAccessibleName(tr("Time since the action started"));
    row->addWidget(elapsed_);
    cancel_ = new QPushButton(tr("Ca&ncel request"), progressRow_);
    cancel_->setObjectName(QStringLiteral("contextActionCancel"));
    cancel_->setAutoDefault(false);  // a second press of Enter must not cancel what the first one started
    row->addWidget(cancel_);
    progressRow_->hide();
    lay->addWidget(progressRow_);
    tick_ = new QTimer(this);
    tick_->setInterval(1000);
    connect(tick_, &QTimer::timeout, this, &ContextActionDialog::showElapsed);
    waitNotice_ = std::make_unique<WaitNotice>([this] { return status_->text(); }, [this](const QString& s) { status_->setText(s); }, [](int seconds) {
        return tr("Waiting %1 s before asking the model: its provider asked for this pause after too many requests. This request has not "
                  "been sent yet; Cancel now adds no cost.")
            .arg(seconds);
    });
    connect(cancel_, &QPushButton::clicked, this, &ContextActionDialog::cancelRequest);

    auto* buttons = new QDialogButtonBox(this);
    refresh_ = buttons->addButton(tr("&Preview again"), QDialogButtonBox::ActionRole);
    refresh_->setObjectName(QStringLiteral("contextActionRefresh"));
    create_ = buttons->addButton(tr("&Create candidate"), QDialogButtonBox::ActionRole);  // MG-4864: a button box presets its accept button
    create_->setObjectName(QStringLiteral("contextActionCreate"));
#ifdef Q_OS_MACOS  // no underlined letters there
    const QString createKeys = tr("Press Space to start it. Enter doesn't start it.");
#else
    const QString createKeys = tr("Press Space or Alt+C to start it. Enter doesn't start it.");  // ruling 345
#endif
    create_->setToolTip(createKeys);
    create_->setAccessibleDescription(tr("Stores the request and candidates that wait for your approval; the song does not change") + QStringLiteral(". ") + createKeys);
    approvals_ = buttons->addButton(tr("Open a&pprovals"), QDialogButtonBox::ActionRole);
    approvals_->setObjectName(QStringLiteral("contextActionOpenApprovals"));
    approvals_->setEnabled(false);
    auto* close = buttons->addButton(QDialogButtonBox::Close);
    close->setObjectName(QStringLiteral("contextActionClose"));
    lay->addWidget(buttons);
    // MG-4864, ruling 345: no button is preset, so Enter in a field starts no request. Creation keeps the dialog open.
    for (QPushButton* b : {refresh_, create_, approvals_, close}) b->setAutoDefault(false);
    connect(refresh_, &QPushButton::clicked, this, [this] {
        (void)adoptProviderNow();  // MG-4844: also the way on after AI was switched off and connected again
        (void)refreshPreview();
    });
    connect(create_, &QPushButton::clicked, this, [this] { (void)createCandidates(); });
    connect(approvals_, &QPushButton::clicked, this, &ContextActionDialog::openApprovals);
    connect(close, &QPushButton::clicked, this, &ContextActionDialog::reject);
    auto again = [this] { (void)refreshPreview(); };
    connect(count_, &QSpinBox::valueChanged, this, again);
    connect(seed_, &QSpinBox::valueChanged, this, again);
    connect(editKind_, &QComboBox::currentIndexChanged, this, again);
    connect(amount_, &QSpinBox::valueChanged, this, again);
    for (auto* box : {density_, register_, contour_}) connect(box, &QComboBox::currentIndexChanged, this, again);
    // MG-3551 FR-006 (amendment 001): with no words of the person, the provider route starts from the default instruction
    // in the words box; the person reads it and sends it. Nothing is sent here.
    auto prefill = [this] {
        if (!words_->toPlainText().isEmpty() || route_->currentData().toInt() != int(ContextRoute::Provider)) return;
        auto snap = song_->snapshot(branch_.toStdString());
        if (!snap.ok()) return;
        auto words = suggestedContextWords(snap.value().envelope.score, base_);
        if (words.ok()) words_->setPlainText(QString::fromStdString(words.value()));
    };
    prefill();
    connect(route_, &QComboBox::currentIndexChanged, this, prefill);
    connect(route_, &QComboBox::currentIndexChanged, this, again);
    connect(words_, &QPlainTextEdit::textChanged, this, again);
    resize(560, 520);
    (void)refreshPreview();
}

ContextActionRequest ContextActionDialog::request() const {
    ContextActionRequest r = base_;
    r.count = r.action == ContextActionKind::Vary ? count_->value() : 1;
    r.seed = static_cast<std::uint64_t>(seed_->value());
    r.text = words_->toPlainText().toStdString();
    r.route = route_->currentData().toInt() == int(ContextRoute::Provider) ? ContextRoute::Provider : ContextRoute::Offline;
    r.steering = {};
    if (r.action != ContextActionKind::Revise)
        r.steering = {edit::SteerDensity(density_->currentIndex()), edit::SteerRegister(register_->currentIndex()), edit::SteerContour(contour_->currentIndex())};
    r.edit.reset();
    if (r.action == ContextActionKind::Revise && r.route == ContextRoute::Offline)
        r.edit = NativeCorrection{static_cast<NativeCorrectionKind>(editKind_->currentData().toInt()), amount_->value()};
    if (r.route == ContextRoute::Provider) {
        r.providerProfile = provider_.profile.toStdString();
        r.model = provider_.model.toStdString();
        r.mock = provider_.mock;
    } else {
        r.providerProfile = "offline";
        r.model.clear();
        r.mock = false;
    }
    return r;
}

bool ContextActionDialog::refreshPreview() {
    if (answerWaits()) return false;  // MG-4448: no new request is prepared, and the status keeps saying what waits
    preview_.reset();
    createWaits_ = false;
    create_->setEnabled(false);
    const ContextActionRequest req = request();
    if (req.route == ContextRoute::Provider && !provider_.seam) {
        previewBox_->setPlainText(tr("No preview: no provider is connected.\n\nNothing has been stored or sent."));
        status_->setText(noProviderStatus());
        return false;
    }
    if (beforeRead_) beforeRead_();
    SessionService sessions(song_->store());
    ContextActionService svc(*song_, sessions);
    auto p = svc.preview(branch_.toStdString(), req, static_cast<bool>(provider_.seam));
    if (!p.ok()) {
        const QString why = QString::fromStdString(p.error().message);
        previewBox_->setPlainText(tr("No preview: %1\n\nNothing has been stored or sent.").arg(why));
        if (p.error().code == "ctx.provider_unavailable")
            status_->setText(noProviderStatus());
        else
            status_->setText(tr("Not available: %1").arg(why));
        target_->setText(tr("(not resolved)"));
        return false;
    }
    preview_ = std::move(p).take();
    target_->setText(QString::fromStdString(preview_->target.label));
    previewBox_->setPlainText(QString::fromStdString(preview_->text()));
    const std::string nothing = preview_->nothingText();  // MG-4148: a refusal is named, never "nothing would change"
    create_->setEnabled(nothing.empty() && !song_->readOnly());
    status_->setText(!nothing.empty() ? QString::fromStdString(nothing)
                                    : song_->readOnly() ? tr("The project is open read-only; candidates cannot be stored.")
                                                        : tr("Preview ready. Create candidate stores it for your approval."));
    return true;
}

// MG-4048: the status after a stored action; names an early end (stored of asked, the failure, nothing sent again).
QString ContextActionDialog::storedStatusText(const orch::ContextActionView& view) const {
    const int n = int(view.candidates.size());
    // MG-4131: other answers of the same action that were refused: why, and where they are kept.
    const QString refused = view.refused > 0 ? tr(" Refused: %n answer(s). %1", nullptr, view.refused).arg(QString::fromStdString(view.refusedText()))
                                             : QString();
    if (view.failure.empty())
        return tr("%n candidate(s) stored; they wait in Approvals. The song has not changed.", nullptr, n) + refused;
    const QString more = view.unstored > 0 ? QLatin1Char(' ') + QString::fromStdString(view.unstoredText()) : QString();
    if (view.failure == orch::kContextSwitchedOff)  // MG-4844
        return tr("%1 of %2 alternatives stored; they wait in Approvals. AI was switched off; the rest was not asked for. The song has not changed.")
                   .arg(n).arg(view.count) + more + refused;
    return tr("%1 of %2 alternatives stored; they wait in Approvals. The rest stopped: %3 after %4 request(s); nothing was sent again. "
              "The song has not changed.")
        .arg(n)
        .arg(view.count)
        .arg(QString::fromStdString(view.failure))
        .arg(view.requests) + more + refused;
}

// MG-4443: the status after Cancel, when an alternative is missing because of it.
QString ContextActionDialog::cancelledText(const ContextActionView& view) const {
    if (view.state == ContextActionState::Stored) {
        const QString more = view.unstored > 0 ? QLatin1Char(' ') + QString::fromStdString(view.unstoredText()) : QString();
        const QString refused = view.refused > 0 ? QLatin1Char(' ') + QString::fromStdString(view.refusedText()) : QString();
        return tr("%1 of %2 alternatives stored; they wait in Approvals. You cancelled the rest after %3 request(s); nothing was sent again. "
                  "The song has not changed.").arg(view.candidates.size()).arg(view.count).arg(view.requests) + more + refused;
    }
    if (view.requests == 0) return tr("Cancelled: nothing was sent, and no candidate was stored.");
    return tr("Cancelled after %1 request(s): no candidate was stored. The request may be charged all the same. Nothing was sent again.")
               .arg(view.requests) + (view.refused > 0 ? QLatin1Char(' ') + QString::fromStdString(view.refusedText()) : QString());
}

void ContextActionDialog::startAsking() {
    askingWindow = this;
    asking_ = true;
    const bool createHadFocus = create_->hasFocus();
    offMeanwhile_.clear();
    for (QWidget* w : std::vector<QWidget*>{count_, seed_, editKind_, amount_, words_, density_, register_, contour_, route_, refresh_, create_, approvals_})
        if (w->isEnabled()) {
            offMeanwhile_.push_back(w);
            w->setEnabled(false);
        }
    if (createHadFocus) previewBox_->setFocus();  // not on Close, where the next press of Enter would go
    progress_->setRange(0, preview_->request.count);
    progress_->setValue(0);
    cancel_->setEnabled(true);
    since_.start();
    showElapsed();
    tick_->start();
    progressRow_->show();
    status_->setText(tr("Checking the connection. Nothing has been sent yet."));
}

void ContextActionDialog::stopAsking() {
    asking_ = false;
    stopRequest_ = {};
    waitNotice_->stop();
    waitMs_ = {};
    askingWindow = nullptr;
    tick_->stop();
    progressRow_->hide();
    for (QWidget* w : offMeanwhile_) w->setEnabled(true);
    offMeanwhile_.clear();
}

void ContextActionDialog::showElapsed() {
    const qint64 s = since_.elapsed() / 1000;
    elapsed_->setText(QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0')));
}

bool ContextActionDialog::paidRequestRuns() const { return asking_ && !stopped_ && !(provider_.mockNow ? provider_.mockNow() : provider_.mock); }

void ContextActionDialog::cancelRequest() {
    if (!asking_ || stopped_) return;
    stopped_ = true;
    cancel_->setEnabled(false);
    waitNotice_->stop();
    status_->setText(tr("Cancelling. An answer that still arrives is stored; nothing more is sent."));
    if (stopRequest_) stopRequest_();
}

// The words of MG-4399's question. Here every answer that arrives is stored at once, so there is nothing to ask about later.
bool ContextActionDialog::mayStopRequest() {
    QMessageBox box(QMessageBox::Warning, tr("The AI is still working"),
                    tr("A paid request to the AI is still running. If you stop it, it may be charged all the same, and its answer may not "
                       "arrive. You will be asked about every answer that has arrived."), QMessageBox::NoButton, this);
    box.setObjectName("sessionRequestRunsBox");
    auto* stop = box.addButton(tr("Stop the request and close"), QMessageBox::DestructiveRole);
    auto* keep = box.addButton(tr("Keep the window open"), QMessageBox::RejectRole);
    box.setDefaultButton(keep);
    box.setEscapeButton(keep);
    box.exec();
    return box.clickedButton() == stop;
}

void ContextActionDialog::reject() {
    if (!asking_) {
        if (mayLoseAnswer()) QDialog::reject();
        return;
    }
    if (closesWhenEnded_) return;  // it closes when the request has stopped
    if (paidRequestRuns() && !mayStopRequest()) return;
    closesWhenEnded_ = true;
    cancelRequest();
}

// MG-4400: the answers are in the song, but the song could not be written any more to list them, or to record the action's end.
void ContextActionDialog::showUnfinished() {
    candidatesStored_ = false;
    if (unfinished_->candidates.empty()) {  // MG-4448: only refused answers
        status_->setText(tr("The answer is stored under Refused AI answers in AI activity, but the end of the action isn't recorded yet: %1. "
                            "Open approvals records it when the song can be written. The song has not changed.")
                             .arg(QString::fromStdString(unfinished_->reason)));
        approvals_->setEnabled(true);
        return;
    }
    const QString said = unfinished_->listed
        ? tr("%1 of %2 answers are stored in the song and listed in Approvals, but the end of the action isn't recorded yet: %3. "
             "Open approvals records it when the song can be written.")
        : tr("%1 of %2 answers are stored in the song but are not listed in Approvals yet: %3. Press Open approvals to list them when "
             "the song can be written; opening the song again lists them too.");
    QString text = said.arg(unfinished_->candidates.size()).arg(unfinished_->asked).arg(QString::fromStdString(unfinished_->reason));
    if (!unfinished_->unstoredText.empty()) text += QLatin1Char(' ') + QString::fromStdString(unfinished_->unstoredText);
    text += tr(" Nothing was sent again. The song has not changed.");
    if (answerWaits()) text += waitingText(static_cast<int>(unfinished_->unstored.size()));
    status_->setText(text);
    approvals_->setEnabled(true);
}

QString ContextActionDialog::refusedText() const {  // MG-4400: beside an answer that isn't in the song
    const std::string text = unfinished_->refusedText();
    return text.empty() ? QString() : QLatin1Char(' ') + QString::fromStdString(text);
}

// MG-4998: what the action has cost at most, before anything about its answers.
QString ContextActionDialog::sentText(const QString& end) const {
    if (sent_ == 0) return {};
    return (sent_ == 1 ? tr("1 request was sent to the AI and may be charged") : tr("%1 requests were sent to the AI and may be charged").arg(sent_)) + end + QLatin1Char(' ');
}

QString ContextActionDialog::waitingText(int n) const {
    return n == 1 ? tr(" It is only in this window. Store the answer tries again; nothing is sent again.")
                  : tr(" They are only in this window. Store the answer tries again; nothing is sent again.");
}

void ContextActionDialog::showAnswers() {
    QStringList texts, notes;
    if (answerWaits())
        for (const auto& a : unfinished_->unstored) {
            if (!a.text.empty()) texts << QString::fromStdString(a.text);
            if (!a.refused || a.refused->notes) continue;
            const QString why = QString::fromStdString(orch::refusalText(a.refused->reasons));
            notes << (a.text.empty() ? tr("The reply has no text to show. Only the reason can be stored: %1.").arg(why)
                                     : tr("The reply could not be used: %1. The song stores only this reason; copy the text or save it to a file to keep it.").arg(why));
        }
    answerBox_->setPlainText(texts.join(QStringLiteral("\n\n")));
    for (QWidget* w : std::initializer_list<QWidget*>{answerBox_, copyAnswer_, saveAnswer_}) w->setVisible(!texts.isEmpty());
    answerNote_->setText(notes.join(QLatin1Char('\n')));
    answerNote_->setVisible(!notes.isEmpty());
    answerRow_->setVisible(answerWaits());
    if (!answerWaits()) return;
    create_->setEnabled(false);
    refresh_->setEnabled(false);
}

void ContextActionDialog::answersGone() {
    unfinished_.reset();
    answersKept_ = true;
    showAnswers();
    refresh_->setEnabled(true);
}

bool ContextActionDialog::storeAnswer() {
    if (asking_) return false;
    if (!answerWaits()) return true;
    const auto& waiting = unfinished_->unstored;
    const std::size_t before = waiting.size();
    const bool usable = std::any_of(waiting.begin(), waiting.end(), [](const UnstoredAnswer& a) { return !a.refused; });
    SessionService sessions(song_->store());
    ContextActionService svc(*song_, sessions);
    const Status st = svc.storeUnstored(*unfinished_);
    const QString id = QString::fromStdString(unfinished_->id);
    const std::size_t left = unfinished_->unstored.size();
    if (left > 0) {
        const QString why = QString::fromStdString(unfinished_->unstoredReason);
        status_->setText(left == 1 ? tr("Still not stored: %1. The answer stays in this window.").arg(why)
                                   : tr("Still not stored: %1. %2 answers stay in this window.").arg(why).arg(left));
        showAnswers();
        if (left < before) emit created(id);  // an open Approvals tab shows what is stored now
        return false;
    }
    if (!st.ok()) {  // stored, but not listed or its end not recorded: as after a request
        answersKept_ = true;
        showAnswers();
        refresh_->setEnabled(true);
        showUnfinished();
        if (unfinished_->listed) emit created(id);
        return true;
    }
    const bool toApprove = !unfinished_->candidates.empty();
    answersGone();
    if (!usable)
        status_->setText(tr("The answer is stored under Refused AI answers in AI activity. The song has not changed."));
    else
        status_->setText(before == 1 ? tr("The answer is stored; it waits in Approvals. The song has not changed.")
                                     : tr("%1 answers are stored; they wait in Approvals or under Refused AI answers. The song has not changed.").arg(before));
    if (toApprove) approvals_->setEnabled(true);
    candidatesStored_ = toApprove;
    emit created(id);
    return true;
}

// The question of the other AI windows (MG-4260, MG-4399), after one more try to store the answer.
bool ContextActionDialog::mayLoseAnswer(ws::WriteWait* wait) {
    ws::WorkspaceStore* const store = wait ? &song_->store() : nullptr;  // MG-5402: not shared while the question is open
    const auto stored = [&] {
        const ws::SharedWriteWait shared(store, wait);
        return storeAnswer();
    };
    if (!answerWaits() || stored()) return true;
    QMessageBox box(QMessageBox::Warning, tr("The AI's answer isn't saved"),
                    tr("An answer of %1 could not be stored in the song: %2. If you close now, it is lost.")
                        .arg(QString::fromStdString(contextActionLabel(base_.action, base_.target)), QString::fromStdString(unfinished_->unstoredReason)),
                    QMessageBox::NoButton, this);
    box.setObjectName("actionAnswerDropBox");
    box.setInformativeText(answerBox_->toPlainText().isEmpty() ? tr("Go back lets you store it when the song can be written.")
                                                              : tr("Go back lets you store it when the song can be written, or copy it."));
    auto* discard = box.addButton(tr("Discard the answer"), QMessageBox::DestructiveRole);
    auto* back = box.addButton(tr("Go back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);
    box.setEscapeButton(back);
    box.exec();
    if (box.clickedButton() != discard) return false;
    SessionService sessions(song_->store());
    ContextActionService svc(*song_, sessions);
    QString said = tr("You discarded the answer. Nothing was sent again. The song has not changed.") + refusedText();
    const ws::SharedWriteWait shared(store, wait);
    if (!svc.discardUnstored(*unfinished_).ok())  // it is recovered when the song is opened again
        said += tr(" The end of the action isn't recorded yet: %1.").arg(QString::fromStdString(unfinished_->reason));
    answersGone();
    status_->setText(said);
    return true;
}

// A copy for the person. The answer stays here: a file is not the song.
void ContextActionDialog::saveAnswerToFile() {
    const QString path = fileChooser_ ? fileChooser_()
                                      : QFileDialog::getSaveFileName(this, tr("Save the AI's answer"), QStringLiteral("ai-answer.txt"), tr("Text (*.txt)"));
    if (path.isEmpty()) return;
    const QByteArray text = answerBox_->toPlainText().toUtf8();
    QSaveFile f(path);
    if (f.open(QIODevice::WriteOnly) && f.write(text) == text.size() && f.commit())
        status_->setText(tr("A copy of the answer is in %1. The answer itself is still not stored in the song.").arg(path));
    else
        status_->setText(tr("The copy could not be written: %1. The answer stays in this window.").arg(f.errorString()));
}

bool ContextActionDialog::listUnfinished() {
    if (!unfinished_) return true;
    SessionService sessions(song_->store());
    ContextActionService svc(*song_, sessions);
    if (!svc.finish(*unfinished_).ok()) {
        showUnfinished();
        return false;
    }
    const std::string id = unfinished_->id;
    const QString waits = answerWaits() ? waitingText(static_cast<int>(unfinished_->unstored.size())) : QString();
    if (waits.isEmpty()) unfinished_.reset();  // MG-4448: otherwise it still holds the answer that waits
    if (const auto v = svc.load(id); v.ok()) {
        candidatesStored_ = v.value().state == ContextActionState::Stored;
        status_->setText((v.value().state == ContextActionState::Stored ? storedStatusText(v.value()) : QString::fromStdString(v.value().stateText())) + waits);
    }
    emit created(QString::fromStdString(id));
    return true;
}

void ContextActionDialog::openApprovals() {
    const bool nothingToList = answerWaits() && (unfinished_->recorded || unfinished_->candidates.empty());
    const bool all = nothingToList || listUnfinished();
    if (!all) announce(this, AlertLevel::Assertive, status_->text());  // MG-4866: answers that still can't be listed or recorded
    if (all || unfinished_->listed) emit approvalsRequested();
}

// MG-4036: before the first send of an imported song in this run, the person confirms they may send it (No by default).
// The Yes is recorded with the song's identity and covers later sends of the same song only.
bool ContextActionDialog::confirmRights(QString* why) {
    if (preview_->request.route != ContextRoute::Provider) return true;  // the offline engine sends nothing
    auto snap = song_->snapshotAt(preview_->base.str());
    if (!snap.ok()) {
        *why = QString::fromStdString(snap.error().message);
        return false;  // material that cannot be read is never sent
    }
    const Composition& score = snap.value().envelope.score;
    const auto material = ai::sendrights::materialOf(&score, edit::canonicalEventHash(score), song_->info().id.str());
    if (!material.imported() || ai::sendrights::rightsBook().covers(material)) return true;
    const std::string route = provider_.model.isEmpty() ? std::string("the AI") : provider_.model.toStdString();
    const std::string name = song_->info().title.empty() ? song_->info().id.str() : song_->info().title;
    const QString question = QString::fromStdString(ai::sendrights::questionText(material, route, name, ai::sendrights::YesCovers::ThisRun));
    bool yes = false;
    if (rightsRunner_) {
        yes = rightsRunner_(question);
    } else {
        QMessageBox box(QMessageBox::Question, tr("Imported song"), question, QMessageBox::Yes | QMessageBox::No, this);
        box.setAccessibleName(tr("Confirm you may send this imported song"));
        box.setDefaultButton(QMessageBox::No);
        box.setEscapeButton(QMessageBox::No);
        yes = box.exec() == QMessageBox::Yes;
    }
    if (!yes) {
        *why = tr("you did not confirm that you may send this imported song (%1)").arg(QString::fromUtf8(ai::sendrights::kDeclinedCode));
        return false;
    }
    const QString dir = rightsDir_.isEmpty() ? qt::studioAppDataFolder() : rightsDir_;
    const std::int64_t at = QDateTime::currentSecsSinceEpoch();
    if (auto s = ai::sendrights::appendSongRecord(std::filesystem::path(dir.toStdWString()), material, route, at, kWindowRecordWait); !s.ok()) {
        *why = QString::fromStdString(s.error().code + ": " + s.error().message);
        return false;
    }
    ai::sendrights::rightsBook().grant(material, route, at);
    return true;
}

bool ContextActionDialog::createCandidates() {
    if (asking_) return false;
    if (beforeRead_) beforeRead_();
    if (answerWaits()) return sayResult(false);  // MG-4448: the status says what waits; nothing new is asked for
    if (!preview_) return false;
    if (!listUnfinished()) return sayResult(false);  // MG-4400: nothing new is asked for before the paid answers are listed
    createWaits_ = false;
    notRecorded_.clear();
    stopped_ = false;
    candidatesStored_ = false;
    asked_ = 0;
    sent_ = 0;
    if (preview_->request.route != ContextRoute::Provider) return sayResult(storeCandidates(provider_.seam));
    if (askingWindow) {
        status_->setText(tr("Not created: another AI action is asking the model. Wait until it has ended, or cancel it there. Nothing was sent."));
        return sayResult(false);
    }
    // Ruling 621: before the action is recorded the window compares with what the connection was told; a change only the stored
    // settings know of is refused by the connection after the action is recorded (ctx.model_changed), and shown below.
    if (takeOverNewModel(false)) return sayResult(false);
    if (QString why; !confirmRights(&why)) {
        status_->setText(tr("Not created: %1. Nothing was sent.").arg(why));
        return sayResult(false);
    }
    // MG-5429: asked before the action is recorded, so a crash while the question is open leaves nothing that may have been sent. Why no
    // account can be used at all is told by the connection.
    if (QString why; provider_.account && provider_.account->canPay() && !provider_.account->agreed(&why)) {
        status_->setText(tr("Not created: %1. Nothing was sent.").arg(why));
        return sayResult(false);
    }
    if (takeOverNewModel(false)) return sayResult(false);  // the questions took time
    nameStandIn();
    showProviderName();
    // MG-4443: the model is asked. Before each request the window shows which one it is, unless the person has cancelled.
    startAsking();
    const bool stored = storeCandidates([this](const ContextProviderCall& call) {
        ContextProviderCall shown = call;
        shown.waitSource = [this](std::function<std::int64_t()> ms) { waitMs_ = std::move(ms); };
        shown.onRequest = [this](int number, int of, std::function<void()> stop) {
            if (stopped_) return false;
            ++asked_;
            stopRequest_ = std::move(stop);
            progress_->setRange(0, of);
            progress_->setValue(number - 1);
            status_->setText(of == 1 ? tr("Asking the model. The answer is stored as soon as it arrives.")
                                     : tr("Asking the model for alternative %1 of %2. Each answer is stored as soon as it arrives.").arg(number).arg(of));
            if (waitMs_) waitNotice_->follow(waitMs_);
            return true;
        };
        shown.stillAllowed = [this, asked = call.stillAllowed] {  // MG-4740: with the edits made while this window is open
            if (beforeRead_) beforeRead_();
            return asked ? asked() : okStatus();
        };
        auto reply = provider_.seam(shown);
        // MG-4998: a request that a limit or a lock stopped before it left isn't in the reply's count. An error names none: then all count.
        sent_ = reply.ok() ? reply.value().requests : asked_;
        return reply;
    });
    (void)sayResult(stored);
    emit requestEnded(answersKept_);
    if (closesWhenEnded_ && answersKept_) QDialog::reject();
    else if (asked_ == 0 && takeOverNewModel()) {  // MG-4844: the connection refused, because only it knew of the change
        if (!notRecorded_.isEmpty()) status_->setText(status_->text() + QLatin1Char(' ') + notRecorded_);  // a fault of the storage is not hidden
        (void)sayResult(false);
    }
    closesWhenEnded_ = false;
    return stored;
}

// MG-4866: said once, when the action has ended. That all candidates wait is said by the studio (`created`); everything else here.
bool ContextActionDialog::sayResult(bool stored) {
    if (!candidatesStored_) announce(this, stopped_ && answersKept_ && !unfinished_ ? AlertLevel::Polite : AlertLevel::Assertive, status_->text());
    return stored;
}

// Ruling 620 named the AI from the settings. The press has built the connection, so the record says whether a stand-in answers: a stand-in
// never counts as a real model. The song must be as it was shown; else create() says what changed.
void ContextActionDialog::nameStandIn() {
    if (!provider_.mockNow || provider_.mockNow() == preview_->request.mock) return;
    ContextActionRequest req = preview_->request;
    req.mock = !req.mock;
    SessionService sessions(song_->store());
    auto p = ContextActionService(*song_, sessions).preview(branch_.toStdString(), req, true);
    if (p.ok() && p.value().base == preview_->base && p.value().payloadHash == preview_->payloadHash) preview_ = std::move(p).take();
}

// MG-4844: the person agreed to the model that this window names. When another one is connected now, nothing is sent: the window
// shows it, and the next press of Create asks it.
bool ContextActionDialog::takeOverNewModel(bool rebind) {
    const QString before = provider_.model;
    if (!adoptProviderNow(rebind)) return false;
    const bool ready = refreshPreview();
    if (!provider_.seam) {
        status_->setText(tr("Nothing was sent.") + QLatin1Char(' ') + noProviderStatus() + QLatin1Char(' ') +
                         tr("Or connect an AI and press Preview again."));
        return true;
    }
    if (ready && create_->isEnabled()) {  // the second press of a double click must not ask a model whose name nobody has read yet
        if (create_->hasFocus()) previewBox_->setFocus();
        create_->setEnabled(false);
        createWaits_ = true;
        QTimer::singleShot(kReadFirstMs, this, [this] {
            if (createWaits_) create_->setEnabled(true);
            createWaits_ = false;
        });
    }
    const QString change = before == provider_.model
        ? tr("Nothing was sent: the connection to %1 has changed since this window was opened.").arg(before)
        : tr("Nothing was sent: the AI has changed since this window was opened. It was %1; now it is %2.").arg(before, provider_.model);
    status_->setText(change + QLatin1Char(' ') + (createWaits_ ? tr("Press Create candidate again to ask %1.").arg(provider_.model)
                                                                                : status_->text()));
    return true;
}

bool ContextActionDialog::adoptProviderNow(bool rebind) {
    if (!providerNow_) return false;
    ContextProviderInfo now = providerNow_(rebind);
    const bool same = static_cast<bool>(now.seam) == static_cast<bool>(provider_.seam) && now.profile == provider_.profile && now.model == provider_.model;
    if (same && provider_.seam) {  // MG-5429: the account that this window has named stays the one compared with
        now.seam = provider_.seam;
        now.account = provider_.account;
    }
    provider_ = std::move(now);
    showProviderName();
    return !same;
}

void ContextActionDialog::showProviderName() {
    route_->setItemText(route_->findData(int(ContextRoute::Provider)), providerLabel());
    emit providerShown();
}

bool ContextActionDialog::storeCandidates(const ContextProviderSeam& seam) {
    SessionService sessions(song_->store());
    ContextActionService svc(*song_, sessions);
    auto v = [&] {
        const auto ended = qScopeGuard([this] {
            if (asking_) stopAsking();
        });
        ContextActionPreview p = *preview_;  // a copy: the window handles events meanwhile
        p.request.person = ws::Actor::user();  // MG-4378: the person pressed the button, so the answers are proposals of this action
        return svc.create(branch_.toStdString(), p.request, p.digest, TaskActor::user(), seam, &unfinished_);
    }();
    // An answer that arrived and is nowhere in the song: the window stays open and says so (MG-4443).
    answersKept_ = !answerWaits() && (v.ok() || unfinished_ || asked_ == 0);
    showAnswers();  // MG-4448
    if (!v.ok() && answerWaits() && unfinished_->candidates.empty()) {  // no usable answer is in the song
        const int n = static_cast<int>(unfinished_->unstored.size());
        const QString why = QString::fromStdString(unfinished_->unstoredReason);
        status_->setText(sentText(tr(".")) + (n == 1 ? tr("The AI's answer arrived but is not stored in the song: %1.").arg(why)
                                 : tr("%1 answers of the AI arrived but are not stored in the song: %2.").arg(n).arg(why)) + waitingText(n) + refusedText());
        return false;
    }
    if (!v.ok() && unfinished_) {  // MG-4400: stored, so never "Not created", and not to be asked and paid for again
        create_->setEnabled(false);
        showUnfinished();
        if (unfinished_->listed) emit created(QString::fromStdString(unfinished_->id));  // an open Approvals tab shows them now
        return true;
    }
    if (!v.ok()) {
        const QString why = QString::fromStdString(v.error().message);
        notRecorded_ = sent_ == 0 ? tr("Not created: %1").arg(why)
                                  : sentText(tr("; nothing is sent again by itself.")) + tr("The action's result could not be stored: %1").arg(why);
        status_->setText(notRecorded_);
        if (v.error().code == "ctx.stale" || v.error().code == "ctx.locked") (void)refreshPreview();  // MG-4740: nothing to send any more
        return false;
    }
    create_->setEnabled(false);
    const auto& view = v.value();
    if (view.state == ContextActionState::Stored) {
        status_->setText((stopped_ && !view.failure.empty() ? cancelledText(view) : storedStatusText(view)) +
                         (answerWaits() ? waitingText(view.unstored) : QString()));
        approvals_->setEnabled(true);
    } else {
        status_->setText(stopped_ ? cancelledText(view) : QString::fromStdString(view.stateText()));
    }
    candidatesStored_ = view.state == ContextActionState::Stored && view.failure.empty() && view.refused == 0 && answersKept_;
    emit created(QString::fromStdString(view.id));
    return view.state == ContextActionState::Stored;
}

QString ContextActionDialog::previewText() const { return previewBox_->toPlainText(); }
QString ContextActionDialog::statusText() const { return status_->text(); }

QString ContextActionDialog::providerLabel() const {
    if (!provider_.seam) return noProviderLabel();
    const QString account = provider_.account ? provider_.account->text() : QString();  // read anew: it follows a Yes to another account
    if (!provider_.goesTo.isEmpty()) return provider_.goesTo + (account.isEmpty() ? account : QLatin1Char('.') + account) + (provider_.mock ? tr(" (mock)") : QString());
    return tr("Connected model: %1%2").arg(provider_.model.isEmpty() ? provider_.profile : provider_.model, provider_.mock ? tr(" (mock)") : QString());
}

QString ContextActionDialog::noProviderLabel() const {
    if (provider_.unavailable.isEmpty()) return tr("Connected model (none available)");
    return tr("Connected model (none: %1)").arg(provider_.unavailable);
}

QString ContextActionDialog::noProviderStatus() const {
    if (provider_.unavailable.isEmpty())
        return tr("No provider is available. Choose the offline engine to do this without a model.");
    return tr("No model can be used: %1. Choose the offline engine to do this without a model.").arg(provider_.unavailable);
}

}  // namespace mg::gui
