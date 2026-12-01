// MG-467 role catalog panel.
#include "role_catalog_panel.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "agent_viz_style.h"
#include "midigenesis/orchestration/agent_viz.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

RoleCatalogPanel::RoleCatalogPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("roleCatalogPanel");
    setAccessibleName(tr("Role catalog"));
    auto* root = new QVBoxLayout(this);
    auto* top = new QHBoxLayout();
    auto* sourceLabel = new QLabel(tr("&Statuses from:"), this);
    source_ = new QComboBox(this);
    source_->setObjectName("roleCatalogSource");
    source_->setAccessibleName(tr("Stored session the role statuses come from"));
    sourceLabel->setBuddy(source_);
    top->addWidget(sourceLabel);
    top->addWidget(source_, 1);
    refresh_ = new QPushButton(tr("&Refresh"), this);
    refresh_->setObjectName("roleCatalogRefresh");
    refresh_->setAccessibleName(tr("Read the stored role work again"));
    top->addWidget(refresh_);
    root->addLayout(top);
    roles_ = new QListWidget(this);
    roles_->setObjectName("roleCatalogList");
    roles_->setAccessibleName(tr("Roles with their status"));
    root->addWidget(roles_, 2);
    detail_ = new QPlainTextEdit(this);
    detail_->setObjectName("roleCatalogDetail");
    detail_->setAccessibleName(tr("Contract and capabilities of the selected role"));
    detail_->setReadOnly(true);
    detail_->setTabChangesFocus(true);
    root->addWidget(detail_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("roleCatalogStatus");
    status_->setAccessibleDescription(tr("Role catalog status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(refresh_, &QPushButton::clicked, this, &RoleCatalogPanel::refresh);
    connect(source_, &QComboBox::currentIndexChanged, this, [this](int) {
        if (!updating_) rebuild();
    });
    connect(roles_, &QListWidget::currentRowChanged, this, [this](int r) { showRole(r); });
    if (doc_) connect(doc_, &StudioDocument::changed, this, &RoleCatalogPanel::refresh);
    refresh();
    exposeLabelTextTree(this);
}

void RoleCatalogPanel::refresh() {
    // Keep the chosen source (by kind and session id) across re-reads.
    orch::RoleCatalogSource keep;
    bool hadChoice = false;
    if (const int i = source_->currentIndex(); i >= 0 && i < static_cast<int>(sources_.size())) {
        keep = sources_[static_cast<std::size_t>(i)];
        hadChoice = true;
    }
    sources_.clear();
    auto* svc = doc_ ? doc_->workspaceService() : nullptr;
    QString problem;
    if (svc) {
        auto s = orch::roleCatalogSources(*svc);
        if (s.ok())
            sources_ = std::move(s).value();
        else
            problem = tr("Stored sessions could not be listed (%1).").arg(q(s.error().code));
    }
    if (sources_.empty()) sources_.push_back(orch::RoleCatalogSource{orch::RoleCatalogSourceKind::None, std::nullopt, "No session", {}});
    int pick = -1;
    for (std::size_t i = 0; i < sources_.size() && hadChoice; ++i)
        if (sources_[i].kind == keep.kind && sources_[i].session == keep.session) pick = static_cast<int>(i);
    if (pick < 0) {  // newest durable session, else the composer session, else none
        for (std::size_t i = 0; i < sources_.size() && pick < 0; ++i)
            if (sources_[i].kind == orch::RoleCatalogSourceKind::Session) pick = static_cast<int>(i);
        for (std::size_t i = 0; i < sources_.size() && pick < 0; ++i)
            if (sources_[i].kind == orch::RoleCatalogSourceKind::ComposerSession) pick = static_cast<int>(i);
        if (pick < 0) pick = 0;
    }
    updating_ = true;
    source_->clear();
    for (const auto& s : sources_) source_->addItem(q(s.label));
    source_->setCurrentIndex(pick);
    updating_ = false;
    rebuild();
    if (!problem.isEmpty()) status_->setText(problem + QLatin1Char(' ') + status_->text());
}

void RoleCatalogPanel::rebuild() {
    const int i = source_->currentIndex();
    const orch::RoleCatalogSource src = (i >= 0 && i < static_cast<int>(sources_.size())) ? sources_[static_cast<std::size_t>(i)]
                                                                                          : orch::RoleCatalogSource{};
    auto* svc = doc_ ? doc_->workspaceService() : nullptr;
    catalog_ = svc ? orch::roleCatalogFor(*svc, src) : orch::buildRoleCatalog(nullptr, src);
    const int keepRow = roles_->currentRow();
    roles_->clear();
    for (const auto& e : catalog_.entries) {
        auto* item = new QListWidgetItem(q(e.line()), roles_);
        item->setForeground(agentVizColor(this, orch::vizCue(orch::roleCatalogStatusWord(e.status)).colorToken));
        item->setData(Qt::AccessibleTextRole, q(e.line()));
        item->setToolTip(q(e.countsText()));
    }
    listing_ = q(catalog_.text());
    roles_->setAccessibleDescription(listing_);
    QString status;
    if (!svc)
        status = tr("Capabilities of the 20 roles. Role work is recorded only in a song workspace; open or create one to see statuses.");
    else if (!catalog_.problemCode.empty())
        status = tr("The stored session could not be read (%1): %2. Every status is unknown.").arg(q(catalog_.problemCode), q(catalog_.problemMessage));
    else
        status = tr("Statuses from %1: %2 available, %3 assigned, %4 skipped, %5 completed, %6 contract only.")
                     .arg(q(catalog_.source.label))
                     .arg(catalog_.countWithStatus(orch::RoleCatalogStatus::Available))
                     .arg(catalog_.countWithStatus(orch::RoleCatalogStatus::Assigned))
                     .arg(catalog_.countWithStatus(orch::RoleCatalogStatus::Skipped))
                     .arg(catalog_.countWithStatus(orch::RoleCatalogStatus::Completed))
                     .arg(catalog_.countWithStatus(orch::RoleCatalogStatus::ContractOnly));
    status_->setText(status);
    if (roles_->count() > 0) roles_->setCurrentRow(keepRow >= 0 && keepRow < roles_->count() ? keepRow : 0);
    showRole(roles_->currentRow());
}

void RoleCatalogPanel::showRole(int row) {
    if (row < 0 || row >= static_cast<int>(catalog_.entries.size())) {
        detail_->setPlainText(QString());
        return;
    }
    detail_->setPlainText(q(catalog_.entries[static_cast<std::size_t>(row)].detail()));
}

int RoleCatalogPanel::sourceCount() const { return source_->count(); }
QString RoleCatalogPanel::sourceLabel(int i) const { return source_->itemText(i); }
bool RoleCatalogPanel::selectSource(int i) {
    if (i < 0 || i >= source_->count()) return false;
    source_->setCurrentIndex(i);
    return true;
}
int RoleCatalogPanel::roleCount() const { return roles_->count(); }
QString RoleCatalogPanel::roleText(int row) const {
    auto* it = roles_->item(row);
    return it ? it->text() : QString();
}
QColor RoleCatalogPanel::roleColor(int row) const {
    auto* it = roles_->item(row);
    return it ? it->foreground().color() : QColor();
}
bool RoleCatalogPanel::selectRole(int row) {
    if (row < 0 || row >= roles_->count()) return false;
    roles_->setCurrentRow(row);
    return true;
}
QString RoleCatalogPanel::detailText() const { return detail_->toPlainText(); }
QString RoleCatalogPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
