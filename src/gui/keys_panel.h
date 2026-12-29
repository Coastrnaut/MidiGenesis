#pragma once
// MG-872 Claude keys panel: the MG-871 key ring with per-key spent, remaining and cap, the active key (marked by
// text), the combined cap and the rollover log. Add (from the clipboard only; the key text is never shown), remove and
// set a cap; the combined cap is never changed here. Every action has a shortcut and an accessible name:
//   F5 refresh, Ctrl+Shift+V add from clipboard, Delete remove the selected key (asks first, MG-4864), Ctrl+Shift+C set the cap.
// No network. Opened from the Provider studio ("Claude keys...").
#include <QString>
#include <QDateTime>
#include <QWidget>
#include <functional>
#include <memory>

#include "midigenesis/ai/key_ring.h"

class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class KeysPanel : public QWidget {
    Q_OBJECT
public:
    // `clipboard` returns the clipboard text (only read by "Add from clipboard").
    // MG-4535: `now` is the window's clock for the ring's stop date (default: the computer's clock).
    KeysPanel(std::shared_ptr<mg::ai::KeyVault> vault, QString ledgerPath, std::function<QString()> clipboard, QWidget* parent = nullptr,
              std::function<QDateTime()> now = {});
    QString summaryText() const;  // the window's summary: what the ring governs and what governs the studio's own sends

    QString statusText() const;
    // Asks before every removal (MG-4864, MG-4683); empty: a question box, with "Keep the key" as the default answer.
    void setConfirm(std::function<bool(const QString& question)> confirm) { confirm_ = std::move(confirm); }
    void setRemovalSave(mg::ai::KeyRingUpdateOptions options) { removalSave_ = std::move(options); }  // test switch; no product caller
    QTableWidget* table() const { return table_; }
    QListWidget* rolloverLog() const { return log_; }

public slots:
    void refresh();
    void addFromClipboard();  // label from the label field, cap from the cap box
    void removeSelected();  // asks first
    void setCapSelected();

private:
    QString selectedLabel() const;
    bool askRemove(const QString& label, const std::string& why);
    void setStatus(const QString& text);
    bool recordNamed();  // MG-4741: false, with a status line, when there is no key-ring record to change

    std::shared_ptr<mg::ai::KeyVault> vault_;
    QString ledgerPath_;
    std::function<QString()> clipboard_;
    std::function<QDateTime()> now_;
    std::function<bool(const QString&)> confirm_;
    mg::ai::KeyRingUpdateOptions removalSave_;
    QTableWidget* table_ = nullptr;
    QLabel* combined_ = nullptr;
    QListWidget* log_ = nullptr;
    QLineEdit* label_ = nullptr;
    QDoubleSpinBox* cap_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QPushButton* add_ = nullptr;
    QPushButton* remove_ = nullptr;
    QPushButton* setCap_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
