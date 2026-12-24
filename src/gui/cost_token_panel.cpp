// MG-463 cost and token panel. See cost_token_panel.h.
#include "cost_token_panel.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
QString qs(std::string_view s) { return QString::fromUtf8(s.data(), int(s.size())); }

QString tokenSourceText(mg::ws::TokenSource s) {
    switch (s) {
        case mg::ws::TokenSource::Reported: return QObject::tr("reported");
        case mg::ws::TokenSource::ReservedEstimate: return QObject::tr("estimate (reserved, not reported)");
        case mg::ws::TokenSource::None: return QObject::tr("not counted");
    }
    return {};
}
QString costSourceText(mg::ws::CostSource s) {
    switch (s) {
        case mg::ws::CostSource::Estimate: return QObject::tr("estimate from your prices");
        case mg::ws::CostSource::ReservedEstimate: return QObject::tr("estimate (reserved, not reported)");
        case mg::ws::CostSource::Unknown: return QObject::tr("unknown (no price)");
        case mg::ws::CostSource::None: return QObject::tr("not counted");
    }
    return {};
}

QTableWidget* makeTable(QWidget* parent, const QString& accessible, const QStringList& headers) {
    auto* t = new QTableWidget(0, int(headers.size()), parent);
    t->setAccessibleName(accessible);
    t->setHorizontalHeaderLabels(headers);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setTabKeyNavigation(false);  // Tab leaves the table; arrows move inside
    t->horizontalHeader()->setStretchLastSection(true);
    t->verticalHeader()->setVisible(false);
    return t;
}

void setRow(QTableWidget* t, int row, const QStringList& cells) {
    for (int c = 0; c < cells.size(); ++c) t->setItem(row, c, new QTableWidgetItem(cells[c]));
}
}  // namespace

CostTokenPanel::CostTokenPanel(StoreSource store, LabelSource labels, QWidget* parent)
    : QWidget(parent), store_(std::move(store)), labels_(std::move(labels)) {
    setObjectName(QStringLiteral("costTokenPanel"));
    setAccessibleName(tr("Cost and tokens"));
    auto* layout = new QVBoxLayout(this);
    auto* top = new QHBoxLayout();
    auto* periodLabel = new QLabel(tr("Budget &period:"), this);
    periods_ = new QComboBox(this);
    periods_->setObjectName(QStringLiteral("costPeriodBox"));
    periods_->setAccessibleName(tr("Budget period"));
    periodLabel->setBuddy(periods_);
    refresh_ = new QPushButton(tr("&Refresh"), this);
    refresh_->setObjectName(QStringLiteral("costRefresh"));
    refresh_->setAccessibleName(tr("Refresh cost and tokens"));
    top->addWidget(periodLabel);
    top->addWidget(periods_, 1);
    top->addWidget(refresh_);
    layout->addLayout(top);

    auto* note = new QLabel(tr("Values come from the song's saved provider ledger. Costs are estimates from your prices; the "
                               "provider's bill is not known here. Unknown means no price was available, not zero. Prices and limits are "
                               "set in Provider studio (Cost and budget). Batch requests sent from the Provider studio are not included here; the "
                               "Provider studio counts them (Cost and budget)."),
                            this);
    note->setWordWrap(true);
    note->setTextFormat(Qt::PlainText);
    note->setObjectName(QStringLiteral("costNote"));
    layout->addWidget(note);

    auto* capsLabel = new QLabel(tr("&Limits and what is left:"), this);
    layout->addWidget(capsLabel);
    caps_ = makeTable(this, tr("Limits and what is left"),
                      {tr("Budget"), tr("Kind"), tr("Used"), tr("Held by open requests"), tr("Limit"), tr("Left")});
    caps_->setObjectName(QStringLiteral("costCapTable"));
    capsLabel->setBuddy(caps_);
    layout->addWidget(caps_, 1);

    windowNote_ = new QLabel(this);  // MG-4354
    windowNote_->setWordWrap(true);
    windowNote_->setTextFormat(Qt::PlainText);
    windowNote_->setObjectName(QStringLiteral("costWindowNote"));
    windowNote_->hide();
    layout->addWidget(windowNote_);

    auto* attemptsLabel = new QLabel(tr("Recorded provider &attempts:"), this);
    layout->addWidget(attemptsLabel);
    attempts_ = makeTable(this, tr("Recorded provider attempts"),
                          {tr("Role"), tr("Provider profile"), tr("Model"), tr("State"), tr("Input tokens"), tr("Output tokens"),
                           tr("Tokens are"), tr("Cost"), tr("Cost is")});
    attempts_->setObjectName(QStringLiteral("costAttemptTable"));
    attemptsLabel->setBuddy(attempts_);
    layout->addWidget(attempts_, 2);

    totals_ = new QLabel(this);
    totals_->setWordWrap(true);
    totals_->setTextFormat(Qt::PlainText);
    totals_->setObjectName(QStringLiteral("costTotals"));
    totals_->setAccessibleName(tr("Cost and token totals"));
    layout->addWidget(totals_);

    setTabOrder(periods_, refresh_);
    setTabOrder(refresh_, caps_);
    setTabOrder(caps_, attempts_);
    connect(periods_, &QComboBox::currentIndexChanged, this, [this](int) {
        if (!filling_) showPeriod();
    });
    connect(refresh_, &QPushButton::clicked, this, [this] { refresh(); });
    refresh();
}

void CostTokenPanel::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    refresh();
}

QString CostTokenPanel::totalsText() const { return totals_->text(); }

QString CostTokenPanel::windowNote() const { return windowNote_->text(); }

void CostTokenPanel::setLimitsSource(LimitsSource limits) {
    limits_ = std::move(limits);
    refresh();
}

QString CostTokenPanel::tableText() const {
    QString out;
    for (auto* t : {caps_, attempts_}) {
        for (int r = 0; r < t->rowCount(); ++r) {
            QStringList cells;
            for (int c = 0; c < t->columnCount(); ++c) cells << (t->item(r, c) ? t->item(r, c)->text() : QString());
            out += cells.join(QStringLiteral(" | ")) + QLatin1Char('\n');
        }
    }
    return out;
}

bool CostTokenPanel::selectPeriod(const QString& label) {
    const int i = periods_->findData(label);
    if (i < 0) return false;
    periods_->setCurrentIndex(i);
    showPeriod();
    return true;
}

int CostTokenPanel::refresh() {
    const QString keep = periods_->currentData().toString();
    filling_ = true;
    periods_->clear();
    auto* store = store_ ? store_() : nullptr;
    if (store) {
        auto p = mg::ws::budgetPeriods(*store, labels_ ? labels_() : std::vector<std::string>{});
        if (p.ok()) {
            for (const auto& period : p.value()) {
                const QString label = qs(period.label);
                periods_->addItem(period.exists ? label : tr("%1 (no budget recorded)").arg(label), label);
            }
        } else {
            totals_->setText(tr("Could not list budget periods (%1): %2").arg(qs(p.error().code), qs(p.error().message)));
        }
    }
    int idx = periods_->findData(keep);
    if (idx < 0) {
        idx = -1;
        for (int i = periods_->count() - 1; i >= 0 && idx < 0; --i)
            if (!periods_->itemText(i).endsWith(tr("(no budget recorded)"))) idx = i;
        if (idx < 0 && periods_->count() > 0) idx = 0;
    }
    periods_->setCurrentIndex(idx);
    filling_ = false;
    showPeriod();
    return attempts_->rowCount();
}

void CostTokenPanel::showPeriod() {
    caps_->setRowCount(0);
    attempts_->setRowCount(0);
    windowNote_->clear();
    windowNote_->hide();
    auto* store = store_ ? store_() : nullptr;
    if (!store) {
        totals_->setText(tr("No song workspace is open; there is no AI budget to show."));
        return;
    }
    const QString label = periods_->currentData().toString();
    if (label.isEmpty()) {
        totals_->setText(tr("No AI budget is recorded in this song yet: no AI request has been recorded here. Requests made while a song "
                            "workspace is open are recorded here."));
        return;
    }
    auto r = mg::ws::costTokenView(*store, label.toStdString());
    if (!r.ok()) {
        totals_->setText(tr("Could not read the budget (%1): %2. No numbers are shown.").arg(qs(r.error().code), qs(r.error().message)));
        emit statusPosted(totals_->text(), true);
        return;
    }
    const auto& v = r.value();
    // MG-4354: a window's period ("studio <time>") is recorded without limits, because they are kept in the settings.
    const auto now = limits_ ? limits_() : LimitsNow{};
    const bool present = !now.period.empty() && now.period == v.label;
    const bool olderWindow = !present && v.label.rfind("studio ", 0) == 0;
    const std::vector<mg::ws::CapRow> shown = present ? mg::ws::capsUnderLimits(v, now.limits) : v.caps;
    const auto noLimit = [&](mg::ws::CapDimension d) {
        const char* word = d == mg::ws::CapDimension::Requests ? "request" : d == mg::ws::CapDimension::Cost ? "cost" : "token";
        return olderWindow ? tr("not recorded") : present && now.unconfirmed.find(word) != std::string::npos ? tr("cannot be read") : tr("no limit");
    };
    if (present) {
        windowNote_->setText(tr("Each page counts for itself, and Claude and the local model apart. This table adds up everything of this window."));
        windowNote_->show();
    }
    caps_->setRowCount(int(shown.size()));
    for (std::size_t i = 0; i < shown.size(); ++i) {
        const auto& c = shown[i];
        const bool cost = c.dimension == mg::ws::CapDimension::Cost;
        auto num = [&](std::int64_t x) { return cost ? qs(mg::ws::formatCostMicros(x, v.currency)) : QString::number(x); };
        QString left = !c.limited ? noLimit(c.dimension) : (c.upperBound ? tr("at most %1 (unknown costs not included)").arg(num(*c.remaining))
                                                                    : num(*c.remaining));
        QString used = num(c.settled + c.held);
        if (cost) {
            used += tr(" estimate");
            if (v.totals.unknownCostAttempts > 0 && c.scope == "session")
                used += tr(" + %n unknown", nullptr, v.totals.unknownCostAttempts);
        }
        setRow(caps_, int(i), {c.scope == "session" ? tr("Session") : tr("Role %1").arg(qs(c.scope)), qs(mg::ws::capDimensionName(c.dimension)),
                               used, num(c.held), c.limited ? num(c.limit) : noLimit(c.dimension), left});
        if (!olderWindow) caps_->item(int(i), 0)->setToolTip(qs(mg::ws::capText(c, v.currency, v.totals.unknownCostAttempts)));
    }
    attempts_->setRowCount(int(v.attempts.size()));
    for (std::size_t i = 0; i < v.attempts.size(); ++i) {
        const auto& a = v.attempts[i];
        QString state = qs(mg::ws::attemptStateName(a.record.state));
        if (a.record.overrun) state += tr(" (used more than reserved)");
        if (!a.record.failureCode.empty()) state += tr(" (%1)").arg(qs(a.record.failureCode));
        setRow(attempts_, int(i), {qs(a.record.role), qs(a.record.providerProfile), qs(a.record.model), state,
                                   QString::number(a.charge.inputTokens), QString::number(a.charge.outputTokens),
                                   tokenSourceText(a.tokenSource), qs(mg::ws::formatCostMicros(a.charge.costMicros, v.currency)),
                                   costSourceText(a.costSource)});
    }
    totals_->setText(qs(mg::ws::totalsText(v)));
    totals_->setAccessibleDescription(totals_->text());
}

}  // namespace mg::gui
