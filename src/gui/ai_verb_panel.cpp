// MG-3589 studio AI verbs panel.
#include "ai_verb_panel.h"

#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "ai_verb_preview.h"
#include "midigenesis/generators/candidate_record.h"
#include "brief_editor.h"
#include "midigenesis/ai/model_names.h"
#include "midigenesis/workspace/approval_author.h"
#include "midigenesis/workspace/chart_project.h"
#include "network_mode_link.h"

namespace mg::gui {

namespace v = ai::verbs;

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

AiVerbPanel::AiVerbPanel(ws::WorkspaceService& song, std::string branch, QWidget* parent)
    : QWidget(parent), song_(&song), branch_(std::move(branch)) {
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
    auto* srow = new QHBoxLayout();
    send_ = new QPushButton(tr("Sen&d"), this);
    send_->setObjectName("aiVerbSend");
    send_->setAccessibleName(tr("Send the text shown above, once"));
    cancel_ = new QPushButton(tr("&Cancel send"), this);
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
    status_ = new QLabel(this);
    status_->setObjectName("aiVerbStatus");
    status_->setWordWrap(true);
    root->addWidget(status_);
    replyPlace_ = new QLabel(this);
    replyPlace_->setObjectName("aiVerbReplyPlace");
    replyPlace_->setAccessibleDescription(tr("Where the full text of the reply that was not used is"));
    replyPlace_->setTextFormat(Qt::PlainText);
    replyPlace_->setWordWrap(true);
    replyPlace_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    root->addWidget(replyPlace_);
    replyShow_ = new QPushButton(this);
    replyShow_->setObjectName("aiVerbReplyShow");
    replyShow_->setAccessibleName(tr("Show or hide the full reply that was not used"));
    replyCopy_ = new QPushButton(tr("Cop&y the reply"), this);
    replyCopy_->setObjectName("aiVerbReplyCopy");
    replyCopy_->setAccessibleName(tr("Copy the full reply that was not used"));
    replyDelete_ = new QPushButton(tr("Delete the &reply..."), this);
    replyDelete_->setObjectName("aiVerbReplyDelete");
    replyDelete_->setAccessibleName(tr("Delete the reply that was not used, and its file"));
    auto* rrow = new QHBoxLayout();
    for (auto* b : {replyShow_, replyCopy_, replyDelete_}) rrow->addWidget(b);
    root->addLayout(rrow);
    replyText_ = new QPlainTextEdit(this);
    replyText_->setObjectName("aiVerbReplyText");
    replyText_->setReadOnly(true);
    replyText_->setAccessibleName(tr("The full reply that was not used"));
    replyText_->setVisible(false);
    root->addWidget(replyText_);
    connect(replyShow_, &QPushButton::clicked, this, [this] {
        replyText_->setVisible(replyText_->isHidden());
        updateReply();
    });
    connect(replyCopy_, &QPushButton::clicked, this, [this] {
        if (!kept_) return;
        QGuiApplication::clipboard()->setText(kept_->text);
        setStatus(tr("The full reply was copied."));
    });
    connect(replyDelete_, &QPushButton::clicked, this, [this] { deleteKeptReply(); });
    updateReply();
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
    proofE_->setMayLoseReply([this](const QString& draftLine) { return askLoseBriefReply(draftLine); });

    watcher_ = new QFutureWatcher<VerbSendResult>(this);
    connect(watcher_, &QFutureWatcher<VerbSendResult>::finished, this, [this] {
        reply(watcher_->result());
        awaitingReply_ = false;
        updateHeader();
    });
    connect(prepare_, &QPushButton::clicked, this, [this] { (void)prepare(); });
    connect(answer_, &QPushButton::clicked, this, [this] { (void)answerQuestion(choices_->currentIndex()); });
    connect(send_, &QPushButton::clicked, this, [this] { (void)confirmSend(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancel(); });
    connect(answerLabel_, &QLabel::linkActivated, this, [this](const QString& l) { openBarLink(l); });
    connect(preview_, &AiVerbPreview::applyRequested, this, [this] { (void)applyResult(); });
    connect(preview_, &AiVerbPreview::cancelRequested, this, [this] { cancelResult(); });
    connect(verbBox_, &QComboBox::currentIndexChanged, this, [this] {
        resetRun();
        updateHeader();
    });
    refreshSong();
    resetRun();
    updateHeader();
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
    if (!t.isEmpty() && headToken() != appliedToken_) t += "\n" + tr("The song has changed since this edit.");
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
    scope_->setText(scopeText());
}

AiVerbPanel::~AiVerbPanel() {
    if (watcher_->isRunning()) {
        if (transport_) transport_->cancel();
        watcher_->waitForFinished();
    }
}

void AiVerbPanel::setTransport(std::shared_ptr<VerbTransport> transport) {
    transport_ = std::move(transport);
    pinnedTransport_ = transport_ != nullptr;
    proofE_->setTransport(transport_);
    updateHeader();
}

void AiVerbPanel::setVerb(v::Verb verb) { verbBox_->setCurrentIndex(verbBox_->findData(static_cast<int>(verb))); }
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
    resetRun();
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
    if (!transport_) return tr("No AI connected. Choose Claude Code in the AI settings.");
    return tr("AI: %1%2").arg(transport_->label(), transport_->isMock() ? tr(" (mock, not a real model)") : QString());
}

void AiVerbPanel::updateHeader() {
    backend_->setText(backendText());
    scope_->setText(scopeText());
    fields_->setEnabled(verb() == v::Verb::GlobalChange);
    const bool running = busy();
    prepare_->setEnabled(!running);
    send_->setEnabled(!running && request_.has_value() && transport_ != nullptr && !check_);
    cancel_->setEnabled(running);
    const bool asking = question_.has_value();
    question_label_->setVisible(asking);
    choices_->setVisible(asking);
    answer_->setVisible(asking);
}

void AiVerbPanel::resetRun() {
    question_.reset();
    request_.reset();
    base_.reset();
    check_.reset();
    candidate_.reset();
    notKept_ = false;
    callRecordId_.clear();
    preparedToken_.clear();
    links_.clear();
    if (outbound_) outbound_->clear();
    if (answerLabel_) answerLabel_->clear();
    modelServed_.reset();
    modelAsked_.clear();
    if (modelNote_) {
        modelNote_->clear();
        modelNote_->hide();
    }
    if (preview_) preview_->clear();
}

// ---- MG-3939: the reply that was not used ----

QString AiVerbPanel::keptReplyText() const { return kept_ ? kept_->text : QString(); }
QString AiVerbPanel::keptReplyFile() const { return kept_ ? kept_->file : QString(); }

QString AiVerbPanel::keptReplyPlace() const {
    if (!kept_) return {};
    const QString file = QDir::toNativeSeparators(kept_->file);
    if (kept_->file.isEmpty() && kept_->onlyHere)  // MG-3939: the Claude API route stores nothing by itself
        return tr("This answer is only in this window. If the window closes, the program stops or the power fails, it is lost. You can show or copy it below.");
    if (kept_->file.isEmpty())
        return tr("The reply could not be saved: it is only in this window and is lost when it closes. You can show or copy it below.");
    if (!kept_->complete)
        return tr("The full reply is only in this window and is lost when it closes; %1 holds it with private parts removed.").arg(file);
    return tr("The full reply is saved in %1. You can show or copy it below.").arg(file);
}

QString AiVerbPanel::keepLastReply() {
    if (last_.text.isEmpty()) return {};  // nothing arrived
    kept_ = last_;
    updateReply();
    return keptReplyPlace();
}

void AiVerbPanel::notUsed(const QString& reason) {
    const QString place = keepLastReply();
    setStatus(place.isEmpty() ? reason : reason + QLatin1Char(' ') + place);
}

void AiVerbPanel::updateReply() {
    const bool any = kept_.has_value();
    replyPlace_->setText(keptReplyPlace());
    replyPlace_->setVisible(any);
    for (auto* b : {replyShow_, replyCopy_, replyDelete_}) b->setVisible(any);
    if (!any) replyText_->setVisible(false);
    if (replyText_->toPlainText() != keptReplyText()) replyText_->setPlainText(keptReplyText());
    replyShow_->setText(replyText_->isHidden() ? tr("Sho&w the reply") : tr("&Hide the reply"));
}

bool AiVerbPanel::ask(const QString& title, const QString& question) {
    if (replyQuestion_) return replyQuestion_(question);
    QMessageBox box(QMessageBox::Warning, title, question, QMessageBox::Yes | QMessageBox::No, this);
    box.setAccessibleName(title);
    box.setDefaultButton(QMessageBox::No);
    box.setEscapeButton(QMessageBox::No);
    return box.exec() == QMessageBox::Yes;
}

// The window closes: the reply of this panel and, MG-3939, an unused brief reply that only the brief part holds.
bool AiVerbPanel::mayLoseReply() {
    if (proofE_->holdsUnsavedReply() && !askLoseBriefReply(proofE_->unusedReplyDraftLine())) return false;
    return mayLoseVerbReply();
}

// MG-3939, in MG-4260's words: the brief part's unused reply; with its song on a draft line only the full text is lost.
bool AiVerbPanel::askLoseBriefReply(const QString& draftLine) {
    return ask(tr("Reply not saved"),
               draftLine.isEmpty() ? tr("This answer was paid for and is only in this window. If you go on, it is lost.")
                                   : tr("The full text of this answer was paid for and is only in this window. If you go on, it is lost. Its song stays on the draft line %1.").arg(draftLine));
}

bool AiVerbPanel::mayLoseVerbReply() {
    if (!kept_ || (kept_->complete && QFile::exists(kept_->file))) return true;
    if (kept_->onlyHere) return ask(tr("Reply not saved"), tr("This answer was paid for and is only in this window. If you go on, it is lost."));
    return ask(tr("Reply not saved"), tr("An AI reply that was not used is not saved in full. If you go on, its text is lost. Go on?"));
}

void AiVerbPanel::deleteKeptReply() {
    if (!kept_) return;
    const QString question = kept_->file.isEmpty() ? tr("Delete the text of this reply? The song and the record of the call stay.")
                                                   : tr("Delete the text of this reply and its file? The song and the record of the call stay.");
    if (!ask(tr("Delete the reply"), question)) return;
    if (!kept_->file.isEmpty() && QFile::exists(kept_->file) && !QFile::remove(kept_->file)) {
        setStatus(tr("The reply was not deleted: %1 cannot be removed.").arg(QDir::toNativeSeparators(kept_->file)));
        return;
    }
    kept_.reset();
    last_ = {};
    updateReply();
    setStatus(tr("The reply was deleted. The song is unchanged."));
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

QString AiVerbPanel::questionText() const { return question_ ? q(question_->text) : QString(); }
QStringList AiVerbPanel::questionChoices() const {
    QStringList l;
    if (question_)
        for (const auto& c : question_->choices) l << q(c);
    return l;
}

bool AiVerbPanel::prepare() {
    if (busy()) return false;
    // One outcome per call: a shown result that was neither applied nor cancelled is dropped by the new Prepare; it is
    // recorded as declined and its kept candidate discarded.
    if (check_ && check_->canApply() && request_) {
        if (flow_ && candidate_) (void)flow_->discard(*candidate_);
        record("declined", "ai.verb.superseded");
    }
    if (!pinnedTransport_) {
        probeVerbTransport();  // the person's click: the only time the program is looked for
        transport_ = currentVerbTransport();  // the backend chosen in the AI settings now
    }
    const std::set<std::string> resolved = input_.resolved;
    resetRun();
    input_.resolved = resolved;
    input_.verb = verb();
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
    input_.song = nullptr;
    if (input_.verb != v::Verb::Create) {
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
    if (!prepared.ok()) {
        setStatus(tr("Nothing was sent (%1): %2").arg(q(prepared.error().code), q(prepared.error().message)));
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
    setStatus(transport_ ? tr("Check the text above, then press Send. Nothing has been sent (%1 bytes).").arg(request_->text.size())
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

bool AiVerbPanel::confirmSend() {
    if (!request_ || !transport_ || busy() || check_) return false;
    if (!mayLoseVerbReply()) {
        setStatus(tr("Nothing was sent. The earlier reply is kept below."));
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
                setStatus(tr("Nothing was sent: your answer about this imported song could not be stored (%1).").arg(q(kept.error().code)));
                updateHeader();
                return false;
            }
        }
        if (!yes) {
            record("refused", ai::sendrights::kDeclinedCode);
            request_.reset();
            setStatus(tr("Nothing was sent: you did not confirm that you may send this imported song (%1).").arg(q(ai::sendrights::kDeclinedCode)));
            updateHeader();
            return false;
        }
        ai::sendrights::Confirmation c;
        c.requestTextSha256 = req.textSha256;
        c.at = QDateTime::currentSecsSinceEpoch();
        req.rights = c;
    }
    awaitingReply_ = true;
    if (song_) t->setProject(song_->info().id.str(), QString());  // MG-3588: consent and records are per project
    repeatsNote_.clear();  // MG-4369: a note belongs to one send's result
    setStatus(tr("Sending once to %1...").arg(transport_->label()));
    watcher_->setFuture(QtConcurrent::run([t, req] { return t->send(req); }));
    updateHeader();
    return true;
}

void AiVerbPanel::cancel() {
    if (!watcher_->isRunning() || !transport_) return;  // an ended call has nothing left to stop
    transport_->cancel();
    setStatus(tr("Cancelling; nothing will be written or resent."));
}

void AiVerbPanel::record(std::string kind, std::string code, std::string version) {
    v::VerbOutcome o{std::move(kind), std::move(code), std::move(version), callRecordId_};
    outcomes_.push_back(o);
    if (transport_) transport_->recordOutcome(o);
}

void AiVerbPanel::reply(const VerbSendResult& r) {
    callRecordId_ = r.callRecordId;
    cliVersion_ = r.cliVersion;
    repeatsNote_ = q(r.repeatsNote);  // MG-4369: shown with every status line of this result
    if (!r.cancelled && !r.reply.empty()) {  // takes the place of an earlier one that was not used
        last_ = Reply{q(r.reply), q(r.replyFile), r.replyFileComplete, r.onlyHere};
        kept_.reset();
        updateReply();
    } else {
        last_ = {};
    }
    modelServed_ = r.modelServed;
    modelAsked_ = r.modelAsked;
    if (modelServed_) {
        modelNote_->setText(q(ai::otherModelText(*modelServed_, modelAsked_)));
        modelNote_->show();
    }
    if (r.cancelled) {
        record("cancelled", {});
        request_.reset();
        setStatus(tr("Cancelled. Nothing was written and nothing will be resent."));
        return;
    }
    if (!r.ok) {
        record("refused", r.failureCode);
        request_.reset();
        notUsed(tr("The AI call did not complete (%1): %2. The song is unchanged; nothing is resent.").arg(q(r.failureCode), q(r.failureText)));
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
        // FR-011 (MG-3592): the song changed while the AI answered: the answer is about the older version.
        const bool older = headToken() != preparedToken_;
        if (older) html = tr("Based on an older version of the song (it changed after the preview).") + QStringLiteral("<br>") + html;
        answerLabel_->setText(html.replace('\n', "<br>"));
        record("answered", older ? std::string("ai.verb.older_version") : std::string());
        setStatus(older ? tr("Answered, based on an older version of the song. Nothing was changed.") : tr("Answered. Ask never changes the song."));
        return;
    }
    // an edit result: kept as a candidate before it is shown (MG-3590); create has no base song
    QString note;
    if (c.canApply() && req.verb != v::Verb::Create) {
        // MG-4133 FR-005: the paid reply stays readable with the reason; Apply stays off, Cancel closes it, and nothing
        // is sent again (the request is dropped; the one outcome of this call is "refused").
        const auto notKept = [&](const Error& e) {
            record("refused", e.code);
            candidate_.reset();
            request_.reset();
            notKept_ = true;
            preview_->show(c, tr("Not kept (%1): %2").arg(q(e.code), q(e.message)), false);
            notUsed(tr("The result could not be kept (%1): %2. The song is unchanged; nothing is sent again.").arg(q(e.code), q(e.message)));
            updateHeader();
        };
        if (!flow_) {
            auto f = orch::CandidateFlow::open(*song_, branch_);
            if (!f.ok()) {  // the kept candidates could not be read: the reply cannot be kept, so it cannot be applied
                notKept(f.error());
                return;
            }
            flow_.emplace(std::move(f).take());
        }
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
        auto kept = flow_->keep(proposal, d, orch::CandidateSource::AiVerb, input_.sentence.substr(0, 200));
        if (!kept.ok()) {
            notKept(kept.error());
            return;
        }
        candidate_ = kept.value();
        // MG-4133 FR-004: what the kept candidate changes, in the fixed words of MG-4132 (bends are controllers)
        note = tr("Kept as candidate %1 (changes: %2).")
                   .arg(q(kept.value().substr(0, 12)), q(edit::songChangeText(edit::songChanges(proposal.base, proposal.result))));
    }
    preview_->show(c, note);
    if (c.canApply()) return setStatus(tr("Review the result, then Apply or Cancel. The song has not changed."));
    record("refused", "ai.verb.unreadable");
    notUsed(tr("The reply could not be read; it cannot be applied."));
}

void AiVerbPanel::openBarLink(const QString& link) {
    if (!links_.contains(link)) return;
    bool ok = false;
    const int bar = link.mid(4).toInt(&ok);
    if (ok) emit barRequested(bar);
}

std::string AiVerbPanel::headToken() const {
    auto h = song_->snapshot(branch_);
    return h.ok() ? h.value().token.str() : std::string();
}

void AiVerbPanel::setBeforeWrite(std::function<QString()> store) {
    beforeWrite_ = store;
    proofE_->setBeforeWrite(std::move(store));
}

bool AiVerbPanel::applyResult() {
    if (!check_ || !check_->canApply() || !preview_->applyEnabled()) return false;
    if (const QString why = beforeWrite_ ? beforeWrite_() : QString(); !why.isEmpty()) {
        setStatus(tr("%1 Nothing was changed; the result stays for Apply.").arg(why));
        return false;
    }
    const auto& req = *request_;
    std::string version;
    if (req.verb == v::Verb::Create) {
        if (headToken() != preparedToken_) {  // FR-011 (MG-3592): the open song changed after the preview
            record("refused", "candidate.stale");
            notUsed(tr("Apply refused (candidate.stale): the song changed after the preview. Nothing was written; prepare again."));
            check_.reset();  // one outcome per call: the result cannot be applied any more
            request_.reset();
            preview_->clear();
            updateHeader();
            return false;
        }
        // MG-4146: the person approves the model's new song; the backend's model is named as its author.
        const ws::ProviderRef model{"ai_verb.create", ws::modelLabel(transport_ ? transport_->label().toStdString() : std::string())};
        auto r = ws::chartproj::importChart(*song_, branch_, check_->resultChart, check_->dialect, "claude-code", ws::Actor::user(), {}, model);
        if (!r.ok()) {
            record("refused", r.error().code);
            notUsed(tr("Apply refused (%1): %2. The song is unchanged.").arg(q(r.error().code), q(r.error().message)));
            check_.reset();
            request_.reset();
            preview_->clear();
            updateHeader();
            return false;
        }
        version = r.value().revision.str();
        record("applied", {}, version);
        emit createApplied();
    } else {
        if (!flow_ || !candidate_) return false;
        const std::string label = std::string("AI ") + v::verbName(req.verb) + ": " + input_.sentence.substr(0, 60);
        auto r = flow_->apply(*candidate_, ws::Actor::user(), label);
        if (!r.ok()) {
            record("refused", r.error().code);
            notUsed(tr("Apply refused (%1): %2. The song is unchanged.").arg(q(r.error().code), q(r.error().message)));
            check_.reset();
            preview_->clear();
            updateHeader();
            return false;
        }
        version = r.value().revision.str();
        record("applied", {}, version);
    }
    applied_ = base_ && req.verb != v::Verb::Create ? appliedDifferenceText(*check_, *base_) : QString();
    appliedToken_ = headToken();
    showDifference();
    setStatus(tr("Applied as version %1. Undo is in the candidate list.").arg(q(version)));
    check_.reset();
    request_.reset();
    preview_->clear();
    updateHeader();
    emit songChanged();
    return true;
}

void AiVerbPanel::cancelResult() {
    if (!check_) return;
    if (flow_ && candidate_) (void)flow_->discard(*candidate_);
    if (check_->canApply() && !notKept_) record("cancelled", {});  // an unreadable or unkept reply was recorded as refused
    check_.reset();
    request_.reset();
    candidate_.reset();
    notKept_ = false;
    preview_->clear();
    setStatus(tr("Result discarded. The song is unchanged."));
    updateHeader();
}

}  // namespace mg::gui
