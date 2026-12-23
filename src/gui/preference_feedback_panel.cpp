// MG-504 preference feedback panel.
#include "preference_feedback_panel.h"

#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/orchestration/candidate_store.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString shortHash(const QString& h) { return h.left(12); }
}  // namespace

PreferenceFeedbackPanel::PreferenceFeedbackPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("preferenceFeedbackPanel");
    setAccessibleName(tr("Preference feedback"));
    confirm_ = [this](const QString& question) {
        return QMessageBox::question(this, tr("Reset choices"), question, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    };
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    first_ = new QComboBox(this);
    first_->setObjectName("preferenceFirst");
    first_->setAccessibleName(tr("First candidate to compare"));
    second_ = new QComboBox(this);
    second_->setObjectName("preferenceSecond");
    second_->setAccessibleName(tr("Second candidate to compare"));
    reason_ = new QLineEdit(this);
    reason_->setObjectName("preferenceReason");
    reason_->setAccessibleName(tr("Optional reason for your choice"));
    form->addRow(tr("F&irst"), first_);
    form->addRow(tr("&Second"), second_);
    form->addRow(tr("&Reason"), reason_);
    root->addLayout(form);
    auto* buttons = new QHBoxLayout();
    preferFirst_ = new QPushButton(tr("&Prefer first"), this);
    preferFirst_->setObjectName("preferenceChooseFirst");
    preferFirst_->setAccessibleName(tr("I prefer the first candidate"));
    preferSecond_ = new QPushButton(tr("Prefer sec&ond"), this);
    preferSecond_->setObjectName("preferenceChooseSecond");
    preferSecond_->setAccessibleName(tr("I prefer the second candidate"));
    noPreference_ = new QPushButton(tr("&No preference"), this);
    noPreference_->setObjectName("preferenceNoPreference");
    noPreference_->setAccessibleName(tr("I have no preference between them"));
    buttons->addWidget(preferFirst_);
    buttons->addWidget(preferSecond_);
    buttons->addWidget(noPreference_);
    root->addLayout(buttons);
    choices_ = new QListWidget(this);
    choices_->setObjectName("preferenceChoices");
    choices_->setAccessibleName(tr("Your recorded choices for this task"));
    root->addWidget(choices_, 1);
    summary_ = new QLabel(this);
    summary_->setObjectName("preferenceSummary");
    summary_->setAccessibleDescription(tr("Summary of your choices"));
    summary_->setWordWrap(true);
    root->addWidget(summary_);
    reset_ = new QPushButton(tr("Reset &choices of this task..."), this);
    reset_->setObjectName("preferenceReset");
    reset_->setAccessibleName(tr("Stop using your recorded choices for this task; music and candidates stay"));
    root->addWidget(reset_);
    status_ = new QLabel(this);
    status_->setObjectName("preferenceStatus");
    status_->setAccessibleDescription(tr("Preference status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(preferFirst_, &QPushButton::clicked, this, [this] { choose(orch::PreferenceChoice::First); });
    connect(preferSecond_, &QPushButton::clicked, this, [this] { choose(orch::PreferenceChoice::Second); });
    connect(noPreference_, &QPushButton::clicked, this, [this] { choose(orch::PreferenceChoice::NoPreference); });
    connect(reset_, &QPushButton::clicked, this, [this] { reset(); });
    exposeLabelTextTree(this);
    summary_->setText(tr("No task selected."));
}

bool PreferenceFeedbackPanel::setTaskOf(const QString& candidateRecordHash) {
    auto l = orch::loadCandidate(*song_, candidateRecordHash.toStdString());
    if (!l.ok()) {
        have_ = false;
        status_->setText(tr("The candidate could not be read: %1").arg(q(l.error().message)));
        return false;
    }
    task_ = l.value().record.task;
    auto list = orch::listCandidates(*song_, task_);
    if (!list.ok()) {
        have_ = false;
        status_->setText(tr("The candidates could not be read: %1").arg(q(list.error().message)));
        return false;
    }
    have_ = true;
    candidates_.clear();
    first_->clear();
    second_->clear();
    for (std::size_t i = 0; i < list.value().size(); ++i) {
        const QString h = q(list.value()[i].recordHash);
        candidates_ << h;
        const QString label = tr("Candidate %1 (%2)").arg(i + 1).arg(shortHash(h));
        first_->addItem(label, h);
        second_->addItem(label, h);
    }
    if (second_->count() > 1) second_->setCurrentIndex(1);
    refresh();
    return true;
}

void PreferenceFeedbackPanel::setResetConfirmation(std::function<bool(const QString&)> confirm) { confirm_ = std::move(confirm); }

void PreferenceFeedbackPanel::setPair(int first, int second) {
    first_->setCurrentIndex(first);
    second_->setCurrentIndex(second);
}

void PreferenceFeedbackPanel::setReason(const QString& text) { reason_->setText(text); }

bool PreferenceFeedbackPanel::choose(orch::PreferenceChoice choice) {
    if (!have_) {
        status_->setText(tr("Select a candidate first."));
        return false;
    }
    orch::PreferenceInput in;
    in.first = first_->currentData().toString().toStdString();
    in.second = second_->currentData().toString().toStdString();
    in.choice = choice;
    in.reason = reason_->text().trimmed().toStdString();
    auto r = orch::recordPreference(*song_, ws::processIdGenerator(), in, orch::TaskActor::user(), ws::UtcTime{QDateTime::currentMSecsSinceEpoch()});
    if (!r.ok()) {
        status_->setText(tr("Not recorded: %1").arg(q(r.error().message)));
        return false;
    }
    reason_->clear();
    status_->setText(tr("Recorded on this computer. It is never sent anywhere unless you include it in a request yourself."));
    refresh();
    return true;
}

bool PreferenceFeedbackPanel::reset() {
    if (!have_) {
        status_->setText(tr("Select a candidate first."));
        return false;
    }
    // MG-4175: the question counts real choices and names the damaged entries the reset also retires.
    const QString damaged = damagedCount_ > 0 ? tr(" and %1 stored choice(s) that could not be read").arg(damagedCount_) : QString();
    const QString question =
        tr("Reset your %1 recorded choice(s)%2 for this task?\n\n%3").arg(realChoices_).arg(damaged).arg(q(orch::kPreferenceResetNotice));
    if (!confirm_ || !confirm_(question)) {
        status_->setText(tr("Nothing was reset."));
        return false;
    }
    auto r = orch::resetPreferences(*song_, ws::processIdGenerator(), task_, orch::TaskActor::user(), ws::UtcTime{QDateTime::currentMSecsSinceEpoch()});
    if (!r.ok()) {
        status_->setText(tr("Not reset: %1").arg(q(r.error().message)));
        return false;
    }
    const QString retiredDamaged =
        r.value().retiredDamaged > 0 ? tr(" and %1 stored choice(s) that could not be read").arg(r.value().retiredDamaged) : QString();  // MG-4175
    status_->setText(tr("%1 choice(s)%2 no longer used. Every candidate and the music are unchanged.").arg(r.value().retired).arg(retiredDamaged));
    refresh();
    return true;
}

void PreferenceFeedbackPanel::refresh() {
    choices_->clear();
    realChoices_ = 0;
    damagedCount_ = 0;
    auto act = orch::activePreferences(*song_, task_);
    if (!act.ok()) {
        choices_->addItem(tr("Choices could not be read: %1").arg(q(act.error().message)));
        return;
    }
    auto name = [this](const std::string& h) {
        const int i = static_cast<int>(candidates_.indexOf(q(h)));
        return i >= 0 ? tr("candidate %1").arg(i + 1) : shortHash(q(h));
    };
    for (const auto& c : act.value()) {
        QString line = c.choice == orch::PreferenceChoice::NoPreference ? tr("No preference between %1 and %2").arg(name(c.first), name(c.second))
                                                                         : tr("Preferred %1 over %2")
                                                                               .arg(name(c.preferred()), name(c.preferred() == c.first ? c.second : c.first));
        if (!c.reason.empty()) line += " - " + q(c.reason);
        choices_->addItem(line);
        ++realChoices_;
    }
    // MG-4175: one last line names the stored choices that could not be read; it is not a choice.
    if (auto dmg = orch::damagedPreferences(*song_, task_); dmg.ok() && !dmg.value().empty()) {
        QStringList ids;
        for (const auto& d : dmg.value()) ids << q(d.id);
        damagedCount_ = static_cast<int>(dmg.value().size());
        choices_->addItem(tr("Left out: %1 stored choice(s) of this task could not be read (%2).").arg(damagedCount_).arg(ids.join(", ")));
    }
    auto sum = orch::preferenceSummary(*song_, task_);
    summary_->setText(sum.ok() ? q(sum.value().text) : tr("Summary unavailable: %1").arg(q(sum.error().message)));
}

int PreferenceFeedbackPanel::candidateCount() const { return static_cast<int>(candidates_.size()); }
QStringList PreferenceFeedbackPanel::choiceLines() const {
    QStringList out;
    for (int i = 0; i < choices_->count(); ++i) out << choices_->item(i)->text();
    return out;
}
QString PreferenceFeedbackPanel::summaryText() const { return summary_->text(); }
QString PreferenceFeedbackPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
