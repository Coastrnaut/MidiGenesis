#include "develop_idea_panel.h"

#include <QAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QStatusBar>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/shell/develop_idea.h"
#include "midigenesis/workspace/stale_edit.h"

namespace mg::gui {

namespace {
QPushButton* panelButton(QWidget* parent, const QString& text) {
    auto* b = new QPushButton(text, parent);
    b->setAccessibleName(text);
    b->setFocusPolicy(Qt::StrongFocus);
    return b;
}
}  // namespace

DevelopIdeaPanel::DevelopIdeaPanel(MainWindow* window, QWidget* parent) : QWidget(parent), w_(window) {
    setObjectName(QStringLiteral("developIdeaPanel"));
    setAccessibleName(tr("Develop an idea"));
    auto* lay = new QVBoxLayout(this);
    auto* title = new QLabel(tr("<b>Develop an idea</b>: import your MIDI file, lock the hook, add bass and drums around it."), this);
    title->setWordWrap(true);
    lay->addWidget(title);
    import_ = panelButton(this, tr("Import MIDI idea..."));
    import_->setObjectName(QStringLiteral("developImport"));
    tracks_ = new QListWidget(this);
    tracks_->setObjectName(QStringLiteral("developTracks"));
    tracks_->setAccessibleName(tr("Tracks of the idea"));
    tracks_->setAccessibleDescription(tr("The tracks of the imported idea; select the one that holds the hook"));
    tracks_->setMaximumHeight(90);
    lock_ = panelButton(this, tr("Lock hook"));
    lock_->setObjectName(QStringLiteral("developLockHook"));
    accompany_ = panelButton(this, tr("Add bass and drums"));
    accompany_->setObjectName(QStringLiteral("developAccompany"));
    scope_ = new QLabel(this);
    scope_->setObjectName(QStringLiteral("developScope"));
    scope_->setWordWrap(true);
    scope_->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);  // FR-010: Tab reaches it
    scope_->setFocusPolicy(Qt::StrongFocus);
    accept_ = panelButton(this, tr("Accept"));
    accept_->setObjectName(QStringLiteral("developAccept"));
    reject_ = panelButton(this, tr("Reject"));
    reject_->setObjectName(QStringLiteral("developReject"));
    undo_ = panelButton(this, tr("Undo"));
    undo_->setObjectName(QStringLiteral("developUndo"));
    repropose_ = panelButton(this, tr("Make a new proposal"));
    repropose_->setObjectName(QStringLiteral("developRepropose"));
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("developStatus"));
    status_->setWordWrap(true);
    status_->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);  // FR-010: Tab reaches it
    status_->setFocusPolicy(Qt::StrongFocus);
    auto* row1 = new QHBoxLayout;
    row1->addWidget(import_);
    row1->addWidget(lock_);
    row1->addWidget(accompany_);
    row1->addStretch(1);
    auto* row2 = new QHBoxLayout;
    for (auto* b : {accept_, reject_, undo_, repropose_}) row2->addWidget(b);
    row2->addStretch(1);
    lay->addLayout(row1);
    lay->addWidget(tracks_);
    lay->addWidget(scope_);
    lay->addLayout(row2);
    lay->addWidget(status_);
    connect(import_, &QPushButton::clicked, this, [this] { (void)importIdea(); });
    connect(lock_, &QPushButton::clicked, this, [this] { (void)lockHook(); });
    connect(accompany_, &QPushButton::clicked, this, [this] { (void)accompany(); });
    connect(accept_, &QPushButton::clicked, this, [this] { (void)acceptProposal(); });
    connect(reject_, &QPushButton::clicked, this, [this] { (void)rejectProposal(); });
    connect(undo_, &QPushButton::clicked, this, [this] { undoAccepted(); });
    connect(repropose_, &QPushButton::clicked, this, [this] { (void)repropose(); });
    connect(w_->document(), &StudioDocument::changed, this, [this] { refresh(); });
    refresh();
    exposeLabelTextTree(this);
}

QString DevelopIdeaPanel::proposalState() const {
    if (!current_) return QStringLiteral("none");
    if (outOfDate_) return QStringLiteral("out_of_date");
    const auto st = set_.state(*current_);
    return st ? QString::fromLatin1(edit::proposalStateName(*st)) : QStringLiteral("none");
}

const edit::ScopedProposal* DevelopIdeaPanel::proposal() const { return current_ ? set_.get(*current_) : nullptr; }

bool DevelopIdeaPanel::importIdea() {
    const Status st = w_->importMidiFileCommand();
    if (st) {
        current_.reset();
        outOfDate_ = false;
        acceptedToken_.clear();
        scope_->clear();
    }
    status_->setText(w_->statusBar()->currentMessage());
    refresh();
    return st.ok();
}

bool DevelopIdeaPanel::lockHook() {
    const int row = tracks_->currentRow() >= 0 ? tracks_->currentRow() : 0;
    const Composition& c = w_->document()->comp();
    if (row >= static_cast<int>(c.tracks.size())) {
        status_->setText(tr("Not locked: the song has no track yet; import an idea first."));
        return false;
    }
    const StableId id = c.tracks[static_cast<std::size_t>(row)].id;
    const QString name = QString::fromStdString(c.tracks[static_cast<std::size_t>(row)].name);
    QString err;
    const bool ok = w_->document()->apply(tr("Lock track"), [id](Composition& s) -> Status {
        for (auto& t : s.tracks)
            if (t.id == id) {
                t.locked = true;
                return okStatus();
            }
        return Status::fail("edit.track", "track not found");
    }, &err);
    status_->setText(ok ? tr("%1 is locked: its notes stay exactly as they are.").arg(name) : tr("Not locked: %1").arg(err));
    tracks_->setCurrentRow(row);
    refresh();
    return ok;
}

bool DevelopIdeaPanel::accompany() {
    StudioDocument* doc = w_->document();
    const QString token = doc->revisionToken();
    Composition base = doc->comp();
    const auto hook = shell::hookBars(base);
    if (!hook) {
        status_->setText(tr("No proposal: %1. Import an idea first.").arg(QString::fromStdString(hook.error().message)));
        return false;
    }
    const auto added = shell::ensureAccompanimentTracks(base);
    if (added.empty()) {
        status_->setText(tr("No proposal: the song already has bass and drums tracks."));
        return false;
    }
    edit::RegenSpec spec;
    spec.tracks = added;
    spec.startBar = hook.value().startBar;
    spec.endBar = hook.value().endBar;
    spec.seed = seed_++;
    auto p = edit::proposeRegeneration(base, token.toStdString(), spec);
    if (!p) {
        status_->setText(tr("No proposal: %1").arg(QString::fromStdString(p.error().message)));
        return false;
    }
    if (current_ && set_.state(*current_) == edit::ProposalState::Pending) (void)set_.reject(*current_);
    current_ = set_.add(std::move(p.value()), spec.seed);
    outOfDate_ = false;
    acceptedToken_.clear();
    QStringList lines;
    for (const auto& l : shell::scopeDisplay(*set_.get(*current_), base)) lines << QString::fromStdString(l);
    scope_->setText(lines.join('\n'));
    status_->setText(tr("Proposal ready; nothing is changed until you accept it."));
    refresh();
    return true;
}

void DevelopIdeaPanel::refuseOutOfDate(const edit::ScopedProposal& p) {
    StudioDocument* doc = w_->document();
    outOfDate_ = true;
    if (doc->revisionToken().toStdString() == p.baseToken) (void)doc->followCommittedHead();  // another window made the change
    std::string text = shell::staleMessage(p.baseToken, doc->revisionToken().toStdString()).value_or(std::string());
    if (const auto harmony = ws::harmonyWarning(p.base, doc->comp(), p.scope.begin, p.scope.end); !harmony.empty()) text += " " + harmony;
    status_->setText(QString::fromStdString(text));
}

bool DevelopIdeaPanel::acceptProposal() {
    const edit::ScopedProposal* p = proposal();
    if (!p || proposalState() != QStringLiteral("pending")) return false;
    StudioDocument* doc = w_->document();
    if (doc->revisionToken().toStdString() != p->baseToken) {
        refuseOutOfDate(*p);
        refresh();
        return false;
    }
    QString err;
    if (!doc->approve(p->result, QString::fromStdString(p->baseToken), tr("Add bass and drums"), &err)) {
        if (doc->lastErrorCode() == QStringLiteral("ws.service.stale")) {
            refuseOutOfDate(*p);
        } else {
            status_->setText(tr("Not accepted: %1. Nothing was changed.").arg(err));
        }
        refresh();
        return false;
    }
    (void)set_.markAccepted(*current_);
    acceptedToken_ = doc->revisionToken();
    status_->setText(tr("Accepted. %1").arg(QString::fromStdString(shell::undoScopeText(*p, p->base))));
    refresh();
    return true;
}

bool DevelopIdeaPanel::rejectProposal() {
    if (!current_ || proposalState() != QStringLiteral("pending")) return false;
    (void)set_.reject(*current_);
    status_->setText(tr("Rejected; the song is unchanged."));
    refresh();
    return true;
}

void DevelopIdeaPanel::undoAccepted() {
    if (acceptedToken_.isEmpty() || w_->document()->revisionToken() != acceptedToken_) return;
    if (auto* a = w_->findChild<QAction*>(QStringLiteral("actionUndo"))) a->trigger();
    acceptedToken_.clear();
    status_->setText(tr("Undone: bass and drums were taken back; the song is as it was before the proposal."));
    refresh();
}

bool DevelopIdeaPanel::repropose() {
    if (!outOfDate_) return false;
    return accompany();
}

void DevelopIdeaPanel::refreshTracks() {
    const Composition& c = w_->document()->comp();
    const int row = tracks_->currentRow();
    tracks_->clear();
    for (const auto& t : c.tracks)
        tracks_->addItem(tr("%1 (%2 notes%3)").arg(QString::fromStdString(t.name)).arg(t.notes.size()).arg(t.locked ? tr(", locked") : QString()));
    if (tracks_->count()) tracks_->setCurrentRow(row >= 0 && row < tracks_->count() ? row : 0);
}

void DevelopIdeaPanel::refresh() {
    refreshTracks();
    const QString st = proposalState();
    const bool pending = st == QStringLiteral("pending");
    lock_->setEnabled(tracks_->count() > 0);
    accompany_->setEnabled(tracks_->count() > 0 && !pending);
    accept_->setVisible(pending);
    reject_->setVisible(pending);
    repropose_->setVisible(st == QStringLiteral("out_of_date"));
    // MG-1076: the panel's primary next control (the focus-recovery target when a focused control hides).
    repropose_->setDefault(st == QStringLiteral("out_of_date"));
    accompany_->setDefault(st != QStringLiteral("out_of_date"));
    undo_->setVisible(!acceptedToken_.isEmpty() && w_->document()->displayToken() == acceptedToken_);
    if (!acceptedToken_.isEmpty() && proposal()) undo_->setToolTip(QString::fromStdString(shell::undoScopeText(*proposal(), proposal()->base)));
}

}  // namespace mg::gui
