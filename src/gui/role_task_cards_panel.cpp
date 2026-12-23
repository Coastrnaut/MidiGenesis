// MG-468 role task cards panel.
#include "role_task_cards_panel.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>

#include "accessible_naming.h"
#include "agent_viz_style.h"
#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_catalog_view.h"
#ifdef Q_OS_MACOS
#include "mac_enter_activates.h"  // MAC-RUN-011
#endif

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

RoleTaskCardsPanel::RoleTaskCardsPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("roleTaskCardsPanel");
    setAccessibleName(tr("Role task cards"));
    auto* root = new QVBoxLayout(this);
    auto* top = new QHBoxLayout();
    auto* sessionLabel = new QLabel(tr("&Session:"), this);
    session_ = new QComboBox(this);
    session_->setObjectName("taskCardsSession");
    session_->setAccessibleName(tr("Stored session whose tasks are shown"));
    sessionLabel->setBuddy(session_);
    auto* roleLabel = new QLabel(tr("R&ole:"), this);
    role_ = new QComboBox(this);
    role_->setObjectName("taskCardsRole");
    role_->setAccessibleName(tr("Show the cards of one role"));
    roleLabel->setBuddy(role_);
    role_->addItem(tr("All roles"), QString());
    for (const auto& p : orch::builtinRoleProfiles()) role_->addItem(q(p.title), q(p.id));
    refresh_ = new QPushButton(tr("&Refresh"), this);
    refresh_->setObjectName("taskCardsRefresh");
    refresh_->setAccessibleName(tr("Read the stored tasks again"));
    top->addWidget(sessionLabel);
    top->addWidget(session_, 1);
    top->addWidget(roleLabel);
    top->addWidget(role_);
    top->addWidget(refresh_);
    root->addLayout(top);
    list_ = new QListWidget(this);
    list_->setObjectName("taskCardsList");
    list_->setAccessibleName(tr("Task cards"));
    list_->setWordWrap(true);
    list_->setSpacing(4);
    list_->setAlternatingRowColors(true);
    root->addWidget(list_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("taskCardsStatus");
    status_->setAccessibleDescription(tr("Task cards status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(refresh_, &QPushButton::clicked, this, &RoleTaskCardsPanel::refresh);
    connect(session_, &QComboBox::currentIndexChanged, this, [this](int) {
        if (!updating_) refresh();
    });
    connect(role_, &QComboBox::currentIndexChanged, this, [this](int) {
        if (!updating_) rebuild();
    });
#ifdef Q_OS_MACOS
    enterActivates(list_);  // MAC-RUN-011
#endif
    connect(list_, &QListWidget::itemActivated, this, [this](QListWidgetItem* it) { emit cardActivated(it->data(Qt::UserRole).toString()); });
    if (doc_) connect(doc_, &StudioDocument::changed, this, &RoleTaskCardsPanel::refresh);
    refresh();
    exposeLabelTextTree(this);
}

void RoleTaskCardsPanel::setProfileSource(std::function<ai::ProviderProfileRegistry()> source) {
    profiles_ = std::move(source);
    refresh();
}

void RoleTaskCardsPanel::refresh() {
    std::optional<ws::SessionId> keep;
    if (const int i = session_->currentIndex(); i >= 0 && i < static_cast<int>(sessions_.size())) keep = sessions_[static_cast<std::size_t>(i)];
    sessions_.clear();
    problem_.clear();
    set_ = {};
    auto* svc = doc_ ? doc_->workspaceService() : nullptr;
    std::vector<QString> labels;
    if (svc) {
        auto sources = orch::roleCatalogSources(*svc);
        if (sources.ok()) {
            for (const auto& s : sources.value())
                if (s.kind == orch::RoleCatalogSourceKind::Session && s.session) {
                    sessions_.push_back(*s.session);
                    labels.push_back(q(s.label));
                }
        } else {
            problem_ = tr("Stored sessions could not be listed (%1).").arg(q(sources.error().code));
        }
    }
    int pick = sessions_.empty() ? -1 : 0;  // newest first
    for (std::size_t i = 0; i < sessions_.size() && keep; ++i)
        if (sessions_[i] == *keep) pick = static_cast<int>(i);
    updating_ = true;
    session_->clear();
    for (const auto& l : labels) session_->addItem(l);
    session_->setCurrentIndex(pick);
    updating_ = false;
    if (svc && pick >= 0) {
        const std::optional<ai::ProviderProfileRegistry> configured = profiles_ ? std::optional(profiles_()) : std::nullopt;
        auto loaded = orch::roleTaskCardsFor(*svc, sessions_[static_cast<std::size_t>(pick)], configured ? &*configured : nullptr);
        if (loaded.ok())
            set_ = std::move(loaded).value();
        else
            problem_ = tr("The session could not be read (%1): %2. No cards are shown.").arg(q(loaded.error().code), q(loaded.error().message));
    }
    rebuild();
}

void RoleTaskCardsPanel::rebuild() {
    const QString role = role_->currentData().toString();
    const int keep = list_->currentRow();
    list_->clear();
    listing_.clear();
    int shown = 0;
    for (const auto& c : set_.cards) {
        if (!role.isEmpty() && q(c.role) != role) continue;
        const QString text = q(c.text()).trimmed();
        auto* it = new QListWidgetItem(text, list_);
        it->setData(Qt::UserRole, q(c.task.str()));
        it->setData(Qt::AccessibleTextRole, text);
        it->setForeground(agentVizColor(this, orch::vizCue(orch::taskStateName(c.state)).colorToken));
        listing_ += text + QStringLiteral("\n\n");
        ++shown;
    }
    list_->setAccessibleDescription(listing_);
    auto* svc = doc_ ? doc_->workspaceService() : nullptr;
    QString status;
    if (!svc)
        status = tr("Task cards exist only for sessions of a song workspace; open or create one.");
    else if (!problem_.isEmpty())
        status = problem_;
    else if (sessions_.empty())
        status = tr("This song workspace has no stored orchestration session yet.");
    else
        status = tr("%1 of %2 task card(s) shown, from stored records.").arg(shown).arg(set_.cards.size());
    status_->setText(status);
    if (list_->count() > 0) list_->setCurrentRow(keep >= 0 && keep < list_->count() ? keep : 0);
}

int RoleTaskCardsPanel::sessionCount() const { return session_->count(); }
bool RoleTaskCardsPanel::selectSession(int i) {
    if (i < 0 || i >= session_->count()) return false;
    session_->setCurrentIndex(i);
    return true;
}
void RoleTaskCardsPanel::setRoleFilter(const QString& role) {
    const int i = role_->findData(role);
    role_->setCurrentIndex(i < 0 ? 0 : i);
}
QString RoleTaskCardsPanel::roleFilter() const { return role_->currentData().toString(); }
int RoleTaskCardsPanel::cardCount() const { return list_->count(); }
QString RoleTaskCardsPanel::cardText(int i) const {
    auto* it = list_->item(i);
    return it ? it->text() : QString();
}
QColor RoleTaskCardsPanel::cardColor(int i) const {
    auto* it = list_->item(i);
    return it ? it->foreground().color() : QColor();
}
bool RoleTaskCardsPanel::selectCard(int i) {
    if (i < 0 || i >= list_->count()) return false;
    list_->setCurrentRow(i);
    return true;
}
QString RoleTaskCardsPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
