#pragma once
// MG-479 per-role configuration panel for one song: choose a role (title; "native algorithms only" for roles that
// never consult a provider), its provider profile (label, kind, origin, model and whether consent is needed, in words),
// the request and output-token budget of one task, its input limit (MG-4017: MG-1375's multiple of the first request), whether its curated tools are offered, and a reason; the preview
// lists every problem, the consent statement and what changes and what stays (only this role; default, other roles and
// existing tasks unchanged). Save (Alt+S) asks for consent first when the consent rule requires it (declining stores
// nothing). Apply to a session (Alt+A) reassigns that role's unfinished tasks through the person-only reassignment after
// showing exactly which tasks change (the MG-461 handoff: consent and session budget rechecked). Nothing is sent.
// Shown in the Roles dock (Role settings tab).
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "midigenesis/orchestration/role_configuration.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class RoleConfigPanel : public QWidget {
    Q_OBJECT
public:
    using ConsentPrompt = std::function<bool(const QString& statement)>;
    RoleConfigPanel(ws::WorkspaceService& song, orch::SessionService& sessions, const ai::ProviderProfileRegistry& registry,
                    ai::ConsentPolicy policy = {}, QWidget* parent = nullptr);

    void setConsentPrompt(ConsentPrompt prompt) { consentPrompt_ = std::move(prompt); }
    bool selectRole(const QString& roleId);
    bool selectProvider(const QString& profileId);
    void setBudget(int requests, int tokens);
    void setToolsEnabled(bool on);
    bool toolsEnabled() const;                          // MG-611
    QString toolsNoteText() const;                      // MG-611: the cost note shown under the tools switch
    void setBudgetLabel(const QString& label);
    orch::RoleConfiguration configuration() const;
    QString previewText() const;
    QString statusText() const;
    bool save();
    bool applyToSession();
    void refresh();
    QStringList providerTexts() const;

private:
    void loadRole();
    void updatePreview();

    ws::WorkspaceService* song_;
    ws::WorkspaceStore* store_;
    orch::SessionService* sessions_;
    const ai::ProviderProfileRegistry* registry_;
    ai::ConsentPolicy policy_;
    std::unique_ptr<orch::RoleConfigService> service_;
    std::optional<orch::StoredRoleConfiguration> current_;
    ConsentPrompt consentPrompt_;
    QComboBox* role_ = nullptr;
    QComboBox* provider_ = nullptr;
    QLabel* model_ = nullptr;
    QSpinBox* requests_ = nullptr;
    QSpinBox* tokens_ = nullptr;
    QSpinBox* inputLimit_ = nullptr;     // MG-4017
    QLabel* inputLimitNote_ = nullptr;
    QCheckBox* tools_ = nullptr;
    QLabel* toolsNote_ = nullptr;  // MG-611 cost note
    QLineEdit* reason_ = nullptr;
    QPlainTextEdit* preview_ = nullptr;
    QPushButton* save_ = nullptr;
    QComboBox* session_ = nullptr;
    QLineEdit* budgetLabel_ = nullptr;
    QPushButton* apply_ = nullptr;
    QLabel* status_ = nullptr;
    bool loading_ = false;
};

}  // namespace mg::gui
