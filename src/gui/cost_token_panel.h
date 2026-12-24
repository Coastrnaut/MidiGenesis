#pragma once
// MG-463 cost and token panel (AI composer). A read-only view of one budget period of the song workspace's durable
// provider ledger (mg::ws::costTokenView): remaining caps of the session and role budgets, every recorded attempt with
// reported or estimated tokens and estimated or unknown cost, and a totals line. Unknown costs read "unknown", never 0;
// costs are labelled as estimates (the provider's bill is not known locally). It never writes, renews or retries.
// Contract: specs/463-mg-463-cost-and-token-view/contracts/cost-token-view.md.
#include <QWidget>
#include <functional>
#include <optional>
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
    // MG-4354: the limits that hold now. The song's record of a window holds none, so its rows take them from here.
    struct LimitsNow {
        std::string period;  // the present window's
        mg::ws::OutsideLimits limits;
        std::string unconfirmed;  // the limits that cannot be read, in words ("the cost limit"); "" = all are known
    };
    using LimitsSource = std::function<LimitsNow()>;
    explicit CostTokenPanel(StoreSource store, LabelSource labels = {}, QWidget* parent = nullptr);
    void setLimitsSource(LimitsSource limits);

    // Re-reads the periods and the selected period. Returns the number of attempt rows shown.
    int refresh();
    bool selectPeriod(const QString& label);

    QComboBox* periodBox() const { return periods_; }
    QTableWidget* capTable() const { return caps_; }
    QTableWidget* attemptTable() const { return attempts_; }
    QPushButton* refreshButton() const { return refresh_; }
    QString totalsText() const;
    QString windowNote() const;  // MG-4354: "" for every period but the present window's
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
    LimitsSource limits_;
    QComboBox* periods_;
    QTableWidget* caps_;
    QTableWidget* attempts_;
    QLabel* totals_;
    QLabel* windowNote_;
    QPushButton* refresh_;
    bool filling_ = false;
};

}  // namespace mg::gui
