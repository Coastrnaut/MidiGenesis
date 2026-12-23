#pragma once
// MG-459 session controls bar: Start, Pause, Resume, Cancel and Save & close for a durable song session, with the
// session's truthful state in words (status, actual task counts by state, requests waiting for the person) and, for
// every control that is not available, the reason (tooltip and accessible description). Every control goes through
// mg::orch::SessionControls (the existing MG-369/370/371 authorities). Cancel asks for confirmation (replaceable).
// Reopening a project calls reopen(): the restart rule only - nothing is sent, nothing starts until the person resumes.
// No database access here; this bar never contacts a provider.
// Follow-up (MG-369 after the MG-557 journey): "Promote draft..." is the person's explicit promotion of the session's
// draft branch into main (autonomous and collaborative sessions). It is shown only when the host sets a promoter
// (the shell does, through the MG-368/369 mode authorities), asks for confirmation and states the result in words.
#include <QWidget>
#include <functional>
#include <optional>

#include "midigenesis/orchestration/session_controls.h"

class QLabel;
class QPushButton;

namespace mg::gui {

class SessionControlsBar : public QWidget {
    Q_OBJECT
public:
    using Confirmer = std::function<bool(const QString& question)>;
    // Promotes the session's draft into main for the person; returns what happened in words or the refusal.
    using Promoter = std::function<mg::Result<QString>(const mg::ws::SessionId& session)>;
    explicit SessionControlsBar(mg::orch::SessionControls& controls, QWidget* parent = nullptr);

    void setSession(const mg::ws::SessionId& session);
    void setConfirmer(Confirmer c) {  // replaces the Cancel run and Promote draft confirmations
        confirm_ = c;
        promoteConfirm_ = std::move(c);
    }
    void setPromoter(Promoter p);
    void refresh();
    // After the project was opened again (restart rule only; never dispatches).
    bool reopen();

    bool start();
    bool pause();
    bool resume();
    bool cancel();
    bool saveAndClose();
    void closeRefused();  // MG-4405: the window that closeRequested asked to close stayed open
    bool promote();

    QString statusText() const;
    QString countsText() const;
    std::optional<mg::orch::SessionControlState> lastState() const { return state_; }

signals:
    void stateChanged();
    void closeRequested();  // after a successful save & close: the host closes its window

private:
    void showState(const mg::orch::SessionControlState& s);
    bool finish(const mg::Result<mg::orch::SessionControlState>& r, const QString& done);
    void setStatus(const QString& text);

    mg::orch::SessionControls& controls_;
    std::optional<mg::ws::SessionId> session_;
    std::optional<mg::orch::SessionControlState> state_;
    Confirmer confirm_;
    Promoter promoter_;
    Confirmer promoteConfirm_;
    QPushButton* start_ = nullptr;
    QPushButton* pause_ = nullptr;
    QPushButton* resume_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QPushButton* close_ = nullptr;
    QPushButton* promote_ = nullptr;
    QLabel* counts_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
