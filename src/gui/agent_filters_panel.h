#pragma once
// MG-477 agent filters panel: five checkable facet lists (role, section, track, status, provider), each choice read as
// "label (count)" where the count is how many tasks choosing it would show; a result list of every visible durable
// agent task as text rows; a summary sentence "Showing V of M tasks" that always equals the row count. Space toggles
// the focused choice, Alt+L clears every filter, Alt+U reads the records again (selections kept). Nothing is written,
// sent or started. Shown in the Roles dock (Filters tab).
#include <QString>
#include <QStringList>
#include <QWidget>

#include <array>
#include <vector>

#include "midigenesis/orchestration/agent_filters.h"

class QLabel;
class QListWidget;
class QPushButton;
class QTreeWidget;

namespace mg::gui {

class AgentFiltersPanel : public QWidget {
    Q_OBJECT
public:
    AgentFiltersPanel(orch::SessionService& sessions, const ai::ProviderProfileRegistry* registry = nullptr, QWidget* parent = nullptr);

    void refresh();          // re-read durable records, keep selections
    void clearFilters();
    int visibleCount() const;   // rows in the result list
    int totalCount() const;
    QString summaryText() const;
    QStringList rowTexts() const;
    QStringList choiceTexts(orch::AgentFacet f) const;
    bool toggleChoice(orch::AgentFacet f, const QString& value);  // as Space on that choice
    QListWidget* facetList(orch::AgentFacet f) const;
    const orch::AgentFilter& filter() const { return filter_; }

private:
    void apply();
    void rebuildFacets(const orch::AgentFilterResult& r);

    orch::SessionService* sessions_;
    const ai::ProviderProfileRegistry* registry_;
    orch::AgentRecordSet records_;
    orch::AgentFilter filter_;
    std::array<QListWidget*, orch::kAgentFacetCount> lists_{};
    QTreeWidget* results_ = nullptr;
    QLabel* summary_ = nullptr;
    QLabel* notes_ = nullptr;
    QPushButton* clear_ = nullptr;
    QPushButton* refresh_ = nullptr;
    bool rebuilding_ = false;
};

}  // namespace mg::gui
