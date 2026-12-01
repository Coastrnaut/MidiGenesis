#include "history_search_dialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTimeZone>
#include <QVBoxLayout>

#include "document.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }

QString entryText(const ws::HistoryEntry& e) {
    QString who = e.authorType == ws::ActorKind::Agent ? QObject::tr("agent %1").arg(q(e.role))
                  : e.authorType == ws::ActorKind::System ? QObject::tr("system")
                                                          : QObject::tr("you");
    QString via = e.provider ? QObject::tr(" via %1 (%2)").arg(q(e.provider->profile), q(e.provider->model)) : QString();
    QStringList decisions;
    for (auto d : e.decisions) decisions << q(std::string(ws::decisionKindName(d)));
    QString text = QObject::tr("Version %1, %2, %3%4: %5").arg(e.sequence).arg(q(ws::formatUtc(e.createdAt)), who, via, q(e.operation));
    if (!decisions.isEmpty()) text += QObject::tr(" [decision: %1]").arg(decisions.join(", "));
    if (!e.summary.empty()) text += QObject::tr(" - %1").arg(q(e.summary));
    return text;
}

ws::UtcTime utcOf(const QDateTime& t) { return ws::UtcTime{t.toMSecsSinceEpoch()}; }
}  // namespace

HistorySearchDialog::HistorySearchDialog(StudioDocument* doc, QWidget* parent) : QDialog(parent), doc_(doc) {
    setWindowTitle(tr("Search history"));
    setObjectName("historySearchDialog");
    setAccessibleName(tr("Search the version history"));
    auto* lay = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    author_ = new QComboBox(this);
    author_->setObjectName("historyAuthor");
    author_->setAccessibleName(tr("Author"));
    author_->addItems({tr("Anyone"), tr("You"), tr("Any agent"), tr("System")});
    form->addRow(tr("&Author:"), author_);
    auto line = [&](QLineEdit* e, const QString& label, const QString& a11y, const QString& hint) {
        e->setAccessibleName(a11y);
        e->setPlaceholderText(hint);
        form->addRow(label, e);
    };
    role_ = new QLineEdit(this);
    role_->setObjectName("historyRole");
    line(role_, tr("Agent &role:"), tr("Agent role"), tr("for example bass"));
    provider_ = new QLineEdit(this);
    provider_->setObjectName("historyProvider");
    line(provider_, tr("&Provider:"), tr("Provider profile"), tr("provider profile id"));
    model_ = new QLineEdit(this);
    model_->setObjectName("historyModel");
    line(model_, tr("&Model:"), tr("Model"), tr("model label"));
    useWindow_ = new QCheckBox(tr("Limit to a time &window (UTC)"), this);
    useWindow_->setObjectName("historyUseWindow");
    useWindow_->setAccessibleName(tr("Limit to a time window"));
    form->addRow(useWindow_);
    const QDateTime now = QDateTime::currentDateTimeUtc();
    from_ = new QDateTimeEdit(now.addDays(-7), this);
    from_->setTimeZone(QTimeZone::UTC);
    from_->setObjectName("historyFrom");
    from_->setAccessibleName(tr("From time (inclusive)"));
    from_->setDisplayFormat("yyyy-MM-dd HH:mm:ss");
    to_ = new QDateTimeEdit(now.addDays(1), this);
    to_->setTimeZone(QTimeZone::UTC);
    to_->setObjectName("historyTo");
    to_->setAccessibleName(tr("To time (inclusive)"));
    to_->setDisplayFormat("yyyy-MM-dd HH:mm:ss");
    form->addRow(tr("&From:"), from_);
    form->addRow(tr("&To:"), to_);
    instrument_ = new QLineEdit(this);
    instrument_->setObjectName("historyInstrument");
    line(instrument_, tr("&Instrument:"), tr("Instrument"), tr("track name, program:<0-127> or trk:<id>"));
    section_ = new QLineEdit(this);
    section_->setObjectName("historySection");
    line(section_, tr("&Section:"), tr("Section"), tr("section label or bar:<start bar>"));
    decision_ = new QComboBox(this);
    decision_->setObjectName("historyDecision");
    decision_->setAccessibleName(tr("Decision"));
    decision_->addItem(tr("Any or none"), QString());
    for (auto k : {ws::DecisionKind::Approve, ws::DecisionKind::Reject, ws::DecisionKind::Revise, ws::DecisionKind::Promote,
                   ws::DecisionKind::Restore, ws::DecisionKind::Merge, ws::DecisionKind::Lock, ws::DecisionKind::DetachPlan})
        decision_->addItem(q(std::string(ws::decisionKindName(k))), q(std::string(ws::decisionKindName(k))));
    form->addRow(tr("&Decision:"), decision_);
    branch_ = new QComboBox(this);
    branch_->setObjectName("historyBranch");
    branch_->setAccessibleName(tr("Branch"));
    branch_->addItem(tr("All branches"), QString());
    if (auto* svc = doc_->workspaceService())
        if (auto bs = svc->branches(); bs.ok())
            for (const auto& b : bs.value()) branch_->addItem(q(b.name) + (b.archived ? tr(" (archived)") : QString()), q(b.name));
    form->addRow(tr("&Branch:"), branch_);
    lay->addLayout(form);
    search_ = new QPushButton(tr("S&earch"), this);
    search_->setObjectName("historySearch");
    search_->setAccessibleName(tr("Search (reads only)"));
    search_->setDefault(true);
    lay->addWidget(search_);
    results_ = new QListWidget(this);
    results_->setObjectName("historyResults");
    results_->setAccessibleName(tr("History search results"));
    lay->addWidget(results_);
    status_ = new QLabel(this);
    status_->setObjectName("historyStatus");
    status_->setWordWrap(true);
    status_->setFocusPolicy(Qt::TabFocus);
    lay->addWidget(status_);
    auto* box = new QDialogButtonBox(QDialogButtonBox::Close, this);
    lay->addWidget(box);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(search_, &QPushButton::clicked, this, [this] { (void)search(); });
    resize(760, 620);
}

ws::HistoryQuery HistorySearchDialog::currentQuery() const {
    ws::HistoryQuery query;
    switch (author_->currentIndex()) {
        case 1: query.authorType = ws::ActorKind::User; break;
        case 2: query.authorType = ws::ActorKind::Agent; break;
        case 3: query.authorType = ws::ActorKind::System; break;
        default: break;
    }
    query.role = role_->text().toStdString();
    query.providerProfile = provider_->text().toStdString();
    query.model = model_->text().toStdString();
    if (useWindow_->isChecked()) {
        query.from = utcOf(from_->dateTime());
        query.to = utcOf(to_->dateTime());
    }
    query.instrument = instrument_->text().toStdString();
    query.section = section_->text().toStdString();
    if (const QString d = decision_->currentData().toString(); !d.isEmpty()) query.decision = ws::decisionKindFromName(d.toStdString());
    query.branch = branch_->currentData().toString().toStdString();
    query.limit = ws::kDefaultHistoryPage;
    return query;
}

bool HistorySearchDialog::search() {
    results_->clear();
    auto* svc = doc_->workspaceService();
    if (!svc) {
        status_->setText(tr("History search needs a song workspace."));
        return false;
    }
    // Versions are immutable: the index is built once and extended with versions saved since.
    if (!index_) {
        auto built = ws::HistoryIndex::build(*svc);
        if (!built.ok()) {
            status_->setText(tr("Cannot read the history (%1): %2").arg(q(built.error().code), q(built.error().message)));
            return false;
        }
        index_ = std::move(built).take();
    } else if (auto st = index_->extend(*svc); !st.ok()) {
        status_->setText(tr("Cannot read the history (%1): %2").arg(q(st.error().code), q(st.error().message)));
        return false;
    }
    auto page = index_->query(currentQuery());
    if (!page.ok()) {
        status_->setText(tr("Not searched (%1): %2").arg(q(page.error().code), q(page.error().message)));
        return false;
    }
    for (const auto& e : page->entries) {
        auto* item = new QListWidgetItem(entryText(e), results_);
        item->setData(Qt::UserRole, q(e.revision.str()));
    }
    if (results_->count() > 0) results_->setCurrentRow(0);
    status_->setText(page->entries.empty() ? tr("No version matches these filters (%1 versions searched).").arg(index_->size())
                     : page->next ? tr("Showing the newest %1 matching versions of %2.").arg(page->entries.size()).arg(index_->size())
                                  : tr("%1 matching versions of %2, newest first.").arg(page->entries.size()).arg(index_->size()));
    return true;
}

QString HistorySearchDialog::statusText() const { return status_->text(); }

QString HistorySearchDialog::selectedRevision() const {
    const auto* item = results_->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

}  // namespace mg::gui
