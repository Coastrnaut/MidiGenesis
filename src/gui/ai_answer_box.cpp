// MG-4260: the AI's answer as it came. See ai_answer_box.h.
#include "ai_answer_box.h"

#include <QDir>
#include <QFileDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString suggestedName(const std::string& callId) {
    QString id;
    for (const QChar c : QString::fromStdString(callId))
        id += (c.unicode() < 128 && (c.isLetterOrNumber() || c == QLatin1Char('-'))) ? c : QLatin1Char('_');
    return id.isEmpty() ? QStringLiteral("ai-answer.txt") : QStringLiteral("ai-answer-%1.txt").arg(id);
}
}  // namespace

AiAnswerBox::AiAnswerBox(QWidget* parent) : QWidget(parent) {
    setObjectName("aiAnswerBox");
    setAccessibleName(tr("The AI's answer"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    where_ = new QLabel(this);
    where_->setObjectName("aiAnswerWhere");
    where_->setAccessibleDescription(tr("Where the AI's answer is stored"));
    where_->setTextFormat(Qt::PlainText);
    where_->setWordWrap(true);
    where_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    root->addWidget(where_);
    text_ = new QPlainTextEdit(this);
    text_->setObjectName("aiAnswerText");
    text_->setAccessibleName(tr("The whole answer of the AI"));
    text_->setReadOnly(true);
    text_->setTabChangesFocus(true);
    root->addWidget(text_);
    save_ = new QPushButton(tr("Save the ans&wer as a file..."), this);
    save_->setObjectName("aiAnswerSave");
    save_->setAccessibleName(tr("Save the AI's answer as a file"));
    root->addWidget(save_);
    connect(save_, &QPushButton::clicked, this, [this] { (void)save(); });
    clear();
}

void AiAnswerBox::setAnswer(Answer answer) {
    clear();
    answer_ = std::move(answer);
    text_->setPlainText(QString::fromUtf8(answer_->text.data(), static_cast<qsizetype>(answer_->text.size())));
    updateWhere();
    setVisible(true);
}

void AiAnswerBox::clear() {
    answer_.reset();
    applied_ = keptInSong_ = false;
    savedFile_.clear();
    saveError_.clear();
    copyNote_.clear();
    where_->clear();
    text_->clear();
    text_->setVisible(false);
    setVisible(false);
}

const std::string& AiAnswerBox::bytes() const {
    static const std::string none;
    return answer_ ? answer_->text : none;
}

void AiAnswerBox::openText() { text_->setVisible(answer_.has_value()); }
bool AiAnswerBox::textOpen() const { return answer_ && !text_->isHidden(); }
QString AiAnswerBox::shownText() const { return textOpen() ? text_->toPlainText() : QString(); }
QString AiAnswerBox::whereText() const { return where_->text(); }

void AiAnswerBox::setMusic(bool on) {
    if (answer_) answer_->music = on;
}

void AiAnswerBox::setCopyNote(const QString& note) {
    copyNote_ = note;
    updateWhere();
}

void AiAnswerBox::updateWhere() {
    if (!answer_) return;
    QStringList t;
    if (!answer_->routeFile.isEmpty()) t << tr("The answer is stored in %1.").arg(QDir::toNativeSeparators(answer_->routeFile));
    if (!savedFile_.isEmpty()) t << tr("You saved the answer in %1.").arg(QDir::toNativeSeparators(savedFile_));
    if (t.isEmpty()) t << tr("This answer is only in this window. Save it as a file to keep it.");
    if (!copyNote_.isEmpty()) t << copyNote_;
    if (!saveError_.isEmpty()) t << tr("The answer was not saved: %1. It is still here.").arg(saveError_);
    where_->setText(t.join('\n'));
}

bool AiAnswerBox::save() {
    if (!answer_) return false;
    const QString suggested = QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).filePath(suggestedName(answer_->callId));
    const QString path = savePathRunner_ ? savePathRunner_(suggested)
                                         : QFileDialog::getSaveFileName(this, tr("Save the AI's answer"), suggested, tr("Text (*.txt);;All files (*)"));
    if (path.isEmpty()) return false;  // no place chosen: nothing changes
    QSaveFile f(path);
    const qint64 size = static_cast<qint64>(answer_->text.size());
    const bool ok = f.open(QIODevice::WriteOnly) && f.write(answer_->text.data(), size) == size && f.commit();
    if (ok) savedFile_ = path;
    saveError_ = ok ? QString() : f.errorString();
    updateWhere();
    return ok;
}

AiAnswerBox::Choice AiAnswerBox::ask() {
    if (dropRunner_) return dropRunner_();
    QMessageBox box(QMessageBox::Warning, tr("The AI's answer isn't saved"),
                    tr("This answer was paid for and is only in this window. If you go on, it is lost."), QMessageBox::NoButton, this);
    box.setObjectName("aiAnswerDropBox");
    QPushButton* save = box.addButton(tr("Save as a file..."), QMessageBox::AcceptRole);
    QPushButton* discard = box.addButton(tr("Discard the answer"), QMessageBox::DestructiveRole);
    QPushButton* back = box.addButton(tr("Go back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);
    box.setEscapeButton(back);
    box.exec();
    if (box.clickedButton() == save) return Choice::Save;
    return box.clickedButton() == discard ? Choice::Discard : Choice::GoBack;
}

bool AiAnswerBox::mayDrop(bool candidateStays) {
    if (!answer_ || !answer_->music || !answer_->paid) return true;
    if (applied_ || !savedFile_.isEmpty() || !answer_->routeFile.isEmpty()) return true;
    if (candidateStays && keptInSong_) return true;
    switch (ask()) {
    case Choice::Save: return save();
    case Choice::Discard: return true;
    case Choice::GoBack: break;
    }
    return false;
}

}  // namespace mg::gui
