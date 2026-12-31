// MG-479 per-role configuration panel.
#include "role_config_panel.h"

#include <utility>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QSpinBox>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/task_assignment.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

RoleConfigPanel::RoleConfigPanel(ws::WorkspaceService& song, orch::SessionService& sessions, const ai::ProviderProfileRegistry& registry,
                                 ai::ConsentPolicy policy, QWidget* parent)
    : QWidget(parent), song_(&song), store_(&song.store()), sessions_(&sessions), registry_(&registry), policy_(policy),
      service_(std::make_unique<orch::RoleConfigService>(song.store())) {
    setObjectName("roleConfigPanel");
    setAccessibleName(tr("Role settings for this song"));
    consentPrompt_ = [this](const QString& statement) {
        return QMessageBox::question(this, tr("Consent needed"), statement + "\n\n" + tr("Do you agree?"), QMessageBox::Yes | QMessageBox::No,
                                     QMessageBox::No) == QMessageBox::Yes;
    };
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    role_ = new QComboBox(this);
    role_->setObjectName("roleConfigRole");
    role_->setAccessibleDescription(tr("The role whose provider, budget and tools you change."));  // MG-608
    role_->setAccessibleName(tr("Role to configure"));
    for (const auto& p : orch::builtinRoleProfiles())
        role_->addItem(p.mayUseProvider ? q(p.title) : tr("%1 (native algorithms only)").arg(q(p.title)), q(p.id));
    form->addRow(tr("&Role"), role_);
    provider_ = new QComboBox(this);
    provider_->setObjectName("roleConfigProvider");
    provider_->setAccessibleDescription(tr("Offline, or a provider profile you set up; nothing is sent until you agree."));  // MG-608
    provider_->setAccessibleName(tr("Provider and model for this role"));
    for (const auto& p : registry_->all()) {
        QString text;
        if (p.kind == ai::ProviderKind::Offline) {
            text = tr("Offline (native algorithms) - this role sends nothing");
        } else {
            const bool consent = ai::consentRequired(p.kind, p.caps.remote, policy_);
            text = tr("%1 - %2%3, model %4 - %5")
                       .arg(p.label.empty() ? q(ai::providerKindName(p.kind)) : q(p.label), q(ai::providerKindName(p.kind)),
                            p.origin.empty() ? QString() : tr(" at %1").arg(q(p.origin)), q(p.model),
                            consent ? tr("needs your consent") : tr("no consent needed under the current setting"));
        }
        provider_->addItem(text, p.kind == ai::ProviderKind::Offline ? QString(orch::kOfflineProfile) : q(p.id));
    }
    form->addRow(tr("&Provider"), provider_);
    model_ = new QLabel(this);
    model_->setObjectName("roleConfigModel");
    model_->setAccessibleDescription(tr("Model of the chosen provider profile"));
    form->addRow(tr("Model"), model_);
    requests_ = new QSpinBox(this);
    requests_->setObjectName("roleConfigRequests");
    requests_->setAccessibleDescription(tr("How many requests one task of this role may make."));  // MG-608
    requests_->setAccessibleName(tr("Provider requests per task"));
    requests_->setRange(0, orch::kMaxRoleTaskRequests);
    form->addRow(tr("Re&quests per task"), requests_);
    tokens_ = new QSpinBox(this);
    tokens_->setObjectName("roleConfigTokens");
    tokens_->setAccessibleDescription(tr("Longest answer per request; 0 uses the role default."));  // MG-608
    tokens_->setAccessibleName(tr("Output tokens per request, 0 for the role default"));
    tokens_->setRange(0, orch::kMaxRoleOutputTokens);
    tokens_->setSpecialValueText(tr("role default"));
    form->addRow(tr("Output to&kens"), tokens_);
    // MG-4017: the limit of MG-1375. The field goes past the highest limit, so that a number out of range is refused in the preview
    // instead of being changed without a word.
    inputLimit_ = new QSpinBox(this);
    inputLimit_->setObjectName("roleConfigInputLimit");
    inputLimit_->setAccessibleName(tr("Input limit of the role, as a multiple of its first request, 0 for no limit"));
    inputLimit_->setRange(0, 999);
    inputLimit_->setSpecialValueText(tr("no limit"));
    inputLimit_->setSuffix(tr(" times the first request"));
    form->addRow(tr("Input &limit"), inputLimit_);
    inputLimitNote_ = new QLabel(tr("Counts when the role uses its musical tools: each further request then sends the whole conversation again. "
                                    "The role stops before a request that would pass the limit. Answers that were already paid for stay, and the "
                                    "rest of its work is done offline."),
                                 this);
    inputLimitNote_->setObjectName("roleConfigInputLimitNote");
    inputLimitNote_->setWordWrap(true);
    inputLimit_->setAccessibleDescription(inputLimitNote_->text());
    form->addRow(inputLimitNote_);
    tools_ = new QCheckBox(tr("Offer the role's curated musical tools (propose only)"), this);
    tools_->setObjectName("roleConfigTools");
    tools_->setAccessibleName(tools_->text());
    form->addRow(tools_);
    // MG-611: tools are on by default for tool-capable providers; the note states the cost.
    toolsNote_ = new QLabel(tr("On by default with a provider that supports tools; untick and save to switch this role off. "
                               "More requests, about 2x the cost."),
                            this);
    toolsNote_->setObjectName("roleConfigToolsNote");
    toolsNote_->setWordWrap(true);
    tools_->setAccessibleDescription(toolsNote_->text());  // MG-608: the cost note is read with the switch
    form->addRow(toolsNote_);
    reason_ = new QLineEdit(this);
    reason_->setObjectName("roleConfigReason");
    reason_->setAccessibleDescription(tr("Saved with the change in the song's history."));  // MG-608
    reason_->setAccessibleName(tr("Reason for the change (optional)"));
    form->addRow(tr("Reas&on"), reason_);
    session_ = new QComboBox(this);
    session_->setObjectName("roleConfigSession");
    session_->setAccessibleDescription(tr("Apply reassigns this session's unfinished tasks of the role."));  // MG-608
    session_->setAccessibleName(tr("Session whose unfinished tasks of this role would be reassigned"));
    form->addRow(tr("Sess&ion"), session_);
    budgetLabel_ = new QLineEdit(this);
    budgetLabel_->setObjectName("roleConfigBudgetLabel");
    budgetLabel_->setAccessibleDescription(tr("The name of the session budget; Apply charges the reassigned tasks' requests to it."));  // MG-608
    budgetLabel_->setAccessibleName(tr("Session budget that provider requests of the applied tasks are charged to"));
    form->addRow(tr("Session &budget"), budgetLabel_);
    root->addLayout(form);
    preview_ = new QPlainTextEdit(this);
    preview_->setObjectName("roleConfigPreview");
    preview_->setAccessibleDescription(tr("Read-only summary of what Save or Apply would change."));  // MG-608
    preview_->setAccessibleName(tr("What saving would change and what stays the same"));
    preview_->setReadOnly(true);
    preview_->setTabChangesFocus(true);
    root->addWidget(preview_, 1);
    auto* buttons = new QHBoxLayout();
    save_ = new QPushButton(tr("Save for this song (Alt+S)"), this);
    save_->setObjectName("roleConfigSave");
    save_->setAccessibleName(tr("Save this role's settings for this song"));
    apply_ = new QPushButton(tr("Apply to unfinished tasks (Alt+A)"), this);
    apply_->setObjectName("roleConfigApply");
    apply_->setAccessibleName(tr("Apply the saved settings to this role's unfinished tasks in the chosen session"));
    buttons->addWidget(save_);
    buttons->addWidget(apply_);
    buttons->addStretch(1);
    root->addLayout(buttons);
    status_ = new QLabel(this);
    status_->setObjectName("roleConfigStatus");
    status_->setAccessibleDescription(tr("Role settings status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    const std::pair<QPushButton*, QKeySequence> keys[] = {{save_, QKeySequence(Qt::ALT | Qt::Key_S)}, {apply_, QKeySequence(Qt::ALT | Qt::Key_A)}};
    for (const auto& [b, k] : keys) {
        auto* sc = new QShortcut(k, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(sc, &QShortcut::activated, b, [b] { if (b->isEnabled()) b->click(); });
        b->setAccessibleDescription(tr("Shortcut %1").arg(k.toString(QKeySequence::NativeText)));
    }
    connect(save_, &QPushButton::clicked, this, [this] { save(); });
    connect(apply_, &QPushButton::clicked, this, [this] { applyToSession(); });
    connect(role_, &QComboBox::currentIndexChanged, this, [this] { loadRole(); });
    connect(provider_, &QComboBox::currentIndexChanged, this, [this] {
        if (!loading_) {  // MG-611: a tool-capable profile turns the role's tools on by default; offline turns them off
            const auto* p = registry_->find(provider_->currentData().toString().toStdString());
            const bool capable = p && p->kind != ai::ProviderKind::Offline && p->caps.toolUse &&
                                 !orch::roleToolNames(role_->currentData().toString().toStdString()).empty();
            tools_->setChecked(capable);
            // MG-1313: 0 requests now means offline in a run, so choosing an AI doesn't leave the 0 of "offline" behind.
            const bool ai = p && p->kind != ai::ProviderKind::Offline;
            if (!ai) requests_->setValue(0), tokens_->setValue(0);
            else if (requests_->value() == 0) requests_->setValue(orch::kDefaultRoleToolTurns);
        }
        updatePreview();
    });
    connect(requests_, &QSpinBox::valueChanged, this, [this] { updatePreview(); });
    connect(tokens_, &QSpinBox::valueChanged, this, [this] { updatePreview(); });
    connect(inputLimit_, &QSpinBox::valueChanged, this, [this] { updatePreview(); });
    connect(tools_, &QCheckBox::toggled, this, [this] { updatePreview(); });
    exposeLabelTextTree(this);
    refresh();
}

void RoleConfigPanel::refresh() {
    session_->clear();
    auto list = sessions_->list();
    if (list.ok())
        for (const auto& s : list.value())
            session_->addItem(tr("Session %1 (%2)").arg(q(s.id.str()), q(std::string(ws::sessionStatusName(s.status)))), q(s.id.str()));
    loadRole();
}

void RoleConfigPanel::loadRole() {
    loading_ = true;
    const std::string role = role_->currentData().toString().toStdString();
    auto cur = service_->current(role);
    current_ = cur.ok() ? cur.value() : std::nullopt;
    const orch::RoleConfiguration c = current_ ? current_->config : orch::defaultRoleConfiguration(role);
    const int idx = provider_->findData(q(c.providerProfile));
    if (idx >= 0) provider_->setCurrentIndex(idx);
    requests_->setValue(c.budget.maxRequests);
    tokens_->setValue(c.budget.maxOutputTokens);
    inputLimit_->setValue(c.budget.maxLoopInputMultiple);
    tools_->setChecked(c.settings.toolsEnabled);
    loading_ = false;
    if (!cur.ok()) status_->setText(tr("The saved settings could not be read: %1").arg(q(cur.error().message)));
    else if (current_ && idx < 0)
        status_->setText(tr("The saved provider profile %1 is not configured on this computer; choose again.").arg(q(c.providerProfile)));
    else
        status_->setText(current_ ? tr("%1: saved version %2.").arg(role_->currentText()).arg(current_->version)
                                  : tr("%1: nothing is saved for this role. It follows the run.").arg(role_->currentText()));
    updatePreview();
}

orch::RoleConfiguration RoleConfigPanel::configuration() const {
    orch::RoleConfiguration c;
    c.role = role_->currentData().toString().toStdString();
    c.providerProfile = provider_->currentData().toString().toStdString();
    const auto* p = registry_->find(c.providerProfile);
    c.model = (p && p->kind != ai::ProviderKind::Offline) ? p->model : std::string();
    c.budget.maxRequests = requests_->value();
    c.budget.maxOutputTokens = tokens_->value();
    if (p && p->kind != ai::ProviderKind::Offline) c.budget.maxLoopInputMultiple = inputLimit_->value();  // MG-4017; an offline role has none
    c.settings.toolsEnabled = tools_->isChecked();
    return c;
}

void RoleConfigPanel::updatePreview() {
    if (loading_) return;
    const auto c = configuration();
    const auto* p = registry_->find(c.providerProfile);
    inputLimit_->setEnabled(p && p->kind != ai::ProviderKind::Offline);
    model_->setText(c.model.empty() ? tr("none (native algorithms)") : q(c.model));
    model_->setAccessibleName(tr("Model: %1").arg(model_->text()));
    const auto pv = orch::previewRoleConfiguration(c, current_, *registry_, policy_);
    preview_->setPlainText(q(pv.text()));
    save_->setEnabled(pv.ok() && !pv.unchanged && !store_->readOnly());
    apply_->setEnabled(current_.has_value() && session_->count() > 0 && !store_->readOnly());
}

QString RoleConfigPanel::previewText() const { return preview_->toPlainText(); }
QString RoleConfigPanel::statusText() const { return status_->text(); }

QStringList RoleConfigPanel::providerTexts() const {
    QStringList out;
    for (int i = 0; i < provider_->count(); ++i) out << provider_->itemText(i);
    return out;
}

bool RoleConfigPanel::selectRole(const QString& roleId) {
    const int i = role_->findData(roleId);
    if (i < 0) return false;
    role_->setCurrentIndex(i);
    loadRole();
    return true;
}

bool RoleConfigPanel::selectProvider(const QString& profileId) {
    const int i = provider_->findData(profileId);
    if (i < 0) return false;
    provider_->setCurrentIndex(i);
    updatePreview();
    return true;
}

void RoleConfigPanel::setBudget(int requests, int tokens) {
    requests_->setValue(requests);
    tokens_->setValue(tokens);
}

void RoleConfigPanel::setToolsEnabled(bool on) { tools_->setChecked(on); }
bool RoleConfigPanel::toolsEnabled() const { return tools_->isChecked(); }
QString RoleConfigPanel::toolsNoteText() const { return toolsNote_->text(); }
void RoleConfigPanel::setBudgetLabel(const QString& label) { budgetLabel_->setText(label); }

bool RoleConfigPanel::save() {
    const auto c = configuration();
    const auto pv = orch::previewRoleConfiguration(c, current_, *registry_, policy_);
    bool consent = false;
    if (pv.ok() && pv.consentRequired) {
        consent = consentPrompt_ && consentPrompt_(q(pv.consentStatement));
        if (!consent) {
            status_->setText(tr("Not saved: consent was not given. Nothing was stored."));
            return false;
        }
    }
    auto r = service_->save(c, current_ ? current_->version : 0, orch::TaskActor::user(), consent, *registry_, policy_, reason_->text().toStdString());
    if (!r.ok()) {
        status_->setText(tr("Not saved: %1").arg(q(r.error().message)));
        return false;
    }
    reason_->clear();
    loadRole();
    status_->setText(tr("Saved %1 settings as version %2. A new run takes these settings. Existing tasks keep their provider until you apply.")
                         .arg(role_->currentText())
                         .arg(r.value().version));
    return true;
}

bool RoleConfigPanel::applyToSession() {
    if (!current_) {
        status_->setText(tr("Save settings for this role first."));
        return false;
    }
    auto sid = ws::SessionId::parse(session_->currentData().toString().toStdString());
    if (!sid.ok()) {
        status_->setText(tr("Choose a session."));
        return false;
    }
    const std::string budget = budgetLabel_->text().toStdString();
    auto plan = orch::planRoleApply(*song_, *sessions_, sid.value(), current_->config, budget);
    bool consent = false;
    if (plan.ok() && plan.value().consentRequired && plan.value().changes() > 0) {
        const auto pv = orch::previewRoleConfiguration(current_->config, std::nullopt, *registry_, policy_);
        const QString what = plan.ok() ? q(plan.value().text()) : QString();
        consent = consentPrompt_ && consentPrompt_(q(pv.consentStatement) + "\n" + what);
        if (!consent) {
            status_->setText(tr("Not applied: consent was not given. No task changed."));
            return false;
        }
    }
    orch::RoleConfigApplier applier(*song_, *sessions_);
    auto r = applier.apply(sid.value(), current_->config.role, current_->version, orch::TaskActor::user(), consent, *registry_, policy_, budget);
    if (!r.ok()) {
        status_->setText(tr("Not applied: %1").arg(q(r.error().message)));
        return false;
    }
    status_->setText(tr("Applied: %1 task(s) reassigned. Nothing was sent.").arg(r.value().changes()));
    preview_->setPlainText(q(r.value().text()));
    return true;
}

}  // namespace mg::gui
