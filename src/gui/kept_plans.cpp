#include "kept_plans.h"

#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>

#include "ai_answer_box.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/qt/cli_studio_route.h"

namespace mg::gui {

namespace {
const QString kUsed = QStringLiteral("used-");
QDir replies(const QString& folder) { return QDir(QDir(folder).filePath(QStringLiteral("replies"))); }  // keepNewCallFile writes there
}  // namespace

QString keptPlansFolder(const QString& libraryPath) { return QFileInfo(libraryPath).absoluteDir().filePath(QStringLiteral("compose-plans")); }

bool canKeepPlans(const QString& folder) {
    const QString probe = qt::keepNewCallFile(folder, 0, QStringLiteral(".probe"), "probe");
    return !probe.isEmpty() && QFile::remove(probe);
}

std::vector<KeptPlan> keptPlans(const QString& folder) {
    std::vector<KeptPlan> all;
    for (const QFileInfo& f : replies(folder).entryInfoList({QStringLiteral("call-*.txt"), kUsed + QStringLiteral("call-*.txt")}, QDir::Files)) {
        QFile file(f.absoluteFilePath());
        const bool used = f.fileName().startsWith(kUsed);
        KeptPlan p{f.absoluteFilePath(), f.completeBaseName().section(QLatin1Char('-'), used ? 2 : 1, used ? 2 : 1).toLongLong(), used, {}};
        if (file.open(QIODevice::ReadOnly)) p.text = file.readAll().toStdString();
        else p.problem = file.errorString();
        all.push_back(std::move(p));
    }
    std::stable_sort(all.begin(), all.end(), [](const KeptPlan& a, const KeptPlan& b) { return a.when > b.when; });
    return all;
}

void markPlanUsed(const KeptPlan& plan) {
    const QFileInfo f(plan.file);
    if (plan.file.isEmpty() || f.fileName().startsWith(kUsed)) return;
    (void)QFile::rename(plan.file, f.absoluteDir().filePath(kUsed + f.fileName()));
}

bool PlanAnswers::receive(const ai::StructuredResponse& answer) {
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    // MG-4612: the text of a denied answer never goes to a file; the window holds it until the studio closes.
    // MG-4969: the safety checks passed the answer of another model, so its text is kept like every other answer's.
    const bool otherModel = ai::answeredByOtherModel(answer) && !answer.isolationDenied;
    if (!answer.refusedText.empty() && !otherModel) plans_.push_back({QString(), now, false, answer.refusedText, true});
    const std::string& text = otherModel ? answer.refusedText : answer.text;
    if (text.empty()) return true;
    const QString file = answer.isolationDenied ? QString() : qt::keepNewCallFile(folder_, now, QStringLiteral(".txt"), text);
    plans_.push_back({file, now, false, text, answer.isolationDenied});
    return answer.isolationDenied || !file.isEmpty();
}

KeptPlansWindow::KeptPlansWindow(Lister list, Maker make, QWidget* parent) : QDialog(parent), lister_(std::move(list)), maker_(std::move(make)) {
    setObjectName(QStringLiteral("keptPlans"));
    setWindowTitle(tr("Kept AI plans"));
    setAccessibleName(tr("Kept AI plans"));
    auto* lay = new QVBoxLayout(this);
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("keptPlansList"));
    list_->setAccessibleName(tr("Kept answers of the AI, the newest first"));
    box_ = new AiAnswerBox(this);
    reason_ = new QLabel(this);
    reason_->setObjectName(QStringLiteral("keptPlansReason"));
    reason_->setAccessibleName(tr("What can be done with this answer"));
    reason_->setTextFormat(Qt::PlainText);
    reason_->setWordWrap(true);
    make_ = new QPushButton(tr("&Make the song from this plan"), this);
    make_->setObjectName(QStringLiteral("keptPlansMake"));
    make_->setAccessibleName(tr("Make the song from this plan without asking the AI again"));
    make_->setAutoDefault(false);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
    for (QWidget* w : std::initializer_list<QWidget*>{list_, box_, reason_, make_, buttons}) lay->addWidget(w);
    connect(list_, &QListWidget::currentRowChanged, this, &KeptPlansWindow::showChosen);
    connect(box_, &AiAnswerBox::said, this, [this](const QString& text) {
        const int row = list_->currentRow();
        if (!box_->hasAnswer() && row >= 0) {  // deleted
            const KeptPlan gone = plans_[static_cast<std::size_t>(row)];  // the list is read again meanwhile
            emit removed(gone);
            refresh();
        }
        reason_->setText(text);
    });
    connect(box_, &AiAnswerBox::saved, this, [this](const QString& file) {
        const int row = list_->currentRow();
        if (row < 0 || !plans_[static_cast<std::size_t>(row)].file.isEmpty()) return;
        plans_[static_cast<std::size_t>(row)].savedAs = file;
        emit savedAs(plans_[static_cast<std::size_t>(row)], file);
    });
    connect(make_, &QPushButton::clicked, this, [this] {
        const int row = list_->currentRow();
        if (row < 0) return;
        const KeptPlan chosen = plans_[static_cast<std::size_t>(row)];
        if (const auto plan = ai::planFromKeptText(chosen.text)) maker_(chosen, plan.value());
    });
    resize(560, 420);
    refresh();
}

void KeptPlansWindow::refresh() {
    const int row = list_->currentRow();
    const KeptPlan before = row >= 0 ? plans_[static_cast<std::size_t>(row)] : KeptPlan{};
    plans_ = lister_();
    int show = plans_.empty() ? -1 : 0;
    {
        const QSignalBlocker quiet(list_);
        list_->clear();
        for (std::size_t i = 0; i < plans_.size(); ++i) {
            const KeptPlan& p = plans_[i];
            QString line = QLocale().toString(QDateTime::fromMSecsSinceEpoch(p.when), QLocale::ShortFormat);
            if (p.used) line = tr("%1 (used)").arg(line);
            if (p.file.isEmpty() && p.savedAs.isEmpty()) line = tr("%1 (not saved as a file)").arg(line);
            if (!p.problem.isEmpty()) line = tr("%1 (cannot be read)").arg(line);
            list_->addItem(line);
            if (row >= 0 && p.when == before.when && p.text == before.text) show = static_cast<int>(i);
        }
        list_->setCurrentRow(show);
    }
    showChosen();
}

bool KeptPlansWindow::mayClose() {
    for (std::size_t i = 0; i < plans_.size(); ++i) {
        if (!plans_[i].file.isEmpty()) continue;
        list_->setCurrentRow(static_cast<int>(i));  // the person sees the answer that the question is about
        if (!box_->mayDrop(AiAnswerBox::Leave::Close)) return false;
    }
    return true;
}

void KeptPlansWindow::showChosen() {
    const int row = list_->currentRow();
    if (row < 0) {
        box_->clear();
        make_->setEnabled(false);
        reason_->setText(tr("No plan is kept."));
        return;
    }
    const KeptPlan& p = plans_[static_cast<std::size_t>(row)];
    if (!p.problem.isEmpty()) {
        box_->clear();
        make_->setEnabled(false);
        reason_->setText(tr("The answer cannot be read: %1 (%2)").arg(QDir::toNativeSeparators(p.file), p.problem));
        return;
    }
    box_->setAnswer({p.text, "compose-" + std::to_string(p.when), true, p.file});
    box_->setUnused();
    if (!p.savedAs.isEmpty()) box_->setSavedFile(p.savedAs);
    const auto plan = ai::planFromKeptText(p.text);
    make_->setEnabled(plan.ok());
    reason_->setText(plan ? tr("Making the song sends nothing. It takes the place of the song that is open; Undo brings that one back.")
                          : tr("No song can be made from this answer: %1").arg(QString::fromStdString(plan.error().message)));
}

}  // namespace mg::gui
