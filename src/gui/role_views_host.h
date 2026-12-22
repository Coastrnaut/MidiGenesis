#pragma once
// MG-481: the Roles dock of the Studio 2.0 shell. One tabbed host for the role views of the open song workspace
// (MG-467..MG-480): catalog, task cards, progress map, filters, queue, role settings, review coverage, findings,
// hand-offs, conflicts, results and stage history, built over the document's durable song workspace and one session
// chosen in the host. Every view is a read model of durable records (actions stay the person's, through the existing
// services). A .mgproj file or no song has
// no durable sessions: the host says so in words and shows only the role catalog. Rebuilt when another song is opened.
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <memory>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/orchestration/session_service.h"

class QComboBox;
class QLabel;
class QTabWidget;

namespace mg::gui {

class StudioDocument;

class RoleViewsHost : public QWidget {
    Q_OBJECT
public:
    RoleViewsHost(StudioDocument* doc, ai::ProviderProfileRegistry registry, QWidget* parent = nullptr);
    ~RoleViewsHost() override;

    // MG-2523: a live source of the configured provider profiles for the task cards; without one they use the registry
    // given above, which is read once.
    void setProfileSource(std::function<ai::ProviderProfileRegistry()> source);
    // Re-reads the document's workspace and sessions and rebuilds every view.
    void rebuild();
    // Brings the view with this tab id to the front ("catalog", "cards", "progress", "filters", "queue", "settings",
    // "coverage", "findings", "handoffs", "conflicts", "results", "stages"). False when there is no such view.
    bool showView(const QString& id);
    bool selectSession(const QString& sessionId);
    QStringList viewIds() const;
    QString currentViewId() const;
    QString statusText() const;
    QTabWidget* tabs() const { return tabs_; }

private:
    void buildViews();
    void clearViews();

    StudioDocument* doc_;
    ai::ProviderProfileRegistry registry_;
    std::function<ai::ProviderProfileRegistry()> profileSource_;
    std::unique_ptr<orch::SessionService> sessions_;
    QComboBox* session_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QLabel* status_ = nullptr;
    bool building_ = false;
};

}  // namespace mg::gui
