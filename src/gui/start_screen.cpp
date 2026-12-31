// MG-586 start screen dialog. See start_screen.h.
#include "start_screen.h"

#include <QCheckBox>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QVBoxLayout>

#include "accessible_alerts.h"
#include "ai_connection_flow.h"
#include "mainwindow.h"
#include "midigenesis/shell/guided_tour.h"
#include "midigenesis/shell/start_screen.h"
#include "online_offer_store.h"
#include "studio_shell.h"

#include "mac_enter_activates.h"  // MAC-RUN-011

namespace mg::gui {

namespace {
QString qs(std::string_view v) { return QString::fromUtf8(v.data(), int(v.size())); }
QString qs(const std::string& v) { return QString::fromStdString(v); }
// Button text with the item's mnemonic marked (the first matching letter).
QString withMnemonic(const shell::StartItem& it) {
    QString t = qs(it.label);
    const int i = t.indexOf(QChar::fromLatin1(it.mnemonic), 0, Qt::CaseInsensitive);
    if (i >= 0) t.insert(i, QLatin1Char('&'));
    return t;
}
constexpr int kLocationRole = Qt::UserRole + 1;
constexpr int kExistsRole = Qt::UserRole + 2;

// Enter in the recent list opens the selected song.
class EnterOpens : public QObject {
public:
    explicit EnterOpens(StartScreenDialog* d) : QObject(d), d_(d) {}
    bool eventFilter(QObject* o, QEvent* e) override {
        if (e->type() == QEvent::KeyPress) {
            const int k = static_cast<QKeyEvent*>(e)->key();
            if (k == Qt::Key_Return || k == Qt::Key_Enter) {
                (void)d_->openSelectedRecent();
                return true;
            }
        }
        return QObject::eventFilter(o, e);
    }

private:
    StartScreenDialog* d_;
};
}  // namespace

StartScreenDialog::StartScreenDialog(MainWindow* window, StudioShell* shell) : QDialog(window), w_(window), shell_(shell) {
    setObjectName(QStringLiteral("startScreen"));
    setWindowTitle(tr("Start"));
    setAccessibleName(tr("Start screen"));
    setAccessibleDescription(tr("Choose how to begin: compose with AI (recommended), compose offline or open a recent song."));
    setWindowModality(Qt::WindowModal);

    const auto items = shell::startItems();
    auto* lay = new QVBoxLayout(this);
    auto* title = new QLabel(tr("How do you want to start?"), this);
    QFont f = title->font();
    f.setPointSizeF(f.pointSizeF() * 1.3);
    f.setBold(true);
    title->setFont(f);
    lay->addWidget(title);

    auto makeChoice = [&](const shell::StartItem& it) {
        auto* b = new QPushButton(withMnemonic(it), this);
        b->setAccessibleName(qs(it.label));
        b->setAccessibleDescription(qs(it.description));
        b->setToolTip(qs(it.description));
        b->setAutoDefault(true);
        b->setMinimumHeight(b->sizeHint().height() * 3 / 2);
        auto* hint = new QLabel(qs(it.description), this);
        hint->setWordWrap(true);
        hint->setBuddy(b);
        lay->addWidget(b);
        lay->addWidget(hint);
        return b;
    };
    ai_ = makeChoice(items[0]);
    ai_->setObjectName(QStringLiteral("startComposeAi"));  // literal names for the UX inventory (MG-309)
    ai_->setDefault(true);
    QFont bf = ai_->font();
    bf.setBold(true);  // emphasis in addition to the "(recommended)" words, never colour alone
    ai_->setFont(bf);
    offline_ = makeChoice(items[1]);
    offline_->setObjectName(QStringLiteral("startComposeOffline"));

    state_ = new QLabel(this);
    state_->setObjectName(QStringLiteral("startConnectionState"));
    // MG-529 label policy: a text label speaks its live text; the caption is its description.
    state_->setAccessibleDescription(tr("Connection state: whether an AI provider is connected. Nothing is contacted before you accept."));
    state_->setWordWrap(true);
    lay->addWidget(state_);

    announcement_ = new QLabel(this);
    announcement_->setObjectName(QStringLiteral("startAnnouncement"));
    announcement_->setAccessibleDescription(tr("Announcement: why the studio continues offline and how to use AI again."));
    announcement_->setWordWrap(true);
    announcement_->setVisible(false);
    lay->addWidget(announcement_);

    auto* recentTitle = new QLabel(withMnemonic(items[2]), this);
    lay->addWidget(recentTitle);
    recent_ = new QListWidget(this);
    recent_->setObjectName(QStringLiteral("startRecentList"));
    recent_->setAccessibleName(tr("Recent songs"));
    recent_->setAccessibleDescription(qs(items[2].description));
    recent_->setMaximumHeight(recent_->sizeHintForRow(0) > 0 ? recent_->sizeHintForRow(0) * 9 : 160);
    recentTitle->setBuddy(recent_);
    recent_->installEventFilter(new EnterOpens(this));
    lay->addWidget(recent_);

    auto* row = new QHBoxLayout;
    open_ = new QPushButton(tr("Open"), this);
    open_->setObjectName(QStringLiteral("startOpenRecent"));
    open_->setAccessibleName(tr("Open the selected recent song"));
    open_->setAccessibleDescription(tr("Opens the song selected in the recent list."));
    open_->setAutoDefault(false);
    row->addWidget(open_);
    row->addStretch(1);
    dontShow_ = new QCheckBox(tr("&Don't show this again"), this);
    dontShow_->setObjectName(QStringLiteral("startDontShow"));
    dontShow_->setAccessibleName(tr("Don't show this again"));
    dontShow_->setAccessibleDescription(tr("Starts the studio without this screen. File > Start screen... shows it again."));
    row->addWidget(dontShow_);
    close_ = new QPushButton(tr("Close"), this);
    close_->setObjectName(QStringLiteral("startClose"));
    close_->setAccessibleName(tr("Close the start screen"));
    close_->setAccessibleDescription(tr("Closes this screen without choosing anything."));
    close_->setAutoDefault(false);
    row->addWidget(close_);
    lay->addLayout(row);

    // MG-603: the guided tour is offered once, as a secondary choice, while the person has never answered it.
    tour_ = new QPushButton(tr("Start a short &tour"), this);
    tour_->setObjectName(QStringLiteral("startTour"));
    tour_->setAccessibleName(tr("Start a short tour"));
    tour_->setAccessibleDescription(tr("Seven short steps: the start screen, AI composing, editing, the Panels tab and Review. "
                                       "Offered once; Help > Guided tour... shows it any time."));
    tour_->setAutoDefault(false);
    tour_->setFlat(true);
    {
        auto st = shell_->userSettings();
        const auto state = st ? shell::parseTourState(st->value(qs(shell::kTourStateKey)).toString().toStdString()) : shell::TourState::Declined;
        tourOffered_ = shell::shouldOfferTour(state, false);
    }
    tour_->setVisible(tourOffered_);
    lay->addWidget(tour_, 0, Qt::AlignLeft);

    setTabOrder(ai_, offline_);
    setTabOrder(offline_, recent_);
    setTabOrder(recent_, open_);
    setTabOrder(open_, dontShow_);
    setTabOrder(dontShow_, close_);
    setTabOrder(close_, tour_);

    connect(ai_, &QPushButton::clicked, this, &StartScreenDialog::composeWithAi);
    connect(offline_, &QPushButton::clicked, this, &StartScreenDialog::composeOffline);
    connect(open_, &QPushButton::clicked, this, [this] { (void)openSelectedRecent(); });
    connect(close_, &QPushButton::clicked, this, &QDialog::reject);
    connect(tour_, &QPushButton::clicked, this, &StartScreenDialog::takeTour);
    connect(recent_, &QListWidget::currentRowChanged, this, [this] { refresh(); });
#ifdef Q_OS_MACOS
    enterActivates(recent_);  // MAC-RUN-011
#endif
    connect(recent_, &QListWidget::itemActivated, this, [this] { (void)openSelectedRecent(); });

    if (auto s = shell_->userSettings())
        dontShow_->setChecked(shell::parseDontShow(s->value(qs(shell::kStartDontShowKey)).toString().toStdString()));

    // Recent songs, newest first; a missing one is labelled and cannot be opened.
    const QStringList locations = shell_->recentSongs();
    if (locations.isEmpty()) {
        auto* it = new QListWidgetItem(tr("No recent songs yet"), recent_);
        it->setFlags(Qt::ItemIsEnabled);
        it->setData(kExistsRole, false);
    } else {
        for (const QString& loc : locations) {
            const bool exists = QFileInfo::exists(loc);
            const QString name = QString::fromStdString(shell::recentName(loc.toStdString()));
            auto* it = new QListWidgetItem(exists ? name : tr("%1 (missing)").arg(name), recent_);
            it->setData(kLocationRole, loc);
            it->setData(kExistsRole, exists);
            it->setToolTip(QDir::toNativeSeparators(loc));
            it->setData(Qt::AccessibleDescriptionRole, exists ? QDir::toNativeSeparators(loc) : tr("This song can no longer be found."));
        }
        recent_->setCurrentRow(0);
    }
    refresh();
    ai_->setFocus(Qt::OtherFocusReason);
}

void StartScreenDialog::refresh() {
    const auto& p = shell_->onlineOffer();
    const auto& a = p.announcements();
    const std::string provider = p.target() ? p.target()->name : std::string(lastProvider_.toStdString());
    state_->setText(qs(shell::connectionStateText(p.mode(), provider, lastMock_, a.empty() ? std::string() : a.back().message)));
    const QListWidgetItem* it = recent_->currentItem();
    open_->setEnabled(it && it->data(kExistsRole).toBool() && !flowRunning_);
    ai_->setEnabled(!flowRunning_);
}

void StartScreenDialog::composeWithAi() {
    if (flowRunning_) return;
    AiConnectionFlow* flow = shell_->connectionFlow();
    if (!flow) return;
    flowRunning_ = true;
    announcement_->setVisible(false);
    refresh();
    QPointer<StartScreenDialog> self(this);
    flow->start(this, shell_->onlineOffer(), [self](const ConnectionOutcome& o) {
        if (self) self->onOutcome(o);
    });
}

void StartScreenDialog::onOutcome(const ConnectionOutcome& o) {
    flowRunning_ = false;
    auto& p = shell_->onlineOffer();
    switch (o.kind) {
        case ConnectionOutcome::Kind::Cancelled:
            // MG-828: the flow restored the session as it was before; "Compose offline" chosen inside the flow goes
            // through the same announced offline path as the button here.
            if (o.offlineChosen) {
                composeOffline();
                return;
            }
            refresh();
            ai_->setFocus(Qt::OtherFocusReason);
            return;
        case ConnectionOutcome::Kind::Failed: {
            const auto a = p.fallback(o.reason);
            const auto& all = p.announcements();
            const QString text = a ? qs(a->message + " " + a->retryHint)
                                   : (all.empty() ? tr("AI could not be used; the studio continues offline.") : qs(all.back().message + " " + all.back().retryHint));
            showAnnouncement(text, AlertLevel::Assertive);  // MG-2587: a failed connection is an error
            refresh();
            offline_->setFocus(Qt::OtherFocusReason);
            return;
        }
        case ConnectionOutcome::Kind::Connected:
            break;
    }
    // Connected: the flow accepted its provider before contacting it; accept here too when it did not (contact rules
    // still apply to every later request through the policy and the provider pipeline).
    if (!p.target() || !mg::ai::sameTarget(*p.target(), o.target)) (void)p.accept(o.target);
    if (!p.connected().ok()) {
        const auto a = p.fallback(mg::ai::FallbackReason::ConnectionFailed);
        if (a) showAnnouncement(qs(a->message + " " + a->retryHint), AlertLevel::Assertive);  // MG-2587
        refresh();
        offline_->setFocus(Qt::OtherFocusReason);
        return;
    }
    lastProvider_ = QString::fromStdString(o.target.name);
    lastMock_ = o.isMock;
    if (auto s = shell_->userSettings()) saveOfferChoice(*s, mg::ai::OfferChoice::Ai);
    const QString state = qs(shell::connectionStateText(p.mode(), o.target.name, o.isMock, {}));
    w_->statusBar()->showMessage(state);
    // Round 4 integration: connected -> the AI composer (MG-592 composeWithAi), then the composing state.
    accept();
    (void)shell_->composeWithAi();
    shell_->enterComposing();
    emit composingReached();
}

void StartScreenDialog::composeOffline() {
    auto& p = shell_->onlineOffer();
    const auto a = p.chooseOffline();
    if (auto s = shell_->userSettings()) saveOfferChoice(*s, mg::ai::OfferChoice::Offline);
    const auto& all = p.announcements();
    // Always announced (MG-585): the new announcement, or the one that already made the studio offline.
    const QString text = a ? qs(a->message) : (all.empty() ? tr("Composing offline.") : qs(all.back().message));
    w_->statusBar()->showMessage(text);
    // MG-2587: heard too. The alert centre stays quiet on a repeated text; choosing offline again is a new event.
    AlertCenter* alerts = w_->alertCenter();
    if (!alerts || !alerts->post(AlertKind::Provider, AlertLevel::Polite, text)) announce(w_, AlertLevel::Polite, text);
    reachComposing();
}

bool StartScreenDialog::openSelectedRecent() {
    const QListWidgetItem* it = recent_->currentItem();
    if (!it || !it->data(kExistsRole).toBool()) {
        showAnnouncement(tr("Select a recent song that still exists to open it."));
        return false;
    }
    const QString loc = it->data(kLocationRole).toString();
    Status st = okStatus();
    if (QFileInfo(loc).isDir())
        st = w_->openSongWorkspace(loc, QString::fromStdString(shell::recentName(loc.toStdString())));  // MG-4049: the shared way
    else
        st = w_->openProject(loc);
    if (!st.ok()) {
        const QString why = QString::fromStdString(st.error().message);
        showAnnouncement(st.error().code == "doc.open.cancelled" ? why : tr("The song could not be opened: %1").arg(why));  // MG-4349
        return false;
    }
    accept();
    shell_->enterComposing();
    emit composingReached();
    return true;
}

void StartScreenDialog::showAnnouncement(const QString& text, AlertLevel level) {
    announcement_->setText(text);
    announcement_->setVisible(true);
    announce(announcement_, level, text);  // MG-2587: assistive technology hears it; focus stays where it is
}

void StartScreenDialog::reachComposing() {
    accept();
    shell_->enterComposing();
    emit composingReached();
}

void StartScreenDialog::takeTour() {
    // MG-603: closes the start screen without recording any start-screen choice and opens the tour at step 1.
    tookTour_ = true;
    reject();
    (void)shell_->openGuidedTour();
}

void StartScreenDialog::done(int result) {
    // MG-603: a start screen that offered the tour and closed any other way records "declined" (offered once).
    if (tourOffered_ && !tookTour_) {
        if (auto s = shell_->userSettings()) {
            const auto state = shell::parseTourState(s->value(qs(shell::kTourStateKey)).toString().toStdString());
            const auto after = shell::stateAfterStartScreen(state, false);
            if (after != state) s->setValue(qs(shell::kTourStateKey), qs(shell::tourStateText(after)));
        }
        tourOffered_ = false;
    }
    // Only a changed check box is written: closing records nothing else.
    if (auto s = shell_->userSettings()) {
        const bool stored = shell::parseDontShow(s->value(qs(shell::kStartDontShowKey)).toString().toStdString());
        if (stored != dontShow_->isChecked()) s->setValue(qs(shell::kStartDontShowKey), qs(shell::dontShowText(dontShow_->isChecked())));
    }
    QDialog::done(result);
}

}  // namespace mg::gui
