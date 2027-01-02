// MG-4260: the AI's answer as it came. See ai_answer_box.h.
#include "ai_answer_box.h"
#include "midigenesis/ai/api_verb_route.h"  // MG-5231: markAnswerUsed

#include <QClipboard>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QFileDialog>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QVBoxLayout>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/studio_profile.h"

namespace mg::gui {

namespace {
QString suggestedName(const std::string& callId) {
    QString id;
    for (const QChar c : QString::fromStdString(callId))
        id += (c.unicode() < 128 && (c.isLetterOrNumber() || c == QLatin1Char('-'))) ? c : QLatin1Char('_');
    return id.isEmpty() ? QStringLiteral("ai-answer.txt") : QStringLiteral("ai-answer-%1.txt").arg(id);
}

// What the saved file will show to others. The answer itself is never changed.
QString personalData(const std::string& text) {
    ai::RedactionReport found;
    (void)ai::redactText(text, ai::PrivacyPolicy{}, &found);
    QStringList parts;
    if (found.emails > 0) parts << AiAnswerBox::tr("e-mail addresses: %1").arg(found.emails);
    if (found.paths > 0) parts << AiAnswerBox::tr("file paths: %1").arg(found.paths);
    if (found.secrets > 0) parts << AiAnswerBox::tr("keys or passwords: %1").arg(found.secrets);
    if (parts.isEmpty()) return AiAnswerBox::tr("No e-mail address, file path or key was found in this answer.");
    return AiAnswerBox::tr("This answer holds e-mail addresses, file paths or keys (%1). A file that you save will hold them too.").arg(parts.join(QStringLiteral(", ")));
}
}  // namespace

AiAnswerBox::AiAnswerBox(QWidget* parent) : QWidget(parent) {
    setObjectName("aiAnswerBox");
    setAccessibleName(tr("The AI's answer"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    where_ = new QLabel(this);
    where_->setObjectName("aiVerbReplyPlace");
    where_->setAccessibleDescription(tr("Where the AI's answer is stored"));
    where_->setTextFormat(Qt::PlainText);
    where_->setWordWrap(true);
    where_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    root->addWidget(where_);
    show_ = new QPushButton(this);
    show_->setObjectName("aiVerbReplyShow");
    show_->setAccessibleName(tr("Show or hide the full reply that was not used"));
    copy_ = new QPushButton(tr("Cop&y the reply"), this);
    copy_->setObjectName("aiVerbReplyCopy");
    copy_->setAccessibleName(tr("Copy the full reply that was not used"));
    delete_ = new QPushButton(tr("Delete the &reply..."), this);
    delete_->setObjectName("aiVerbReplyDelete");
    delete_->setAccessibleName(tr("Delete the reply that was not used, and its file"));
    aside_ = new QPushButton(tr("Put &aside"), this);  // MG-5284 (FR-006, S7)
    aside_->setObjectName("aiAnswerPutAside");
    aside_->setAccessibleName(tr("Put this answer aside"));
    aside_->setToolTip(tr("Put this answer aside. It won't be offered again; its file stays until you delete it."));
    auto* row = new QHBoxLayout();
    for (auto* b : {show_, copy_, aside_, delete_}) row->addWidget(b);
    root->addLayout(row);
    text_ = new QPlainTextEdit(this);
    text_->setObjectName("aiVerbReplyText");
    text_->setAccessibleName(tr("The whole answer of the AI"));
    text_->setReadOnly(true);
    text_->setTabChangesFocus(true);
    root->addWidget(text_);
    private_ = new QLabel(this);
    private_->setObjectName("aiAnswerPrivate");
    private_->setAccessibleDescription(tr("Whether the AI's answer holds e-mail addresses, file paths or keys"));
    private_->setTextFormat(Qt::PlainText);
    private_->setWordWrap(true);
    private_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    root->addWidget(private_);
    save_ = new QPushButton(tr("Sav&e the answer as a file..."), this);
    save_->setObjectName("aiAnswerSave");
    save_->setAccessibleName(tr("Save the AI's answer as a file"));
    root->addWidget(save_);
    connect(save_, &QPushButton::clicked, this, [this] { (void)save(); });
    connect(show_, &QPushButton::clicked, this, [this] {
        text_->setVisible(text_->isHidden());
        updateControls();
    });
    connect(copy_, &QPushButton::clicked, this, [this] {
        if (!answer_) return;
        QGuiApplication::clipboard()->setText(QString::fromUtf8(answer_->text.data(), static_cast<qsizetype>(answer_->text.size())));
        emit said(tr("The full reply was copied."));
    });
    connect(delete_, &QPushButton::clicked, this, [this] { remove(); });
    connect(aside_, &QPushButton::clicked, this, [this] { emit putAsideAsked(); });
    clear();
}


void AiAnswerBox::setAnswer(Answer answer) {
    clear();
    use_ = Use::None;
    takenAt_ = -1;
    takeRefusal_.clear();
    answer_ = std::move(answer);
    text_->setPlainText(QString::fromUtf8(answer_->text.data(), static_cast<qsizetype>(answer_->text.size())));
    private_->setText(personalData(answer_->text));
    updateWhere();
    updateControls();
    setVisible(true);
}

void AiAnswerBox::clear() {
    letGo();
    answer_.reset();
    applied_ = keptInSong_ = unused_ = toldKept_ = false;
    savedFile_.clear();
    saveError_.clear();
    copyNote_.clear();
    draftLine_.clear();
    where_->clear();
    private_->clear();
    text_->clear();
    text_->setVisible(false);
    updateControls();
    setVisible(false);
}

const std::string& AiAnswerBox::bytes() const {
    static const std::string none;
    return answer_ ? answer_->text : none;
}

void AiAnswerBox::setUnused() {
    if (!answer_ || unused_) return;
    unused_ = true;
    text_->setVisible(true);
    updateWhere();
    updateControls();
}

void AiAnswerBox::resultGone() {
    if (!answer_) return;
    if (unused_ || answer_->paid) return setUnused();
    tellKept(ai::apiroute::kDropped);  // a stand-in's answer: let go without a question
    clear();
}

// MG-4803: the first way counts; a later one adds nothing to the record.
void AiAnswerBox::tellKept(const char* way) {
    if (!answer_ || toldKept_) return;
    toldKept_ = true;
    emit kept(answer_->callId, way);
}

void AiAnswerBox::letGo() {
    if (mayGo_) tellKept(ai::apiroute::kDropped);
    mayGo_ = false;
}

void AiAnswerBox::exchangeAnswer(AiAnswerBox& other) {
    const bool open = textOpen(), otherOpen = other.textOpen();
    std::swap(answer_, other.answer_);
    std::swap(applied_, other.applied_);
    std::swap(keptInSong_, other.keptInSong_);
    std::swap(unused_, other.unused_);
    std::swap(use_, other.use_);
    std::swap(takenAt_, other.takenAt_);
    std::swap(untaken_, other.untaken_);
    std::swap(takeRefusal_, other.takeRefusal_);
    std::swap(savedFile_, other.savedFile_);
    std::swap(saveError_, other.saveError_);
    std::swap(copyNote_, other.copyNote_);
    std::swap(draftLine_, other.draftLine_);
    std::swap(toldKept_, other.toldKept_);
    std::swap(mayGo_, other.mayGo_);
    const auto refresh = [](AiAnswerBox& box, bool textShown) {
        const std::string& text = box.bytes();
        box.text_->setPlainText(QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size())));
        box.text_->setVisible(textShown);
        box.private_->setText(box.answer_ ? personalData(text) : QString());
        box.where_->clear();
        box.updateWhere();
        box.updateControls();
        box.setVisible(box.hasAnswer());
    };
    refresh(*this, otherOpen);
    refresh(other, open);
}

void AiAnswerBox::askLike(const AiAnswerBox& other) {
    dropRunner_ = other.dropRunner_;
    questionRunner_ = other.questionRunner_;
    savePathRunner_ = other.savePathRunner_;
    songInMemory_ = other.songInMemory_;
    setReadOnly(other.readOnly_);
}

void AiAnswerBox::setApplied(bool on) {
    const bool was = std::exchange(applied_, on);
    if (on && !songInMemory_) markUsed();  // MG-5284 (N5): a song in memory holds it only once it is stored (songStored)
    else if (was) giveBackUse();  // MG-5231 FR-017: what was applied isn't stored after all, so it is offered again
    if (on && !songInMemory_) tellKept(ai::apiroute::kInSong);
    updateControls();
}

void AiAnswerBox::setKeptInSong(bool on) {
    keptInSong_ = on;
    if (on) markUsed();
    if (on && !songInMemory_) tellKept(ai::apiroute::kInSong);
    updateControls();
}

void AiAnswerBox::songStored() {
    if (!applied_) return;
    markUsed();
    tellKept(ai::apiroute::kInSong);
}


void AiAnswerBox::updateControls() {
    for (auto* b : {show_, copy_}) b->setVisible(unused());
    delete_->setVisible(unused() && !readOnly_);  // MG-5284 (reader's point 14, N10): a read-only window removes no file
    if (aside_) aside_->setVisible(canPutAside());
    show_->setText(text_->isHidden() ? tr("Sho&w the reply") : tr("&Hide the reply"));
}

bool AiAnswerBox::textOpen() const { return answer_ && !text_->isHidden(); }
QString AiAnswerBox::shownText() const { return textOpen() ? text_->toPlainText() : QString(); }
QString AiAnswerBox::whereText() const { return where_->text(); }
QString AiAnswerBox::privateText() const { return private_->text(); }

void AiAnswerBox::setDraftLine(const QString& line) {
    draftLine_ = line;
    if (!line.isEmpty() && !songInMemory_) tellKept(ai::apiroute::kInSong);  // MG-4803: the song it holds is in the song's folder
    updateWhere();
}

QStringList AiAnswerBox::checkNotes(const ai::UnusedAnswer& answer) {
    QStringList notes;
    if (answer.refusedByCheck) notes << tr("A safety check refused this answer, so the studio doesn't store it.");
    if (answer.raw)
        notes << (answer.brokeOff ? tr("The server's reply could not be read as an answer. It is shown as far as it came.")
                                  : tr("The server's reply could not be read as an answer. It is shown as it came."));
    return notes;
}

void AiAnswerBox::setCopyNote(const QString& note) {
    copyNote_ = note;
    updateWhere();
}

void AiAnswerBox::setSavedFile(const QString& path) {
    savedFile_ = path;
    updateWhere();
}

void AiAnswerBox::updateWhere() {
    if (!answer_) return;
    QStringList t;
    if (!answer_->routeFile.isEmpty()) {
        const QString file = QDir::toNativeSeparators(answer_->routeFile);
        t << (unused_ ? tr("The full reply is saved in %1. You can show or copy it below.") : tr("The full reply is saved in %1.")).arg(file);
    }
    if (!savedFile_.isEmpty()) t << tr("You saved the answer in %1.").arg(QDir::toNativeSeparators(savedFile_));
    if (t.isEmpty() && answer_->storeFailed)  // MG-5231: closing asks, so it doesn't say that closing loses it (owner text 3)
        t << tr("This answer couldn't be saved and is only in this window. If the program stops or the power fails, it is lost. Save it as a file to keep it.");
    if (t.isEmpty() && answer_->heldInSong) t << tr("The song's record of the run holds this answer, but the studio can show it only here.");
    if (t.isEmpty() && !draftLine_.isEmpty())
        t << tr("The song of this answer is the draft line %1 of the open song. The full text of the answer is only in this window. If the window closes, the program stops or the power fails, the text is lost. Save it as a file to keep it.").arg(draftLine_);
    if (t.isEmpty()) t << tr("This answer is only in this window. If the window closes, the program stops or the power fails, it is lost. Save it as a file to keep it.");
    if (!copyNote_.isEmpty()) t << copyNote_;
    if (!saveError_.isEmpty()) t << tr("The answer was not saved: %1. It is still here.").arg(saveError_);
    where_->setText(t.join('\n'));
}

bool AiAnswerBox::save() {
    if (!answer_) return false;
    const QString suggested = QDir(qt::studioDocumentsFolder()).filePath(suggestedName(answer_->callId));
    const QString path = savePathRunner_ ? savePathRunner_(suggested)
                                         : QFileDialog::getSaveFileName(this, tr("Save the AI's answer"), suggested, tr("Text (*.txt);;All files (*)"));
    if (path.isEmpty()) return false;  // no place chosen: nothing changes
    QSaveFile f(path);
    const qint64 size = static_cast<qint64>(answer_->text.size());
    const bool ok = f.open(QIODevice::WriteOnly) && f.write(answer_->text.data(), size) == size && f.commit();
    if (ok) savedFile_ = path;
    if (ok) tellKept(ai::apiroute::kInFile);
    saveError_ = ok ? QString() : f.errorString();
    updateWhere();
    if (ok) emit saved(path);
    return ok;
}

AiAnswerBox::Choice AiAnswerBox::ask() {
    emit aboutToAsk();
    if (dropRunner_) return dropRunner_();
    const QString question = !draftLine_.isEmpty() ? tr("The full text of this answer was paid for and is only in this window. If you go on, it is lost. Its song stays on the draft line %1.").arg(draftLine_)
                             : answer_->heldInSong ? tr("The studio can show this answer only in this window. If you go on, it closes here; the song's record of the run still holds it.")
                             : answer_->paid       ? tr("This answer was paid for and is only in this window. If you go on, it is lost.")
                                                   : tr("This answer is only in this window. If you go on, it is lost.");
    if (questionRunner_) return questionRunner_(question) ? Choice::Discard : Choice::GoBack;
    QMessageBox box(QMessageBox::Warning, tr("The AI's answer isn't saved"), question, QMessageBox::NoButton, this);
    box.setObjectName("aiAnswerDropBox");
    box.setInformativeText(private_->text());  // before "Save as a file"
    QPushButton* save = box.addButton(tr("Save as a file..."), QMessageBox::AcceptRole);
    QPushButton* discard = box.addButton(tr("Discard the answer"), QMessageBox::DestructiveRole);
    QPushButton* back = box.addButton(tr("Go back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);
    box.setEscapeButton(back);
    box.exec();
    if (box.clickedButton() == save) return Choice::Save;
    return box.clickedButton() == discard ? Choice::Discard : Choice::GoBack;
}

bool AiAnswerBox::onDisk() const {
    const auto holdsAll = [this](const QString& path) {
        QFile f(path);
        const auto size = static_cast<qint64>(answer_->text.size());
        return !path.isEmpty() && f.size() == size && f.open(QIODevice::ReadOnly) && f.readAll().toStdString() == answer_->text;
    };
    return answer_ && (holdsAll(savedFile_) || holdsAll(answer_->routeFile));
}

std::filesystem::path answerRouteFolder(const QString& file) {
    return std::filesystem::path(file.toStdWString()).parent_path().parent_path().parent_path().parent_path();
}

namespace {
// MG-5284: the record key and the answer's own name of a stored answer file, from `<folder>/projects/<key>/replies/<answer>.<...>`.
struct RouteName {
    std::filesystem::path folder;
    std::string key, answer;
};
std::optional<RouteName> routeNameOf(const QString& file) {
    const std::filesystem::path p(file.toStdWString());
    if (p.parent_path().filename() != L"replies") return std::nullopt;
    const QString name = QString::fromStdWString(p.filename().wstring());
    const QString answer = name.left(name.indexOf(QLatin1Char('.')));
    if (!answer.startsWith(QStringLiteral("api-call-"))) return std::nullopt;
    return RouteName{answerRouteFolder(file), QString::fromStdWString(p.parent_path().parent_path().filename().wstring()).toStdString(),
                     answer.toStdString()};
}
QString usedNameOf(const RouteName& n) {
    return QString::fromStdWString((n.folder / "projects" / n.key / "replies" / (n.answer + ".used.txt")).wstring());
}
}  // namespace

bool AiAnswerBox::canPutAside() const {
    // ruling 517: the New song window too (a song in memory); FR-006 and SC-004 make no exception
    if (!answer_ || readOnly_ || applied_ || keptInSong_ || use_ == Use::Used || answer_->routeFile.isEmpty()) return false;
    if (answer_->routeFile.endsWith(QStringLiteral(".used.txt")) || !routeNameOf(answer_->routeFile)) return false;
    return QFileInfo::exists(answer_->routeFile);
}

bool AiAnswerBox::putAside() {
    if (!canPutAside()) return false;
    markUsed();
    if (use_ != Use::Used) return false;  // the rename failed: nothing changes, and it is offered again
    const QString where = QDir::toNativeSeparators(answer_->routeFile);
    tellKept(ai::apiroute::kDropped);
    mayGo_ = false;
    clear();
    emit said(tr("The answer was put aside and won't be offered again. It stays as plain text in %1 until you delete it.").arg(where));
    return true;
}

std::string AiAnswerBox::takenAnswer() const {
    if (!answer_ || use_ != Use::Taken) return {};
    const auto n = routeNameOf(answer_->routeFile);
    return n ? n->answer : std::string();
}

void AiAnswerBox::dropQuietly() {
    mayGo_ = false;
    toldKept_ = true;
    clear();
}

void AiAnswerBox::setReadOnly(bool on) {
    readOnly_ = on;
    updateControls();
}

void AiAnswerBox::markTold() {
    if (!answer_) return;
    markUsed();
    tellKept(ai::apiroute::kTold);
}

void AiAnswerBox::markUsed() {
    if (!answer_ || answer_->routeFile.isEmpty() || use_ == Use::Used) return;
    if (use_ == Use::Taken) {  // MG-5284 (N5): taken -> used, now that the song holds it; a failure leaves it taken for the next opening
        const auto n = routeNameOf(answer_->routeFile);
        if (!n || !ai::apiroute::settleTaken(n->folder, n->key, n->answer, takenAt_)) return;
        use_ = Use::Used;
        // in the form the name had before the take, so a give-back after the store failed names the same file (T030)
        answer_->routeFile = untaken_.endsWith(QStringLiteral(".txt")) ? untaken_.left(untaken_.size() - 4) + QStringLiteral(".used.txt") : usedNameOf(*n);
        updateWhere();
        updateControls();
        return;
    }
    const std::string file = answer_->routeFile.toUtf8().toStdString();
    if (!ai::apiroute::markAnswerUsed(file)) return;  // not an answer of that route, or the rename failed: offered again
    use_ = Use::Used;
    answer_->routeFile = QString::fromStdString(ai::apiroute::usedAnswerFile(file));
    updateWhere();
    updateControls();
}

bool AiAnswerBox::takeForUse() {
    takeRefusal_.clear();
    if (!answer_ || answer_->routeFile.isEmpty() || use_ != Use::None) return true;
    const auto n = routeNameOf(answer_->routeFile);
    if (!n || answer_->routeFile.endsWith(QStringLiteral(".used.txt"))) return true;  // not a stored answer of that route
    std::int64_t at = -1;
    switch (ai::apiroute::takeAnswer(n->folder, n->key, n->answer, &at)) {
    case ai::apiroute::TakeResult::Taken:
        use_ = Use::Taken;
        takenAt_ = at;
        untaken_ = answer_->routeFile;
        answer_->routeFile = QString::fromStdWString((n->folder / "projects" / n->key / "replies" / (n->answer + "." + std::to_string(at) + ".taken.txt")).wstring());
        updateWhere();
        return true;
    case ai::apiroute::TakeResult::NotUnused:  // FR-017: another window has it (taken or used)
        return false;
    case ai::apiroute::TakeResult::NotMarked:
    case ai::apiroute::TakeResult::NotRenamed:
        break;
    }
    if (!songInMemory_) return true;  // a song with a folder: its lock guards it, so the candidate or version is stored all the same
    takeRefusal_ = tr("This answer can't be used right now. Nothing was changed. Try again, or start the studio again.");
    return false;
}

void AiAnswerBox::giveBackUse() {
    if (!answer_ || use_ == Use::None) return;
    const Use was = std::exchange(use_, Use::None);
    if (was == Use::Taken) {  // N2, M1: only the taken file of this take
        const auto n = routeNameOf(answer_->routeFile);
        if (!n || !ai::apiroute::giveBackTaken(n->folder, n->key, n->answer, takenAt_)) return;
        const QString before = std::exchange(untaken_, QString());
        answer_->routeFile = !before.isEmpty() ? before  // the same name, so a claim or a comparison by name still matches
                                               : QString::fromStdWString((n->folder / "projects" / n->key / "replies" / (n->answer + ".txt")).wstring());
        updateWhere();
        return;
    }
    const std::string used = answer_->routeFile.toUtf8().toStdString();
    if (!ai::apiroute::unmarkAnswerUsed(used)) return;
    answer_->routeFile = answer_->routeFile.left(answer_->routeFile.size() - 9) + QStringLiteral(".txt");
    updateWhere();
}

void AiAnswerBox::remove() {
    if (!answer_ || readOnly_) return;
    const QString file = answer_->routeFile;
    if (file.isEmpty() || !QFile::exists(file)) {
        if (!mayDrop(Leave::Send)) return;
    } else {
        const QString question = tr("Delete the text of this reply and its file? The song and the record of the call stay.");
        bool yes = false;
        if (questionRunner_) {
            yes = questionRunner_(question);
        } else {
            QMessageBox box(QMessageBox::Warning, tr("Delete the reply"), question, QMessageBox::Yes | QMessageBox::No, this);
            box.setAccessibleName(tr("Delete the reply"));
            box.setDefaultButton(QMessageBox::No);
            box.setEscapeButton(QMessageBox::No);
            yes = box.exec() == QMessageBox::Yes;
        }
        if (!yes) return;
        if (!QFile::remove(file)) {
            emit said(tr("The reply was not deleted: %1 cannot be removed.").arg(QDir::toNativeSeparators(file)));
            return;
        }
    }
    tellKept(ai::apiroute::kDropped);
    clear();
    emit said(tr("The reply was deleted. The song is unchanged."));
    emit deleted();
}

bool AiAnswerBox::mayDrop(Leave how) {
    mayGo_ = false;
    if (!answer_) return true;
    if (onDisk()) {
        tellKept(ai::apiroute::kInFile);
        return true;
    }
    if (!songInMemory_ && (applied_ || (how == Leave::Close && keptInSong_))) return true;
    // MG-3939 asks for every reply that was not used; a stand-in's is no loss when the person cancels it.
    if (!answer_->paid && (how == Leave::Cancel || !unused_)) return mayGo_ = true;
    switch (ask()) {
    case Choice::Save: return save();
    case Choice::Discard: return mayGo_ = true;
    case Choice::GoBack: break;
    }
    setVisible(true);  // a box whose file is gone was hidden (the brief part)
    return false;
}

}  // namespace mg::gui
