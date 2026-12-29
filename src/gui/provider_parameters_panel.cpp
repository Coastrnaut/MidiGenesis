// MG-588 Advanced provider parameters panel.
#include "provider_parameters_panel.h"

#include <QCheckBox>
#include <algorithm>
#include <QComboBox>
#include <QDateTime>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/qt/provider_parameters.h"

namespace mg::gui {

namespace {
// MG-1362: the current UTC calendar date (YYYY-MM-DD) for the retirement line.
std::string todayUtc() { return QDateTime::currentDateTimeUtc().date().toString(Qt::ISODate).toStdString(); }

QSpinBox* spin(QWidget* parent, const char* key, int lo, int hi, int step, const QString& accessible, const QString& suffix = {}) {
    auto* s = new QSpinBox(parent);
    s->setObjectName(QString("paramsEdit_%1").arg(key));
    s->setRange(lo, hi);
    s->setSingleStep(step);
    s->setGroupSeparatorShown(true);
    s->setAccessibleName(accessible);
    if (!suffix.isEmpty()) s->setSuffix(suffix);
    return s;
}
}  // namespace

ProviderParametersPanel::ProviderParametersPanel(std::shared_ptr<qt::ProviderParameterStore> store, mg::ai::ProviderKind kind, QWidget* parent)
    : QWidget(parent), store_(std::move(store)), kind_(kind) {
    setObjectName("providerParametersPanel");
    setAccessibleName(tr("Advanced provider parameters"));
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    auto* intro = new QLabel(tr("These values are set automatically from what the provider reports about the model. Change one "
                                "only if you need to; Reset returns to automatic."),
                             this);
    intro->setWordWrap(true);
    lay->addWidget(intro);
    auto* grid = new QGridLayout();
    const bool claude = kind_ == mg::ai::ProviderKind::Claude;
    context_ = spin(this, "context_tokens", 0, 16'000'000, 1000, tr("Context window override (tokens)"));
    output_ = spin(this, "request_output_tokens", 1, mg::ai::kMaxRequestOutputTokens, 512, tr("Output limit per request override (tokens)"));
    effort_ = new QComboBox(this);
    effort_->setObjectName("paramsEdit_effort");
    effort_->setAccessibleName(tr("Effort override"));
    structured_ = new QCheckBox(tr("On"), this);
    structured_->setObjectName("paramsEdit_structured_output");
    structured_->setAccessibleName(tr("Structured output override"));
    tools_ = new QCheckBox(tr("On"), this);
    tools_->setObjectName("paramsEdit_tool_use");
    tools_->setAccessibleName(tr("Tool use override"));
    timeout_ = spin(this, "timeout_seconds", 1, claude ? 600 : 900, 10, tr("Timeout per request override (seconds)"), tr(" s"));
    requests_ = spin(this, "max_requests_per_session", 0, 10000, 10, tr("Request limit override, this window and the open song (0 = no limit)"));
    budget_ = spin(this, "session_token_budget", 0, 1'000'000'000, 100'000, tr("Token limit override, this window and the open song (0 = no limit)"));
    struct RowDef {
        const char* key;
        QString label;
        QWidget* editor;
    };
    const RowDef rows[] = {
        {"context_tokens", tr("Context window"), context_},
        {"model_max_output_tokens", tr("Model output maximum"), nullptr},
        {"request_output_tokens", tr("Output limit per request"), output_},
        {"effort", tr("Effort"), effort_},
        {"structured_output", tr("Structured output"), structured_},
        {"tool_use", tr("Tool use"), tools_},
        {"timeout_seconds", tr("Timeout per request"), timeout_},
        {"max_requests_per_session", tr("Request limit (window and song)"), requests_},
        {"session_token_budget", tr("Token limit (window and song)"), budget_},
    };
    int r = 0;
    grid->addWidget(new QLabel(tr("<b>Parameter</b>"), this), r, 0);
    grid->addWidget(new QLabel(tr("<b>Value</b>"), this), r, 1);
    grid->addWidget(new QLabel(tr("<b>Source</b>"), this), r, 2);
    grid->addWidget(new QLabel(tr("<b>Your setting</b>"), this), r, 3);
    QWidget* previous = nullptr;
    for (const auto& row : rows) {
        ++r;
        auto* name = new QLabel(row.label, this);
        auto* value = new QLabel(this);
        value->setObjectName(QString("paramsRow_%1").arg(row.key));
        value->setAccessibleName(tr("%1 value").arg(row.label));
        value->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
        auto* source = new QLabel(this);
        source->setObjectName(QString("paramsSource_%1").arg(row.key));
        source->setAccessibleName(tr("%1 source").arg(row.label));
        source->setWordWrap(true);
        grid->addWidget(name, r, 0);
        grid->addWidget(value, r, 1);
        grid->addWidget(source, r, 2);
        if (row.editor) {
            name->setBuddy(row.editor);
            grid->addWidget(row.editor, r, 3);
            if (previous) setTabOrder(previous, row.editor);
            previous = row.editor;
        }
        values_[row.key] = value;
        sources_[row.key] = source;
    }
    // MG-1362: the provider's scheduled retirement of the model, read from the saved metadata (never fetched here).
    ++r;
    auto* retirementName = new QLabel(tr("Retirement"), this);
    auto* retirement = new QLabel(this);
    retirement->setObjectName("paramsRetirement");
    retirement->setAccessibleName(tr("Retirement"));
    retirement->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    retirement->setWordWrap(true);
    grid->addWidget(retirementName, r, 0);
    grid->addWidget(retirement, r, 1, 1, 3);
    values_["retirement"] = retirement;
    lay->addLayout(grid);
    auto* scope = new QLabel(qt::limitScopeText(store_->settingsFile()), this);  // MG-4735, MG-4650
    scope->setObjectName("paramsLimitScope");
    capLabelName(scope, tr("What the limits count"));  // MG-2787: a long text keeps a short spoken name
    scope->setWordWrap(true);
    lay->addWidget(scope);
    // MG-4650 (FR-016, rulings 480 and 481): a person content with the limits goes on without inventing another number; the
    // sentence of what it does stands beside it before it is pressed. It acts on the song open in this page's window only.
    newCount_ = new QPushButton(tr("Start a new count"), this);
    newCount_->setObjectName("paramsNewCount");
    newCount_->setAccessibleName(tr("Start a new count for the open song, or for all songs without a song folder"));
    newCount_->setAutoDefault(false);
    newCountSays_ = new QLabel(tr("The counts for this song and this window start again at 0; what was spent stays spent. For a song without a song folder this "
                                  "is the count of all such songs."), this);
    newCountSays_->setObjectName("paramsNewCountSays");
    newCountSays_->setAccessibleName(tr("What Start a new count does"));
    newCountSays_->setWordWrap(true);
    auto* newCountRow = new QHBoxLayout();
    newCountRow->addWidget(newCount_);
    newCountRow->addWidget(newCountSays_, 1);
    lay->addLayout(newCountRow);
    newCount_->setVisible(false);
    newCountSays_->setVisible(false);
    connect(newCount_, &QPushButton::clicked, this, [this, scope] {
        if (!newSongCount_) return;
        newCountSays_->setText(newSongCount_());
        scope->setText(qt::limitScopeText(store_->settingsFile()));
        capLabelName(scope, tr("What the limits count"));
    });
    message_ = new QLabel(this);
    message_->setObjectName("paramsMessage");
    message_->setAccessibleName(tr("Parameter message"));
    message_->setWordWrap(true);
    lay->addWidget(message_);
    auto* buttons = new QHBoxLayout();
    reset_ = new QPushButton(tr("&Reset to automatic"), this);
    reset_->setObjectName("paramsReset");
    reset_->setAccessibleName(tr("Reset all parameters to automatic"));
    reset_->setAutoDefault(false);
    apply_ = new QPushButton(tr("&Apply"), this);
    apply_->setObjectName("paramsApply");
    apply_->setAccessibleName(tr("Apply parameter settings"));
    apply_->setAutoDefault(false);
    buttons->addStretch();
    buttons->addWidget(reset_);
    buttons->addWidget(apply_);
    lay->addLayout(buttons);
    if (previous) {
        setTabOrder(previous, reset_);
        setTabOrder(reset_, apply_);
    }
    connect(apply_, &QPushButton::clicked, this, [this] { apply(); });
    // MG-4318: a number that is typed again, or an effort that is chosen again, counts as changed although it looks the same.
    const auto typedAgain = [this](QSpinBox* box, auto member) {
        connect(box->findChild<QLineEdit*>(), &QLineEdit::textEdited, this, [this, member] { (shown_.*member).reset(); });
    };
    using O = mg::ai::ParameterOverrides;
    typedAgain(context_, &O::contextTokens);
    typedAgain(output_, &O::requestOutputTokens);
    typedAgain(timeout_, &O::timeoutSeconds);
    typedAgain(requests_, &O::maxRequestsPerSession);
    typedAgain(budget_, &O::sessionTokenBudget);
    connect(effort_, &QComboBox::activated, this, [this] { shown_.effort.reset(); });
    connect(reset_, &QPushButton::clicked, this, &ProviderParametersPanel::resetToAutomatic);
    refresh();
}

QString ProviderParametersPanel::message() const { return message_->text(); }
QString ProviderParametersPanel::valueText(const QString& key) const {
    auto it = values_.find(key.toStdString());
    return it == values_.end() ? QString() : it->second->text();
}
QString ProviderParametersPanel::sourceText(const QString& key) const {
    auto it = sources_.find(key.toStdString());
    return it == sources_.end() ? QString() : it->second->text();
}

void ProviderParametersPanel::showValues(const mg::ai::DerivedParameters& p) {
    for (const auto& row : mg::ai::describeParameters(p)) {
        if (auto it = values_.find(row.key); it != values_.end()) it->second->setText(QString::fromStdString(row.value));
        if (auto it = sources_.find(row.key); it != sources_.end()) {
            QString text = QString::fromStdString(row.source);
            it->second->setText(text);
            it->second->setToolTip(QString::fromStdString(row.note));
            it->second->setAccessibleDescription(QString::fromStdString(row.note));
        }
    }
    // MG-1362: a limit neither the provider nor the person stated is labelled assumed, in words (FR-001, FR-011).
    for (const auto& limit : mg::ai::limitsView(p)) {
        if (limit.authority != mg::ai::LimitAuthority::Unknown) continue;
        if (auto it = sources_.find(limit.key); it != sources_.end()) {
            it->second->setText(tr("assumed: %1").arg(it->second->text()));
            it->second->setAccessibleDescription(tr("assumed, not stated by the provider"));
        }
    }
    context_->setValue(static_cast<int>(std::min<std::int64_t>(p.contextTokens.value, context_->maximum())));
    output_->setValue(p.requestOutputTokens.value);
    effort_->clear();
    for (const auto& l : p.effortLevels) effort_->addItem(l.empty() ? tr("Model default") : QString::fromStdString(l), QString::fromStdString(l));
    effort_->setCurrentIndex(std::max(0, effort_->findData(QString::fromStdString(p.effort.value))));
    effort_->setEnabled(p.effortLevels.size() > 1);
    structured_->setChecked(p.structuredOutput.value);
    tools_->setChecked(p.toolUse.value);
    timeout_->setValue(p.timeoutSeconds.value);
    requests_->setValue(p.maxRequestsPerSession.value);
    budget_->setValue(static_cast<int>(std::min<std::int64_t>(p.sessionTokenBudget.value, budget_->maximum())));
    shown_ = editors();
}

void ProviderParametersPanel::refresh() {
    message_->clear();
    auto m = store_ ? store_->metadata(kind_) : std::nullopt;
    hasModel_ = m.has_value();
    setEnabled(hasModel_);
    values_["retirement"]->setText(m ? QString::fromStdString(mg::ai::retirementView(*m, todayUtc()).text) : QString());  // MG-1362
    if (!m) {
        message_->setText(tr("Connect a model first; its parameters then appear here."));
        return;
    }
    if (auto cur = store_->current(kind_)) {
        showValues(*cur);
        showContextFit(*cur);
    }
}

// MG-2577: one planned request that does not fit the loaded context is warned in the message line (never blocks).
void ProviderParametersPanel::showContextFit(const mg::ai::DerivedParameters& p) {
    const auto fit = mg::ai::contextFit(p, plannedInput_);
    if (fit.state != mg::ai::ContextFitState::TooSmall) return;
    const QString warning = QString::fromStdString(fit.message);
    message_->setText(message_->text().isEmpty() ? warning : message_->text() + QStringLiteral("\n") + warning);
}

void ProviderParametersPanel::setPlannedInputTokens(std::int64_t tokens) {
    plannedInput_ = tokens;
    refresh();
}

mg::ai::ParameterOverrides ProviderParametersPanel::editors() const {
    mg::ai::ParameterOverrides o;
    o.contextTokens = context_->value();
    o.requestOutputTokens = output_->value();
    o.effort = effort_->currentData().toString().toStdString();
    o.structuredOutput = structured_->isChecked();
    o.toolUse = tools_->isChecked();
    o.timeoutSeconds = timeout_->value();
    o.maxRequestsPerSession = requests_->value();
    o.sessionTokenBudget = budget_->value();
    return o;
}

bool ProviderParametersPanel::apply() {
    if (!hasModel_ || !store_) return false;
    // MG-4318: only what the person changed here; the rest may have been changed elsewhere since the editors were filled.
    using O = mg::ai::ParameterOverrides;
    O edited = editors();
    const auto drop = [&](auto... member) { ((edited.*member == shown_.*member ? (edited.*member).reset() : void()), ...); };
    drop(&O::contextTokens, &O::requestOutputTokens, &O::effort, &O::structuredOutput, &O::toolUse, &O::timeoutSeconds, &O::maxRequestsPerSession,
         &O::sessionTokenBudget);
    auto r = store_->applyChanges(kind_, edited);
    if (!r.ok()) {
        message_->setText(tr("Not applied: %1").arg(QString::fromStdString(r.error().message)));
        if (auto cur = store_->current(kind_)) showValues(*cur);  // the editors return to the values in effect
        return false;
    }
    showValues(r.value());
    message_->setText(tr("Applied."));
    showContextFit(r.value());
    emit applied();
    return true;
}

void ProviderParametersPanel::resetToAutomatic() {
    if (!hasModel_ || !store_) return;
    auto r = store_->reset(kind_);
    if (!r.ok()) {
        message_->setText(tr("Not reset: %1").arg(QString::fromStdString(r.error().message)));
        return;
    }
    showValues(r.value());
    message_->setText(tr("All parameters are automatic again."));
    emit applied();
}

void ProviderParametersPanel::setNewSongCount(std::function<QString()> f) {
    newSongCount_ = std::move(f);
    newCount_->setVisible(static_cast<bool>(newSongCount_));
    newCountSays_->setVisible(static_cast<bool>(newSongCount_));
}

}  // namespace mg::gui
