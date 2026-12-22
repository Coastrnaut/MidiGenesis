#pragma once
// MG-468 role task cards panel: one card per durable task of the selected session, generated from stored records only -
// assignment, region and tracks, provider profile and recorded model (mock and unrecorded models labelled), status with
// symbol and word, budget (allowed calls, attempts, reservation, reported usage, unknown usage) and last stored result.
// A role filter shows one role's cards (the MG-467 catalog selection can set it). Reads on open, session change, song
// change and Refresh; never writes, starts or sends anything. Not docked yet (shell integration seam, as MG-444/467).
#include <QString>
#include <QWidget>
#include <functional>
#include <optional>
#include <vector>

#include "document.h"
#include "midigenesis/orchestration/role_task_cards.h"
#include "midigenesis/workspace/ids.h"

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;

namespace mg::gui {

class RoleTaskCardsPanel : public QWidget {
    Q_OBJECT
public:
    explicit RoleTaskCardsPanel(StudioDocument* doc, QWidget* parent = nullptr);
    void refresh();
    // MG-2523: where the configured provider profiles are read from (at every refresh, so a new setting shows); the
    // cards then name each task's provider. Without it they show the stored profile id only.
    void setProfileSource(std::function<ai::ProviderProfileRegistry()> source);
    int sessionCount() const;
    bool selectSession(int i);
    void setRoleFilter(const QString& role);  // "" = all roles
    QString roleFilter() const;
    int cardCount() const;
    QString cardText(int i) const;  // full card text (all lines)
    QColor cardColor(int i) const;
    bool selectCard(int i);
    QString statusText() const;
    QString listingText() const { return listing_; }
    const orch::TaskCardSet& cards() const { return set_; }

signals:
    void cardActivated(const QString& taskId);  // Enter or double-click on a card

private:
    void rebuild();

    StudioDocument* doc_;
    std::function<ai::ProviderProfileRegistry()> profiles_;
    std::vector<ws::SessionId> sessions_;
    orch::TaskCardSet set_;
    QString listing_;
    QString problem_;
    bool updating_ = false;
    QComboBox* session_ = nullptr;
    QComboBox* role_ = nullptr;
    QListWidget* list_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
