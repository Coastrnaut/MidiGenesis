#pragma once
// MG-462 offline fallback panel (AI composer). Lists the offline fallback offers of the song workspace as text rows
// (task or paused request, role, provider profile, what happened, blocked reason) and acts only on the person's explicit
// choice: "Continue offline" for the selected row (mg::orch::OfflineFallback::chooseOffline, user actor), "Not now"
// (clears the selection; writes nothing) and "Refresh". Nothing is sent; no generation starts; candidates are never
// touched. State is text, never colour alone. Contract: specs/462-mg-462-offline-fallback-choice/contracts/offline-fallback.md.
#include <QWidget>
#include <functional>
#include <vector>

#include "midigenesis/orchestration/offline_fallback.h"

class QLabel;
class QListWidget;
class QPushButton;

namespace mg::gui {

class OfflineFallbackPanel : public QWidget {
    Q_OBJECT
public:
    using StoreSource = std::function<mg::ws::WorkspaceStore*()>;  // the attached song workspace store, or null
    explicit OfflineFallbackPanel(StoreSource source, QWidget* parent = nullptr);

    // Re-derives the offers (read-only). Returns the number of offers listed.
    int refresh();
    // Chooses offline for the selected row. False (status says why) when nothing is selected, the offer is blocked or
    // the choice is refused.
    bool continueOffline();
    void notNow();

    QListWidget* offerList() const { return list_; }
    QPushButton* continueButton() const { return continue_; }
    QPushButton* notNowButton() const { return notNow_; }
    QPushButton* refreshButton() const { return refresh_; }
    // MG-1289: "Hand off..." opens the MG-461 handoff for the selected offer's session (every role, Offline first)
    // through the opener the studio sets. Without an opener the action is disabled and says the handoff is not
    // available here. The opener returns false when it could not open the dialog (no workspace).
    using HandoffOpener = std::function<bool(const mg::ws::SessionId& session, const QString& role)>;
    void setHandoffOpener(HandoffOpener opener);
    bool hasHandoffOpener() const { return static_cast<bool>(opener_); }
    QPushButton* handoffButton() const { return handoff_; }
    bool openHandoff();
    QString statusText() const;
    QString detailsText() const;
    const std::vector<mg::orch::OfflineFallbackOffer>& offers() const { return offers_; }

signals:
    void offlineChosen(const QString& key);
    // MG-465: the outcome of a choice for the studio alert center (assertive for refusals).
    void statusPosted(const QString& text, bool assertive);

protected:
    void showEvent(QShowEvent* e) override;

private:
    void updateDetails();
    void setStatus(const QString& s);

    StoreSource source_;
    std::vector<mg::orch::OfflineFallbackOffer> offers_;
    QLabel* intro_;
    QListWidget* list_;
    QLabel* details_;
    QPushButton *continue_, *notNow_, *refresh_;
    QPushButton* handoff_ = nullptr;
    HandoffOpener opener_;
    QLabel* status_;
};

}  // namespace mg::gui
