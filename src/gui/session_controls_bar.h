#pragma once
// MG-459 session controls bar: Start, Pause, Resume, Cancel and Save & close for a durable song session, with the
// session's truthful state in words (status, actual task counts by state, requests waiting for the person) and, for
// every control that is not available, the reason (tooltip and accessible description). Every control goes through
// mg::orch::SessionControls (the existing MG-369/370/371 authorities). Cancel asks for confirmation (replaceable).
// Reopening a project calls reopen(): the restart rule only - nothing is sent, nothing starts until the person resumes.
// No database access here; this bar never contacts a provider.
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
    explicit SessionControlsBar(mg::orch::SessionControls& controls, QWidget* parent = nullptr);

    void setSession(const mg::ws::SessionId& session);
    void setConfirmer(Confirmer c) { confirm_ = std::move(c); }
    void refresh();
    // After the project was opened again (restart rule only; never dispatches).
    bool reopen();

    bool start();
    bool pause();
    bool resume();
    bool cancel();
    bool saveAndClose();

    QString statusText() const;
    QString countsText() const;
    std::optional<mg::orch::SessionControlState> lastState() const { return state_; }

signals:
    void stateChanged();
    void closeRequested();  // after a successful save & close

private:
    void showState(const mg::orch::SessionControlState& s);
    bool finish(const mg::Result<mg::orch::SessionControlState>& r, const QString& done);
    void setStatus(const QString& text);

    mg::orch::SessionControls& controls_;
    std::optional<mg::ws::SessionId> session_;
    std::optional<mg::orch::SessionControlState> state_;
    Confirmer confirm_;
    QPushButton* start_ = nullptr;
    QPushButton* pause_ = nullptr;
    QPushButton* resume_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QPushButton* close_ = nullptr;
    QLabel* counts_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
