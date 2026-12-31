// MG-3589 studio AI verbs panel.
#include "ai_verb_panel.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QScopeGuard>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "accessible_alerts.h"
#include "ai_answer_box.h"
#include "ai_verb_preview.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/generators/candidate_record.h"
#include "brief_editor.h"
#include "midigenesis/ai/connect_reopen.h"
#include "midigenesis/ai/model_names.h"
#include "midigenesis/workspace/approval_author.h"
#include "midigenesis/workspace/chart_project.h"
#include "network_mode_link.h"
#include "private_line.h"
#include "window_thread.h"

namespace mg::gui {

namespace v = ai::verbs;

constexpr const char* kLockedCode = "ai.verb.locked";         // MG-4740: refused before the send
constexpr const char* kNotStoredCode = "ai.verb.not_stored";  // MG-4740: the newest edits could not be stored first
constexpr const char* kSongChangedCode = "ai.verb.song_changed";  // MG-4805: the song is not the one of the preview any more
constexpr const char* kBranchChangedCode = "ai.verb.branch_changed";  // MG-4958: another branch came in front

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }

QString fieldsText(const std::vector<v::Field>& fs) {
    QStringList l;
    for (auto f : fs) l << q(v::fieldName(f));
    return l.join(", ");
}

std::vector<v::Field> parseFields(const QString& text) {
    std::vector<v::Field> out;
    for (const auto& part : text.split(',', Qt::SkipEmptyParts))
        if (auto f = v::fieldFromName(part.trimmed().toLower().toStdString())) out.push_back(*f);
    return out;
}

// MG-5284 (plan item 10): a brought-back answer's kept line goes to the record of its own key; no transport sent it now.
void writeKeptLine(const ws::WorkspaceService& song, const std::string& key, bool off, const std::filesystem::path& folder,
                   VerbTransport* answeredBy, const std::string& call, const std::string& way) {
    if (!key.empty()) {  // N10: read-only writes nothing; finding 8a: nor does a file that doesn't match its line
        if (!song.readOnly() && !off) (void)ai::apiroute::recordAnswer(folder, key, call, way);
    } else if (answeredBy) {
        answeredBy->answerKept(call, way);  // MG-4803
    }
}

QString verbLabel(v::Verb verb) {
    switch (verb) {
    case v::Verb::Create: return QObject::tr("Create a song");
    case v::Verb::Ask: return QObject::tr("Ask about the song");
    case v::Verb::SectionEdit: return QObject::tr("Edit the selected bars");
    case v::Verb::GlobalChange: return QObject::tr("Change the whole song");
    }
    return {};
}
}  // namespace

struct AiVerbPanel::Aside {
    std::string branch;  // name or id
    QString name;        // as it was when the answer was laid aside
    AiAnswerBox* box = nullptr;
    QString status, preview, answerText, modelText, outbound;
    std::string sentence, requestBranch, preparedToken, callRecordId, cliVersion, answerKey, modelAsked;
    std::optional<v::VerbRequest> request;
    std::optional<Composition> base;
    std::optional<v::VerbCheck> check;
    std::optional<std::string> candidate, modelServed;
    std::optional<ai::apiroute::UnusedAnswer> waiting, brought;
    std::filesystem::path keptFolder;
    std::shared_ptr<VerbTransport> transport, answeredBy;
    QString resultNote, claimed, repeatsNote;
    QStringList links;
    bool notKept = false, keptLinesOff = false, gotText = false, nothingToApply = false;
};

AiVerbPanel::AiVerbPanel(ws::WorkspaceService& song, std::string branch, QWidget* parent)
    : QWidget(parent), song_(&song), branch_(std::move(branch)), requestBranch_(branch_) {
    setObjectName("aiVerbPanel");
    setAccessibleName(tr("AI verbs"));
    auto* root = new QVBoxLayout(this);
    backend_ = new QLabel(this);
    backend_->setObjectName("aiVerbBackend");
    backend_->setAccessibleDescription(tr("The AI that receives the request"));
    root->addWidget(backend_);
    auto* form = new QFormLayout();
    verbBox_ = new QComboBox(this);
    verbBox_->setObjectName("aiVerbKind");
    verbBox_->setAccessibleName(tr("What the AI should do"));
    for (auto verb : {v::Verb::Ask, v::Verb::SectionEdit, v::Verb::GlobalChange, v::Verb::Create})
        verbBox_->addItem(verbLabel(verb), static_cast<int>(verb));
    form->addRow(tr("&Verb:"), verbBox_);
    scope_ = new QLabel(this);
    scope_->setObjectName("aiVerbScope");
    scope_->setAccessibleDescription(tr("The part of the song the request is about"));
    form->addRow(tr("Scope:"), scope_);
    occurrence_ = new QComboBox(this);
    occurrence_->setObjectName("aiVerbOccurrence");
    occurrence_->setAccessibleName(tr("Section occurrence"));
    form->addRow(tr("&Occurrence:"), occurrence_);
    lanes_ = new QLineEdit(this);
    lanes_->setObjectName("aiVerbLanes");
    lanes_->setAccessibleName(tr("Lane codes to change"));
    lanes_->setPlaceholderText(tr("lane codes, e.g. KICK,SNARE,HATS"));
    form->addRow(tr("&Lanes:"), lanes_);
    auto* bars = new QHBoxLayout();
    barFrom_ = new QSpinBox(this);
    barTo_ = new QSpinBox(this);
    barFrom_->setObjectName("aiVerbBarFrom");
    barTo_->setObjectName("aiVerbBarTo");
    barFrom_->setAccessibleName(tr("First bar"));
    barTo_->setAccessibleName(tr("Last bar"));
    barFrom_->setRange(1, 9999);
    barTo_->setRange(1, 9999);
    bars->addWidget(barFrom_);
    bars->addWidget(barTo_);
    form->addRow(tr("&Bars:"), bars);
    connect(occurrence_, &QComboBox::activated, this, [this] {
        const QString d = occurrence_->currentData().toString();
        const int from = d.section('|', 1, 1).toInt(), to = d.section('|', 2, 2).toInt();
        if (from > 0) {
            barFrom_->setValue(from);
            barTo_->setValue(to);
        }
        selectionFromControls();
    });
    for (auto* sb : {barFrom_, barTo_}) connect(sb, &QSpinBox::valueChanged, this, [this] { selectionFromControls(); });
    connect(lanes_, &QLineEdit::editingFinished, this, [this] { selectionFromControls(); });
    sentence_ = new QPlainTextEdit(this);
    sentence_->setObjectName("aiVerbSentence");
    sentence_->setAccessibleName(tr("Your sentence to the AI"));
    sentence_->setMaximumHeight(90);
    form->addRow(tr("&Sentence:"), sentence_);
    fields_ = new QLineEdit(this);
    fields_->setObjectName("aiVerbFields");
    fields_->setAccessibleName(tr("Fields a whole-song change may touch"));
    fields_->setPlaceholderText(tr("from the sentence, e.g. pitch, velocity"));
    form->addRow(tr("&Fields:"), fields_);
    root->addLayout(form);
    prepare_ = new QPushButton(tr("P&repare send..."), this);
    prepare_->setObjectName("aiVerbPrepare");
    prepare_->setAccessibleName(tr("Prepare the request and show what will be sent"));
    root->addWidget(prepare_);

    question_label_ = new QLabel(this);
    question_label_->setObjectName("aiVerbQuestion");
    question_label_->setWordWrap(true);
    choices_ = new QComboBox(this);
    choices_->setObjectName("aiVerbChoices");
    choices_->setAccessibleName(tr("Answers to the question"));
    answer_ = new QPushButton(tr("A&nswer"), this);
    answer_->setObjectName("aiVerbAnswer");
    answer_->setAccessibleName(tr("Answer the question"));
    auto* qrow = new QHBoxLayout();
    qrow->addWidget(choices_, 1);
    qrow->addWidget(answer_);
    root->addWidget(question_label_);
    root->addLayout(qrow);

    outbound_ = new QPlainTextEdit(this);
    outbound_->setObjectName("aiVerbOutbound");
    outbound_->setReadOnly(true);
    outbound_->setAccessibleName(tr("The exact text that will be sent"));
    root->addWidget(outbound_);
    copyNotice_ = new CopyNotice(song_, this);  // MG-4260
    copyNotice_->setObjectName("aiVerbCopyNotice");
    root->addWidget(copyNotice_);
    root->addWidget(new PrivateLine(song.privateMarksSource(), this));  // MG-4341
    auto* srow = new QHBoxLayout();
    send_ = new QPushButton(tr("Sen&d"), this);
    send_->setObjectName("aiVerbSend");
    send_->setAutoDefault(false);  // MG-4864: Enter elsewhere in the New song window never sends
    send_->setAccessibleName(tr("Send the text shown above, once"));
    cancel_ = new QPushButton(tr("&Cancel send"), this);
    cancel_->setAutoDefault(false);  // nor stops a paid request
    cancel_->setObjectName("aiVerbCancelSend");
    cancel_->setAccessibleName(tr("Stop the running request"));
    srow->addWidget(send_);
    srow->addWidget(cancel_);
    root->addLayout(srow);

    answerLabel_ = new QLabel(this);
    answerLabel_->setObjectName("aiVerbAnswerText");
    answerLabel_->setWordWrap(true);
    answerLabel_->setTextFormat(Qt::RichText);
    answerLabel_->setTextInteractionFlags(Qt::TextBrowserInteraction);
    answerLabel_->setOpenExternalLinks(false);
    root->addWidget(answerLabel_);
    modelNote_ = new QLabel(this);  // MG-1329 FR-012: only for an answer of another model; stays until the next request
    modelNote_->setObjectName("aiVerbModelNote");
    modelNote_->setAccessibleDescription(tr("Which model wrote the answer"));
    modelNote_->setTextFormat(Qt::PlainText);
    modelNote_->setWordWrap(true);
    modelNote_->hide();
    root->addWidget(modelNote_);
    preview_ = new AiVerbPreview(this);
    root->addWidget(preview_);
    answerBox_ = new AiAnswerBox(this);
    root->addWidget(answerBox_);
    waitingLine_ = new QLabel(this);
    waitingLine_->setObjectName("aiVerbWaiting");
    waitingLine_->setAccessibleDescription(tr("Answers for other branches"));
    waitingLine_->setTextFormat(Qt::PlainText);
    waitingLine_->setWordWrap(true);
    waitingLine_->hide();
    root->addWidget(waitingLine_);
    asideBoxes_ = new QWidget(this);
    asideBoxes_->hide();
    status_ = new QLabel(this);
    status_->setObjectName("aiVerbStatus");
    status_->setWordWrap(true);
    root->addWidget(status_);
    openNetworkMode_ = new NetworkModeButton(this);
    openNetworkMode_->setObjectName("aiVerbOpenNetworkMode");
    root->addWidget(openNetworkMode_, 0, Qt::AlignLeft);
    difference_ = new QLabel(this);
    difference_->setObjectName("aiVerbDifference");
    difference_->setAccessibleDescription(tr("Difference of the last applied AI edit"));
    difference_->setTextFormat(Qt::PlainText);
    difference_->setWordWrap(true);
    difference_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    difference_->setVisible(false);
    root->addWidget(difference_);
    proofE_ = new ProofEPanel(song, this);
    root->addWidget(proofE_);
    connect(proofE_, &ProofEPanel::songChanged, this, &AiVerbPanel::songChanged);
    connect(proofE_, &ProofEPanel::applied, this, [this](const QString& sentence, bool offline) { emit resultApplied(sentence, !offline); });
    connect(proofE_, &ProofEPanel::sendEnded, this, [this] { requestEnded(); });

    watcher_ = new QFutureWatcher<VerbSendResult>(this);
    waitNotice_ = std::make_unique<WaitNotice>([this] { return status_->text(); }, [this](const QString& s) { setStatus(s); }, [this](int seconds) {
        return tr("Waiting %1 s before sending to %2: the provider asked for this pause after too many requests. This request has not been sent "
                  "yet; Cancel send now adds no cost.")
            .arg(seconds)
            .arg(transport_ ? transport_->label() : tr("the AI"));
    });
    connect(watcher_, &QFutureWatcher<VerbSendResult>::finished, this, [this] {
        waitNotice_->stop();
        const std::size_t before = outcomes_.size();
        const VerbSendResult r = watcher_->result();
        reply(r);
        awaitingReply_ = false;
        // MG-4866: said once, when the result is complete. What failed, was refused or could not be saved interrupts; what the person
        // stopped doesn't.
        const bool bad = (outcomes_.size() > before &&
                          (outcomes_.back().kind == "refused" || (outcomes_.back().kind == "cancelled" && !outcomes_.back().code.empty()))) ||
                         (r.cancelled && r.unusedReply && r.replyFile.empty());
        announce(this, bad ? AlertLevel::Assertive : AlertLevel::Polite, statusText());
        // MG-4958: the person switched while it ran, and the branch in front has an answer waiting. Without an answer now, what
        // became of the request stays on the status line.
        (void)takeBack(gotText_ ? QString() : statusText());
        markShown();
        updateHeader();
        requestEnded();
    });
    connect(prepare_, &QPushButton::clicked, this, [this] { (void)prepare(); });
    connect(answer_, &QPushButton::clicked, this, [this] { (void)answerQuestion(choices_->currentIndex()); });
    connect(send_, &QPushButton::clicked, this, [this] { (void)confirmSend(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancel(); });
    connect(answerLabel_, &QLabel::linkActivated, this, [this](const QString& l) { openBarLink(l); });
    connect(answerBox_, &AiAnswerBox::said, this, [this](const QString& t) { setStatus(t); });
    connect(answerBox_, &AiAnswerBox::deleted, this, [this] {
        if (!claimed_.isEmpty()) offerNextKept();
    });
    connect(answerBox_, &AiAnswerBox::kept, this, [this](const std::string& call, const std::string& way) {
        writeKeptLine(*song_, answerKey_, keptLinesOff_, keptFolder_, answeredBy_.get(), call, way);
    });
    connect(answerBox_, &AiAnswerBox::putAsideAsked, this, [this] { cancelResult(); });  // MG-5284 (FR-006): as Cancel of the result
    answerBox_->setReadOnly(song_->readOnly());
    connect(preview_, &AiVerbPreview::applyRequested, this, [this] { (void)applyResult(); });
    connect(preview_, &AiVerbPreview::cancelRequested, this, [this] { cancelResult(); });
    connect(verbBox_, &QComboBox::currentIndexChanged, this, [this] {
        // MG-5284 (reader's M3): while an earlier answer that can be applied is offered, a change of kind leaves the offer, its
        // Apply and its line as they are; Prepare lets it go as before. MG-4958: so does one that waits for another branch.
        if (!brought_ && !waitsElsewhere()) resetRun();
        updateHeader();
    });
    refreshSong();
    resetRun();
    updateHeader();
    offerKeptAnswer();  // MG-5231 ruling 467: a panel built late brings it back too
}

void AiVerbPanel::setBranch(std::string branch) {
    if (branch.empty() || branch == branch_) return;
    branch_ = std::move(branch);
    refreshSong();  // the sections and bars of the next request
    selectionFromControls();
    QString notSentText;
    if (!busy() && !check_ && (request_ || question_)) {  // MG-4958 (FR-003): a text of the branch before is not sent
        request_.reset();
        question_.reset();
        notSent(kBranchChangedCode, {});
        notSentText = statusText();
    }
    if (!takeBack(notSentText)) {
        offerResultHere();
        offerWaitingAnswer();
    }
    updateHeader();
}

bool AiVerbPanel::isInFront(const std::string& branch) const {
    if (branch == branch_) return true;
    if (const auto all = song_->branches(); all.ok())
        for (const auto& b : all.value())
            if (b.id.str() == branch || b.name == branch) return b.id.str() == branch_ || b.name == branch_;
    return false;
}

bool AiVerbPanel::waitsElsewhere() const {
    if (busy()) return false;
    if (check_ && check_->canApply() && request_ && !notKept_) return !isInFront(requestBranch_);
    return waiting_ && answerBox_->hasAnswer() && answerBox_->routeFile() == q(waiting_->file) && !isInFront(waiting_->facts.branch);
}

void AiVerbPanel::exchange(Aside& o) {
    answerBox_->exchangeAnswer(*o.box);
    std::swap(input_.sentence, o.sentence);  // names the version when the result is applied
    std::swap(requestBranch_, o.requestBranch);
    std::swap(preparedToken_, o.preparedToken);
    std::swap(callRecordId_, o.callRecordId);
    std::swap(cliVersion_, o.cliVersion);
    std::swap(answerKey_, o.answerKey);
    std::swap(modelAsked_, o.modelAsked);
    std::swap(request_, o.request);
    std::swap(base_, o.base);
    std::swap(check_, o.check);
    std::swap(candidate_, o.candidate);
    std::swap(modelServed_, o.modelServed);
    std::swap(waiting_, o.waiting);
    std::swap(brought_, o.brought);
    std::swap(keptFolder_, o.keptFolder);
    std::swap(transport_, o.transport);  // its outcome goes to the record of the connection it came from
    std::swap(answeredBy_, o.answeredBy);
    std::swap(resultNote_, o.resultNote);
    std::swap(claimed_, o.claimed);
    std::swap(repeatsNote_, o.repeatsNote);
    std::swap(links_, o.links);
    std::swap(notKept_, o.notKept);
    std::swap(keptLinesOff_, o.keptLinesOff);
    std::swap(gotText_, o.gotText);
    std::swap(nothingToApply_, o.nothingToApply);
    const auto swapText = [](QString now, QString& kept, const auto& show) {
        std::swap(now, kept);
        show(now);
    };
    swapText(answerLabel_->text(), o.answerText, [this](const QString& t) { answerLabel_->setText(t); });
    swapText(modelNote_->text(), o.modelText, [this](const QString& t) {
        modelNote_->setText(t);
        modelNote_->setVisible(!t.isEmpty());
    });
    swapText(outbound_->toPlainText(), o.outbound, [this](const QString& t) { outbound_->setPlainText(t); });
    swapText(status_->text(), o.status, [this](const QString& t) {
        status_->setText(t);
        openNetworkMode_->follow(t);
    });
    swapText(preview_->text(), o.preview, [this](const QString& t) {
        if (t.isEmpty()) preview_->clear();
        else preview_->showRefused(t);  // Apply off; offerResultHere shows a result that can be applied
    });
    copyNotice_->forget();
}

void AiVerbPanel::layAside() {
    auto a = std::make_unique<Aside>();
    const bool stored = waiting_ && !request_ && answerBox_->routeFile() == q(waiting_->file);
    a->branch = stored ? waiting_->facts.branch : requestBranch_;
    a->name = branchName(a->branch);
    a->box = new AiAnswerBox(asideBoxes_);
    a->box->askLike(*answerBox_);
    connect(a->box, &AiAnswerBox::kept, this,
            [this, held = a.get()](const std::string& call, const std::string& way) {
                writeKeptLine(*song_, held->answerKey, held->keptLinesOff, held->keptFolder, held->answeredBy.get(), call, way);
            });
    a->requestBranch = branch_;
    a->transport = transport_;  // stays the one of the next request too
    exchange(*a);
    aside_.push_back(std::move(a));
    sayWhoWaits();
}

bool AiVerbPanel::takeBack(const QString& said) {
    if (busy() || asking_ || aside_.empty()) return false;
    auto it = std::find_if(aside_.begin(), aside_.end(), [this](const auto& a) { return isInFront(a->branch); });
    const bool gone = it == aside_.end();
    if (gone) {  // an answer whose branch the song no longer has comes when its place is free
        if (answerBox_->hasAnswer() || check_ || request_ || question_) return false;
        it = std::find_if(aside_.begin(), aside_.end(), [this](const auto& a) { return branchGone(a->branch); });
        if (it == aside_.end()) return false;
    } else if (answerBox_->hasAnswer() && isInFront(requestBranch_) && !waitsElsewhere()) {
        return false;  // the one shown is of this branch as well
    }
    const std::unique_ptr<Aside> a = std::move(*it);
    aside_.erase(it);
    if (answerBox_->hasAnswer()) layAside();
    releaseClaim();  // only when no answer was there to lay aside
    question_.reset();
    exchange(*a);
    delete a->box;
    if (check_ && check_->canApply() && request_ && !notKept_) {
        offerResultHere();
    } else if (gone && waiting_) {
        setStatus(otherBranchText(waiting_->facts.branch));
    } else {
        offerWaitingAnswer();
    }
    if (!said.isEmpty()) setStatus(said + QLatin1Char(' ') + statusText());
    markShown();
    sayWhoWaits();
    return true;
}

// MG-5231, ruling 487: an answer with nothing to apply isn't offered again once it was shown. MG-4958 (FR-011): one that was laid
// aside at once wasn't shown yet.
void AiVerbPanel::markShown() {
    if (std::exchange(nothingToApply_, false)) answerBox_->markSeen();
}

void AiVerbPanel::sayWhoWaits() {
    QStringList lines;
    for (const auto& a : aside_) {
        const QString now = branchName(a->branch);
        lines << tr("An answer for the branch %1 is waiting in this tab. It is shown again when you go back to that branch.").arg(now.isEmpty() ? a->name : now);
    }
    waitingLine_->setText(lines.join(QLatin1Char('\n')));
    waitingLine_->setVisible(!lines.isEmpty());
}

// FR-004: the paid answer stays here; it goes to no other branch.
void AiVerbPanel::refuseForGoneBranch() {
    const QString why = otherBranchText(requestBranch_);
    record("refused", "ai.verb.branch_gone");
    candidate_.reset();
    request_.reset();
    notKept_ = true;
    preview_->show(*check_, why, false);
    notUsed(why, false);
}

QString AiVerbPanel::branchName(const std::string& branch) const {
    if (const auto all = song_->branches(); all.ok())
        for (const auto& b : all.value())
            if (b.id.str() == branch || b.name == branch) return q(b.name);
    return {};
}

// MG-4958 (FR-010): the person reads which branch goes to the AI before pressing Send; a running or waiting request keeps its own.
QString AiVerbPanel::scopeLine() const {
    if (!song_) return scopeText();
    const auto all = song_->branches();
    const QString name = all.ok() && all.value().size() > 1 ? branchName(request_ ? requestBranch_ : branch_) : QString();
    return name.isEmpty() ? scopeText() : scopeText() + QStringLiteral(". ") + tr("Branch: %1").arg(name);
}

// The sentences of MG-5284 for an answer that the box offers as not used: it has the buttons they name. A result that waits has only
// the one that saves it.
QString AiVerbPanel::otherBranchText(const std::string& branch) const {
    const QString name = branchName(branch);
    if (!name.isEmpty() && !answerBox_->unused())
        return tr("This answer was made for another branch of the song (%1), so it can't be applied here. Go back to that branch to apply it, or save the answer as a file.").arg(name);
    return name.isEmpty() ? tr("This answer was made for a branch that this song no longer has, so it can't be applied. You can show, copy, save or delete it.")
                          : tr("This answer was made for another branch of the song (%1), so it can't be applied here. You can show, copy, save or delete it.").arg(name);
}

bool AiVerbPanel::branchGone(const std::string& branch) const {
    const auto all = song_->branches();
    if (!all.ok()) return false;  // reading the song then gives its own error
    return std::none_of(all.value().begin(), all.value().end(),
                        [&branch](const auto& b) { return b.id.str() == branch || b.name == branch; });
}

// MG-4958 (FR-004, FR-005): Apply is on only while the branch of the result is in front. Nothing is kept, written or sent here.
void AiVerbPanel::offerResultHere() {
    const bool applicable = check_ && check_->canApply() && request_ && !notKept_ && (request_->verb == v::Verb::Create || candidate_ || brought_);
    if (!applicable) return;
    if (branchGone(requestBranch_)) return refuseForGoneBranch();
    if (requestBranch_ != branch_) {
        const QString why = otherBranchText(requestBranch_);
        preview_->show(*check_, why, false);
        setStatus(why);
        return;
    }
    preview_->show(*check_, resultNote_);
    setStatus(tr("Review the result, then Apply or Cancel. The song has not changed."));
}

// MG-4958 (FR-006): a stored answer that was refused only because another branch was in front.
void AiVerbPanel::offerWaitingAnswer() {
    if (busy() || !waiting_ || !answerBox_->hasAnswer() || answerBox_->routeFile() != q(waiting_->file)) return;
    const auto head = song_->snapshot(branch_);
    if (!head.ok() || head.value().branch.id.str() != waiting_->facts.branch) return;
    const ai::apiroute::UnusedAnswer again = *waiting_;
    releaseClaim();
    (void)showKeptAnswer(again);
}

void AiVerbPanel::refreshSong() {
    occurrence_->blockSignals(true);
    const QString keep = occurrence_->currentData().toString().section('|', 0, 0);
    occurrence_->clear();
    occurrence_->addItem(tr("none (whole song)"), QString());
    if (auto head = song_->snapshot(branch_); head.ok()) {
        const auto& c = head.value().envelope.score;
        for (std::size_t k = 0; k < c.sections.size(); ++k) {
            const auto& sec = c.sections[k];
            const QString id = QStringLiteral("s%1").arg(k + 1);
            occurrence_->addItem(tr("%1 %2, bars %3-%4").arg(id, q(sec.label)).arg(sec.startBar + 1).arg(sec.startBar + sec.bars),
                                 QStringLiteral("%1|%2|%3").arg(id).arg(sec.startBar + 1).arg(sec.startBar + sec.bars));
            if (id == keep) occurrence_->setCurrentIndex(occurrence_->count() - 1);
        }
    }
    occurrence_->blockSignals(false);
    showDifference();
}

// MG-3781: kept until the next applied edit or song; a later version of the song is said, the difference is not redone.
void AiVerbPanel::showDifference() {
    QString t = applied_;
    if (!t.isEmpty() && headTokenOf(appliedBranch_) != appliedToken_) t += "\n" + tr("The song has changed since this edit.");
    difference_->setText(t);
    difference_->setVisible(!t.isEmpty());
}

QString AiVerbPanel::differenceText() const { return difference_->text(); }

void AiVerbPanel::selectionFromControls() {
    if (filling_) return;
    selection_.occurrenceId = occurrence_->currentData().toString().section('|', 0, 0).toStdString();
    selection_.lanes.clear();
    for (const auto& l : lanes_->text().split(',', Qt::SkipEmptyParts)) selection_.lanes.push_back(l.trimmed().toUpper().toStdString());
    if (auto head = song_->snapshot(branch_); head.ok()) {
        const auto& tm = head.value().envelope.score.timeMap;
        selection_.begin = tm.barToTick(barFrom_->value() - 1);
        selection_.end = tm.barToTick(barTo_->value());
    }
    scope_->setText(scopeLine());
}

AiVerbPanel::~AiVerbPanel() {
    *closing_ = true;
    if (watcher_->isRunning()) {
        if (transport_) transport_->cancel();
        watcher_->waitForFinished();
    }
    answersLetGo();
}

namespace {
QStringList& keptAnswerClaims() {
    static QStringList claims;  // GUI thread only
    return claims;
}
}  // namespace
// MG-5231 FR-017: one panel per opening shows a stored answer, so it can't be applied twice.
bool claimKeptAnswer(const QString& file) {
    if (keptAnswerClaims().contains(file)) return false;
    keptAnswerClaims().append(file);
    return true;
}
void releaseKeptAnswerClaims() { keptAnswerClaims().clear(); }
void releaseKeptAnswerClaim(const QString& file) { keptAnswerClaims().removeAll(file); }

void AiVerbPanel::releaseAllClaims() {
    releaseClaim();
    for (const auto& a : aside_)
        if (!a->claimed.isEmpty()) releaseKeptAnswerClaim(std::exchange(a->claimed, QString()));
}

void AiVerbPanel::releaseClaim() {
    if (!claimed_.isEmpty()) releaseKeptAnswerClaim(std::exchange(claimed_, QString()));
}

QString AiVerbPanel::usedElsewhereText() { return tr("This answer was used already in another studio window. Nothing was changed."); }

void AiVerbPanel::showKeptAnswer(const QString& text, const QString& file, const QString& callId) {
    // MG-5231: as an answer that came now and wasn't used; its file holds all of it, so nothing is asked before it is dropped.
    // It can be shown, copied, saved or deleted. Applying it is MG-5284.
    answerBox_->setAnswer({text.toStdString(), callId.toStdString(), true, file});
    answerBox_->setUnused();
    gotText_ = true;
    setStatus(tr("An earlier answer from the Claude API (%1) that you didn't use is back. You can show or copy it. Nothing was sent.").arg(callId));
}

bool AiVerbPanel::showKeptAnswer(const ai::apiroute::UnusedAnswer& a) {
    const QString file = QString::fromStdString(a.file);
    if (!a.problem.empty() || !claimKeptAnswer(file)) return false;
    releaseClaim();  // the answer shown before is let go
    claimed_ = file;
    const QString callId = QString::fromStdString(a.callId);
    brought_.reset();
    waiting_.reset();
    showKeptAnswer(QString::fromStdString(a.text), file, callId);
    answerKey_ = a.key;  // MG-5284 (M5): what is recorded about it goes to its own record
    keptFolder_ = answerRouteFolder(file);
    keptLinesOff_ = a.state.empty();  // finding 8a: its text isn't the one an answer line names, so no line is written for it
    if (a.state.empty()) {  // FR-016: no answer line, so whether it came whole can't be told; showing it marks nothing
        setStatus(tr("An earlier answer from the Claude API (%1) that you didn't use is back; whether it came whole can't be told. You can show or copy it. Nothing was sent.").arg(callId));
        return true;
    }
    if (!a.applicable) {  // a refused or cut-off text can never be applied: shown once, then marked seen (not read-only)
        setStatus(tr("An earlier answer from the Claude API (%1) is incomplete or was refused. It is shown once; you can show or copy it now. Nothing was sent.").arg(callId));
        if (!song_->readOnly()) answerBox_->markSeen();
        return true;
    }
    answerBox_->setReadOnly(song_->readOnly());
    if (a.factsKnown && v::verbFromName(a.facts.verb) == v::Verb::Ask) {  // ruling 487, row 12: shown this once, then marked
        if (song_->readOnly()) return true;                                // N10: shown; nothing marked or written
        setStatus(tr("An earlier answer from the Claude API to your question (%1) is back. It is shown this once; copy or save it if you want to keep it.").arg(callId));
        answerBox_->markTold();
        return true;
    }
    // MG-5284 (FR-003, T017): only checked and shown at the opening; nothing is kept, taken, written or sent until the person's Apply.
    KeptLook k = lookAtKept(a);
    if (song_->readOnly()) {
        setStatus(a.taken ? tr("Another studio window may be using this answer. It is only shown here; nothing was changed.")
                          : tr("This song is open read-only, so the answer can't be applied here."));
        return true;
    }
    if (k.rank != 0) {
        if (k.otherBranch) waiting_ = a;  // MG-4958: looked at again when its branch comes in front
        if (!k.status.isEmpty()) setStatus(k.status);
        return true;
    }
    brought_ = a;
    callRecordId_ = a.callId;
    request_ = std::move(k.request);
    base_ = std::move(k.base);
    check_ = std::move(k.check);
    candidate_.reset();
    requestBranch_ = branch_;
    resultNote_ = k.note;
    preparedToken_ = headToken();
    preview_->show(*check_, k.note);
    setStatus(tr("An earlier answer from the Claude API (%1) that you didn't use is back. You can review and apply it. Nothing was sent.").arg(callId));
    updateHeader();
    return true;
}

// MG-5284 (T016): the request of a brought-back answer, rebuilt from the recorded facts and the song at the base revision. No sentence
// is stored, so a fixed text stands in for it; it names no part and asks nothing, and the rebuilt request is never sent or named.
const char* const kBroughtBackSentence = "(an earlier answer brought back)";

AiVerbPanel::KeptLook AiVerbPanel::lookAtKept(const ai::apiroute::UnusedAnswer& a) const {
    KeptLook k;
    const QString callId = q(a.callId);
    if (a.state.empty() || !a.applicable) return k;  // FR-016: MG-5231's words
    if (a.taken) {  // T021: still taken after the opening's resolve: another window has it, or it can't be given back yet
        k.rank = 2;
        k.status = tr("Another studio window may be using this answer. It is only shown here; nothing was changed.");
        return k;
    }
    const auto cantApply = [&](const std::string& reason) {
        std::string plain = reason;
        while (!plain.empty() && (plain.back() == '.' || plain.back() == ' ')) plain.pop_back();
        k.rank = 2;
        k.status = tr("An earlier answer from the Claude API (%1) is back, but it can't be applied: %2. You can show, copy, save or delete it.").arg(callId, q(plain));
        return k;
    };
    if (!a.factsKnown) {
        k.rank = 1;
        k.status = tr("An earlier answer from the Claude API (%1) that you didn't use is back. The studio didn't record what it was asked for, so it can't be "
                      "applied. You can show, copy, save or delete it. Nothing was sent.").arg(callId);
        return k;
    }
    if (a.markUnreadable) {  // core reading section 2: never read as "no mark"
        k.rank = 2;
        k.status = tr("The studio can't tell whether this answer is already in a song, so it can't be applied. You can show, copy, save or delete it. "
                      "Nothing was changed.");
        return k;
    }
    const auto verb = v::verbFromName(a.facts.verb);
    // a question, the brief part's answer, a new song's Section edit or Global change: only shown (N3)
    if (!verb || *verb == v::Verb::Ask || (a.newSong && *verb != v::Verb::Create)) return k;
    auto head = song_->snapshot(branch_);
    if (!head.ok()) return cantApply("the song could not be read");
    // N3: a new song's Create was made on the branch of a song that was only in memory; its branch isn't compared
    const bool newSongsCreate = *verb == v::Verb::Create && a.key != ai::apiroute::projectKey(song_->info().id.str());
    if (!newSongsCreate && a.facts.branch != head.value().branch.id.str()) {
        k.rank = 2;
        k.otherBranch = true;
        k.status = otherBranchText(a.facts.branch);
        return k;
    }
    v::VerbInput in;
    in.verb = *verb;
    in.sentence = kBroughtBackSentence;
    in.privateMarks = song_->privateMarksSource();
    std::optional<Composition> open;
    if (*verb == v::Verb::Create) {
        open = head.value().envelope.score;
        in.replaces = &*open;
    } else {
        if (a.facts.baseRevision != head.value().revision.id.str()) {
            k.rank = 2;
            k.status = tr("The song changed since this answer, so it can't be applied. You can show, copy, save or delete it.");
            return k;
        }
        auto at = song_->snapshotAt(a.facts.baseRevision);
        if (!at.ok()) return cantApply("the song could not be read at the version the answer was made for");
        k.base = at.value().envelope.score;
        in.song = &*k.base;
        in.baseRevision = a.facts.baseRevision;
        in.baseToken = head.value().token.str();
        if (*verb == v::Verb::SectionEdit) {
            in.scope.occurrenceId = "s" + std::to_string(*a.facts.occurrence);
            in.scope.lanes = a.facts.lanes;
            in.scope.begin = a.facts.ticks->first;
            in.scope.end = a.facts.ticks->second + 1;  // the first and last tick of [begin, end)
        } else {
            for (const auto& f : a.facts.fields)
                if (const auto field = v::fieldFromName(f)) in.scope.permittedFields.push_back(*field);
        }
    }
    auto built = v::buildVerbRequest(in);
    if (!built.ok()) return cantApply(built.error().message);
    if (!built.value().request) return cantApply("it can't be checked against the song now");
    k.request = *built.value().request;
    const chart::Dialect dialect = chart::dialectFromName(a.facts.dialect).value_or(createDialect_);
    auto checked = v::checkVerbReply(*k.request, k.base ? &*k.base : nullptr, a.text, dialect);
    if (!checked.ok()) return cantApply(checked.error().message);
    if (!checked.value().canApply())
        return cantApply(checked.value().diagnostics.empty() ? std::string("it isn't a song the studio can read") : checked.value().diagnostics.front());
    k.check = std::move(checked).take();
    // The coordinator's ruling (T016): the stand-in sentence is never shown; the note below says that the request wasn't checked.
    auto& notChecked = k.check->notChecked;
    notChecked.erase(std::remove_if(notChecked.begin(), notChecked.end(),
                                    [](const std::string& c) { return c.find(kBroughtBackSentence) != std::string::npos; }),
                     notChecked.end());
    k.rank = 0;
    // FR-003: kind, place and time, never the text now in the box; N7: what needs the sentence wasn't checked.
    QString place;
    if (*verb == v::Verb::SectionEdit && k.base) {
        const auto i = static_cast<std::size_t>(*a.facts.occurrence);
        if (i >= 1 && i <= k.base->sections.size()) place += QStringLiteral(", ") + q(k.base->sections[i - 1].label);
        QStringList lanes;
        for (const auto& l : a.facts.lanes) lanes << q(l).toLower();
        if (!lanes.isEmpty()) place += QStringLiteral(", ") + lanes.join(QStringLiteral(", "));
    } else if (*verb == v::Verb::GlobalChange) {
        QStringList fields;
        for (const auto& f : a.facts.fields) fields << q(f);
        if (!fields.isEmpty()) place += QStringLiteral(", ") + fields.join(tr(" and "));
    }
    const QString kind = *verb == v::Verb::Create ? tr("Create") : *verb == v::Verb::SectionEdit ? tr("Section edit") : tr("Global change");
    const QString asked = a.askedAtMs > 0 ? QDateTime::fromMSecsSinceEpoch(a.askedAtMs).toString(QStringLiteral("d MMMM HH:mm")) : tr("at a time not recorded");
    k.note = tr("%1%2, asked %3.").arg(kind, place, asked) + QLatin1Char(' ') +
             tr("Not checked: whether it does what you asked for. Your request isn't stored with this answer.");
    return k;
}

bool answerHeldInSong(ws::WorkspaceService& song, const ai::apiroute::UnusedAnswer& a, chart::Dialect createDialect) {
    if (!a.requestSha256.empty())
        if (auto branches = song.branches(); branches.ok())
            for (const auto& b : branches.value()) {
                auto flow = orch::CandidateFlow::open(song, b.id.str());
                if (!flow.ok()) continue;
                const auto names = [&a](const orch::FlowCandidate& c) {  // V2: the call number alone can come again
                    const auto& p = c.record.details.parameters;
                    const auto call = p.find("call_record"), sha = p.find("request_sha256");
                    return call != p.end() && sha != p.end() && call->second == a.callId && sha->second == a.requestSha256;
                };
                for (const auto& c : flow.value().list())
                    if (names(c)) return true;
                for (const auto& c : flow.value().discarded())
                    if (names(c)) return true;
            }
    if (!a.factsKnown || a.facts.verb != "create") return false;
    v::VerbInput in;
    in.verb = v::Verb::Create;
    in.sentence = kBroughtBackSentence;
    in.privateMarks = song.privateMarksSource();
    auto built = v::buildVerbRequest(in);
    if (!built.ok() || !built.value().request) return false;
    auto checked = v::checkVerbReply(*built.value().request, nullptr, a.text, chart::dialectFromName(a.facts.dialect).value_or(createDialect));
    if (!checked.ok() || checked.value().resultChart.empty()) return false;
    // N3: a new song's Create (another record key) is looked for on the main branch of the song that it became
    const std::string branch = a.key == ai::apiroute::projectKey(song.info().id.str()) ? a.facts.branch : std::string("main");
    auto history = song.history(branch, 1000);  // the newest 1000 versions of that branch
    if (!history.ok()) return false;
    for (const auto& h : history.value()) {
        auto at = song.snapshotAt(h.record.id.str());
        if (!at.ok()) continue;
        auto source = ws::chartproj::chartSourceOf(at.value().envelope.score);
        if (source.ok() && source.value() == checked.value().resultChart) return true;
    }
    return false;
}

std::vector<ai::apiroute::UnusedAnswer> resolveKeptAnswers(ws::WorkspaceService& song, std::vector<ai::apiroute::UnusedAnswer> answers,
                                                           chart::Dialect createDialect) {
    namespace ar = ai::apiroute;
    std::vector<ar::UnusedAnswer> rest;
    const bool writes = !song.readOnly();
    for (auto& a : answers) {
        if (!a.problem.empty() || a.newSong) {  // a new song's answer is the New song window's (T024)
            rest.push_back(std::move(a));
            continue;
        }
        const std::filesystem::path folder = answerRouteFolder(QString::fromStdString(a.file));
        if (answerHeldInSong(song, a, createDialect)) {
            if (!writes) continue;  // read-only: nothing renamed, nothing written; it isn't offered
            const bool marked = a.taken ? ar::settleTaken(folder, a.key, a.answer, a.takenAt) : ar::markAnswerUsed(a.file);
            if (marked) (void)ar::recordAnswer(folder, a.key, a.callId, ar::kInSong);
            continue;
        }
        if (a.taken && writes && ar::giveBackFoundTaken(folder, a.key, a.answer)) {
            a.file = QString::fromStdWString((folder / "projects" / a.key / "replies" / (a.answer + ".txt")).generic_wstring()).toUtf8().toStdString();
            a.taken = false;
            a.takenAt = -1;
        }
        rest.push_back(std::move(a));
    }
    return rest;
}

// The candidates of the branch of the request. A result of an earlier request was dealt with before the next one is kept.
Status AiVerbPanel::openFlow() {
    if (flow_ && flowBranch_ == requestBranch_) return okStatus();
    flow_.reset();
    auto f = orch::CandidateFlow::open(*song_, requestBranch_);
    if (!f.ok()) return Status(f.error());
    flow_.emplace(std::move(f).take());
    flowBranch_ = requestBranch_;
    return okStatus();
}

std::string AiVerbPanel::broughtBackLabel() const { return brought_ ? "Answer " + brought_->callId + " brought back" : std::string(); }

bool AiVerbPanel::keepBroughtBack() {
    if (!brought_ || !check_ || !request_ || !base_) return false;
    const auto& req = *request_;
    const auto& c = *check_;
    if (const Status st = openFlow(); !st.ok()) {
        setStatus(tr("The result could not be kept (%1): %2. The song is unchanged.").arg(q(st.error().code), q(st.error().message)));
        return false;
    }
    edit::CandidateDetails d;
    d.tool = std::string("ai.verb.") + v::verbName(req.verb);
    d.parameters["provider"] = "Claude API";  // not the connection of now: the model below is the one the request named
    d.parameters["model_served"] = brought_->model.empty() ? std::string("not recorded") : brought_->model;
    d.parameters["call_record"] = brought_->callId;            // N7: the opening line's call and request sha256,
    d.parameters["request_sha256"] = brought_->requestSha256;  // never the rebuilt request's
    d.parameters["base_revision"] = brought_->facts.baseRevision;
    const auto proposal = c.proposal(req, *base_);
    if (!answerBox_->takeForUse()) {  // MG-5231 FR-017: another window used this stored answer; N1 for a song in memory
        const QString why = answerBox_->takeRefusal().isEmpty() ? usedElsewhereText() : answerBox_->takeRefusal();
        preview_->show(c, why, false);
        setStatus(why);
        return false;
    }
    auto kept = flow_->keep(proposal, d, orch::CandidateSource::AiVerb, broughtBackLabel());
    if (!kept.ok()) {
        answerBox_->giveBackUse();
        record("refused", kept.error().code);
        setStatus(tr("The result could not be kept (%1): %2. The song is unchanged.").arg(q(kept.error().code), q(kept.error().message)));
        return false;
    }
    candidate_ = kept.value();
    answerBox_->setKeptInSong(true);
    return true;
}

void AiVerbPanel::offerKeptAnswer() {
    if (keptOffered_ || answerBox_->hasAnswer()) return;
    const auto t = transport_ ? transport_ : currentVerbTransport();
    if (!t) return;
    keptOffered_ = true;
    // MG-5284 (FR-007): after the check, the first that can be applied (newest first); then whole ones whose facts are unknown; then
    // the ones that can't be applied, with the reason; then the rest. Only the first is put into the panel.
    (void)offerAnswers(resolveKeptAnswers(*song_, t->keptAnswers(song_->info().id.str()), createDialect_));  // T021: resolved first
}

// MG-4958: two branches can each have a stored answer. The next one is shown without a restart, after what became of the one before.
void AiVerbPanel::offerNextKept() {
    if (songInMemory_ || song_->readOnly() || busy() || check_ || answerBox_->hasAnswer()) return;
    const auto t = transport_ ? transport_ : currentVerbTransport();
    if (!t) return;  // offerKeptAnswer comes with the next connection
    releaseClaim();
    auto rest = resolveKeptAnswers(*song_, t->keptAnswers(song_->info().id.str()), createDialect_);
    std::erase_if(rest, [this](const auto& a) {
        const QString file = q(a.file);
        if (keptAnswerClaims().contains(file)) return true;  // shown elsewhere
        return std::any_of(aside_.begin(), aside_.end(),     // waits in this tab, also one that came in this session and was never claimed
                           [&file](const auto& held) { return QDir::fromNativeSeparators(held->box->routeFile()) == file; });
    });
    const QString before = statusText();
    if (offerAnswers(rest)) setStatus(before + QLatin1Char(' ') + statusText());
    updateHeader();
}

bool AiVerbPanel::offerAnswers(const std::vector<ai::apiroute::UnusedAnswer>& all) {
    const ai::apiroute::UnusedAnswer* best = nullptr;
    int bestRank = 4;
    for (const auto& a : all) {
        if (!a.problem.empty()) continue;
        const int rank = lookAtKept(a).rank;
        if (rank < bestRank) best = &a, bestRank = rank;
        if (rank == 0) break;
    }
    return best && showKeptAnswer(*best);
}

void AiVerbPanel::setTransport(std::shared_ptr<VerbTransport> transport) {
    transport_ = pinned_ = std::move(transport);
    proofE_->setTransport(transport_);
    updateHeader();
    offerKeptAnswer();
}

void AiVerbPanel::setVerb(v::Verb verb) {
    if (!busy()) verbBox_->setCurrentIndex(verbBox_->findData(static_cast<int>(verb)));
}
v::Verb AiVerbPanel::verb() const { return static_cast<v::Verb>(verbBox_->currentData().toInt()); }
void AiVerbPanel::setSentence(const QString& s) { sentence_->setPlainText(s); }

void AiVerbPanel::setSelection(const v::VerbScope& scope) {
    refreshSong();
    filling_ = true;
    for (int i = 0; i < occurrence_->count(); ++i)
        if (occurrence_->itemData(i).toString().section('|', 0, 0).toStdString() == scope.occurrenceId) occurrence_->setCurrentIndex(i);
    QStringList lanes;
    for (const auto& l : scope.lanes) lanes << q(l);
    lanes_->setText(lanes.join(","));
    if (auto head = song_->snapshot(branch_); head.ok() && scope.end > scope.begin) {
        const auto& tm = head.value().envelope.score.timeMap;
        barFrom_->setValue(tm.tickToBar(scope.begin).bar + 1);
        barTo_->setValue(tm.tickToBar(scope.end - 1).bar + 1);
    }
    filling_ = false;
    selection_ = scope;
    if (!brought_ && !waitsElsewhere()) resetRun();  // MG-5284 (reader's M3): the same for a change of the selection
    updateHeader();
}

void AiVerbPanel::setControls(const v::VerbControls& c) { input_.controls = c; }
void AiVerbPanel::setCritique(const QString& c) { input_.critique = c.toStdString(); }

QString AiVerbPanel::scopeText() const {
    switch (verb()) {
    case v::Verb::Create: return tr("a new song");
    case v::Verb::GlobalChange: return tr("the whole song");
    case v::Verb::Ask:
        return selection_.occurrenceId.empty() ? tr("the whole song (read only)") : tr("occurrence %1 (read only)").arg(q(selection_.occurrenceId));
    case v::Verb::SectionEdit:
        if (selection_.occurrenceId.empty()) return tr("select bars in the song first");
        return tr("occurrence %1, lanes %2, ticks %3 to %4")
            .arg(q(selection_.occurrenceId))
            .arg(QStringList([&] {
                     QStringList l;
                     for (const auto& x : selection_.lanes) l << q(x);
                     return l;
                 }())
                     .join(","))
            .arg(selection_.begin)
            .arg(selection_.end);
    }
    return {};
}

QString AiVerbPanel::backendText() const {
    const auto t = transport_ ? transport_ : currentVerbTransport();
    if (t && !transport_) return tr("AI: %1%2").arg(t->label(), t->isMock() ? tr(" (mock, not a real model)") : QString());
    if (!transport_) {
        if (const std::string why = chosenVerbUnavailable(); !why.empty())  // MG-4650 (finding 13): the kept reason, not "No AI connected"
            return tr("The Claude API can't be used now: %1.").arg(QString::fromStdString(why));
        return tr("No AI connected. Choose Claude Code in the AI settings.");
    }
    return tr("AI: %1%2").arg(transport_->label(), transport_->isMock() ? tr(" (mock, not a real model)") : QString());
}

void AiVerbPanel::updateHeader() {
    backend_->setText(backendText());
    scope_->setText(scopeLine());
    fields_->setEnabled(verb() == v::Verb::GlobalChange);
    const bool running = busy();
    verbBox_->setEnabled(!running);  // MG-4260 FR-030: the list shows the kind of request that runs
    prepare_->setEnabled(!running);
    send_->setEnabled(!running && request_.has_value() && transport_ != nullptr && !check_);
    cancel_->setEnabled(running);
    const bool asking = question_.has_value();
    question_label_->setVisible(asking);
    choices_->setVisible(asking);
    answer_->setVisible(asking);
}

void AiVerbPanel::resetRun() {
    if (busy()) return;  // MG-4260 FR-030: the answer that is on its way needs its request
    question_.reset();
    request_.reset();
    base_.reset();
    check_.reset();
    candidate_.reset();
    notKept_ = false;
    resultNote_.clear();
    callRecordId_.clear();
    // reader's finding 8b: answerKey_ stays with the answer in the box (cleared by a new answer), so Put aside, Save and Delete still
    // write their line to its record after a change of the kind or the selection
    brought_.reset();
    preparedToken_.clear();
    links_.clear();
    if (outbound_) outbound_->clear();
    if (copyNotice_) copyNotice_->forget();
    if (answerLabel_) answerLabel_->clear();
    modelServed_.reset();
    modelAsked_.clear();
    if (modelNote_) {
        modelNote_->clear();
        modelNote_->hide();
    }
    if (preview_) preview_->clear();
    if (answerBox_) answerBox_->resultGone();  // MG-4260: a paid answer, also one to a question, stays readable until the next Send, which asks first
}

// ---- MG-3939, MG-4260: the answer that was not used ----

bool AiVerbPanel::hasKeptReply() const { return answerBox_->unused(); }
QString AiVerbPanel::keptReplyText() const { return hasKeptReply() ? q(answerBox_->bytes()) : QString(); }
QString AiVerbPanel::keptReplyFile() const { return hasKeptReply() ? answerBox_->routeFile() : QString(); }
QString AiVerbPanel::keptReplyPlace() const { return hasKeptReply() ? answerBox_->whereText() : QString(); }

void AiVerbPanel::setReplyQuestionRunner(ReplyQuestionRunner runner) {
    answerBox_->setQuestionRunner(runner);
    for (const auto& a : aside_) a->box->setQuestionRunner(runner);
    proofE_->setReplyQuestionRunner(std::move(runner));
}

void AiVerbPanel::setSongInMemory(bool on) {
    songInMemory_ = on;
    answerBox_->setSongInMemory(on);
    proofE_->setSongInMemory(on);
}

void AiVerbPanel::notUsed(const QString& reason, bool inPreview) {
    if (!gotText_) return setStatus(reason);
    if (inPreview) preview_->showRefused(reason);
    answerBox_->setKeptInSong(false);
    answerBox_->setUnused();
    setStatus(reason + QLatin1Char(' ') + answerBox_->whereText());
}

// The window or the studio closes: every answer in this panel, those of the brief part too.
bool AiVerbPanel::mayLoseReply() {
    if (paidRequestRuns() && !mayStopRequest()) return false;
    for (AiAnswerBox* box : findChildren<AiAnswerBox*>())
        if (!box->mayDrop(AiAnswerBox::Leave::Close)) return false;
    return true;
}

void AiVerbPanel::answersLetGo() {
    for (AiAnswerBox* box : findChildren<AiAnswerBox*>()) box->letGo();
    releaseAllClaims();  // MG-5284 (T027): the window closes now, so its answers may be offered by the next panel
}

void AiVerbPanel::closeEvent(QCloseEvent* event) {
    releaseAllClaims();  // MG-5284 (T027): its deletion may wait in the event queue; a panel made meanwhile offers the answer
    QWidget::closeEvent(event);
}

bool AiVerbPanel::paidRequestRuns() const { return (busy() && transport_ && !transport_->isMock()) || proofE_->paidSend(); }

// True when the request ended while the question was open. Otherwise the window stays: for good, or until readyToClose.
bool AiVerbPanel::mayStopRequest() {
    if (closeWhenStopped_) return false;
    const QString question = tr("A paid request to the AI is still running. If you stop it, it may be charged all the same, and its answer may not arrive. You will be asked about every answer that has arrived.");
    bool stop = false;
    if (stopQuestion_) {
        stop = stopQuestion_(question);
    } else {
        QMessageBox box(QMessageBox::Warning, tr("The AI is still working"), question, QMessageBox::NoButton, this);
        box.setObjectName(QStringLiteral("aiRequestRunsBox"));
        QPushButton* stopIt = box.addButton(tr("Stop the request and close"), QMessageBox::DestructiveRole);
        QPushButton* keep = box.addButton(tr("Keep the window open"), QMessageBox::RejectRole);
        box.setDefaultButton(keep);
        box.setEscapeButton(keep);
        box.exec();
        stop = box.clickedButton() == stopIt;
    }
    if (!paidRequestRuns()) return stop;
    if (!stop) return false;
    closeWhenStopped_ = true;
    cancel();
    proofE_->cancelSend();
    return false;
}

void AiVerbPanel::requestEnded() {
    if (!closeWhenStopped_ || paidRequestRuns()) return;
    closeWhenStopped_ = false;
    emit readyToClose();
}

void AiVerbPanel::setStatus(const QString& s) {
    status_->setText(repeatsNote_.isEmpty() ? s : s + QLatin1Char(' ') + repeatsNote_);
    openNetworkMode_->follow(s);
}
QString AiVerbPanel::statusText() const { return status_->text(); }
QString AiVerbPanel::answerText() const { return answerLabel_->text(); }
QString AiVerbPanel::modelNote() const { return modelNote_->text(); }
QStringList AiVerbPanel::barLinks() const { return links_; }
QString AiVerbPanel::outboundText() const { return outbound_->toPlainText(); }
// Busy until the result is handled, not only until the call ends: between the two the request is still set, and a Send
// would send it a second time.
bool AiVerbPanel::busy() const { return awaitingReply_; }
void AiVerbPanel::settingsChanged() {
    const QString note = tr("The AI settings have changed. This request finishes under the settings it was sent with; the new ones count from the next request.");
    if (busy() && transport_ && transport_->replaced()) setStatus(note);
    proofE_->settingsChanged(note);
}
QString AiVerbPanel::busyText() {
    return tr("The AI is still working on the request before this one. Nothing new was prepared; its answer comes into the AI panel.");
}

QString AiVerbPanel::questionText() const { return question_ ? q(question_->text) : QString(); }
QStringList AiVerbPanel::questionChoices() const {
    QStringList l;
    if (question_)
        for (const auto& c : question_->choices) l << q(c);
    return l;
}

bool AiVerbPanel::releaseResult() {
    if (waitsElsewhere()) {  // MG-4958 (FR-004): nobody declined it; its place is needed for a request on the branch in front
        layAside();
        return true;
    }
    if (busy() || !check_ || !check_->canApply() || !request_) return true;  // a reply that was not used stays until Send
    if (!answerBox_->mayDrop(AiAnswerBox::Leave::Cancel)) {
        setStatus(tr("Nothing was prepared: the last answer is still here."));
        return false;
    }
    answerBox_->clear();
    return true;
}

bool AiVerbPanel::prepare() {
    if (busy() || !releaseResult()) return false;
    // One outcome per call: a shown result that was neither applied nor cancelled is dropped by the new Prepare; it is
    // recorded as declined and its kept candidate discarded.
    if (check_ && check_->canApply() && request_) {
        if (candidate_ && openFlow().ok()) (void)flow_->discard(*candidate_);
        record("declined", "ai.verb.superseded");
    }
    if (pinned_) {
        transport_ = pinned_;
    } else {
        probeVerbTransport();  // the person's click: the only time the program is looked for
        transport_ = currentVerbTransport();  // the backend chosen in the AI settings now
    }
    const std::set<std::string> resolved = input_.resolved;
    resetRun();
    requestBranch_ = branch_;  // MG-4958 (FR-002): fixed here, whatever branch is in front when the answer comes
    input_.resolved = resolved;
    input_.verb = verb();
    input_.privateMarks = song_ ? song_->privateMarksSource() : ai::PrivateMarksSource{};  // MG-4338
    input_.sentence = sentence_->toPlainText().toStdString();
    input_.scope = selection_;
    if (input_.verb != v::Verb::SectionEdit) {  // Ask reads an occurrence at most; Create and Global take no selection
        input_.scope = {};
        if (input_.verb == v::Verb::Ask) input_.scope.occurrenceId = selection_.occurrenceId;
    }
    if (input_.verb == v::Verb::GlobalChange) {
        if (fields_->text().trimmed().isEmpty()) fields_->setText(fieldsText(v::fieldsNamedIn(input_.sentence)));
        input_.scope.permittedFields = parseFields(fields_->text());
    }
    // MG-4740: the person's newest edits, a new lock among them, are in the song before it is read. Ask changes nothing.
    if (const QString why = beforeWrite_ && input_.verb != v::Verb::Ask ? beforeWrite_() : QString(); !why.isEmpty()) {
        setStatus(tr("%1 Nothing was sent.").arg(why));
        updateHeader();
        return false;
    }
    input_.song = nullptr;
    input_.replaces = nullptr;
    std::optional<Composition> open;  // Create: the song that the new one would take the place of
    if (input_.verb == v::Verb::Create && song_) {
        auto head = song_->snapshot(branch_);
        if (!head.ok()) {
            setStatus(tr("The song could not be read: %1").arg(q(head.error().message)));
            updateHeader();
            return false;
        }
        open = head.value().envelope.score;
        input_.replaces = &*open;
    } else if (input_.verb != v::Verb::Create) {
        auto head = song_->snapshot(branch_);
        if (!head.ok()) {
            setStatus(tr("The song could not be read: %1").arg(q(head.error().message)));
            updateHeader();
            return false;
        }
        base_ = head.value().envelope.score;
        input_.baseRevision = head.value().revision.id.str();
        input_.baseToken = head.value().token.str();
        input_.song = &*base_;
    }
    auto prepared = v::buildVerbRequest(input_);
    input_.replaces = nullptr;  // it ends with this function
    if (!prepared.ok()) {
        // MG-4338: a refusal because of private marks is a whole sentence for the person already.
        setStatus(ai::isPrivateRefusal(prepared.error().code) ? q(prepared.error().message)
                                                              : tr("Nothing was sent (%1): %2").arg(q(prepared.error().code), q(prepared.error().message)));
        updateHeader();
        return false;
    }
    if (prepared.value().question) {
        question_ = prepared.value().question;
        question_label_->setText(q(question_->text));
        choices_->clear();
        for (const auto& c : question_->choices) choices_->addItem(q(c));
        setStatus(tr("Answer the question first; it is not sent to the AI."));
        updateHeader();
        return true;
    }
    request_ = prepared.value().request;
    preparedToken_ = headToken();
    outbound_->setPlainText(q(request_->text));
    copyNotice_->tell(transport_.get());
    const std::string why = transport_ ? std::string() : chosenVerbUnavailable();  // MG-4650 (finding 13)
    setStatus(transport_     ? tr("Check the text above, then press Send. Nothing has been sent (%1 bytes).").arg(request_->text.size())
              : !why.empty() ? tr("Nothing can be sent with the Claude API now: %1.").arg(QString::fromStdString(why))
                             : tr("No AI connected; nothing can be sent."));
    updateHeader();
    return true;
}

bool AiVerbPanel::answerQuestion(int choice) {
    if (!question_ || choice < 0 || choice >= static_cast<int>(question_->choices.size())) return false;
    const auto qn = *question_;
    if (qn.topic == "target") {
        const std::string c = qn.choices[static_cast<std::size_t>(choice)];
        selection_.occurrenceId = c.substr(0, c.find(' '));
    } else if (choice == 0) {  // the sentence wins: drop the field value
        if (qn.topic == "tempo") input_.controls.tempo.reset();
        if (qn.topic == "key") input_.controls.key.reset();
        if (qn.topic == "metre") input_.controls.metre.reset();
    }
    input_.resolved.insert(qn.topic);
    updateHeader();
    return prepare();
}

std::string AiVerbPanel::lockInTheWay(v::Verb verb, const v::VerbScope& scope) const {
    if (!song_ || verb == v::Verb::Ask) return {};
    auto head = song_->snapshot(requestBranch_);
    if (head.ok()) return v::lockInTheWay(verb, scope, head.value().envelope.score);
    return preparedToken_.empty() ? std::string() : std::string("the song could not be read");  // empty: there was no song yet
}

bool AiVerbPanel::stopBeforeSend() {
    if (!song_) return false;
    if (!request_) {  // MG-4958: another branch came in front while a question was open
        notSent(kBranchChangedCode, {});
        updateHeader();
        return true;
    }
    const bool changes = request_->verb != v::Verb::Ask;
    if (const QString why = beforeWrite_ && changes ? beforeWrite_() : QString(); !why.isEmpty()) {
        setStatus(tr("%1 Nothing was sent.").arg(why));
        return true;
    }
    const std::string lock = lockInTheWay(request_->verb, request_->scope);
    if (lock.empty() && requestBranch_ == branch_ && headToken() == preparedToken_) return false;
    const char* const changed = requestBranch_ == branch_ ? kSongChangedCode : kBranchChangedCode;
    request_.reset();
    notSent(lock.empty() ? changed : kLockedCode, lock);
    updateHeader();
    return true;
}

void AiVerbPanel::notSent(const std::string& code, const std::string& why) {
    if (code != kNotStoredCode && outbound_) outbound_->clear();
    setStatus(code == kBranchChangedCode
                  ? tr("Nothing was sent: the window shows another branch now, and this preview was made for the one before. Press Prepare for a new preview.")
              : code == kSongChangedCode
                  ? tr("Nothing was sent: the song changed after this preview, so its answer could not be applied. Press Prepare for a new preview.")
                  : tr("Nothing was sent (%1): %2").arg(q(code), q(why)));
}

bool AiVerbPanel::confirmSend() {
    if (!request_ || !transport_ || busy() || check_) return false;
    asking_ = true;  // MG-4958: until the request runs or this returns
    const auto asked = qScopeGuard([this] {
        asking_ = false;
        if (takeBack(statusText())) updateHeader();
    });
    const auto nothingSent = [this](const QString& why) {  // MG-4866: a pressed Send that sends nothing is said
        setStatus(why);
        announce(this, AlertLevel::Assertive, statusText());
        return false;
    };
    if (!copyNotice_->stillTrue(transport_.get()))  // MG-4260: nobody sends without knowing where a copy goes
        return nothingSent(tr("Nothing was sent: whether the open song keeps a copy has changed since this preview. Read the lines above Send again, then press Send."));
    // MG-4260 (reader AA fault 3): the request was made from the song as the preview showed it. When the song changed
    // since, its answer could not be applied, so nothing is sent or booked; the person prepares a new preview. MG-4740: a lock
    // that refuses every answer is named.
    if (stopBeforeSend()) {
        announce(this, AlertLevel::Assertive, statusText());
        return false;
    }
    if (!answerBox_->mayDrop(AiAnswerBox::Leave::Send))  // the new answer takes its place
        return nothingSent(tr("Nothing was sent. The earlier reply is kept above."));
    if (!request_) {
        (void)stopBeforeSend();
        announce(this, AlertLevel::Assertive, statusText());
        return false;
    }
    auto t = transport_;
    v::VerbRequest req = *request_;
    if (req.material.imported()) {
        // MG-3449: imported or third-party material: the person confirms they may send it, for this request only, apart
        // from the route's cloud consent. No is the default; nothing is sent on No and nothing is resent later.
        const std::string song = song_ ? (song_->info().title.empty() ? song_->info().id.str() : song_->info().title) : std::string("song");
        QString question = q(ai::sendrights::questionText(req.material, transport_->label().toStdString(), song));
        if (rightsRecorder_)  // MG-1290
            question += tr("\n\nYour answer, Yes or No, is kept on this computer beside your send permissions. A kept Yes never sends anything.");
        bool yes = false;
        if (rightsRunner_) {
            yes = rightsRunner_(question);
        } else {
            QMessageBox box(QMessageBox::Question, tr("Imported song"), question, QMessageBox::Yes | QMessageBox::No, this);
            box.setAccessibleName(tr("Confirm you may send this imported song"));
            box.setDefaultButton(QMessageBox::No);
            box.setEscapeButton(QMessageBox::No);
            yes = box.exec() == QMessageBox::Yes;
        }
        if (rightsRecorder_ && song_) {
            if (auto kept = rightsRecorder_(*song_, req.material.origin, yes); !kept.ok()) {
                record("refused", kept.error().code);
                request_.reset();
                updateHeader();
                return nothingSent(tr("Nothing was sent: your answer about this imported song could not be stored (%1).").arg(q(kept.error().code)));
            }
        }
        if (!yes) {
            record("refused", ai::sendrights::kDeclinedCode);
            request_.reset();
            updateHeader();
            return nothingSent(tr("Nothing was sent: you did not confirm that you may send this imported song (%1).").arg(q(ai::sendrights::kDeclinedCode)));
        }
        ai::sendrights::Confirmation c;
        c.requestTextSha256 = req.textSha256;
        c.at = QDateTime::currentSecsSinceEpoch();
        req.rights = c;
    }
    if (stopBeforeSend()) {  // MG-4740: the song can change while a question is open
        announce(this, AlertLevel::Assertive, statusText());
        return false;
    }
    if (req.verb != v::Verb::Ask)  // MG-4740: again after the backend's own questions and waits
        req.lastCheck = [this, closing = closing_, verb = req.verb, scope = req.scope] {
            return inWindowThread<Status>(closing, [this, verb, scope]() -> Status {
                if (const QString why = beforeWrite_ ? beforeWrite_() : QString(); !why.isEmpty()) return Status::fail(kNotStoredCode, why.toStdString());
                const std::string lock = lockInTheWay(verb, scope);
                return lock.empty() ? okStatus() : Status::fail(kLockedCode, lock);
            }, Status::fail(kLockedCode, "the window was closed"));
        };
    awaitingReply_ = true;
    copyNotice_->sending();
    if (auto head = song_->snapshot(requestBranch_); head.ok())
        req.branch = head.value().branch.id.str();  // MG-5284 (FR-004): the branch id, recorded on the opening line
    if (song_) {
        t->setProject(song_->info().id.str(), QString());  // MG-3588: consent and records are per project
        t->setSongStored(songStored_);                      // ruling 450
        t->setSongTitle(song_->info().title);
    }
    t->setAskingWindow(window());
    sentBy_ = t;  // MG-4803
    if (auto m = t->consentMover(); m.move) consentMovers_[m.place] = std::move(m);  // MG-4440
    repeatsNote_.clear();  // MG-4369: a note belongs to one send's result
    // MG-4805: after the question about the locks: is the song still the one of the preview, and did the person cancel meanwhile?
    auto stop = stopAsked_ = std::make_shared<std::atomic<bool>>(false);  // a Cancel counts from here on, whatever the route resets
    req.lastCheck = [this, stop, closing = closing_, locks = std::move(req.lastCheck)]() -> Status {
        const Status stopped = Status::fail(v::kStoppedBeforeSendCode, "cancelled before the request left; nothing was sent");
        if (*stop) return stopped;
        if (locks)
            if (const Status st = locks(); !st.ok()) return *stop ? stopped : st;
        const Status same = inWindowThread<Status>(closing, [this]() -> Status {
            // MG-4958 (FR-003): nor does it leave when another branch came in front
            if (requestBranch_ != branch_) return Status::fail(kBranchChangedCode, "another branch came in front after this preview");
            return takenAsUnchanged_ || headToken() == preparedToken_ ? okStatus() : Status::fail(kSongChangedCode, "the song changed after this preview");
        }, stopped);
        return *stop ? stopped : same;
    };
    setStatus(tr("Sending once to %1...").arg(transport_->label()));
    watcher_->setFuture(QtConcurrent::run([t, req] { return t->send(req); }));
    waitNotice_->follow([t] { return t->waitBeforeSendMs(); });
    updateHeader();
    return true;
}

void AiVerbPanel::setSongStored(bool stored) {
    songStored_ = stored;
    if (proofE_) proofE_->setSongStored(stored);
}

void AiVerbPanel::cancel() {
    if (!watcher_->isRunning() || !transport_) return;  // an ended call has nothing left to stop
    if (stopAsked_) *stopAsked_ = true;
    const bool waiting = transport_->waitBeforeSendMs() > 0;  // MG-4822
    waitNotice_->stop();
    transport_->cancel();
    setStatus(waiting ? tr("Cancelling the wait; the request had not been sent when you cancelled.")
                      : tr("Cancelling; nothing will be written or resent."));
}

void AiVerbPanel::record(std::string kind, std::string code, std::string version) {
    v::VerbOutcome o{std::move(kind), std::move(code), std::move(version), callRecordId_, answerKey_};  // MG-5284: to the answer's record
    outcomes_.push_back(o);
    if (transport_) transport_->recordOutcome(o);
}

void AiVerbPanel::reply(const VerbSendResult& r) {
    callRecordId_ = r.callRecordId;
    if (!r.reply.empty()) releaseClaim();  // T027: a new answer takes the place of a brought-back one
    answerKey_.clear();  // a fresh answer: its record is the one it was sent for
    keptLinesOff_ = false;
    brought_.reset();
    cliVersion_ = r.cliVersion;
    repeatsNote_ = q(r.repeatsNote);  // MG-4369: shown with every status line of this result
    // MG-4260: the answer as it came, before any check. Nothing is stored here. It takes the place of an earlier one.
    gotText_ = !r.reply.empty();
    const QString file = r.replyFileComplete ? q(r.replyFile) : QString();
    if (gotText_) {
        answerBox_->letGo();  // MG-4803: the earlier answer, on the record of its own transport
        answeredBy_ = sentBy_;
        answerBox_->setAnswer({r.reply, r.callRecordId, transport_ && !transport_->isMock(), file, r.replyStoreFailed});
        if (r.recordedExchange) sayEncryptedCopy(*r.recordedExchange);
    }
    const QString arrived =
        gotText_ || file.isEmpty() ? QString() : QStringLiteral(" ") + tr("What arrived is stored in %1.").arg(QDir::toNativeSeparators(file));
    // MG-4865: a request that went out is named with its call before "nothing will be resent".
    const QString ended = (r.callNote.empty() ? QString() : QLatin1Char(' ') + q(r.callNote)) + QLatin1Char(' ') + tr("Nothing was written and nothing will be resent.");
    nothingToApply_ = r.cancelled && gotText_ && request_ && request_->verb == v::Verb::Ask;  // MG-5231, ruling 487: see markShown
    if (r.cancelled && (r.failureCode == "route.api.stopped_by_settings" || r.failureCode == "route.cli.stopped_by_settings")) {
        // MG-4260 (reader AA 8): a setting stopped it, not the person's Cancel
        record("cancelled", r.failureCode);
        request_.reset();
        const QString why = tr("Stopped (%1): %2.").arg(q(r.failureCode), q(r.failureText)) + ended;
        if (gotText_) notUsed(why + QLatin1Char(' ') + tr("This is what had arrived before the request was stopped."));
        else setStatus(why + arrived);
        return;
    }
    modelServed_ = r.modelServed;
    modelAsked_ = r.modelAsked;
    if (modelServed_) {
        modelNote_->setText(q(ai::otherModelText(*modelServed_, modelAsked_)));
        modelNote_->show();
    }
    if (r.cancelled || r.failureCode == v::kStoppedBeforeSendCode) {
        record("cancelled", {});
        request_.reset();
        const QString said = (r.requestLeft && r.callNote.empty() ? q(v::cancelledAfterSend()) : tr("Cancelled.")) + ended;  // MG-4784: said once
        if (gotText_ && r.unusedReply && r.replyFile.empty())
            notUsed(said + QLatin1Char(' ') + tr("The answer had arrived whole, but it could not be saved on this computer."));
        else if (gotText_) notUsed(said + QLatin1Char(' ') + tr("This is what had arrived before the call was cancelled."));
        else setStatus(said + arrived);
        return;
    }
    if (!r.ok) {
        record("refused", r.failureCode);
        request_.reset();
        if (r.failureCode == "journal.over_pot" || r.failureCode == "journal.over_global") {  // MG-4866: said here, not by the status bar
            setStatus(tr("Nothing was sent (%1): your cost limit has no room for this request. Raise the limit in the Models panel, then press "
                         "Prepare. The song is unchanged.").arg(q(r.failureCode)));
            return;
        }
        if (r.failureCode == kLockedCode || r.failureCode == kNotStoredCode || r.failureCode == kSongChangedCode ||
            r.failureCode == kBranchChangedCode) {
            notSent(r.failureCode, r.failureText);  // MG-4740: refused at the last question before the send
            return;
        }
        if (r.failureCode == ai::kSavedModelRetired) {  // MG-2576: the hold's own words; nothing was sent
            setStatus(QStringLiteral("%1 (%2)").arg(q(r.failureText), q(r.failureCode)));
            return;
        }
        notUsed(tr("The AI call did not complete (%1): %2. The song is unchanged; nothing is resent.").arg(q(r.failureCode), q(r.failureText)) + arrived);
        return;
    }
    const auto& req = *request_;
    auto checked = v::checkVerbReply(req, base_ ? &*base_ : nullptr, r.reply, createDialect_);
    if (!checked.ok()) {
        record("refused", checked.error().code);
        request_.reset();
        notUsed(tr("The reply was refused (%1): %2. The song is unchanged.").arg(q(checked.error().code), q(checked.error().message)));
        return;
    }
    check_ = std::move(checked).take();
    const auto& c = *check_;
    if (c.kind == v::ReplyKind::Decline) {
        answerLabel_->setText(tr("The AI declined: %1").arg(q(c.text).toHtmlEscaped()));
        record("declined", {});
        nothingToApply_ = true;
        setStatus(tr("The AI declined. Nothing was changed."));
        return;
    }
    if (c.kind == v::ReplyKind::Text) {
        QString html;
        std::size_t at = 0;
        for (const auto& ref : c.barRefs) {
            html += q(c.text.substr(at, ref.pos - at)).toHtmlEscaped();
            const QString shown = q(c.text.substr(ref.pos, ref.len)).toHtmlEscaped();
            if (ref.exists) {
                const QString link = QStringLiteral("bar:%1").arg(ref.bar);
                if (!links_.contains(link)) links_ << link;
                html += QStringLiteral("<a href=\"%1\">%2</a>").arg(link, shown);
            } else {
                html += shown + tr(" [no such bar]");
            }
            at = ref.pos + ref.len;
        }
        html += q(c.text.substr(std::min(at, c.text.size()))).toHtmlEscaped();
        // MG-4619 FR-009: Claude Code sent no stop reason, so it cannot be told whether the answer is whole
        // (r.stopReasonInferred). MG-4619 T5 waits for the owner's yes: until then no notice is shown.
        // FR-011 (MG-3592): the song changed while the AI answered: the answer is about the older version.
        const bool older = headToken() != preparedToken_;
        if (older) html = tr("Based on an older version of the song (it changed after the preview).") + QStringLiteral("<br>") + html;
        answerLabel_->setText(html.replace('\n', "<br>"));
        record("answered", older ? std::string("ai.verb.older_version") : std::string());
        nothingToApply_ = true;
        setStatus(older ? tr("Answered, based on an older version of the song. Nothing was changed.") : tr("Answered. Ask never changes the song."));
        return;
    }
    // an edit result: kept as a candidate before it is shown (MG-3590); create has no base song
    QString note;
    // MG-4133 FR-005: the paid reply stays readable with the reason; Apply stays off, Cancel closes it, and nothing is sent
    // again (the request is dropped; the one outcome of this call is "refused").
    const auto notStored = [&](const Error& e) {
        record("refused", e.code);
        candidate_.reset();
        request_.reset();
        notKept_ = true;
        preview_->show(c, tr("Not kept (%1): %2").arg(q(e.code), q(e.message)), false);
        notUsed(tr("The result could not be kept (%1): %2. The song is unchanged; nothing is sent again.").arg(q(e.code), q(e.message)), false);
        updateHeader();
    };
    if (c.canApply() && branchGone(requestBranch_)) return refuseForGoneBranch();
    if (c.canApply() && req.verb != v::Verb::Create) {
        if (const Status st = openFlow(); !st.ok()) return notStored(st.error());  // MG-3939: without the store Apply could never write the result
        edit::CandidateDetails d;
        d.tool = std::string("ai.verb.") + v::verbName(req.verb);
        d.parameters["provider"] = transport_ ? transport_->label().toStdString() : std::string();
        if (!cliVersion_.empty()) d.parameters["cli_version"] = cliVersion_;
        if (modelServed_) {  // MG-1329
            d.parameters["model_served"] = modelServed_->empty() ? std::string("not reported") : *modelServed_;
            d.parameters["model_pinned"] = modelAsked_;
        }
        d.parameters["call_record"] = callRecordId_;
        d.parameters["request_sha256"] = req.textSha256;
        d.parameters["base_revision"] = req.baseRevision;
        const auto proposal = c.proposal(req, *base_);
        if (!answerBox_->takeForUse()) {  // MG-5231 FR-017: another window used this stored answer; N1 for a song in memory
            const QString why = answerBox_->takeRefusal().isEmpty() ? usedElsewhereText() : answerBox_->takeRefusal();
            preview_->show(c, why, false);
            return setStatus(why);
        }
        auto kept = flow_->keep(proposal, d, orch::CandidateSource::AiVerb, input_.sentence.substr(0, 200));
        if (!kept.ok()) {
            answerBox_->giveBackUse();
            return notStored(kept.error());
        }
        candidate_ = kept.value();
        answerBox_->setKeptInSong(true);
        // MG-4133 FR-004: what the kept candidate changes, in the fixed words of MG-4132 (bends are controllers)
        note = tr("Kept as candidate %1 (changes: %2).")
                   .arg(q(kept.value().substr(0, 12)), q(edit::songChangeText(edit::songChanges(proposal.base, proposal.result))));
    }
    if (c.canApply()) {
        resultNote_ = note;
        return offerResultHere();
    }
    preview_->show(c, note);
    record("refused", "ai.verb.unreadable");
    notUsed(tr("The reply could not be read; it cannot be applied."), false);  // the preview says why
}

// MG-4260 FR-011: the chain of the studio's connection keeps each call in the song's record, and with transcripts on its
// encrypted text (MG-4207). The panel only says what became of it; it writes nothing.
void AiVerbPanel::sayEncryptedCopy(std::int64_t exchange) {
    ws::WorkspaceService* song = copyNotice_->sentSong();
    if (!song) return;
    ws::TranscriptVault vault(song->store());
    const auto set = vault.settings();
    if (!set.ok() || !set.value().enabled) return;
    const auto kept = vault.list();
    bool found = false;
    if (kept.ok())
        for (const auto& t : kept.value()) found = found || t.auditSeq == exchange;
    if (song != song_) {
        const QString name = CopyNotice::songName(*song);
        answerBox_->setCopyNote((found ? tr("An encrypted copy is in the transcripts of the open song \"%1\".")
                                       : tr("No encrypted copy was kept in the open song \"%1\".")).arg(name));
        return;
    }
    answerBox_->setCopyNote(found ? tr("An encrypted copy is in this song's transcripts.")
                                  : tr("No encrypted copy was kept. Transcripts are on for this song; Tools > Transcripts says whether this computer can encrypt."));
}

void AiVerbPanel::setRecordSong(CopyNotice::RecordSong song) {
    copyNotice_->setRecordSong(song);
    proofE_->copyNotice()->setRecordSong(std::move(song));
}

void AiVerbPanel::answerAppliedAgain(bool ofVerb) {
    if (ofVerb) answerBox_->setApplied(true);
    else proofE_->resultAppliedAgain();
}

QString AiVerbPanel::answerNotStored(const QString& reason) {
    proofE_->resultNotStored(reason);
    if (!answerBox_->applied()) return {};  // the brief part's result: it says where its answers are
    notStored_ = reason;
    answerBox_->setApplied(false);
    answerBox_->setUnused();
    return answerBox_->whereText();
}

void AiVerbPanel::answerStored(bool briefToo) {
    if (answerBox_->applied()) {
        answerBox_->songStored();
        answerBox_->clear();
    } else proofE_->resultStored(briefToo);
}

void AiVerbPanel::openBarLink(const QString& link) {
    if (!links_.contains(link)) return;
    bool ok = false;
    const int bar = link.mid(4).toInt(&ok);
    if (ok) emit barRequested(bar);
}

std::string AiVerbPanel::headToken() const { return headTokenOf(requestBranch_); }

std::string AiVerbPanel::headTokenOf(const std::string& branch) const {
    auto h = song_->snapshot(branch);
    return h.ok() ? h.value().token.str() : std::string();
}

void AiVerbPanel::setBeforeWrite(std::function<QString()> store) {
    beforeWrite_ = store;
    proofE_->setBeforeWrite(std::move(store));
}

bool AiVerbPanel::applyResult() {
    if (!check_ || !check_->canApply() || !preview_->applyEnabled() || requestBranch_ != branch_) return false;
    if (const QString why = beforeWrite_ ? beforeWrite_() : QString(); !why.isEmpty()) {
        setStatus(tr("%1 Nothing was changed; the result stays for Apply.").arg(why));
        announce(this, AlertLevel::Assertive, statusText());  // MG-4866
        return false;
    }
    // MG-5284 (FR-002, T021): another window may have put this brought-back answer into the song while it was shown here.
    if (brought_ && answerHeldInSong(*song_, *brought_, createDialect_)) {
        setStatus(tr("This answer is in the song already. Nothing was changed."));
        announce(this, AlertLevel::Assertive, statusText());
        return false;
    }
    const auto& req = *request_;
    std::string version;
    if (req.verb == v::Verb::Create) {
        if (headToken() != preparedToken_) {  // FR-011 (MG-3592): the open song changed after the preview
            record("refused", "candidate.stale");
            // reader's last look: for a brought-back answer "prepare again" would mean paying again; it comes back at the next opening
            // the New song window has no song to open again, so there the words name the window (reader, after the three conditions)
            notUsed(brought_ ? (songInMemory_ ? tr("The song changed after the preview, so nothing was written. Open this window again to get this answer back.")
                                              : tr("The song changed after the preview, so nothing was written. Open the song again to get this answer back."))
                             : tr("Apply refused (candidate.stale): the song changed after the preview. Nothing was written; prepare again."));
            announce(this, AlertLevel::Assertive, statusText());  // MG-4866
            check_.reset();  // one outcome per call: the result cannot be applied any more
            request_.reset();
            updateHeader();
            return false;
        }
        // MG-4146: the person approves the model's new song; the backend's model is named as its author.
        // MG-5284 (FR-003): a brought-back answer names the model of its request's opening line, or "not recorded".
        const std::string author = brought_ ? (brought_->model.empty() ? std::string("not recorded") : brought_->model)
                                            : (transport_ ? transport_->label().toStdString() : std::string());
        const ws::ProviderRef model{"ai_verb.create", ws::modelLabel(author)};
        if (!answerBox_->takeForUse()) {  // MG-5231 FR-017: another window used this stored answer; nothing changes
            setStatus(answerBox_->takeRefusal().isEmpty() ? usedElsewhereText() : answerBox_->takeRefusal());
            announce(this, AlertLevel::Assertive, statusText());
            return false;
        }
        auto r = ws::chartproj::importChart(*song_, requestBranch_, check_->resultChart, check_->dialect, "claude-code", ws::Actor::user(), {}, model,
                                            preparedToken_);  // MG-4929: a change stored since the check above is refused too
        if (!r.ok()) {
            answerBox_->giveBackUse();
            record("refused", r.error().code);
            notUsed(tr("Apply refused (%1): %2. The song is unchanged.").arg(q(r.error().code), q(r.error().message)));
            announce(this, AlertLevel::Assertive, statusText());  // MG-4866
            check_.reset();
            request_.reset();
            updateHeader();
            return false;
        }
        version = r.value().revision.str();
        record("applied", {}, version);
        notStored_.clear();
        answerBox_->setApplied(true);
        emit createApplied();
        emit resultApplied(q(input_.sentence), true);
    } else {
        if (brought_ && !candidate_ && headToken() != preparedToken_) {  // reader's finding 7, row 14: compared before anything is kept
            const QString why = tr("The song changed since this answer, so it can't be applied. You can show, copy, save or delete it.");
            preview_->showRefused(why);
            check_.reset();
            request_.reset();
            brought_.reset();
            answerBox_->setUnused();
            setStatus(why);
            announce(this, AlertLevel::Assertive, statusText());
            updateHeader();
            return false;
        }
        if (brought_ && !candidate_ && !keepBroughtBack()) return false;  // MG-5284 (T017): one press keeps it, then applies it
        if (!candidate_) return false;
        if (const Status st = openFlow(); !st.ok()) {  // MG-4958: a request on another branch may have opened that one's candidates
            setStatus(tr("The song could not be read: %1").arg(q(st.error().message)));
            announce(this, AlertLevel::Assertive, statusText());
            return false;
        }
        const std::string label = std::string("AI ") + v::verbName(req.verb) + ": " + (brought_ ? broughtBackLabel() : input_.sentence.substr(0, 60));
        auto r = flow_->apply(*candidate_, ws::Actor::user(), label);
        if (!r.ok()) {
            record("refused", r.error().code);
            notUsed(tr("Apply refused (%1): %2. The song is unchanged.").arg(q(r.error().code), q(r.error().message)));
            announce(this, AlertLevel::Assertive, statusText());  // MG-4866
            check_.reset();
            request_.reset();  // MG-4260 (reader AA fault 3): one outcome per call; Send stays off until a new preview
            updateHeader();
            return false;
        }
        version = r.value().revision.str();
        record("applied", {}, version);
        notStored_.clear();
        answerBox_->setApplied(true);
        emit resultApplied(q(input_.sentence), false);
    }
    applied_ = base_ && req.verb != v::Verb::Create ? appliedDifferenceText(*check_, *base_) : QString();
    appliedBranch_ = requestBranch_;
    appliedToken_ = headToken();
    showDifference();
    setStatus(tr("Applied as version %1. Undo is in the candidate list.").arg(q(version)));
    check_.reset();
    request_.reset();
    brought_.reset();
    preview_->clear();
    if (notStored_.isEmpty()) {
        answerBox_->clear();
    } else {
        notUsed(tr("The new song was not stored: %1").arg(notStored_));
        announce(this, AlertLevel::Assertive, statusText());  // MG-4866
    }
    updateHeader();
    const bool wasStored = !claimed_.isEmpty();
    const QPointer<AiVerbPanel> here(this);
    emit songChanged();
    if (here && wasStored) offerNextKept();
    return true;
}

void AiVerbPanel::cancelResult() {
    if (busy()) return;
    if (!check_ && !answerBox_->hasAnswer()) return;
    bool putAside = false;
    // A stored answer that stays unused (its file could not be marked) isn't followed: it would come back at once.
    const bool wasStored = !claimed_.isEmpty(), settled = !answerBox_->hasAnswer() || answerBox_->routeFile().endsWith(QStringLiteral(".used.txt"));
    if (song_->readOnly() && !answerBox_->routeFile().isEmpty()) {
        answerBox_->dropQuietly();  // N10: a read-only window marks and writes nothing; the answer is offered again
    } else if (answerBox_->putAside()) {
        putAside = true;  // MG-5284 (FR-006, S7): a stored answer of the Claude API is put aside without a question; the box said where
    } else {
        if (!answerBox_->mayDrop(AiAnswerBox::Leave::Cancel)) {  // MG-4260
            setStatus(tr("Nothing was discarded: the answer is still here."));
            return;
        }
        answerBox_->clear();
    }
    if (check_ && candidate_ && openFlow().ok()) (void)flow_->discard(*candidate_);
    if (check_ && check_->canApply() && !notKept_ && !song_->readOnly()) record("cancelled", {});  // an unreadable or unkept reply was recorded as refused
    check_.reset();
    request_.reset();
    candidate_.reset();
    notKept_ = false;
    brought_.reset();
    releaseClaim();  // T027: let go
    preview_->clear();
    if (!putAside) setStatus(tr("Result discarded. The song is unchanged."));
    if (!takeBack({}) && wasStored && (settled || putAside)) offerNextKept();
    updateHeader();
}

}  // namespace mg::gui
