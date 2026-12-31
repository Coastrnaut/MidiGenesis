#pragma once
// MG-463 cost and token panel (AI composer). A read-only view of one budget period of the song workspace's durable
// provider ledger (mg::ws::costTokenView): remaining caps of the session and role budgets, every recorded attempt with
// reported or estimated tokens and estimated or unknown cost, and a totals line. Unknown costs read "unknown", never 0;
// costs are labelled as estimates (the provider's bill is not known locally). It never writes, renews or retries.
// MG-4017: the last column and a sentence say which calls used more than was estimated for them (`studio budget overruns`).
// Contract: specs/463-mg-463-cost-and-token-view/contracts/cost-token-view.md.
#include <QWidget>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/workspace/cost_token_view.h"

class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class CostTokenPanel : public QWidget {
    Q_OBJECT
public:
    using StoreSource = std::function<mg::ws::WorkspaceStore*()>;
    using LabelSource = std::function<std::vector<std::string>()>;  // labels the host knows (configured session budget)
    explicit CostTokenPanel(StoreSource store, LabelSource labels = {}, QWidget* parent = nullptr);

    // Re-reads the periods and the selected period. Returns the number of attempt rows shown.
    int refresh();
    bool selectPeriod(const QString& label);
    void setWindowPeriod(const QString& label) { windowPeriod_ = label; }  // MG-1314: the period of the window that shows the panel

    QComboBox* periodBox() const { return periods_; }
    QTableWidget* capTable() const { return caps_; }
    QTableWidget* attemptTable() const { return attempts_; }
    QPushButton* refreshButton() const { return refresh_; }
    QString totalsText() const;
    // All visible table text, row by row (tests and screen-reader equivalents).
    QString tableText() const;

signals:
    // MG-465: a read failure for the studio alert center (assertive).
    void statusPosted(const QString& text, bool assertive);

protected:
    void showEvent(QShowEvent* e) override;

private:
    void showPeriod();

    StoreSource store_;
    LabelSource labels_;
    QString windowPeriod_;
    QComboBox* periods_;
    QTableWidget* caps_;
    QTableWidget* attempts_;
    QLabel* overruns_;  // MG-4017
    QLabel* totals_;
    QPushButton* refresh_;
    bool filling_ = false;
};

}  // namespace mg::gui
