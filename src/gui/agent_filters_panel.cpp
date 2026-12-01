// MG-477 agent filters panel.
#include "agent_filters_panel.h"

#include <utility>

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
constexpr int kValueRole = Qt::UserRole + 1;
}  // namespace

AgentFiltersPanel::AgentFiltersPanel(orch::SessionService& sessions, const ai::ProviderProfileRegistry* registry, QWidget* parent)
    : QWidget(parent), sessions_(&sessions), registry_(registry) {
    setObjectName("agentFiltersPanel");
    setAccessibleName(tr("Role task filters"));
    auto* root = new QVBoxLayout(this);
    auto* grid = new QGridLayout();
    for (auto f : orch::allAgentFacets()) {
        const auto i = static_cast<int>(f);
        auto* title = new QLabel(q(std::string(orch::agentFacetTitle(f))), this);
        auto* list = new QListWidget(this);
        list->setAccessibleName(tr("Filter by %1: each choice shows how many tasks it would show; Space selects or clears it")
                                    .arg(q(std::string(orch::agentFacetName(f)))));
        list->setSelectionMode(QAbstractItemView::SingleSelection);
        title->setBuddy(list);
        grid->addWidget(title, 0, i);
        grid->addWidget(list, 1, i);
        lists_[static_cast<std::size_t>(i)] = list;
        connect(list, &QListWidget::itemChanged, this, [this, f](QListWidgetItem* item) {
            if (rebuilding_) return;
            const std::string v = item->data(kValueRole).toString().toStdString();
            const bool on = item->checkState() == Qt::Checked;
            if (on != (filter_.of(f).count(v) > 0)) filter_.toggle(f, v);
            apply();
        });
    }
    lists_[0]->setObjectName("agentFiltersRole");
    lists_[1]->setObjectName("agentFiltersSection");
    lists_[2]->setObjectName("agentFiltersTrack");
    lists_[3]->setObjectName("agentFiltersStatus");
    lists_[4]->setObjectName("agentFiltersProvider");
    root->addLayout(grid, 1);
    summary_ = new QLabel(this);
    summary_->setObjectName("agentFiltersSummary");
    summary_->setWordWrap(true);
    root->addWidget(summary_);
    results_ = new QTreeWidget(this);
    results_->setObjectName("agentFiltersResults");
    results_->setAccessibleName(tr("Role tasks shown by the filters"));
    results_->setHeaderLabels({tr("Role"), tr("Task"), tr("Region"), tr("Tracks"), tr("Status"), tr("Provider")});
    results_->setRootIsDecorated(false);
    results_->setAllColumnsShowFocus(true);
    root->addWidget(results_, 2);
    notes_ = new QLabel(this);
    notes_->setObjectName("agentFiltersNotes");
    notes_->setAccessibleDescription(tr("Sessions that could not be read"));
    notes_->setWordWrap(true);
    root->addWidget(notes_);
    auto* buttons = new QHBoxLayout();
    clear_ = new QPushButton(tr("Clear filters (Alt+L)"), this);
    clear_->setObjectName("agentFiltersClear");
    clear_->setAccessibleName(tr("Clear every filter and show all tasks"));
    refresh_ = new QPushButton(tr("Refresh (Alt+U)"), this);
    refresh_->setObjectName("agentFiltersRefresh");
    refresh_->setAccessibleName(tr("Read the role tasks again, keeping the filters"));
    buttons->addWidget(clear_);
    buttons->addWidget(refresh_);
    buttons->addStretch(1);
    root->addLayout(buttons);
    const std::pair<QPushButton*, QKeySequence> keys[] = {{clear_, QKeySequence(Qt::ALT | Qt::Key_L)}, {refresh_, QKeySequence(Qt::ALT | Qt::Key_U)}};
    for (const auto& [b, k] : keys) {
        auto* sc = new QShortcut(k, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(sc, &QShortcut::activated, b, [b] { if (b->isEnabled()) b->click(); });
        b->setAccessibleDescription(tr("Shortcut %1").arg(k.toString(QKeySequence::NativeText)));
    }
    connect(clear_, &QPushButton::clicked, this, [this] { clearFilters(); });
    connect(refresh_, &QPushButton::clicked, this, [this] { refresh(); });
    // Tab order: the five facets left to right, then the results and the buttons.
    QWidget* prev = lists_[0];
    for (std::size_t i = 1; i < lists_.size(); ++i) {
        setTabOrder(prev, lists_[i]);
        prev = lists_[i];
    }
    setTabOrder(prev, results_);
    setTabOrder(results_, clear_);
    setTabOrder(clear_, refresh_);
    exposeLabelTextTree(this);
    refresh();
}

void AgentFiltersPanel::refresh() {
    auto r = orch::loadAgentRecords(*sessions_);
    if (!r.ok()) {
        records_ = {};
        notes_->setText(tr("The role tasks could not be read: %1").arg(q(r.error().message)));
    } else {
        records_ = std::move(r).take();
        QStringList n;
        for (const auto& s : records_.notes) n << q(s);
        notes_->setText(n.join("\n"));
    }
    apply();
}

void AgentFiltersPanel::clearFilters() {
    filter_.clear();
    apply();
}

void AgentFiltersPanel::apply() {
    const auto res = orch::applyAgentFilter(records_.records, filter_, registry_);
    rebuildFacets(res);
    results_->clear();
    for (const auto& rec : res.visible) {
        QString tracks = tr("all tracks");
        if (!rec.tracks.empty()) {
            QStringList t;
            for (const auto& x : rec.tracks) t << q(x);
            tracks = t.join(", ");
        }
        auto* item = new QTreeWidgetItem(results_, {q(rec.roleTitle), q(rec.key), q(rec.regionText()), tracks, q(orch::taskStateWords(rec.state)),
                                                    q(orch::providerLabel(rec.providerProfile, registry_))});
        item->setData(0, Qt::AccessibleTextRole, q(rec.text()));
    }
    const QString s = q(res.summary());
    summary_->setText(s);
    summary_->setAccessibleName(s);
    summary_->setAccessibleDescription(tr("Filter result"));
}

void AgentFiltersPanel::rebuildFacets(const orch::AgentFilterResult& r) {
    rebuilding_ = true;
    for (auto f : orch::allAgentFacets()) {
        auto* list = lists_[static_cast<std::size_t>(f)];
        const auto& values = r.facets[static_cast<std::size_t>(f)].values;
        // Same choices as shown: update texts and marks in place (the item being toggled stays alive).
        bool same = list->count() == static_cast<int>(values.size());
        for (int i = 0; same && i < list->count(); ++i) same = list->item(i)->data(kValueRole).toString() == q(values[static_cast<std::size_t>(i)].value);
        const QString current = list->currentItem() ? list->currentItem()->data(kValueRole).toString() : QString();
        if (!same) list->clear();
        int keep = -1;
        for (std::size_t i = 0; i < values.size(); ++i) {
            const auto& v = values[i];
            QListWidgetItem* item = same ? list->item(static_cast<int>(i)) : new QListWidgetItem(list);
            item->setText(QStringLiteral("%1 (%2)").arg(q(v.label)).arg(v.count));
            item->setData(kValueRole, q(v.value));
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
            item->setCheckState(v.selected ? Qt::Checked : Qt::Unchecked);
            item->setData(Qt::AccessibleTextRole, v.selected ? tr("%1, selected").arg(item->text()) : item->text());
            if (q(v.value) == current) keep = static_cast<int>(i);
        }
        if (!same) {
            if (keep >= 0) list->setCurrentRow(keep);
            else if (list->count() > 0) list->setCurrentRow(0);
        }
    }
    rebuilding_ = false;
}

int AgentFiltersPanel::visibleCount() const { return results_->topLevelItemCount(); }
int AgentFiltersPanel::totalCount() const { return static_cast<int>(records_.records.size()); }
QString AgentFiltersPanel::summaryText() const { return summary_->text(); }

QStringList AgentFiltersPanel::rowTexts() const {
    QStringList out;
    for (int i = 0; i < results_->topLevelItemCount(); ++i) out << results_->topLevelItem(i)->data(0, Qt::AccessibleTextRole).toString();
    return out;
}

QStringList AgentFiltersPanel::choiceTexts(orch::AgentFacet f) const {
    QStringList out;
    auto* list = lists_[static_cast<std::size_t>(f)];
    for (int i = 0; i < list->count(); ++i) out << list->item(i)->data(Qt::AccessibleTextRole).toString();
    return out;
}

bool AgentFiltersPanel::toggleChoice(orch::AgentFacet f, const QString& value) {
    auto* list = lists_[static_cast<std::size_t>(f)];
    for (int i = 0; i < list->count(); ++i) {
        auto* item = list->item(i);
        if (item->data(kValueRole).toString() == value) {
            item->setCheckState(item->checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked);
            return true;
        }
    }
    return false;
}

QListWidget* AgentFiltersPanel::facetList(orch::AgentFacet f) const { return lists_[static_cast<std::size_t>(f)]; }

}  // namespace mg::gui
