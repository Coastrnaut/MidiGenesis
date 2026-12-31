#include "develop_idea_panel.h"

#include <QAction>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QVBoxLayout>

#include <initializer_list>

#include "accessible_naming.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/generators/motif_develop.h"
#include "midigenesis/shell/develop_idea.h"
#include "midigenesis/workspace/answer_source.h"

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
    estimate_ = new QCheckBox(tr("Estimate sections and chords"), this);  // MG-1602
    estimate_->setObjectName(QStringLiteral("developEstimate"));
    estimate_->setAccessibleName(estimate_->text());
    estimate_->setAccessibleDescription(tr("With the next import: guess sections and chords that the file does not name; guessed chords are marked as estimated"));
    estimate_->setToolTip(estimate_->accessibleDescription());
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
    reapply_ = panelButton(this, tr("Prepare it on the current song"));
    reapply_->setObjectName(QStringLiteral("developReapply"));
    reapply_->setAccessibleDescription(tr("Puts the same notes on the current version as a new proposal; nothing is changed until you accept it"));
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("developStatus"));
    status_->setWordWrap(true);
    status_->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);  // FR-010: Tab reaches it
    status_->setFocusPolicy(Qt::StrongFocus);
    // MG-4151: answer a motif (bars of the selected track at a later bar, semitones away), as a pending proposal.
    auto spin = [this](int low, int high, int value) {
        auto* b = new QSpinBox(this);
        b->setRange(low, high);
        b->setValue(value);
        b->setFocusPolicy(Qt::StrongFocus);
        return b;
    };
    answerFrom_ = spin(1, 9999, 1);
    answerFrom_->setObjectName(QStringLiteral("developAnswerFrom"));
    answerFrom_->setAccessibleName(tr("Answer from bar"));
    answerFrom_->setAccessibleDescription(tr("First bar of the selected track that the answer repeats"));
    answerTo_ = spin(1, 9999, 1);
    answerTo_->setObjectName(QStringLiteral("developAnswerTo"));
    answerTo_->setAccessibleName(tr("Answer to bar"));
    answerTo_->setAccessibleDescription(tr("Last bar of the selected track that the answer repeats, counted with the first"));
    answerAt_ = spin(1, 9999, 3);
    answerAt_->setObjectName(QStringLiteral("developAnswerAt"));
    answerAt_->setAccessibleName(tr("Answer at bar"));
    answerAt_->setAccessibleDescription(tr("Bar where the answer starts; the answer may not overlap the repeated bars"));
    answerInterval_ = spin(-24, 24, 5);
    answerInterval_->setObjectName(QStringLiteral("developAnswerInterval"));
    answerInterval_->setAccessibleName(tr("Answer interval in semitones"));
    answerInterval_->setAccessibleDescription(tr("How far the answer is moved up (positive) or down (negative), in semitones"));
    answer_ = panelButton(this, tr("Answer motif"));
    answer_->setObjectName(QStringLiteral("developAnswer"));
    answer_->setAccessibleDescription(tr("Answers the chosen bars of the selected track at a later bar, a number of semitones away, as a proposal; nothing is changed until you accept it"));
    answerReport_ = new QLabel(this);
    answerReport_->setObjectName(QStringLiteral("developAnswerReport"));
    answerReport_->setAccessibleName(tr("Relation report of the answer"));
    answerReport_->setWordWrap(true);
    answerReport_->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
    answerReport_->setFocusPolicy(Qt::StrongFocus);
    auto* row1 = new QHBoxLayout;
    row1->addWidget(import_);
    row1->addWidget(lock_);
    row1->addWidget(accompany_);
    row1->addStretch(1);
    auto* row2 = new QHBoxLayout;
    for (auto* b : {accept_, reject_, undo_, reapply_, repropose_}) row2->addWidget(b);
    row2->addStretch(1);
    lay->addLayout(row1);
    lay->addWidget(estimate_);
    lay->addWidget(tracks_);
    auto* row3 = new QHBoxLayout;
    for (QWidget* x : std::initializer_list<QWidget*>{answerFrom_, answerTo_, answerAt_, answerInterval_, answer_}) row3->addWidget(x);
    row3->addStretch(1);
    lay->addLayout(row3);
    lay->addWidget(scope_);
    lay->addWidget(answerReport_);
    lay->addLayout(row2);
    lay->addWidget(status_);
    connect(import_, &QPushButton::clicked, this, [this] { (void)importIdea(); });
    connect(lock_, &QPushButton::clicked, this, [this] { (void)lockHook(); });
    connect(accompany_, &QPushButton::clicked, this, [this] { (void)accompany(); });
    connect(accept_, &QPushButton::clicked, this, [this] { (void)acceptProposal(); });
    connect(reject_, &QPushButton::clicked, this, [this] { (void)rejectProposal(); });
    connect(undo_, &QPushButton::clicked, this, [this] { undoAccepted(); });
    connect(repropose_, &QPushButton::clicked, this, [this] { (void)repropose(); });
    connect(reapply_, &QPushButton::clicked, this, [this] { (void)reapply(); });
    connect(answer_, &QPushButton::clicked, this, [this] { (void)answerMotif(); });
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
    const Status st = w_->importMidiFileCommand({false, estimate_->isChecked()});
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
    spec.guardPadBass = w_->document()->padBassGuard();  // MG-1544
    auto p = edit::proposeRegeneration(base, token.toStdString(), spec);
    if (!p) {
        status_->setText(tr("No proposal: %1").arg(QString::fromStdString(p.error().message)));
        return false;
    }
    if (current_ && set_.state(*current_) == edit::ProposalState::Pending) (void)set_.reject(*current_);
    current_ = set_.add(std::move(p.value()), spec.seed);
    outOfDate_ = false;
    acceptedToken_.clear();
    proposalLabel_.clear();
    answerReport_->clear();
    newTracks_ = added;
    readTracks_ = hook.value().sourceTracks;
    source_.reset();
    madeOn_ = versionName();
    placedOn_.clear();
    showProposal();
    status_->setText(tr("Proposal ready; nothing is changed until you accept it."));
    refresh();
    return true;
}

bool DevelopIdeaPanel::answerMotif() {
    StudioDocument* doc = w_->document();
    const std::string token = doc->revisionToken().toStdString();  // first: a waiting edit becomes part of the base and replaces comp()
    const Composition& base = doc->comp();
    const int row = tracks_->currentRow() >= 0 ? tracks_->currentRow() : 0;
    if (row >= static_cast<int>(base.tracks.size())) {
        status_->setText(tr("No answer: the song has no track yet; import an idea first."));
        return false;
    }
    gen::motif::AnswerRequest request;
    request.track = base.tracks[static_cast<std::size_t>(row)].id;
    request.startBar = answerFrom_->value() - 1;
    request.endBar = answerTo_->value();
    request.atBar = answerAt_->value() - 1;
    request.semitones = answerInterval_->value();
    auto made = gen::motif::answerProposal(base, token, request);
    if (!made) {
        status_->setText(tr("No answer: %1. Nothing was changed.").arg(QString::fromStdString(made.error().message)));
        return false;
    }
    if (current_ && set_.state(*current_) == edit::ProposalState::Pending) (void)set_.reject(*current_);
    current_ = set_.add(std::move(made->proposal), seed_++);
    outOfDate_ = false;
    acceptedToken_.clear();
    proposalLabel_ = tr("Answer motif (%1)").arg(QString::fromStdString(made->report.relation));
    newTracks_.clear();
    readTracks_ = {request.track};
    source_ = edit::RegenScope{{request.track}, base.timeMap.barToTick(request.startBar), base.timeMap.barToTick(request.endBar)};
    madeOn_ = versionName();
    placedOn_.clear();
    showProposal();
    answerReport_->setText(QString::fromStdString(made->reportText).trimmed());
    status_->setText(tr("Answer ready; nothing is changed until you accept it."));
    refresh();
    return true;
}

void DevelopIdeaPanel::showProposal() {
    QStringList lines;
    for (const auto& l : shell::scopeDisplay(*proposal(), proposal()->base)) lines << QString::fromStdString(l);
    scope_->setText(lines.join('\n'));
}

QString DevelopIdeaPanel::versionName() const {
    StudioDocument* doc = w_->document();
    if (doc->workspaceService())
        if (const auto newest = doc->historyEntries(1); !newest.isEmpty()) return tr("version %1").arg(newest.front().number);
    return tr("version %1").arg(doc->committedRevisionToken().section('-', -1));  // "legacy-12"
}

Result<ws::Reapplication> DevelopIdeaPanel::prepareAgain(const std::string& headToken) const {
    if (w_->document()->workspaceReadOnly()) return Result<ws::Reapplication>::fail("ws.service.read_only", "the project is open read-only");
    return ws::prepareReapplication(*proposal(), newTracks_, readTracks_, w_->document()->comp(), headToken, source_);
}

bool DevelopIdeaPanel::reapply() {
    if (!outOfDate_ || !proposal()) return false;
    const QString token = w_->document()->revisionToken();  // first: a waiting edit becomes part of the version
    auto again = prepareAgain(token.toStdString());
    if (!again) {
        offered_ = false;
        status_->setText(tr("Not prepared: %1. Nothing was changed. Make a new proposal on the current version.")
                             .arg(QString::fromStdString(again.error().message)));
        refresh();
        return false;
    }
    const auto seed = set_.seed(*current_).value_or(0);
    (void)set_.reject(*current_);  // the out-of-date proposal can no longer be accepted
    current_ = set_.add(std::move(again->proposal), seed);
    newTracks_ = again->newTracks;
    placedOn_ = versionName();
    outOfDate_ = false;
    showProposal();
    status_->setText(tr("Prepared on the current song: the same part, made on %1, placed on %2; %3 notes added, %4 removed. "
                        "Nothing is changed until you accept it.")
                         .arg(madeOn_, placedOn_)
                         .arg(again->notesAdded)
                         .arg(again->notesRemoved));
    refresh();
    return true;
}

void DevelopIdeaPanel::refuseOutOfDate(const edit::ScopedProposal& p) {
    StudioDocument* doc = w_->document();
    outOfDate_ = true;
    if (doc->revisionToken().toStdString() == p.baseToken) (void)doc->followCommittedHead();  // another window made the change
    std::string text = shell::staleMessage(p.baseToken, doc->revisionToken().toStdString()).value_or(std::string());
    if (const auto harmony = ws::harmonyWarning(p.base, doc->comp(), p.scope.begin, p.scope.end); !harmony.empty()) text += " " + harmony;
    if (source_)  // MG-4968
        if (const auto changed = ws::changedAnswerSource(p.base, doc->comp(), *source_); !changed.empty()) text += " T" + changed.substr(1) + ".";
    offered_ = prepareAgain({}).ok();
    if (offered_) text += " Or prepare the same part on the current song: nothing it was made around has changed.";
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
    const QString what = proposalLabel_.isEmpty() ? tr("Add bass and drums") : proposalLabel_;  // MG-4151
    const QString label = placedOn_.isEmpty() ? what : tr("%1 (made on %2, placed on %3)").arg(what, madeOn_, placedOn_);
    if (!doc->approve(p->result, QString::fromStdString(p->baseToken), label, &err)) {
        if (doc->hasPendingEdits()) {  // MG-4132: an edit that cannot be saved stopped it; the proposal is not out of date
            status_->setText(tr("Not accepted: %1 Nothing was changed.").arg(err));
        } else if (doc->lastErrorCode() == QStringLiteral("ws.service.stale")) {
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
    status_->setText(proposalLabel_.isEmpty() ? tr("Undone: bass and drums were taken back; the song is as it was before the proposal.")
                                              : tr("Undone: the answer was taken back; the song is as it was before the proposal."));
    refresh();
}

bool DevelopIdeaPanel::repropose() {
    if (!outOfDate_) return false;
    return proposalLabel_.isEmpty() ? accompany() : answerMotif();  // MG-4151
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
    if (st != QStringLiteral("out_of_date")) {
        offered_ = false;
    } else {  // checked again at every change of the song
        const auto again = prepareAgain({});
        if (offered_ && !again)
            status_->setText(tr("The same part can no longer be placed on the current song: %1. Make a new proposal on the current version.")
                                 .arg(QString::fromStdString(again.error().message)));
        offered_ = again.ok();
    }
    reapply_->setVisible(offered_);
    const bool pending = st == QStringLiteral("pending");
    lock_->setEnabled(tracks_->count() > 0);
    accompany_->setEnabled(tracks_->count() > 0 && !pending);
    answer_->setEnabled(tracks_->count() > 0 && !pending);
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
