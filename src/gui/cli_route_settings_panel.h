#pragma once
// MG-3588 US1: the Claude Code (subscription) part of the AI settings. The person turns the route on (opt-in: never on
// by default and never turned on by finding a `claude` program), points it at the program ("Find Claude Code" looks on
// the PATH and asks the program for its version only when pressed), and sets the pinned model, effort, the five-hour
// pause limit (95% or lower), an optional personal call cap (none by default; changes are logged), the request size
// limit (400,000 bytes or lower) and the proof run (none by default, or D, B, E, C; the 24-send proof budget is never
// reset here). "Withdraw consent" withdraws Claude Code consent for every project in one action.
#include <QWidget>
#include <functional>
#include <memory>

#include "midigenesis/qt/cli_studio_route.h"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class NetworkModeButton;

class CliRouteSettingsPanel : public QWidget {
    Q_OBJECT
public:
    // Finds the program (path + version), or nullopt when Claude Code is not installed. Empty: the PATH lookup and
    // `<program> --version` (only run when the person presses "Find Claude Code").
    using Finder = std::function<std::optional<qt::CliProgram>(const QString& givenPath)>;
    CliRouteSettingsPanel(std::shared_ptr<qt::CliStudioRoute> route, Finder finder = {}, QWidget* parent = nullptr);

    QString setChosen(bool on);  // MG-1303: on = shows what Claude Code will start; turnOnAsShown() then turns it on
    QString turnOnAsShown();
    QString findProgram();
    QString applySettings();  // the fields -> the route (validated)
    QString withdrawConsent();
    QString startNewSettings();  // MG-4833: the first press says what is lost, the second one does it
    QString statusText() const;
    QString announcementText() const;
    QCheckBox* chosenBox() const { return chosen_; }

signals:
    void routeChanged();

private:
    void refresh();
    QString show(const QString& text, bool askedNew = false);

    std::shared_ptr<qt::CliStudioRoute> route_;
    Finder finder_;            // called on another thread (MG-4116)
    bool finding_ = false;
    std::optional<qt::CliSetupSummary> shown_;  // MG-1303: what the person can read now, before it is on
    QCheckBox* chosen_ = nullptr;
    QLabel* setup_ = nullptr;
    QPushButton* turnOn_ = nullptr;
    QLineEdit* program_ = nullptr;
    QLineEdit* model_ = nullptr;
    QComboBox* effort_ = nullptr;
    QDoubleSpinBox* pause_ = nullptr;
    QSpinBox* cap_ = nullptr;
    QSpinBox* size_ = nullptr;
    QComboBox* proof_ = nullptr;
    QLabel* announcement_ = nullptr;
    QLabel* status_ = nullptr;
    QPushButton* startNew_ = nullptr;  // MG-4833: shown while the settings file cannot be read or is gone
    bool askedNew_ = false;
    NetworkModeButton* openNetworkMode_ = nullptr;  // MG-4279: under a "Local only" refusal
};

}  // namespace mg::gui
