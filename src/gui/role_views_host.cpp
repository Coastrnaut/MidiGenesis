// MG-481 Roles dock host.
#include "role_views_host.h"

#include "album_loop_panel.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QTabWidget>
#include <QVBoxLayout>

#include "ab_audition_controller.h"
#include "accessible_naming.h"
#include "agent_filters_panel.h"
#include "agent_findings_panel.h"
#include "agent_handoff_panel.h"
#include "document.h"
#include "finding_audition_panel.h"
#include "midigenesis/shell/inspector.h"
#include "midigenesis/workspace/service.h"
#include "progress_map_panel.h"
#include "queue_controls_panel.h"
#include "result_summary_panel.h"
#include "reviewer_dashboard_panel.h"
#include "role_catalog_panel.h"
#include "role_config_panel.h"
#include "role_task_cards_panel.h"
#include "stage_history_panel.h"
#include "task_conflict_panel.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

RoleViewsHost::RoleViewsHost(StudioDocument* doc, ai::ProviderProfileRegistry registry, QWidget* parent, qt::TransportService* transport,
                             qt::MidiOutputService* midi)
    : QWidget(parent), doc_(doc), registry_(std::move(registry)) {
    setObjectName("roleViewsHost");
    setAccessibleName(tr("Roles"));
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    session_ = new QComboBox(this);
    session_->setObjectName("roleViewsSession");
    session_->setAccessibleName(tr("Song session whose role work is shown"));
    form->addRow(tr("Session"), session_);
    root->addLayout(form);
    tabs_ = new QTabWidget(this);
    tabs_->setObjectName("roleViewsTabs");
    tabs_->setAccessibleName(tr("Role views"));
    root->addWidget(tabs_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("roleViewsStatus");
    status_->setAccessibleDescription(tr("Roles status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(session_, &QComboBox::currentIndexChanged, this, [this] {
        if (!building_) buildViews();
    });
    if (doc_) connect(doc_, &StudioDocument::projectOpened, this, [this] { rebuild(); });
    if (doc_ && transport) {
        audition_ = new FindingAuditionPanel(new AbAuditionController(transport, midi, this), this);
        audition_->setProperty("roleView", QStringLiteral("finding_audition"));
        audition_->hide();
        audition_->setSource([this](Composition& song, std::vector<analysis::Finding>& findings) {
            song = doc_->comp();
            findings = shell::inspectorFindings(song, doc_->importReport());
        });
        connect(doc_, &StudioDocument::changed, audition_, &FindingAuditionPanel::songChanged);
        connect(doc_, &StudioDocument::songLoaded, audition_, &FindingAuditionPanel::songChanged);
        connect(doc_, &StudioDocument::projectOpened, audition_, &FindingAuditionPanel::songChanged);
    }
    exposeLabelTextTree(this);
    rebuild();
}

RoleViewsHost::~RoleViewsHost() { clearViews(); }

void RoleViewsHost::clearViews() {
    while (tabs_ && tabs_->count() > 0) {
        QWidget* w = tabs_->widget(0);
        tabs_->removeTab(0);
        if (w == audition_) w->setParent(this);  // kept: its loaded audition and its keys outlive a rebuild
        else delete w;
    }
}

void RoleViewsHost::addAudition() {
    if (audition_) tabs_->addTab(audition_, tr("Finding audition"));
}

void RoleViewsHost::rebuild() {
    building_ = true;
    clearViews();
    session_->clear();
    sessions_.reset();
    ws::WorkspaceService* song = doc_ ? doc_->workspaceService() : nullptr;
    if (!song) {
        // The role catalog explains the 20 role contracts even without a song workspace (MG-467).
        auto* catalog = new RoleCatalogPanel(doc_, tabs_);
        catalog->setProperty("roleView", QStringLiteral("catalog"));
        tabs_->addTab(catalog, tr("Catalog"));
        addAudition();
        status_->setText(tr("Open or create a song workspace to see the work of the roles; a .mgproj file has no stored sessions."));
        building_ = false;
        return;
    }
    sessions_ = std::make_unique<orch::SessionService>(song->store());
    auto list = sessions_->list();
    if (!list.ok()) {
        status_->setText(tr("The sessions could not be read: %1").arg(q(list.error().message)));
        building_ = false;
        return;
    }
    for (const auto& s : list.value())
        session_->addItem(tr("Session %1 (%2, %3)").arg(q(s.id.str()), q(std::string(ws::sessionModeName(s.mode))),
                                                        q(std::string(ws::sessionStatusName(s.status)))),
                          q(s.id.str()));
    building_ = false;
    if (session_->count() > 0) session_->setCurrentIndex(session_->count() - 1);  // the newest session
    buildViews();
}

void RoleViewsHost::buildViews() {
    const QString keep = currentViewId();
    clearViews();
    ws::WorkspaceService* song = doc_ ? doc_->workspaceService() : nullptr;
    if (!song || !sessions_) return;
    auto add = [this](QWidget* w, const char* id, const QString& label) {
        w->setProperty("roleView", QString::fromLatin1(id));
        tabs_->addTab(w, label);
    };
    // Song-wide views first; they do not depend on the chosen session (the MG-467..469 views keep their own source
    // and session choice over the same song workspace).
    add(new RoleCatalogPanel(doc_, tabs_), "catalog", tr("Catalog"));
    add(new RoleTaskCardsPanel(doc_, tabs_), "cards", tr("Task cards"));
    add(new ProgressMapPanel(doc_, tabs_), "progress", tr("Progress map"));
    add(new AgentFiltersPanel(*sessions_, &registry_, tabs_), "filters", tr("Filters"));
    add(new RoleConfigPanel(*song, *sessions_, registry_, ai::ConsentPolicy{}, tabs_), "settings", tr("Role settings"));
    add(new ReviewerDashboardPanel(*song, *sessions_, tabs_), "coverage", tr("Review coverage"));
    addAudition();
    // MG-1596: run the autonomous album loop offline on draft branches and watch its curve, decisions and faults.
    if (auto factory = doc_->workerStoreFactory()) add(new AlbumLoopPanel(song, factory, tabs_), "album_loop", tr("Album loop"));
    const QString sid = session_->currentData().toString();
    auto parsed = ws::SessionId::parse(sid.toStdString());
    if (parsed.ok()) {
        add(new QueueControlsPanel(song->store(), *sessions_, parsed.value(), tabs_), "queue", tr("Queue"));
        auto* findings = new AgentFindingsPanel(*song, *sessions_, tabs_);
        findings->showSession(sid);
        add(findings, "findings", tr("Findings"));
        auto* handoffs = new AgentHandoffPanel(*song, *sessions_, tabs_);
        handoffs->showSession(sid);
        add(handoffs, "handoffs", tr("Hand-offs"));
        auto* conflicts = new TaskConflictPanel(*song, *sessions_, ws::processIdGenerator(), tabs_);
        conflicts->showSession(sid);
        add(conflicts, "conflicts", tr("Conflicts"));
        auto* results = new ResultSummaryPanel(*song, *sessions_, tabs_);
        results->showSession(sid);
        add(results, "results", tr("Results"));
        auto* stages = new StageHistoryPanel(*song, *sessions_, tabs_);
        stages->showSession(sid);
        add(stages, "stages", tr("Stage history"));
        status_->setText(tr("Showing the stored work of session %1. Nothing here sends a request.").arg(sid));
    } else {
        status_->setText(tr("This song has no sessions yet: start one from the AI composer. The song-wide views are shown."));
    }
    if (!keep.isEmpty()) showView(keep);
}

bool RoleViewsHost::showView(const QString& id) {
    for (int i = 0; i < tabs_->count(); ++i)
        if (tabs_->widget(i)->property("roleView").toString() == id) {
            tabs_->setCurrentIndex(i);
            return true;
        }
    return false;
}

bool RoleViewsHost::selectSession(const QString& sessionId) {
    const int i = session_->findData(sessionId);
    if (i < 0) return false;
    session_->setCurrentIndex(i);
    return true;
}

QStringList RoleViewsHost::viewIds() const {
    QStringList out;
    for (int i = 0; i < tabs_->count(); ++i) out << tabs_->widget(i)->property("roleView").toString();
    return out;
}

QString RoleViewsHost::currentViewId() const {
    QWidget* w = tabs_ ? tabs_->currentWidget() : nullptr;
    return w ? w->property("roleView").toString() : QString();
}

QString RoleViewsHost::statusText() const { return status_->text(); }

}  // namespace mg::gui
