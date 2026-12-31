#pragma once
// MG-465 composer tabs: places the composer panels of MG-447..MG-461 (which take a song workspace or session at
// construction) in the Studio 2.0 AI composer dock. ComposerServicesProvider owns, per attached song workspace, the
// session service, request journal and the variant, run-policy and session-control services those panels share; it is
// rebuilt when the document attaches another workspace (generation counter). WorkspacePanelHost creates its panel the
// first time it is shown with a workspace open (and again after the workspace changed); until then it shows a text
// placeholder naming what to open. Session-bound panels are bound to the latest song session that is not completed or
// cancelled. Contract: specs/465-mg-465-composer-accessibility/contracts/composer-access.md.
#include <QObject>
#include <QWidget>
#include <functional>
#include <memory>
#include <optional>

#include "midigenesis/orchestration/run_policy.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

class QLabel;
class QVBoxLayout;

namespace mg::gui {

struct ComposerServices {
    explicit ComposerServices(ws::WorkspaceService& song);
    ws::WorkspaceService& song;
    orch::SessionService sessions;
    ws::RequestJournal journal;
    orch::VariantJobService variants;
    orch::RunPolicyService policy;
    orch::SessionControls controls;
    // The most recently created session that is not completed or cancelled.
    std::optional<ws::SessionId> latestOpenSession();
};

class ComposerServicesProvider : public QObject {
    Q_OBJECT
public:
    using WorkspaceSource = std::function<ws::WorkspaceService*()>;
    ComposerServicesProvider(WorkspaceSource source, QObject* parent = nullptr);
    ~ComposerServicesProvider() override;
    // Services of the currently attached workspace (rebuilt when it changed), or null without one.
    ComposerServices* services();
    // MG-4707 FR-003: the open song's save status; the services' request journal refuses a new paid intent
    // (ws.journal.persistence) while it reports a failure. Set before the first services() call.
    using TrackerSource = std::function<const ws::SaveTracker*()>;
    void setSaveTrackerSource(TrackerSource source) { trackerSource_ = std::move(source); }
    int generation() const { return generation_; }

private:
    WorkspaceSource source_;
    TrackerSource trackerSource_;  // MG-4707
    ws::WorkspaceService* for_ = nullptr;
    std::unique_ptr<ComposerServices> services_;
    int generation_ = 0;
};

class WorkspacePanelHost : public QWidget {
    Q_OBJECT
public:
    using Factory = std::function<QWidget*(ComposerServices&, QWidget* parent)>;
    WorkspacePanelHost(const QString& what, Factory factory, ComposerServicesProvider* provider, QWidget* parent = nullptr);
    // Creates (or recreates after a workspace change) the panel when a workspace is open; returns it or null.
    QWidget* ensurePanel();
    QWidget* panel() const { return panel_; }
    QString placeholderText() const;

protected:
    void showEvent(QShowEvent* e) override;

private:
    QString what_;
    Factory factory_;
    ComposerServicesProvider* provider_;
    QVBoxLayout* layout_;
    QLabel* placeholder_;
    QWidget* panel_ = nullptr;
    int generation_ = -1;
};

}  // namespace mg::gui
