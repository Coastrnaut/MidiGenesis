#pragma once
// MG-594 contextual AI action dialog: the preview of one regenerate / vary / revise action on a selection, section or
// track, and the person's explicit "Create candidate". Every change of a field recomputes the read-only preview (exact
// counts per alternative, locked tracks left alone, route and engine; the provider route shows the payload size and
// fingerprint and is unavailable without a provider). Create is enabled only for a current, valid preview and stores
// the request and candidates that wait for approval; the song itself never changes here. Fully keyboard operable.
#include <QDialog>
#include <QString>

#include <functional>
#include <optional>

#include "midigenesis/orchestration/contextual_actions.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace mg::gui {

struct ContextProviderInfo {
    orch::ContextProviderSeam seam;  // empty = no provider available
    QString profile, model;
    bool mock = false;
    QString unavailable;  // MG-4165: why no model can be used (empty when there is a seam, or when not known)
};

class ContextActionDialog : public QDialog {
    Q_OBJECT
public:
    ContextActionDialog(ws::WorkspaceService& song, QString branch, orch::ContextActionRequest request, ContextProviderInfo provider,
                        QWidget* parent = nullptr);

    orch::ContextActionRequest request() const;
    bool refreshPreview();  // false when the preview was refused (reason in the preview text and status)
    bool createCandidates();  // false when refused or nothing was stored
    QString previewText() const;
    QString statusText() const;
    const std::optional<orch::ContextActionPreview>& preview() const { return preview_; }
    QPushButton* createButton() const { return create_; }
    QComboBox* routeBox() const { return route_; }
    QSpinBox* countBox() const { return count_; }
    // MG-4036: the send-rights question for an imported song (test hook; default: a Yes/No box, No by default) and the
    // folder of its record line (default: the studio's per-user data folder).
    using RightsRunner = std::function<bool(const QString& question)>;
    void setRightsRunner(RightsRunner runner) { rightsRunner_ = std::move(runner); }
    void setRightsRecordDir(QString dir) { rightsDir_ = std::move(dir); }
    QPlainTextEdit* wordsBox() const { return words_; }

signals:
    void created(const QString& actionId);
    void approvalsRequested();

private:
    QString storedStatusText(const orch::ContextActionView& view) const;  // MG-4048
    QString noProviderLabel() const;   // MG-4165: the route item without a model, with the reason when known
    QString noProviderStatus() const;  // MG-4165: the status line without a model, with the reason when known
    ws::WorkspaceService* song_;
    QString branch_;
    orch::ContextActionRequest base_;
    ContextProviderInfo provider_;
    std::optional<orch::ContextActionPreview> preview_;
    RightsRunner rightsRunner_;  // MG-4036
    QString rightsDir_;
    bool confirmRights(QString* why);  // MG-4036: true when nothing needs asking or the person said Yes
    std::optional<orch::UnfinishedAction> unfinished_;  // MG-4400: answers stored in the song that Approvals does not list yet
    bool listUnfinished();  // tries it (again); false: the status says why it is still not listed
    void showUnfinished();
    void openApprovals();
    QLabel* target_ = nullptr;
    QSpinBox* count_ = nullptr;
    QSpinBox* seed_ = nullptr;
    QComboBox* editKind_ = nullptr;
    QSpinBox* amount_ = nullptr;
    QPlainTextEdit* words_ = nullptr;
    QComboBox* density_ = nullptr;  // MG-2582 steering
    QComboBox* register_ = nullptr;
    QComboBox* contour_ = nullptr;
    QComboBox* route_ = nullptr;
    QPlainTextEdit* previewBox_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QPushButton* create_ = nullptr;
    QPushButton* approvals_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
