#pragma once
// MG-481: the Roles dock of the Studio 2.0 shell. One tabbed host for the role views of the open song workspace
// (MG-467..MG-480): catalog, task cards, progress map, filters, queue, role settings, review coverage, findings,
// hand-offs, conflicts, results and stage history, built over the document's durable song workspace and one session
// chosen in the host. Every view is a read model of durable records (actions stay the person's, through the existing
// services). A .mgproj file or no song has
// no durable sessions: the host says so in words and shows only the role catalog and the finding audition. Rebuilt when
// another song is opened.
// MG-3779: "Finding audition" is a song-wide view (it needs no session and no workspace): the inspector findings of the
// song in the window, each heard before and after its repair. It is made once and kept across rebuilds.
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <memory>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/orchestration/session_service.h"

class QComboBox;
class QLabel;
class QTabWidget;

namespace mg::qt {
class MidiOutputService;
class TransportService;
}  // namespace mg::qt

namespace mg::gui {

class FindingAuditionPanel;
class StudioDocument;

class RoleViewsHost : public QWidget {
    Q_OBJECT
public:
    RoleViewsHost(StudioDocument* doc, ai::ProviderProfileRegistry registry, QWidget* parent = nullptr, qt::TransportService* transport = nullptr,
                  qt::MidiOutputService* midi = nullptr);  // without a transport there is no finding audition
    ~RoleViewsHost() override;

    // Re-reads the document's workspace and sessions and rebuilds every view.
    void rebuild();
    // Brings the view with this tab id to the front ("catalog", "cards", "progress", "filters", "queue", "settings",
    // "coverage", "finding_audition", "findings", "handoffs", "conflicts", "results", "stages"). False when there is no such view.
    bool showView(const QString& id);
    bool selectSession(const QString& sessionId);
    QStringList viewIds() const;
    QString currentViewId() const;
    QString statusText() const;
    QTabWidget* tabs() const { return tabs_; }

private:
    void buildViews();
    void clearViews();
    void addAudition();  // MG-3779

    StudioDocument* doc_;
    ai::ProviderProfileRegistry registry_;
    FindingAuditionPanel* audition_ = nullptr;  // MG-3779; kept across rebuilds
    std::unique_ptr<orch::SessionService> sessions_;
    QComboBox* session_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QLabel* status_ = nullptr;
    bool building_ = false;
};

}  // namespace mg::gui
