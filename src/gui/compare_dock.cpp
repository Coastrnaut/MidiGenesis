// Compare dock of the Studio 2.0 shell. See compare_dock.h.
#include "compare_dock.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QShortcut>
#include <QTabWidget>
#include <QVBoxLayout>

#include "ab_audition_controller.h"
#include "ab_audition_panel.h"
#include "accessible_naming.h"
#include "candidate_annotation_panel.h"
#include "candidate_browser_panel.h"
#include "candidate_diff_panel.h"
#include "compare_metrics_panel.h"
#include "composer_tabs.h"
#include "midigenesis/export/mixer.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "preference_feedback_panel.h"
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
    abPage->setProperty("mgTab", QStringLiteral("ab"));
    // The A/B switch key is listed in the keyboard action map (MG-527) under a stable id (panel:dockCompare).
    for (auto* sc : abPage->findChildren<QShortcut*>()) {
        sc->setProperty("mgKeyId", QStringLiteral("compare.abToggle"));
        sc->setProperty("mgKeyScope", QStringLiteral("panel:dockCompare"));  // kept when the panel moves to the Review hub
        sc->setProperty("mgKeyLabel", tr("Compare dock A/B: Switch A/B"));
    }
    tabs_->addTab(abPage, tr("A/B"));
    addHost("metrics", tr("Metrics"), tr("the metric comparison"),
            [](ComposerServices& s, QWidget* p) -> QWidget* { return new CompareMetricsPanel(s.song, p); });
    addHost("notes", tr("Notes"), tr("candidate notes"),
            [](ComposerServices& s, QWidget* p) -> QWidget* { return new CandidateAnnotationPanel(s.song, p); });
    addHost("preferences", tr("Preferences"), tr("preference feedback"),
            [](ComposerServices& s, QWidget* p) -> QWidget* { return new PreferenceFeedbackPanel(s.song, p); });
    addHost("revision", tr("Revision"), tr("revision requests"),
            [](ComposerServices& s, QWidget* p) -> QWidget* { return new RevisionRequestPanel(s.song, p); });
    addHost("ranking", tr("Ranking"), tr("variant ranking"),
            [](ComposerServices& s, QWidget* p) -> QWidget* { return new VariantRankingPanel(s.song, p); });

    auto* row = new QHBoxLayout();
    decisions_ = new QPushButton(tr("Candidate &decisions..."), this);
    decisions_->setObjectName(QStringLiteral("compareOpenDecisions"));
    decisions_->setAccessibleName(tr("Open the candidate decisions window"));
    decisions_->setAccessibleDescription(tr("Keep, accept a part of, reject, restore or export a candidate (Edit > Candidate decisions...)"));
    row->addWidget(decisions_);
    row->addStretch(1);
    root->addLayout(row);
    status_ = new QLabel(tr("Open a candidate in the Candidates tab to compare it with its base version."), this);
    status_->setObjectName(QStringLiteral("compareStatus"));
    status_->setAccessibleDescription(tr("Compare status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(decisions_, &QPushButton::clicked, this, [this] { emit decisionsRequested(); });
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
    auto st = ab_->load(base.value().envelope.score, c.value().envelope.score, exporter::PreviewMix{}, idA, idB);
    if (st.ok()) shown << tr("A/B (A = base, B = candidate)");
    setStatus(st.ok() ? tr("Candidate %1 opened: %2. Nothing was changed.").arg(recordHash.left(16), shown.join(QStringLiteral(", ")))
                      : tr("Candidate %1 opened: %2. A/B is not available: %3.")
                            .arg(recordHash.left(16), shown.join(QStringLiteral(", ")), q(st.error().message)));
    return true;
}

QString CompareDock::statusText() const { return status_->text(); }
void CompareDock::setStatus(const QString& text) { status_->setText(text); }

}  // namespace mg::gui
