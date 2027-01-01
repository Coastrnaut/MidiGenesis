// Compare dock of the Studio 2.0 shell. See compare_dock.h.
#include "compare_dock.h"

#include <QApplication>
#include <QComboBox>
#include <QHBoxLayout>
#include <QSignalBlocker>
#include <QLabel>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QShortcut>
#include <QTabWidget>
#include <QVBoxLayout>
#include <optional>

#include "ab_audition_controller.h"
#include "ab_audition_panel.h"
#include "accessible_naming.h"
#include "candidate_annotation_panel.h"
#include "candidate_browser_panel.h"
#include "candidate_decisions_panel.h"
#include "candidate_diff_panel.h"
#include "changed_branch.h"
#include "compare_metrics_panel.h"
#include "composer_tabs.h"
#include "fair_pair_panel.h"
#include "midigenesis/export/mixer.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/fair_ab.h"
#include "midigenesis/orchestration/selective_acceptance.h"
#include "preference_feedback_panel.h"
#include "promotion_notice.h"
#include "revision_request_panel.h"
#include "side_by_side_panel.h"
#include "variant_ranking_panel.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

CompareDock::CompareDock(WorkspaceSource workspace, qt::TransportService* transport, qt::MidiOutputService* midi, QWidget* parent)
    : QWidget(parent), workspace_(std::move(workspace)) {
    setObjectName(QStringLiteral("compareDock"));
    setAccessibleName(tr("Compare candidates"));
    provider_ = new ComposerServicesProvider(workspace_, this);
    ab_ = new AbAuditionController(transport, midi, this);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    tabs_ = new QTabWidget(this);
    tabs_->setObjectName(QStringLiteral("compareTabs"));
    tabs_->setAccessibleName(tr("Candidate comparison views"));
    root->addWidget(tabs_, 1);

    auto addHost = [this](const char* id, const QString& label, const QString& what, WorkspacePanelHost::Factory f) {
        auto* host = new WorkspacePanelHost(what, std::move(f), provider_, tabs_);
        host->setProperty("mgTab", QString::fromLatin1(id));
        tabs_->addTab(host, label);
        return host;
    };
    addHost("browser", tr("Candidates"), tr("the candidate browser"), [this](ComposerServices& s, QWidget* p) -> QWidget* {
        auto* b = new CandidateBrowserPanel(s.song, s.sessions, p);
        connect(b, &CandidateBrowserPanel::candidateChosen, this, [this](const QString& hash) { (void)openCandidate(hash); });
        connect(b, &CandidateBrowserPanel::draftOpenRequested, this, &CompareDock::draftOpenRequested);  // MG-3853
        return b;
    });
    addHost("diff", tr("Differences"), tr("the before and after differences"),
            [](ComposerServices& s, QWidget* p) -> QWidget* { return new CandidateDiffPanel(s.song, p); });
    addHost("side_by_side", tr("Side by side"), tr("the side-by-side rolls"), [this](ComposerServices& s, QWidget* p) -> QWidget* {
        auto* v = new SideBySideRollPanel(s.song, p);
        // Promotion of a candidate is decided in the Candidate decisions window (MG-507), never from this view.
        connect(v, &SideBySideRollPanel::promotionRequested, this, [this](const QString&) { emit decisionsRequested(); });
        return v;
    });
    auto* abPage = new AbAuditionPanel(ab_, tabs_);
    abPanel_ = abPage;
    abPage->setAcceptHandler([this] { return acceptOpened(); });
    fair_ = new FairPairPanel(abPage);
    abPage->layout()->addWidget(fair_);
    connect(fair_, &FairPairPanel::makeRequested, this, [this] { (void)makeFairPair(); });
    connect(fair_, &FairPairPanel::shown, this, &CompareDock::refreshFairInputs);
    confirm_ = [this](const QString& question) { return askAccept(question, this); };
    abPage->setProperty("mgTab", QStringLiteral("ab"));
    // The panel's keys are listed in the keyboard action map (MG-527) under their own ids (MG-1382).
    for (auto* sc : abPage->findChildren<QShortcut*>())
        sc->setProperty("mgKeyScope", QStringLiteral("panel:dockCompare"));  // kept when the panel moves to the Review hub
    tabs_->addTab(abPage, tr("A/B"));
    addHost("metrics", tr("Metrics"), tr("the metric comparison"),
            [](ComposerServices& s, QWidget* p) -> QWidget* { return new CompareMetricsPanel(s.song, p); });
    addHost("notes", tr("Notes"), tr("candidate notes"),
            [](ComposerServices& s, QWidget* p) -> QWidget* { return new CandidateAnnotationPanel(s.song, p); });
    addHost("preferences", tr("Preferences"), tr("preference feedback"),
            [](ComposerServices& s, QWidget* p) -> QWidget* { return new PreferenceFeedbackPanel(s.song, p); });
    addHost("revision", tr("Revision"), tr("revision requests"),
            [this](ComposerServices& s, QWidget* p) -> QWidget* {
                auto* r = new RevisionRequestPanel(s.song, p);
                r->setStoreOpener([this]() -> RevisionRequestPanel::StoreOpener { return workerStore_ ? workerStore_() : WorkerStore{}; });
                return r;
            });
    addHost("ranking", tr("Ranking"), tr("variant ranking"),
            [](ComposerServices& s, QWidget* p) -> QWidget* { return new VariantRankingPanel(s.song, p); });

    auto* row = new QHBoxLayout();
    decisions_ = new QPushButton(tr("Candidate &decisions..."), this);
    decisions_->setObjectName(QStringLiteral("compareOpenDecisions"));
    decisions_->setAccessibleName(tr("Open the candidate decisions window"));
    decisions_->setAccessibleDescription(tr("Keep, accept a part of, reject, restore or export a candidate (Edit > Candidate decisions...)"));
    row->addWidget(decisions_);
    auto* sideLabel = new QLabel(tr("Side A:"), this);
    sideAChoice_ = new QComboBox(this);
    sideAChoice_->setObjectName(QStringLiteral("compareSideA"));
    sideAChoice_->setAccessibleName(tr("Side A of the A/B comparison"));
    sideAChoice_->setAccessibleDescription(tr("The base version, or another candidate of the same task; side B is the opened candidate"));
    sideAChoice_->addItem(tr("base version"), QString());
    sideAChoice_->setEnabled(false);
    sideLabel->setBuddy(sideAChoice_);
    row->addWidget(sideLabel);
    row->addWidget(sideAChoice_);
    row->addStretch(1);
    root->addLayout(row);
    status_ = new QLabel(tr("Open a candidate in the Candidates tab to compare it with its base version."), this);
    status_->setObjectName(QStringLiteral("compareStatus"));
    status_->setAccessibleDescription(tr("Compare status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(decisions_, &QPushButton::clicked, this, [this] { emit decisionsRequested(); });
    connect(sideAChoice_, qOverload<int>(&QComboBox::activated), this, [this](int i) { (void)setSideA(sideAChoice_->itemData(i).toString()); });
    exposeLabelTextTree(this);
}

QWidget* CompareDock::panel(const char* id) {
    for (int i = 0; i < tabs_->count(); ++i)
        if (tabs_->widget(i)->property("mgTab").toString() == QLatin1String(id)) {
            if (auto* host = qobject_cast<WorkspacePanelHost*>(tabs_->widget(i))) return host->ensurePanel();
            return tabs_->widget(i);
        }
    return nullptr;
}

void CompareDock::refreshCandidates() {
    if (auto* b = qobject_cast<CandidateBrowserPanel*>(panel("browser"))) (void)b->refresh();
}

bool CompareDock::openCandidate(const QString& recordHash) {
    ws::WorkspaceService* song = workspace_ ? workspace_() : nullptr;
    if (!song) {
        setStatus(tr("Open a song workspace first; nothing was changed."));
        return false;
    }
    auto c = orch::loadCandidate(*song, recordHash.toStdString());
    if (!c.ok()) {
        setStatus(tr("The candidate could not be read: %1 (%2). Nothing was changed.").arg(q(c.error().message), q(c.error().code)));
        return false;
    }
    auto base = song->snapshotAt(c.value().record.baseRevision.str());
    if (!base.ok()) {
        setStatus(tr("The base version could not be read: %1. Nothing was changed.").arg(q(base.error().message)));
        return false;
    }
    current_ = recordHash;
    QStringList shown;
    if (auto* d = qobject_cast<CandidateDiffPanel*>(panel("diff")); d && d->showCandidate(recordHash)) {
        d->setProperty("mgCandidate", recordHash);
        shown << tr("differences");
    }
    if (auto* v = qobject_cast<SideBySideRollPanel*>(panel("side_by_side")); v && v->showCandidate(recordHash)) shown << tr("side by side");
    if (auto* m = qobject_cast<CompareMetricsPanel*>(panel("metrics"))) {
        m->setCandidates({recordHash});
        m->setBaseReference(true);
        shown << tr("metrics");
    }
    if (auto* n = qobject_cast<CandidateAnnotationPanel*>(panel("notes")); n && n->setCandidate(recordHash)) shown << tr("notes");
    if (auto* p = qobject_cast<PreferenceFeedbackPanel*>(panel("preferences")); p && p->setTaskOf(recordHash)) shown << tr("preferences");
    if (auto* r = qobject_cast<RevisionRequestPanel*>(panel("revision")); r && r->setCandidate(recordHash)) shown << tr("revision");
    if (auto* k = qobject_cast<VariantRankingPanel*>(panel("ranking")); k && k->setTaskOf(recordHash)) shown << tr("ranking");
    // MG-500: A = the base version, B = the candidate; identical instruments and mix, through the single transport.
    const QString idA = tr("base version %1").arg(q(c.value().record.baseRevision.str()));
    const QString idB = tr("candidate %1").arg(recordHash.left(16));
    sideA_.clear();
    ab_->setSideLabels(tr("base version"), tr("candidate %1").arg(recordHash.left(16)));
    auto st = ab_->load(base.value().envelope.score, c.value().envelope.score, exporter::PreviewMix{}, idA, idB);
    if (st.ok()) shown << tr("A/B (A = base, B = candidate)");
    fillSideAChoices();
    updateAcceptState();
    refreshFairInputs();
    showOrigins();
    // MG-1073: a duplicate of an earlier candidate of the same task and base version is named.
    QString same;
    if (auto earlier = earlierSameNotes(*song, c.value().record, recordHash.toStdString()))
        same = tr(" It has the same notes as candidate %1.").arg(q(earlier->recordHash).left(16));
    setStatus((st.ok() ? tr("Candidate %1 opened: %2. Nothing was changed.").arg(recordHash.left(16), shown.join(QStringLiteral(", ")))
                       : tr("Candidate %1 opened: %2. A/B is not available: %3.")
                             .arg(recordHash.left(16), shown.join(QStringLiteral(", ")), q(st.error().message))) +
              same);
    return true;
}

void CompareDock::fillSideAChoices() {
    const QSignalBlocker block(sideAChoice_);
    sideAChoice_->clear();
    sideAChoice_->addItem(tr("base version"), QString());
    ws::WorkspaceService* song = workspace_ ? workspace_() : nullptr;
    if (song && !current_.isEmpty()) {
        if (auto c = orch::loadCandidate(*song, current_.toStdString()); c.ok()) {
            if (auto listed = orch::listCandidates(*song, c.value().record.task); listed.ok())
                for (const auto& other : listed.value())
                    if (q(other.recordHash) != current_) sideAChoice_->addItem(tr("candidate %1").arg(q(other.recordHash).left(16)), q(other.recordHash));
        }
    }
    const int i = sideAChoice_->findData(sideA_);
    sideAChoice_->setCurrentIndex(i < 0 ? 0 : i);
    sideAChoice_->setEnabled(sideAChoice_->count() > 1);
}

bool CompareDock::setSideA(const QString& recordHashOrEmpty) {
    ws::WorkspaceService* song = workspace_ ? workspace_() : nullptr;
    if (!song || current_.isEmpty()) {
        setStatus(tr("Open a candidate first; side A was not changed."));
        return false;
    }
    auto b = orch::loadCandidate(*song, current_.toStdString());
    if (!b.ok()) {
        setStatus(tr("The opened candidate could not be read: %1. Side A was not changed.").arg(q(b.error().message)));
        return false;
    }
    Composition aScore;
    QString idA, labelA;
    if (recordHashOrEmpty.isEmpty()) {
        auto base = song->snapshotAt(b.value().record.baseRevision.str());
        if (!base.ok()) {
            setStatus(tr("The base version could not be read: %1. Side A was not changed.").arg(q(base.error().message)));
            return false;
        }
        aScore = base.value().envelope.score;
        idA = tr("base version %1").arg(q(b.value().record.baseRevision.str()));
        labelA = tr("base version");
    } else {
        if (recordHashOrEmpty == current_) {
            setStatus(tr("Side A must be another version than side B; side A was not changed."));
            return false;
        }
        auto a = orch::loadCandidate(*song, recordHashOrEmpty.toStdString());
        if (!a.ok() || a.value().record.task != b.value().record.task) {
            setStatus(tr("Side A must be a stored candidate of the same task; side A was not changed."));
            return false;
        }
        aScore = a.value().envelope.score;
        idA = tr("candidate %1").arg(recordHashOrEmpty.left(16));
        labelA = idA;
    }
    const QString labelB = tr("candidate %1").arg(current_.left(16));
    ab_->setSideLabels(labelA, labelB);
    auto st = ab_->load(aScore, b.value().envelope.score, exporter::PreviewMix{}, idA, labelB);
    if (!st.ok()) {
        setStatus(tr("A/B is not available: %1.").arg(q(st.error().message)));
        return false;
    }
    sideA_ = recordHashOrEmpty;
    fillSideAChoices();
    updateAcceptState();
    showOrigins();
    setStatus(tr("A/B loaded: %1. Nothing was changed.").arg(sideLabelText()));
    return true;
}

void CompareDock::setPersonBridge(PersonBridge bridge) {
    bridge_ = std::move(bridge);
    updateAcceptState();
    refreshFairInputs();
}

// The branch the person works on (main when the dock has no bridge).
QString CompareDock::branchName() const {
    ws::DocumentBridge* person = bridge_ ? bridge_() : nullptr;
    return person ? q(person->head().branch.name) : QStringLiteral("main");
}

void CompareDock::refreshFairInputs() {
    ws::WorkspaceService* song = workspace_ ? workspace_() : nullptr;
    const QString why = tr("Open a song workspace first.");
    if (!song) {
        fair_->setSong(nullptr, why);
        return;
    }
    auto head = song->snapshot(branchName().toStdString());
    if (!head.ok()) fair_->setSong(nullptr, tr("The song could not be read: %1").arg(q(head.error().message)));
    else fair_->setSong(&head.value().envelope.score, {});
}

void CompareDock::showOrigins() {
    ComposerServices* services = provider_->services();
    if (!services || current_.isEmpty()) {
        fair_->setOrigins(std::nullopt, std::nullopt);
        return;
    }
    if (sideA_.isEmpty()) {  // the base version was not generated here
        auto b = orch::candidateOrigin(services->song, services->sessions, current_.toStdString());
        fair_->setOrigins(orch::CandidateOrigin{}, b.ok() ? b.value() : orch::CandidateOrigin{});
        return;
    }
    auto both = orch::pairOrigins(services->song, services->sessions, sideA_.toStdString(), current_.toStdString());
    if (both.ok()) fair_->setOrigins(both->first, both->second);
    else fair_->setOrigins(orch::CandidateOrigin{}, orch::CandidateOrigin{});
}

bool CompareDock::makeFairPair() {
    ComposerServices* services = provider_->services();
    if (!services) {
        fair_->setStatus(tr("Open a song workspace first. Nothing was changed."));
        return false;
    }
    // The pair starts from what the person sees.
    if (const QString why = beforeWrite_ ? beforeWrite_() : QString(); !why.isEmpty()) {
        fair_->setStatus(why + tr(" No pair was made."));
        return false;
    }
    const orch::FairPairRequest request = fair_->request();
    QPointer<QWidget> focus = QApplication::focusWidget();
    fair_->setBusy(true);
    fair_->repaint();
    auto pair = orch::makeFairPair(services->song, services->sessions, branchName().toStdString(), request, orch::TaskActor::user());
    fair_->setBusy(false);
    if (focus && abPanel_->isAncestorOf(focus)) focus->setFocus();  // the button was off while the pair was made
    if (!pair.ok()) {
        fair_->setStatus(tr("No pair was made (%1): %2. Your song was not changed.").arg(q(pair.error().code), q(pair.error().message)));
        refreshCandidates();
        return false;
    }
    refreshCandidates();
    const QString motif = pair->motifReport.empty() ? QString() : QLatin1Char(' ') + q(pair->motifReport);  // MG-1062 FR-007
    if (pair->a == pair->b) {  // equal notes are stored once, so there is nothing to compare
        const bool opened = openCandidate(q(pair->b));
        fair_->setStatus(tr("With seed %1 the setting changed nothing: both sides have the same notes, so there is one candidate and no pair to compare. "
                            "Try another seed. Your song was not changed.")
                             .arg(qulonglong(pair->seed)) +
                         motif);
        return opened;
    }
    const bool loaded = openCandidate(q(pair->b)) && setSideA(q(pair->a));
    QString text = loaded ? tr("The pair is ready and loaded as A and B, both with seed %1. Your song was not changed.").arg(qulonglong(pair->seed))
                          : tr("The pair was made, but it could not be loaded: %1").arg(statusText());
    if (pair->sameNotes) text += tr(" With this seed the setting changed nothing: both sides have the same notes.");
    text += motif;
    if (!pair->plain.empty()) text += tr(" A plain version was needed on the way; it is kept as an ordinary candidate.");
    fair_->setStatus(text);
    return loaded;
}

void CompareDock::updateAcceptState() {
    ws::WorkspaceService* song = workspace_ ? workspace_() : nullptr;
    QString why;
    if (!song || current_.isEmpty()) why = tr("Open a candidate in the Candidates tab first.");
    else if (song->readOnly()) why = tr("The song is open for reading only; open it for editing to accept a candidate.");
    else if (!bridge_) why = tr("No branch of the song is open for editing here.");
    abPanel_->setAcceptState(why.isEmpty(), why);
}

QMessageBox* CompareDock::acceptQuestion(const QString& question, QWidget* parent) {
    auto* box = new QMessageBox(QMessageBox::Question, tr("Accept the candidate"), question, QMessageBox::Yes | QMessageBox::No, parent);
    box->setDefaultButton(QMessageBox::No);
    box->setEscapeButton(QMessageBox::No);
    return box;
}

bool CompareDock::askAccept(const QString& question, QWidget* parent) {
    QPointer<QMessageBox> box = acceptQuestion(question, parent);
    const int answer = box->exec();
    if (!box) return false;  // closed together with the window: no answer is No
    delete box;
    return answer == QMessageBox::Yes;
}

QString CompareDock::acceptOpened() {
    QString unchanged = tr(" Nothing was changed.");
    auto refused = [&](const Error& e) { return tr("Not accepted (%1): %2.").arg(q(e.code), q(e.message)) + unchanged; };
    ws::WorkspaceService* song = workspace_ ? workspace_() : nullptr;
    if (!song || current_.isEmpty()) return tr("Open a candidate in the Candidates tab first.") + unchanged;
    ws::DocumentBridge* person = bridge_ ? bridge_() : nullptr;
    if (!person) return tr("No branch of the song is open for editing here.") + unchanged;
    const auto was = person->token();
    if (const QString why = beforeWrite_ ? beforeWrite_() : QString(); !why.isEmpty()) return why + unchanged;
    const bool saved = person->token() != was;  // MG-4931: waiting edits are a version now
    if (saved) unchanged = QLatin1Char(' ') + savedEditsKept();  // after a refusal the song may have changed, so no more is said
    auto c = orch::loadCandidate(*song, current_.toStdString());
    if (!c.ok()) return refused(c.error());
    const auto& record = c.value().record;
    orch::AcceptanceSelection whole;  // every track and bar, with the chords and the sections
    whole.chords = whole.sections = true;
    const QString id = current_.left(16), branch = q(person->head().branch.name);
    // The question lets other events run: the dock or the panel may be gone afterwards, so both are watched and the
    // function itself is held here.
    const QPointer<CompareDock> self(this);
    const QPointer<AbAuditionPanel> page(abPanel_);
    const Confirmer ask = confirm_;
    // MG-5370: a yes counts for one version of the branch. When another writer stored a newer one meanwhile, the result is
    // worked out again and the newer change is asked in its turn.
    const ws::RevisionId shown = shownVersion(*person).id;
    SeenVersion seen = shownVersion(*person);
    std::optional<Error> stale;  // the refusal of the round before
    for (;;) {
        auto preview = orch::previewSelection(*song, person->branchId().str(), record.candidateRevision.str(), record.candidateHash, whole);
        if (!preview.ok()) return refused(preview.error());
        if (!preview->safe()) {
            QStringList reasons;
            for (const auto& p : preview->problems) reasons << q(p.reason);
            return tr("Not accepted: %1.").arg(reasons.join(QStringLiteral("; "))) + unchanged;
        }
        if (stale && preview->staged.merge.currentRevision == seen.id) return refused(*stale);  // no newer version to ask about
        const QStringList places = song->readOnly() ? QStringList() : changedSince(seen, preview->staged.merge);
        if (!stale || !places.isEmpty()) {
            QString text;
            if (!places.isEmpty())  // owner wording, draft
                text = changedBranchText(branch, places) + "\n\n" + tr("Your yes is for this version of the branch only.") + "\n\n";
            text += tr("Accept candidate %1 (side B) into %2?\n\n%3\n\nThe candidate itself is kept.")
                        .arg(id, branch, q(preview->diff.summary()) + changedSinceDraftBelow(preview->staged.changed)) +  // MG-4737
                    (saved ? editsSavedForQuestion() : QString());
            QPointer<QWidget> focus = QApplication::focusWidget();
            const bool yes = ask && ask(text);
            if (!self || !page) return {};
            if (focus && page->isAncestorOf(focus)) focus->setFocus();  // the next shortcut works at once
            if (!yes && places.isEmpty()) return saved ? savedEditsStay() : tr("Nothing was changed.");
            if (!yes) {
                emit workspaceChanged();  // the studio shows the branch as it is now
                if (!self || !page) return {};
                QString said = tr("Not accepted: branch %1 changed and you said no.").arg(branch) + unchanged;
                const ws::DocumentBridge* now = bridge_ ? bridge_() : nullptr;
                if (now && shownVersion(*now).id != shown) said += tr(" The studio shows the branch as it is now.");
                return said;
            }
            if (!bridge_ || bridge_() != person || person->branchId() != preview->staged.merge.target.id)
                return tr("Another song or branch was opened meanwhile.") + unchanged;
        }
        seen = preparedVersion(preview->staged.merge);
        auto accepted = orch::acceptSelection(*person, preview.value(), preview->previewHash, "accept candidate in the A/B panel");
        if (accepted.ok()) {
            emit workspaceChanged();
            return tr("Candidate %1 accepted as version %2 on %3.").arg(id, q(accepted->revision.str()), branch) +
                   changedSinceDraftBelow(preview->staged.changed);
        }
        if (accepted.error().code != "ws.service.stale") return refused(accepted.error());
        stale = accepted.error();
    }
}

QString CompareDock::sideLabelText() const {
    return tr("A = %1, B = %2").arg(ab_->sideLabel(exporter::AbSide::A), ab_->sideLabel(exporter::AbSide::B));
}

QString CompareDock::statusText() const { return status_->text(); }
void CompareDock::setStatus(const QString& text) { status_->setText(text); }

}  // namespace mg::gui
