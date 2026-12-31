// MG-3603 (proof E, the window): see brief_editor.h.
#include "brief_editor.h"
#include "accessible_alerts.h"
#include "private_line.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QFuture>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QThread>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <cmath>
#include <set>

#include "ai_answer_box.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/connect_reopen.h"
#include "midigenesis/ai/model_names.h"
#include "midigenesis/shell/fallback_notice.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/workspace/envelope.h"
#include "window_thread.h"

namespace mg::gui {

namespace br = ai::brief;
namespace se = orch::sentence;
namespace cp = orch::chartpatch;

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }

QString num(double v) { return QString::number(v, 'g', 6); }

QString metreText(const br::Brief& b) {
    QStringList parts;
    for (const auto& m : b.metreMap) {
        const QString t = QStringLiteral("%1/%2").arg(m.num).arg(m.den);
        parts << (b.metreMap.size() == 1 && m.bar == 1 ? t : QStringLiteral("%1:%2").arg(m.bar).arg(t));
    }
    return parts.join(", ");
}
QString keyText(const br::Brief& b) { return b.keyTonic.empty() ? QString() : q(b.keyTonic + " " + b.keyMode); }
QString sectionsText(const br::Brief& b) {
    QStringList parts;
    for (const auto& s : b.sections) parts << QStringLiteral("%1:%2").arg(q(s.name)).arg(s.bars);
    return parts.join(", ");
}
QString locksText(const br::Brief& b) {
    QStringList parts;
    for (const auto& l : b.locks) parts << q(l);
    return parts.join(", ");
}
QString lanesText(const br::Brief& b) {
    QStringList parts;
    for (const auto& l : b.lanes) parts << QStringLiteral("%1 (%2, %3-%4)").arg(q(l.id), q(l.role)).arg(l.low).arg(l.high);
    return parts.isEmpty() ? QObject::tr("none") : parts.join(", ");
}

// "4/4" or "1:4/4, 9:3/4"; false when a part cannot be read.
bool readMetre(const QString& text, std::vector<br::MetreRow>& out) {
    out.clear();
    for (const auto& raw : text.split(',', Qt::SkipEmptyParts)) {
        QString part = raw.trimmed();
        br::MetreRow row;
        const int colon = part.indexOf(':');
        bool ok = true;
        if (colon >= 0) {
            row.bar = part.left(colon).trimmed().toInt(&ok);
            if (!ok) return false;
            part = part.mid(colon + 1).trimmed();
        }
        const int slash = part.indexOf('/');
        if (slash <= 0) return false;
        bool a = false, d = false;
        row.num = part.left(slash).trimmed().toInt(&a);
        row.den = part.mid(slash + 1).trimmed().toInt(&d);
        if (!a || !d || row.bar < 1) return false;
        out.push_back(row);
    }
    return !out.empty();
}
bool readSections(const QString& text, std::vector<br::SectionRow>& out) {
    out.clear();
    for (const auto& raw : text.split(',', Qt::SkipEmptyParts)) {
        const QString part = raw.trimmed();
        const int colon = part.lastIndexOf(':');
        if (colon <= 0) return false;
        bool ok = false;
        const int bars = part.mid(colon + 1).trimmed().toInt(&ok);
        if (!ok) return false;
        out.push_back(br::SectionRow{part.left(colon).trimmed().toStdString(), bars});
    }
    return !out.empty();
}

// The unresolved rows' field names for an editor field.
std::set<std::string> unresolvedNames(const std::string& field) {
    if (field == "lanes") return {"lane", "lanes"};
    if (field == "locks") return {"lock", "locks"};
    if (field == "kit_ref") return {"kit", "kit_ref"};
    return {field};
}

void markSaid(br::Brief& b, const std::string& field) {
    b.inferredFields.erase(std::remove(b.inferredFields.begin(), b.inferredFields.end(), field), b.inferredFields.end());
    if (std::find(b.explicitFields.begin(), b.explicitFields.end(), field) == b.explicitFields.end()) b.explicitFields.push_back(field);
    const auto names = unresolvedNames(field);
    std::vector<br::Unresolved> keep;
    for (const auto& u : b.unresolved)
        if (!names.count(u.field)) keep.push_back(u);
    b.unresolved = keep;
}

QLabel* markLabel(QWidget* parent) {  // a text line (not a named control)
    auto* l = new QLabel(parent);
    l->setWordWrap(true);
    return l;
}
}  // namespace

// ---------------- BriefEditor ----------------

BriefEditor::BriefEditor(QWidget* parent) : QWidget(parent) {
    setObjectName("briefEditor");
    setAccessibleName(tr("Brief"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    auto* band = new QGroupBox(tr("Band"), this);
    auto* bandForm = new QFormLayout(band);
    profile_ = new QComboBox(band);
    profile_->setObjectName("briefProfile");
    profile_->setAccessibleName(tr("Genre profile"));
    profile_->addItem(tr("none chosen"), QString());
    for (const auto& p : br::profiles()) profile_->addItem(q(p.name + " (" + p.idAtVersion() + ")"), q(p.idAtVersion()));
    profileMark_ = markLabel(band);
    bandForm->addRow(tr("&Profile:"), profile_);
    bandForm->addRow(QString(), profileMark_);
    lanes_ = new QLabel(band);
    lanes_->setObjectName("briefLanes");
    lanes_->setWordWrap(true);
    lanes_->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
    lanes_->setFocusPolicy(Qt::StrongFocus);
    lanes_->setAccessibleName(tr("Lanes"));
    bandMark_ = markLabel(band);
    bandForm->addRow(tr("Lanes:"), lanes_);
    bandForm->addRow(QString(), bandMark_);
    locks_ = new QLineEdit(band);
    locks_->setObjectName("briefLocks");
    locks_->setAccessibleName(tr("Locked lanes, comma separated (the writer leaves them empty)"));
    locksMark_ = markLabel(band);
    bandForm->addRow(tr("Loc&ked lanes:"), locks_);
    bandForm->addRow(QString(), locksMark_);
    root->addWidget(band);

    auto* feel = new QGroupBox(tr("Feel"), this);
    auto* feelForm = new QFormLayout(feel);
    tempo_ = new QDoubleSpinBox(feel);
    tempo_->setObjectName("briefEditorTempo");
    tempo_->setAccessibleName(tr("Tempo in beats per minute"));
    tempo_->setRange(20, 300);
    tempo_->setDecimals(1);
    tempoMark_ = markLabel(feel);
    feelForm->addRow(tr("&Tempo (BPM):"), tempo_);
    feelForm->addRow(QString(), tempoMark_);
    metre_ = new QLineEdit(feel);
    metre_->setObjectName("briefMetre");
    metre_->setAccessibleName(tr("Metre map, for example 4/4 or 1:4/4, 9:3/4"));
    metreMark_ = markLabel(feel);
    feelForm->addRow(tr("&Metre:"), metre_);
    feelForm->addRow(QString(), metreMark_);
    key_ = new QLineEdit(feel);
    key_->setObjectName("briefKey");
    key_->setAccessibleName(tr("Key: tonic and mode, for example A dorian"));
    keyMark_ = markLabel(feel);
    feelForm->addRow(tr("&Key:"), key_);
    feelForm->addRow(QString(), keyMark_);
    root->addWidget(feel);

    auto* form = new QGroupBox(tr("Form"), this);
    auto* formForm = new QFormLayout(form);
    sections_ = new QLineEdit(form);
    sections_->setObjectName("briefSections");
    sections_->setAccessibleName(tr("Sections and bars, for example Intro:8, Verse:16"));
    sectionsMark_ = markLabel(form);
    formForm->addRow(tr("Sec&tions:"), sections_);
    formForm->addRow(QString(), sectionsMark_);
    root->addWidget(form);

    auto* sound = new QGroupBox(tr("Sound"), this);
    auto* soundForm = new QFormLayout(sound);
    kit_ = new QLabel(sound);
    kit_->setObjectName("briefKit");
    kit_->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
    kit_->setFocusPolicy(Qt::StrongFocus);
    kit_->setAccessibleName(tr("Kit"));
    kitMark_ = markLabel(sound);
    soundForm->addRow(tr("Kit:"), kit_);
    soundForm->addRow(QString(), kitMark_);
    root->addWidget(sound);

    unresolved_ = markLabel(this);
    root->addWidget(unresolved_);
    cost_ = markLabel(this);
    cost_->setAccessibleName(tr("Cost of the next step"));
    root->addWidget(cost_);

    auto changed = [this] {
        if (filling_) return;
        refreshMarks();
        emit edited();
    };
    connect(profile_, &QComboBox::currentIndexChanged, this, changed);
    connect(tempo_, &QDoubleSpinBox::valueChanged, this, changed);
    for (auto* e : {metre_, key_, sections_, locks_}) connect(e, &QLineEdit::textEdited, this, changed);
    setEnabled(false);
}

void BriefEditor::setBrief(const br::Brief& b) {
    filling_ = true;
    base_ = b;
    profile_->setCurrentIndex(std::max(0, profile_->findData(q(b.profile))));
    tempo_->setValue(b.tempo);
    metre_->setText(metreText(b));
    key_->setText(keyText(b));
    sections_->setText(sectionsText(b));
    locks_->setText(locksText(b));
    filling_ = false;
    setEnabled(true);
    refreshMarks();
}

br::Brief BriefEditor::brief() const {
    if (!base_) return {};
    br::Brief b = *base_;
    bool changed = false;
    std::vector<br::Unresolved> unreadable;
    const std::string prof = profile_->currentData().toString().toStdString();
    if (prof != b.profile) {
        changed = true;
        if (prof.empty()) {
            b.profile.clear();
            b.unresolved.push_back(br::Unresolved{"profile", "no profile chosen; pick one"});
        } else {
            (void)br::chooseProfile(b, prof);
        }
    }
    if (std::abs(tempo_->value() - base_->tempo) > 1e-9) {
        b.tempo = tempo_->value();
        markSaid(b, "tempo");
        changed = true;
    }
    // MG-4310: a metre that stands open is answered also by typing the value that is shown (4/4)
    const bool open = std::any_of(base_->unresolved.begin(), base_->unresolved.end(), [](const br::Unresolved& u) { return u.field == "metre_map"; });
    if (metre_->text().trimmed() != metreText(*base_) || (open && metre_->isModified())) {
        std::vector<br::MetreRow> rows;
        if (readMetre(metre_->text(), rows)) b.metreMap = rows;
        else unreadable.push_back(br::Unresolved{"metre_map", "cannot read the metre; write 4/4 or 1:4/4, 9:3/4"});
        markSaid(b, "metre_map");
        changed = true;
    }
    if (key_->text().simplified() != keyText(*base_)) {
        const QStringList parts = key_->text().simplified().split(' ');
        if (parts.size() == 2) {
            b.keyTonic = parts[0].toStdString();
            b.keyMode = parts[1].toLower().toStdString();
        } else {
            unreadable.push_back(br::Unresolved{"key", "cannot read the key; write a tonic and a mode, for example A dorian"});
        }
        markSaid(b, "key");
        changed = true;
    }
    if (sections_->text().trimmed() != sectionsText(*base_)) {
        std::vector<br::SectionRow> rows;
        if (readSections(sections_->text(), rows)) b.sections = rows;
        else unreadable.push_back(br::Unresolved{"sections", "cannot read the sections; write Name:bars, Name:bars"});
        markSaid(b, "sections");
        changed = true;
    }
    if (locks_->text().trimmed() != locksText(*base_)) {
        b.locks.clear();
        for (const auto& l : locks_->text().split(',', Qt::SkipEmptyParts)) b.locks.push_back(l.trimmed().toUpper().toStdString());
        markSaid(b, "locks");
        changed = true;
    }
    if (!changed) return *base_;
    b.parent = br::briefHash(*base_);
    br::recheck(b);
    for (auto& u : unreadable) b.unresolved.push_back(std::move(u));  // after recheck, which drops rows of said fields
    return b;
}

QString BriefEditor::markText(const std::string& field) const {
    const br::Brief b = brief();
    const auto names = unresolvedNames(field);
    for (const auto& u : b.unresolved)
        if (names.count(u.field)) return tr("unresolved: %1").arg(q(u.reason));
    if (std::find(b.explicitFields.begin(), b.explicitFields.end(), field) != b.explicitFields.end()) return tr("said");
    return tr("inferred");
}

void BriefEditor::refreshMarks() {
    if (!base_) return;
    const br::Brief b = brief();
    auto mark = [this](QLabel* l, const std::string& field) { l->setText(tr("Mark: %1").arg(markText(field))); };
    mark(profileMark_, "profile");
    mark(bandMark_, "lanes");
    mark(locksMark_, "locks");
    mark(tempoMark_, "tempo");
    mark(metreMark_, "metre_map");
    mark(keyMark_, "key");
    mark(sectionsMark_, "sections");
    mark(kitMark_, "kit_ref");
    lanes_->setText(lanesText(b));
    kit_->setText(b.kitRef.empty() ? tr("none") : q(b.kitRef));
    QStringList open;
    for (const auto& u : b.unresolved) open << q(u.field + ": " + u.reason);
    unresolved_->setText(open.isEmpty() ? tr("Nothing unresolved.")
                                        : tr("Unresolved (Write stays refused until each is settled): %1").arg(open.join("; ")));
}

void BriefEditor::setCostLine(const QString& text) { cost_->setText(text); }
QString BriefEditor::costLine() const { return cost_->text(); }

// ---------------- ProofEPanel ----------------

ProofEPanel::ProofEPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("proofEPanel");
    setAccessibleName(tr("Sentence to song through a brief"));
    auto* root = new QVBoxLayout(this);
    route_ = new QLabel(this);
    route_->setObjectName("proofERoute");
    route_->setWordWrap(true);
    root->addWidget(route_);
    sentence_ = new QPlainTextEdit(this);
    sentence_->setObjectName("proofESentence");
    sentence_->setAccessibleName(tr("The sentence the brief is read from"));
    sentence_->setTabChangesFocus(true);
    sentence_->setMaximumHeight(70);
    root->addWidget(sentence_);
    auto* row = new QHBoxLayout();
    brief_ = new QPushButton(tr("&Brief"), this);
    brief_->setObjectName("proofEBrief");
    brief_->setAccessibleName(tr("Read the sentence into a brief here, nothing is sent"));
    aiBrief_ = new QPushButton(tr("Ask the AI for the brief"), this);
    aiBrief_->setObjectName("proofEAiBrief");
    aiBrief_->setAccessibleName(tr("Prepare the AI brief request; it is shown before anything is sent"));
    write_ = new QPushButton(tr("&Write"), this);
    write_->setObjectName("proofEWrite");
    write_->setAccessibleName(tr("Write the song from the brief"));
    row->addWidget(brief_);
    row->addWidget(aiBrief_);
    row->addWidget(write_);
    root->addLayout(row);
    editor_ = new BriefEditor(this);
    root->addWidget(editor_);
    outbound_ = new QPlainTextEdit(this);
    outbound_->setObjectName("proofEOutbound");
    outbound_->setAccessibleName(tr("The exact text that will be sent"));
    outbound_->setReadOnly(true);
    outbound_->setTabChangesFocus(true);
    root->addWidget(outbound_);
    copyNotice_ = new CopyNotice(song_, this);  // MG-4260
    copyNotice_->setObjectName("proofECopyNotice");
    root->addWidget(copyNotice_);
    cost_ = markLabel(this);
    root->addWidget(cost_);
    root->addWidget(new PrivateLine(song_->privateMarksSource(), this));  // MG-4341
    auto* srow = new QHBoxLayout();
    send_ = new QPushButton(tr("Send &once"), this);
    send_->setObjectName("proofESend");
    send_->setAutoDefault(false);  // MG-4864: Enter elsewhere in the New song window never sends
    send_->setAccessibleName(tr("Send the text shown above, once"));
    stop_ = new QPushButton(tr("Stop the send"), this);
    stop_->setAutoDefault(false);
    stop_->setObjectName("proofEStop");
    stop_->setAccessibleName(tr("Stop the running send; nothing is resent"));
    srow->addWidget(send_);
    closeSend_ = new QPushButton(tr("Close the open send"), this);
    closeSend_->setAutoDefault(false);
    closeSend_->setObjectName("proofECloseSend");
    closeSend_->setAccessibleName(tr("Close a send with no known outcome; it is never resent"));
    srow->addWidget(stop_);
    srow->addWidget(closeSend_);
    root->addLayout(srow);
    result_ = new QPlainTextEdit(this);
    result_->setObjectName("proofEResult");
    result_->setAccessibleName(tr("Chart check and the comparison with the brief"));
    result_->setReadOnly(true);
    result_->setTabChangesFocus(true);
    root->addWidget(result_);
    auto* arow = new QHBoxLayout();
    apply_ = new QPushButton(tr("&Apply"), this);
    apply_->setObjectName("proofEApply");
    apply_->setAccessibleName(tr("Apply the song to the main line"));
    cancel_ = new QPushButton(tr("Discard the result"), this);
    cancel_->setAutoDefault(false);
    cancel_->setObjectName("proofECancel");
    cancel_->setAccessibleName(tr("Discard the result; the main line is unchanged"));
    arow->addWidget(apply_);
    arow->addWidget(cancel_);
    root->addLayout(arow);
    openReplyFolder_ = new QPushButton(tr("Open the folder of the saved reply"), this);  // MG-4046
    openReplyFolder_->setObjectName("proofEReplyFolder");
    openReplyFolder_->setAccessibleName(openReplyFolder_->text());
    openReplyFolder_->hide();
    root->addWidget(openReplyFolder_);
    answers_ = new QVBoxLayout();  // MG-4260
    root->addLayout(answers_);
    connect(openReplyFolder_, &QPushButton::clicked, this, [this] { openReplyFolder(); });
    status_ = markLabel(this);
    root->addWidget(status_);
    modelNote_ = markLabel(this);
    modelNote_->setObjectName("proofEModelNote");
    modelNote_->setTextFormat(Qt::PlainText);
    modelNote_->hide();
    root->addWidget(modelNote_);

    connect(brief_, &QPushButton::clicked, this, [this] { (void)localBrief(); });
    connect(aiBrief_, &QPushButton::clicked, this, [this] { (void)prepareAiBrief(); });
    connect(write_, &QPushButton::clicked, this, [this] { (void)write(); });
    connect(send_, &QPushButton::clicked, this, [this] { (void)confirmSend(); });
    connect(stop_, &QPushButton::clicked, this, [this] { cancelSend(); });
    connect(closeSend_, &QPushButton::clicked, this, [this] { (void)closeOpenSends(); });
    connect(apply_, &QPushButton::clicked, this, [this] { (void)apply(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancelResult(); });
    connect(editor_, &BriefEditor::edited, this, [this] { updateButtons(); });
    updateButtons();
}

ProofEPanel::~ProofEPanel() {
    *closing_ = true;
    *stopNow_ = true;
    if (sending_ && runTransport_) runTransport_->cancel();
}

void ProofEPanel::setTransport(std::shared_ptr<VerbTransport> transport) {
    transport_ = std::move(transport);
    pinned_ = transport_ != nullptr;
    updateButtons();
}

std::shared_ptr<VerbTransport> ProofEPanel::backend() const { return pinned_ ? transport_ : currentVerbTransport(); }

void ProofEPanel::setSentence(const QString& sentence) { sentence_->setPlainText(sentence); }
QString ProofEPanel::outboundText() const { return outbound_->toPlainText(); }
QString ProofEPanel::resultText() const { return result_->toPlainText(); }
namespace {
const QChar kMayWrapHere(0x200B);  // no width; a label breaks a line only at a blank or here
}
QString ProofEPanel::statusText() const { return status_->text().remove(kMayWrapHere); }
QString ProofEPanel::modelNote() const { return modelNote_->text(); }
QString ProofEPanel::routeText() const { return route_->text(); }
void ProofEPanel::setStatus(const QString& s) {
    QString shown = s;  // MG-4046: a path without a blank would make the panel as wide as the path
    for (const QChar c : {QChar('\\'), QChar('/')}) shown.replace(c, QString(c) + kMayWrapHere);
    status_->setText(shown);
}

void ProofEPanel::updateButtons() {
    const auto t = backend();
    route_->setText(t ? tr("AI: %1%2. Each send is shown first and goes only on your confirm.")
                            .arg(t->label(), t->isMock() ? tr(" (mock, not a real model)") : QString())
                      : tr("No AI connected: Write uses the local engines (offline) and sends nothing."));
    brief_->setEnabled(!sending_);
    aiBrief_->setEnabled(!sending_ && t != nullptr);
    write_->setEnabled(!sending_ && editor_->hasBrief());
    send_->setEnabled(!sending_ && pending_.has_value());
    stop_->setEnabled(sending_);
    auto open = se::openSongSends(*song_);
    closeSend_->setEnabled(!sending_ && open.ok() && !open.value().empty());
    const bool kept = run_ && run_->outcome == "kept";
    apply_->setEnabled(!sending_ && (kept || offline_.has_value()));
    cancel_->setEnabled(!sending_ && (kept || offline_.has_value()));
    if (editor_->hasBrief()) {
        editor_->setCostLine(t ? tr("Next: Write costs 1 call to %1 (plus at most 2 repair calls, each confirmed); the brief cost 0 or 1 call.")
                                     .arg(t->label())
                               : tr("Next: Write uses the local engines offline: 0 calls, nothing is sent."));
    }
}

void ProofEPanel::clearPreview() {
    pending_.reset();
    pendingBrief_.reset();
    outbound_->clear();
    copyNotice_->forget();
    cost_->clear();
}

bool ProofEPanel::localBrief() {
    if (sending_) return false;  // M2: never while a send runs (studio_shell calls this directly)
    auto b = br::localBrief(sentence_->toPlainText().toStdString());
    if (!b.ok()) {
        setStatus(tr("Brief refused (%1): %2").arg(q(b.error().code), q(b.error().message)));
        return false;
    }
    clearPreview();
    editor_->setBrief(b.value());
    setStatus(tr("Local brief: read here from your sentence, 0 calls, nothing sent. Edit any field, then Write."));
    updateButtons();
    return true;
}

bool ProofEPanel::runStaysOpen() const {
    const auto t = backend();
    return t && run_ && run_->outcome == "open" && run_->backend == t->label().toStdString() && runTransport_ == t;
}

bool ProofEPanel::ensureRun() {
    const auto t = backend();
    if (!t) return false;
    if (runStaysOpen()) return true;
    const std::string label = t->label().toStdString();
    auto r = se::startRun(*song_, label, t->isMock(), ws::Actor::user());
    if (!r.ok()) {
        setStatus(tr("Could not start the run (%1): %2").arg(q(r.error().code), q(r.error().message)));
        return false;
    }
    (void)songGone();  // MG-4260 FR-031: Apply is for the new run from now on
    run_ = std::make_shared<se::Run>(r.value());
    runTransport_ = t;
    offline_.reset();
    return true;
}

// MG-4740: the person's newest edits, a new lock among them, are in the song before its locks are read.
bool ProofEPanel::storedForSend() {
    const QString why = beforeWrite_ ? beforeWrite_() : QString();
    if (!why.isEmpty()) setStatus(tr("%1 Nothing was sent.").arg(why));
    return why.isEmpty();
}

Status ProofEPanel::lockBeforeSend(const se::Run& run) const {
    QString why = beforeWrite_ ? beforeWrite_() : QString();
    if (why.isEmpty()) return se::lockBeforeSend(*song_, run);
    if (why.endsWith(QLatin1Char('.'))) why.chop(1);
    return Status::fail("proof_e.not_stored", why.toStdString());
}

bool ProofEPanel::lockedNow() {
    const Status st = se::lockBeforeSend(*song_, *run_);
    if (!st.ok()) setStatus(tr("Nothing was sent (%1): %2.").arg(q(st.error().code), q(st.error().message)));
    return !st.ok();
}

bool ProofEPanel::prepareAiBrief() {
    if (sending_) return false;
    if (!backend()) {
        setStatus(tr("No AI connected: the AI brief needs one. Brief reads the sentence here with no send."));
        return false;
    }
    std::string sentence = sentence_->toPlainText().toStdString();
    std::string keptSha;
    // MG-4260 (reader AA 8): the question comes before a new run starts, so that its Cancel or Edit leaves the earlier
    // song's Apply in place.
    switch (reviewPersonal(ai::personal::scan(sentence), &keptSha)) {  // MG-3450: before the preview, never after
        case PersonalOutcome::Stop: return false;
        case PersonalOutcome::Sanitised:
            sentence = ai::personal::cleanSentence(sentence);  // MG-5360: a repeat of the words too
            sentence_->setPlainText(q(sentence));
            break;
        case PersonalOutcome::Go: break;
    }
    if (!storedForSend() || !ensureRun()) return false;
    carryKept(keptSha);
    auto p = se::prepareBrief(*song_, *run_, sentence);
    if (!p.ok()) {
        setStatus(tr("AI brief refused (%1): %2").arg(q(p.error().code), q(p.error().message)));
        return false;
    }
    pending_ = p.value();
    pendingBrief_.reset();
    pendingSentence_ = sentence;
    outbound_->setPlainText(q(p.value().text));
    copyNotice_->tell(runTransport_.get());
    cost_->setText(q(p.value().cost));
    setStatus(tr("Nothing is sent yet. Read the text above, then Send once.") + personalNote(p.value().personal));
    updateButtons();
    return true;
}

bool ProofEPanel::write() {
    if (sending_) return false;
    if (!editor_->hasBrief()) {
        setStatus(tr("Press Brief first: Write works from a brief."));
        return false;
    }
    const br::Brief b = editor_->brief();
    if (!backend()) {  // FR-015: announced, never silent; nothing is sent
        auto plan = br::offlineRequest(b);
        if (!plan.ok()) {
            setStatus(tr("Write refused (%1): %2").arg(q(plan.error().code), q(plan.error().message)));
            return false;
        }
        gen::ComposeReport report;
        if (padBassGuard_) plan.value().request.guardPadBass = padBassGuard_();  // MG-1544
        auto song = gen::composeSong(plan.value().request, &report);
        if (!song.ok()) {
            setStatus(tr("Offline Write failed (%1): %2").arg(q(song.error().code), q(song.error().message)));
            return false;
        }
        Composition c = std::move(song).take();
        c.metadata["proof_e.route"] = "offline";
        c.metadata["proof_e.brief_sha256"] = br::briefHash(b);
        auto head = song_->snapshot("main");
        offline_ = Offline{std::move(c), b, head.ok() ? head.value().token.str() : std::string()};
        run_.reset();
        (void)songGone();  // MG-4260 FR-031: Apply is for the offline song from now on
        clearPreview();
        QStringList lines;
        lines << tr("OFFLINE: written by the local engines (preset %1), not by an AI. Nothing was sent.").arg(q(plan.value().request.preset));
        lines << tr("Tempo %1 BPM, %2 sections, %3 tracks.").arg(num(b.tempo)).arg(offline_->song.sections.size()).arg(offline_->song.tracks.size());
        if (plan.value().notes.empty()) lines << tr("Brief mismatches: none known.");
        for (const auto& n : plan.value().notes) lines << tr("Brief mismatch: %1").arg(q(n));
        for (const auto& f : shell::fallbackNoticeLines(report)) lines << q(f);  // MG-1696 AC-1: never a silent fallback
        for (const auto& r : report.padBassRepairs) lines << q(gen::padBassRepairText(r));
        result_->setPlainText(lines.join('\n'));
        setStatus(tr("No AI connected, so Write used the local engines offline (announced; 0 calls). Apply keeps it, Discard drops it."));
        announce(this, AlertLevel::Polite, statusText());  // MG-4866: so it is
        updateButtons();
        return true;
    }
    br::Brief wb = b;
    std::string keptSha;
    // MG-4260 (reader AA 8): before a new run starts, so that Cancel here leaves the earlier song's Apply in place.
    switch (reviewPersonal(ai::personal::reviewBrief(wb), &keptSha)) {  // MG-3450; MG-5360: the request carries the whole brief
        case PersonalOutcome::Stop: return false;
        case PersonalOutcome::Sanitised:
            wb = ai::personal::cleanBrief(std::move(wb));
            editor_->setBrief(wb);
            break;
        case PersonalOutcome::Go: break;
    }
    if (!storedForSend() || !ensureRun()) return false;
    carryKept(keptSha);
    auto p = se::prepareWrite(*song_, *run_, wb);
    if (!p.ok()) {
        setStatus(tr("Write refused (%1): %2").arg(q(p.error().code), q(p.error().message)));
        return false;
    }
    pending_ = p.value();
    pendingBrief_ = wb;
    pendingSentence_ = wb.sentence;
    outbound_->setPlainText(q(p.value().text));
    copyNotice_->tell(runTransport_.get());
    cost_->setText(q(p.value().cost));
    setStatus(tr("Nothing is sent yet. Read the writer request above, then Send once.") + personalNote(p.value().personal));
    updateButtons();
    return true;
}

// MG-3450: the personal details of the sentence (Write: of every free text of the brief, MG-5360), shown to the person with a suggestion each, before any preview. The
// person's Keep covers exactly what was reviewed for the rest of the run; Sanitise replaces only the flagged words; Edit and
// Cancel prepare nothing. The status line holds counts and the choice, never the words.
void ProofEPanel::carryKept(const std::string& keptSha) {
    if (keptSha.empty() || !run_) return;
    if (std::find(run_->personalKept.begin(), run_->personalKept.end(), keptSha) == run_->personalKept.end()) run_->personalKept.push_back(keptSha);
}

ProofEPanel::PersonalOutcome ProofEPanel::reviewPersonal(const ai::personal::Review& review, std::string* keptSha) {
    namespace pd = ai::personal;
    if (!review.flagged()) return PersonalOutcome::Go;
    // MG-3450: a Keep covers the sentence for the rest of its run; a run that ensureRun() is about to replace covers nothing.
    se::Run* const current = runStaysOpen() ? run_.get() : nullptr;
    if (current && std::find(current->personalKept.begin(), current->personalKept.end(), review.sentenceSha256) != current->personalKept.end())
        return PersonalOutcome::Go;
    const QString question = q(pd::questionText(review));
    pd::Choice choice = pd::Choice::Cancel;
    if (personalChoice_) {
        choice = personalChoice_(question);
    } else {
        QMessageBox box(QMessageBox::Warning, tr("Personal details in the brief"), question, QMessageBox::NoButton, this);
        box.setAccessibleName(tr("Personal details in the brief"));
        QPushButton* keep = box.addButton(tr("Keep"), QMessageBox::AcceptRole);
        QPushButton* clean = box.addButton(tr("Sanitise"), QMessageBox::ApplyRole);
        QPushButton* edit = box.addButton(tr("Edit"), QMessageBox::ActionRole);
        QPushButton* cancel = box.addButton(tr("Cancel"), QMessageBox::RejectRole);
        box.setDefaultButton(cancel);
        box.setEscapeButton(cancel);
        box.exec();
        const QAbstractButton* clicked = box.clickedButton();
        choice = clicked == keep ? pd::Choice::Keep : clicked == clean ? pd::Choice::Sanitise : clicked == edit ? pd::Choice::Edit : pd::Choice::Cancel;
    }
    switch (choice) {
        case pd::Choice::Keep:
            if (current) current->personalKept.push_back(review.sentenceSha256);
            *keptSha = review.sentenceSha256;  // for the run that starts after the question (carryKept)
            return PersonalOutcome::Go;
        case pd::Choice::Sanitise: return PersonalOutcome::Sanitised;
        case pd::Choice::Edit: {
            const auto in = [&review](const char* field) {
                return std::any_of(review.findings.begin(), review.findings.end(), [&](const pd::Finding& f) { return f.field == field; });
            };
            if (!in("")) {  // MG-5360: the sentence holds none of them; only the section names have a field of their own here
                const bool sectionsOnly = std::all_of(review.findings.begin(), review.findings.end(), [](const pd::Finding& f) { return f.field == "sections"; });
                if (sectionsOnly) editor_->sectionsEdit()->setFocus();
                else sentence_->setFocus();
                setStatus((sectionsOnly ? tr("Nothing was sent. The details are in the section names, not in your sentence. Change them there, then press "
                                             "Write again (%1).")
                                        : tr("Nothing was sent. The details are in a text of the brief that can't be changed here, not in your sentence. Press "
                                             "Write again and choose Sanitise, or press Brief for a new brief from your sentence (%1)."))
                              .arg(q(pd::summaryLine(review, "edit"))));
                return PersonalOutcome::Stop;
            }
            sentence_->setFocus();
            setStatus(tr("Nothing was sent. Edit the sentence, then prepare it again (%1).").arg(q(pd::summaryLine(review, "edit"))));
            return PersonalOutcome::Stop;
        }
        case pd::Choice::Cancel: break;
    }
    setStatus(tr("Nothing was sent (%1).").arg(q(pd::summaryLine(review, "cancelled"))));
    return PersonalOutcome::Stop;
}

QString ProofEPanel::personalNote(const ai::personal::Review& review) const {
    if (!review.flagged()) return {};
    return tr(" The brief holds %1.").arg(q(ai::personal::summaryLine(review, "kept")));
}

// One send through the run's transport (M2). The call runs off the GUI thread; this waits for its one reply while the
// window stays live (Stop the send). Everything the wait needs is held here by value or shared ownership, never through
// the panel: if the panel is destroyed meanwhile, the transport is cancelled, the send ends cancelled (never resent) and
// the core records its outcome on the song, which outlives the panel.
se::Transport ProofEPanel::dispatcher(const std::string& sentence) {
    QPointer<ProofEPanel> self(this);
    auto t = runTransport_;
    const std::string projectId = song_->info().id.str(), title = song_->info().title;
    const bool stored = songStored_;  // ruling 450
    return [self, t, sentence, projectId, title, stored, closing = closing_, run = run_, marks = song_->privateMarksSource()](const std::string& request) -> cp::Dispatch {
        if (!t || !self) return {cp::DispatchStatus::Cancelled, {}};
        ai::verbs::VerbRequest req;
        req.verb = ai::verbs::Verb::Create;
        req.brief = true;  // MG-5284 (M4): recorded as verb `brief`, never applied as a Create
        req.sentence = sentence;
        req.text = request;
        req.content = ai::SongContent::askedIn(marks);  // MG-4338
        // MG-4740: the locks once more, after the backend's own questions and waits. The panel waits below with a live window.
        const auto refused = std::make_shared<Status>(okStatus());
        req.lastCheck = [self, closing, run, refused, stop = self->stopNow_] {
            const auto stopped = [&] { return Status::fail(ai::verbs::kStoppedBeforeSendCode, "stopped before the request left; nothing was sent"); };
            if (*stop) return stopped();  // MG-4805: a Stop that the route's reset would wipe
            *refused = inWindowThread<Status>(closing, [self, run] {
                return self ? self->lockBeforeSend(*run) : Status::fail("proof_e.closed", "the window was closed");
            }, Status::fail("proof_e.closed", "the window was closed"));
            return refused->ok() && *stop ? stopped() : *refused;
        };
        t->setProject(projectId, QString());
        t->setSongStored(stored);  // ruling 450
        t->setSongTitle(title);
        t->setAskingWindow(self->window());
        QFuture<VerbSendResult> future = QtConcurrent::run([t, req] { return t->send(req); });
        bool cancelled = false;
        while (!future.isFinished()) {
            if (!self && !cancelled) {  // the panel went away mid-send: stop the call, never resend
                t->cancel();
                cancelled = true;
            }
            QCoreApplication::processEvents();
            QThread::msleep(10);
        }
        const VerbSendResult r = future.result();
        if (!r.ok && !refused->ok()) {
            cp::Dispatch d{cp::DispatchStatus::NotSent, refused->error().message};
            d.code = refused->error().code;
            return d;
        }
        if (!r.ok && r.failureCode == ai::kSavedModelRetired) {  // MG-2576: held before it left. The run adds "Nothing was sent", but not for a repair
            QString why = q(r.failureText).remove(QStringLiteral(" Nothing was sent."));
            if (why.endsWith(QLatin1Char('.'))) why.chop(1);
            cp::Dispatch d{cp::DispatchStatus::NotSent, why.toStdString()};
            d.code = r.failureCode;
            return d;
        }
        const bool arrived = !r.reply.empty() || !r.replyFile.empty() || r.unusedReply;
        if (self && arrived) self->replies_.push_back({q(r.replyFile), r.replyFileComplete, r.reply, r.callRecordId, r.unusedReply && r.replyFile.empty()});  // MG-4046
        if (self && !r.repeatsNote.empty()) self->repeatsNotes_ << q(r.repeatsNote);  // MG-4369 FR-007: said, never hidden
        if (self) self->callNote_ = q(r.callNote);  // MG-4865: the call number of a stopped send
        // MG-4260 FR-032 (reader HH 1): a setting that stopped the send (Offline, Local only, a removed host) is named
        if (r.cancelled || cancelled || r.failureCode == ai::verbs::kStoppedBeforeSendCode) {
            const bool bySetting = r.failureCode == "route.api.stopped_by_settings" || r.failureCode == "route.cli.stopped_by_settings";
            if (self) self->personStopped_ = !bySetting;
            if (!bySetting && !r.requestLeft && !r.ok && !arrived) {  // MG-4805: nothing had left, so nothing is counted or left open
                cp::Dispatch d{cp::DispatchStatus::NotSent, "you stopped it before it left"};
                d.code = ai::verbs::kStoppedBeforeSendCode;
                return d;
            }
            cp::Dispatch d{cp::DispatchStatus::Cancelled, bySetting ? r.failureText : std::string()};
            d.requestLeft = !bySetting && (r.requestLeft || r.ok);  // MG-4784: a stop by a setting has its own words
            return d;
        }
        if (!r.ok) {
            cp::Dispatch d{cp::DispatchStatus::Failed, r.failureText};
            d.failureCode = r.failureCode;  // MG-4374: the draft's entry names why, for example consent.required
            if (r.failureCode == ai::kPinMismatchCode || r.failureCode == ai::kPinNotReportedCode) d.code = r.failureCode;  // MG-4969 FR-002
            return d;
        }
        if (r.modelServed && self) {  // MG-1329 FR-012: the paid answer is used; the person sees who wrote it
            self->modelNote_->setText(q(ai::otherModelText(*r.modelServed, r.modelAsked)));
            self->modelNote_->show();
        }
        cp::Dispatch d{cp::DispatchStatus::Ok, r.reply};
        d.stopReported = !r.stopReasonInferred;  // MG-4619 FR-008
        return d;
    };
}

// MG-5256: the owner's words for a stopped brief or Write are whole sentences and stand alone. Empty: any other reason.
static QString stoppedWords(const Error& why) {
    if (why.code == ai::verbs::kStoppedBeforeSendCode) return QObject::tr("Stopped before anything was sent. The song is unchanged.");
    return why.message == se::kSendCancelled ? q(why.message) : QString();
}

// MG-4844: the panel names the AI that is chosen now, and the request goes only to the one it names. While the program looks for a
// Claude Code that was just chosen, no AI can be used, and the one of before is not asked in its place.
bool ProofEPanel::sameAiAsPrepared() {
    const auto now = backend();
    if (now && (now == runTransport_ || now->label().toStdString() == run_->backend)) return true;
    const QString text = now ? tr("Nothing was sent: this request was prepared for %1, and now %2 is chosen. Prepare it again.").arg(q(run_->backend), now->label())
                             : tr("Nothing was sent: this request was prepared for %1, and no AI can be used now. Prepare it again when one is connected.")
                                   .arg(q(run_->backend));
    clearPreview();
    updateButtons();
    setStatus(text);
    return false;
}

bool ProofEPanel::confirmSend() {
    if (!pending_ || !run_ || sending_) return false;
    if (!sameAiAsPrepared()) return false;
    if (!copyNotice_->stillTrue(runTransport_.get())) {  // MG-4260
        setStatus(tr("Nothing was sent: whether the open song keeps a copy has changed since this preview. Read the lines above Send again, then press Send."));
        announce(this, AlertLevel::Assertive, statusText());  // MG-4866
        return false;
    }
    const auto refused = [this] {  // MG-4740; MG-4866 FR-003: the pressed Send says why it did nothing
        if (storedForSend() && !lockedNow()) return false;
        announce(this, AlertLevel::Assertive, statusText());
        return true;
    };
    if (refused()) return false;  // before the question about an earlier reply, which stays
    std::vector<AiAnswerBox*> lost = answerBoxes_;  // MG-4260: the paid replies that only this window holds
    if (briefBox_ && pending_->step == "brief") lost.push_back(briefBox_);
    for (AiAnswerBox* box : lost)
        if (box && !box->mayDrop(AiAnswerBox::Leave::Cancel)) {
            setStatus(tr("Nothing was sent. The earlier reply is kept above."));
            announce(this, AlertLevel::Assertive, statusText());  // MG-4866
            return false;
        }
    if (!sameAiAsPrepared()) return false;  // the question took time
    if (refused()) return false;
    // M2: the send holds its own references (run, song, transport); `this` is checked after every wait.
    QPointer<ProofEPanel> self(this);
    const std::shared_ptr<se::Run> run = run_;
    ws::WorkspaceService* song = song_;
    const se::PreparedSend send = *pending_;
    const std::optional<br::Brief> approved = pendingBrief_;
    const std::string sentence = pendingSentence_;
    const se::Transport dispatch = dispatcher(sentence);
    clearPreview();
    replies_.clear();
    repeatsNotes_.clear();
    callNote_.clear();
    dropBoxes();
    if (send.step == "brief") {
        if (briefBox_) briefBox_->letGo();
        delete briefBox_;
        briefBox_ = nullptr;
    }
    replyFolder_.clear();
    openReplyFolder_->hide();
    stopped_ = personStopped_ = false;
    stopNow_ = std::make_shared<std::atomic<bool>>(false);
    sending_ = true;
    modelNote_->clear();
    modelNote_->hide();
    updateButtons();
    setStatus(tr("Sending once to %1...").arg(q(run->backend)));
    bool ok = false;
    if (send.step == "brief") {
        auto b = se::sendBrief(*song, *run, send, run->backend, dispatch);
        if (!self) return false;
        if (b.ok()) {
            editor_->setBrief(b.value());
            if (!replies_.empty() && !replies_.back().text.empty()) briefBox_ = addBox(replies_.back(), QStringLiteral("proofEBriefAnswerBox"));
            setStatus(tr("AI brief received and checked against the profile. Edit any field, then Write."));
            ok = true;
        } else {
            // A30: the words of a cancelled send already say that it is never sent again
            const bool saidAlready = b.error().code == "proof_e.send_cancelled";
            const QString what = (replies_.empty() ? tr("The AI brief did not arrive (%1): %2.") : tr("The AI brief was not used (%1): %2.")) +
                                 (saidAlready ? QString() : QLatin1Char(' ') + tr("It is not resent."));
            const QString stopped = stoppedWords(b.error());
            noteUnusedReplies(stopped.isEmpty() ? what.arg(q(b.error().code), q(b.error().message)) : stopped);
        }
    } else if (approved) {
        auto flow = orch::CandidateFlow::open(*song, run->branch);
        if (!flow.ok()) {
            sending_ = false;
            setStatus(tr("Write refused (%1): %2").arg(q(flow.error().code), q(flow.error().message)));
            announce(this, AlertLevel::Assertive, statusText());  // MG-4866
            updateButtons();
            emit sendEnded();
            return false;
        }
        auto confirm = [self, run](const std::string& request) {
            if (!self || self->stopped_) return false;
            self->answersInSong(*run);  // MG-4803: before the question, which can stay open for long
            const QString text = q(request);
            const auto stored = [&self] { return !self.isNull() && self->storedForSend(); };  // MG-4740: a lock set meanwhile
            if (self->repairConfirm_) return self->repairConfirm_(text) && stored();
            // No parent: the panel may go away while the question is open; the answer then counts as declined.
            QMessageBox box(QMessageBox::Question, QObject::tr("Send a repair request?"),
                            QObject::tr("Chart check found errors. Send this repair request once to %1 (%2 bytes)? Nothing is sent if you decline.")
                                .arg(q(run->backend))
                                .arg(request.size()),
                            QMessageBox::Yes | QMessageBox::No);
            box.setDefaultButton(QMessageBox::No);  // MG-4864: Enter and Escape send nothing
            box.setEscapeButton(QMessageBox::No);
            box.setWindowModality(Qt::ApplicationModal);
            box.setInformativeText(self->copyNotice_->textFor(self->runTransport_.get()));  // MG-4260
            box.setDetailedText(text);
            const bool yes = box.exec() == QMessageBox::Yes;
            return yes && stored();
        };
        auto rec = se::sendWrite(*song, flow.value(), *run, send, *approved, run->backend, dispatch, dispatch, confirm);
        if (!self) return false;
        answersInSong(*run);
        if (rec.ok()) {
            showResult();
            ok = run->outcome == "kept";
        } else {
            const QString stopped = stoppedWords(rec.error());
            noteUnusedReplies(stopped.isEmpty() ? tr("Write did not complete (%1): %2. The song is unchanged; nothing is resent.").arg(q(rec.error().code), q(rec.error().message)) : stopped);
        }
    }
    // MG-4369 FR-007: Claude Code repeated a request of this send by itself (brief, Write or repair): the status says so
    if (!repeatsNotes_.isEmpty()) setStatus(statusText() + QLatin1Char(' ') + repeatsNotes_.join(QLatin1Char(' ')));
    sending_ = false;
    updateButtons();
    announce(this, ok || personStopped_ ? AlertLevel::Polite : AlertLevel::Assertive, statusText());  // MG-4866: once, at the end of the send
    emit sendEnded();
    return ok;
}

// ---- MG-4260: the replies of the run ----

void ProofEPanel::setReplyQuestionRunner(std::function<bool(const QString&)> runner) {
    replyQuestion_ = std::move(runner);
    for (AiAnswerBox* box : findChildren<AiAnswerBox*>()) box->setQuestionRunner(replyQuestion_);
}

AiAnswerBox* ProofEPanel::addBox(const SavedReply& reply, const QString& name) {
    auto* box = new AiAnswerBox(this);
    box->setObjectName(name);
    answers_->addWidget(box);
    box->setQuestionRunner(replyQuestion_);
    box->setSongInMemory(songInMemory_);
    connect(box, &AiAnswerBox::kept, this, [t = runTransport_](const std::string& call, const std::string& way) {
        if (t) t->answerKept(call, way);  // MG-4803
    });
    const bool whole = reply.complete && QFileInfo(reply.file).isFile();
    box->setAnswer({reply.text, reply.callId, runTransport_ && !runTransport_->isMock(), whole ? reply.file : QString()});
    box->setVisible(!whole);  // the status names the file; the box asks when it is gone
    connect(box, &AiAnswerBox::said, this, [this](const QString& t) { setStatus(t); });
    return box;
}

// What the song already holds of this Write: the brief in its record (MG-4260) and the first answer on the draft line (MG-4803).
void ProofEPanel::answersInSong(const se::Run& run) {
    if (briefBox_ && run.briefStored) briefBox_->setApplied(true);
    if (run.songOnDraft && !songInMemory_ && !replies_.empty() && runTransport_) runTransport_->answerKept(replies_.front().callId, ai::apiroute::kInSong);
}

// The song of the first reply is on the draft line, and so is the song that the last repair made of it.
void ProofEPanel::addBoxes() {
    const bool drafted = !songInMemory_ && run_ && run_->songOnDraft, kept = run_ && run_->outcome == "kept";
    for (std::size_t i = 0; i < replies_.size(); ++i) {
        if (replies_[i].text.empty()) {
            answerBoxes_.push_back(nullptr);
            continue;
        }
        auto* box = addBox(replies_[i], QStringLiteral("proofEAnswerBox%1").arg(i + 1));
        const bool holds = i == 0 || (kept && i + 1 == replies_.size());
        if (drafted && holds) box->setDraftLine(q(run_->branch));
        if (kept && holds) box->setApplied(true);  // the kept song is safe once the song itself is (setSongInMemory)
        else if (box->routeFile().isEmpty()) box->setUnused();
        answerBoxes_.push_back(box);
    }
}

// MG-4260 FR-031: the song of these answers can't be applied any more, so what they hold beside it is unsaved again. Returns
// where the last of them is, "" when there is none.
QString ProofEPanel::songGone() {
    QString where;
    for (AiAnswerBox* box : answerBoxes_)
        if (box && box->applied()) {
            box->setApplied(false);
            if (box->routeFile().isEmpty()) box->setUnused();
            where = box->whereText();
        }
    return where;
}

void ProofEPanel::dropBoxes() {
    for (AiAnswerBox* box : answerBoxes_) {
        if (box) box->letGo();
        delete box;
    }
    answerBoxes_.clear();
}

QString ProofEPanel::draftText() const {
    if (songInMemory_ || !run_ || !run_->songOnDraft) return {};
    return tr("The AI's song is stored on the draft line %1 of the open song. A portable archive of the song holds it too.").arg(q(run_->branch));
}

void ProofEPanel::resultStored(bool briefToo) {
    std::vector<AiAnswerBox*> open;
    for (AiAnswerBox* box : answerBoxes_) {
        if (box && box->applied()) {
            box->songStored();  // MG-4803
            delete box;
        }
        else if (box) open.push_back(box);
    }
    answerBoxes_ = std::move(open);
    if (!briefBox_ || !briefBox_->applied()) return;
    if (!briefToo) return briefBox_->setApplied(false);
    briefBox_->songStored();
    delete briefBox_;
    briefBox_ = nullptr;
}

// MG-4260 FR-009 (reader HH 2): after a refused Apply (songGone), one that works stores the song of these answers again
void ProofEPanel::resultAppliedAgain() {
    for (std::size_t i = 0; i < answerBoxes_.size(); ++i)
        if (answerBoxes_[i] && (i == 0 || i + 1 == answerBoxes_.size())) answerBoxes_[i]->setApplied(true);
}

void ProofEPanel::resultNotStored(const QString& reason) { notStored_ = reason; }

void ProofEPanel::settingsChanged(const QString& note) {
    if (sending_ && !stopped_ && runTransport_ && runTransport_->replaced()) setStatus(note);
}

void ProofEPanel::cancelSend() {
    if (!sending_ || !runTransport_) return;
    *stopNow_ = true;
    stopped_ = true;  // a reply that arrived all the same starts no repair
    runTransport_->cancel();
    setStatus(tr("Stopping the send; nothing will be written or resent."));
}

bool ProofEPanel::closeOpenSends() {
    if (sending_) return false;
    auto open = se::openSongSends(*song_);
    if (!open.ok() || open.value().empty()) return false;
    std::set<std::string> done;  // one close per run closes all its open attempts
    std::set<std::string> left;  // MG-4784: the runs of which a request had gone out
    for (const auto& s : open.value()) {
        if (s.requestLeft) left.insert(s.branch + "|" + s.run);
        if (!done.insert(s.branch + "|" + s.run).second) continue;
        auto c = se::closeSend(*song_, s, ws::Actor::user());
        if (!c.ok()) {
            setStatus(tr("Close refused (%1): %2").arg(q(c.error().code), q(c.error().message)));
            updateButtons();
            return false;
        }
    }
    setStatus(q(se::closedSendsText(static_cast<int>(done.size()), static_cast<int>(left.size()))));
    updateButtons();
    return true;
}

void ProofEPanel::showResult() {
    if (!run_) return;
    const auto& r = *run_;
    QStringList lines;
    lines << tr("Written by %1%2; run %3, %4 calls, outcome %5.")
                 .arg(q(r.backend), r.mock ? tr(" (mock, not a real model)") : QString(), q(r.id))
                 .arg(r.sends)
                 .arg(q(r.outcome));
    const Json& counts = r.check["counts"];
    if (counts.isObject())
        lines << tr("Chart check of the written chart: %1 errors, %2 warnings.").arg(counts["error"].asInt()).arg(counts["warning"].asInt());
    if (!r.chart.empty())  // MG-4253: the filled drum rows of the chart that Apply keeps
        for (const auto& row : chart::filledRowWarnings(chart::readChart(r.chart, r.dialect))) lines << tr("Warning: %1").arg(q(row));
    if (!r.repair.isNull()) {
        const auto unread = [&]() -> QString {
            for (const auto& x : r.repair["refusals"].asArray())
                if (x["code"].asString() == ws::kPartReadCode) return q(x["message"].asString());
            return {};
        }();
        lines << (unread.isEmpty() ? tr("Repair: %1.").arg(q(r.repair["outcome"].asString()))  // MG-5313 (owner wording, draft)
                                   : tr("Repair: refused, because %1. The repair request was not sent.").arg(unread));
    }
    const QString charged = r.repairMayBeCharged && callNote_.isEmpty() ? q(ai::verbs::cancelledAfterSend()) : QString();  // MG-4784
    if (!charged.isEmpty()) lines << charged;
    if (!r.lockInTheWay.empty()) lines << tr("The repair request was not sent: %1.").arg(q(r.lockInTheWay));  // MG-4740
    if (r.outcome == "kept") {
        int mismatches = 0;
        for (const auto& row : r.comparison.asArray()) {
            const std::string st = row["status"].asString();
            mismatches += st == "mismatch";
            lines << tr("%1: brief %2, song %3 - %4").arg(q(row["field"].asString()), q(row["brief"].asString()), q(row["song"].asString()), q(st));
        }
        lines << tr("Brief comparison: %1 mismatches. Apply commits this chart to the main line as you.").arg(mismatches);
        addBoxes();
        if (replies_.size() > 1) lines << tr("The AI answered %1 times; each answer is below or in its file.").arg(replies_.size());
        setStatus((tr("The song is ready. Apply keeps it on the main line; Discard leaves the main line unchanged.") + QLatin1Char(' ') + draftText()).trimmed());
    } else if (!draftText().isEmpty()) {
        lines << tr("The song cannot be applied (%1); Apply stays off while chart check has errors.").arg(q(r.code)) << draftText();
        noteUnusedReplies(tr("The song cannot be applied (%1). It is not resent; Write again for a new run.").arg(q(r.code)) + QLatin1Char(' ') + draftText() +
                              (r.lockInTheWay.empty() ? QString() : QLatin1Char(' ') + tr("The repair request was not sent: %1.").arg(q(r.lockInTheWay))) +
                              (charged.isEmpty() ? QString() : QLatin1Char(' ') + charged),
                          lines);
        return;
    } else {
        lines << tr("Nothing was kept (%1); Apply stays off while chart check has errors.").arg(q(r.code));
        noteUnusedReplies(tr("Nothing was kept (%1). It is not resent; Write again for a new run.").arg(q(r.code)) +
                              (charged.isEmpty() ? QString() : QLatin1Char(' ') + charged),
                          lines);
        return;
    }
    result_->setPlainText(lines.join('\n'));
}

// MG-4046: the reason, and where the last reply of the send is. The result text gets `lines` and, for a send that brought more
// than one reply, one line for each. A path is shown only while its file is there.
void ProofEPanel::noteUnusedReplies(const QString& reason, QStringList lines) {
    QString last;
    addBoxes();
    for (std::size_t i = 0; i < replies_.size(); ++i) {
        const QFileInfo file(replies_[i].file);
        const bool there = !replies_[i].file.isEmpty() && file.isFile();
        if (there) replyFolder_ = file.absolutePath();
        const QString path = QDir::toNativeSeparators(replies_[i].file);
        const QString unsaved = replies_[i].text.empty() || replies_[i].notSaved ? tr("The reply could not be saved.") : QString();
        last = !there                 ? (unsaved + QLatin1Char(' ') + (answerBoxes_[i] ? answerBoxes_[i]->whereText() : QString())).trimmed()
               : replies_[i].complete ? tr("The reply is saved in %1.").arg(path)
                                      : tr("The reply is saved in %1, with file paths, addresses and keys removed.").arg(path);
        if (replies_.size() > 1) lines << tr("Reply %1: %2").arg(i + 1).arg(last);
    }
    if (!lines.isEmpty()) result_->setPlainText(lines.join('\n'));
    openReplyFolder_->setVisible(!replyFolder_.isEmpty());
    QStringList said;
    QString why = reason;
    if (!callNote_.isEmpty())  // MG-4784: the call's note says it already
        for (const char* charge : {ai::verbs::kMayBeCharged, se::kSendMayBeCharged}) why.remove(QLatin1Char(' ') + q(charge));
    for (const QString& s : {callNote_, why, last})  // MG-4865: the call comes before any word about not sending again
        if (!s.isEmpty()) said << s;
    setStatus(said.join(QLatin1Char(' ')));
}

void ProofEPanel::openReplyFolder() {
    if (replyFolder_.isEmpty()) return;
    const bool opened = QDir(replyFolder_).exists() &&
                        (openFolder_ ? openFolder_(replyFolder_) : QDesktopServices::openUrl(QUrl::fromLocalFile(replyFolder_)));
    if (!opened) setStatus(tr("The folder %1 could not be opened.").arg(QDir::toNativeSeparators(replyFolder_)));
}

bool ProofEPanel::apply() {
    if (sending_) return false;
    if (!offline_ && !run_) return false;
    if (const QString why = beforeWrite_ ? beforeWrite_() : QString(); !why.isEmpty()) {
        setStatus(tr("%1 Nothing was changed; the song made stays for Apply.").arg(why));
        announce(this, AlertLevel::Assertive, statusText());  // MG-4866
        return false;
    }
    if (offline_) {
        const br::Brief now = editor_->brief();
        auto head = song_->snapshot("main");
        if (!head.ok() || head.value().token.str() != offline_->mainToken || br::briefHash(now) != br::briefHash(offline_->brief)) {
            setStatus(tr("Apply refused (candidate.stale): the main line or the brief changed after this song was made. Write again."));
            announce(this, AlertLevel::Assertive, statusText());  // MG-4866
            offline_.reset();
            updateButtons();
            return false;
        }
        auto env = ws::envelopeFromScore(offline_->song);
        if (!env.ok()) {
            setStatus(tr("Apply refused (%1): %2").arg(q(env.error().code), q(env.error().message)));
            announce(this, AlertLevel::Assertive, statusText());  // MG-4866
            return false;
        }
        ws::ChangeRequest req;
        req.branch = "main";
        req.baseToken = offline_->mainToken;
        req.proposed = std::move(env).take();
        req.kind = ws::ChangeKind::ManualEdit;
        req.reason = "Offline Write (proof E, local engines; brief " + br::briefHash(offline_->brief).substr(0, 16) + ")";
        req.scope = "song";
        auto c = song_->commit(req, ws::Actor::user());
        if (!c.ok()) {
            setStatus(tr("Apply refused (%1): %2").arg(q(c.error().code), q(c.error().message)));
            announce(this, AlertLevel::Assertive, statusText());  // MG-4866
            return false;
        }
        offline_.reset();
        notStored_.clear();
        emit applied(q(now.sentence), true);
        setStatus(notStored_.isEmpty() ? tr("Applied the offline song as version %1.").arg(q(c.value().revision.str()))
                                       : tr("The new song was not stored: %1").arg(notStored_));
        if (!notStored_.isEmpty()) announce(this, AlertLevel::Assertive, statusText());  // MG-4866
        updateButtons();
        emit songChanged();
        return true;
    }
    if (!run_) return false;
    auto a = se::applyKept(*song_, *run_, editor_->brief(), ws::Actor::user());
    if (!a.ok()) {
        const bool stale = a.error().code == "candidate.stale";
        if (stale) se::cancelRun(*run_);
        // MG-4260 FR-031 (reader AA 8): every refused Apply (stale, a lock, the disk) makes the rest of the answer unsaved
        // again, so closing asks; the song itself stays on the draft line.
        const QString where = songGone();
        setStatus((tr("Apply refused (%1): %2. The main line is unchanged.").arg(q(a.error().code), q(a.error().message)) + QLatin1Char(' ') + where).trimmed());
        announce(this, AlertLevel::Assertive, statusText());  // MG-4866
        updateButtons();
        return false;
    }
    run_->outcome = "applied";
    resultAppliedAgain();
    notStored_.clear();
    emit applied(q(run_->brief->sentence), false);
    if (notStored_.isEmpty()) {
        resultStored(true);
        setStatus(tr("Applied as version %1 on the main line, with the brief and the run recorded.").arg(q(a.value().revision.str())));
    } else {  // MG-4260: as after Create, the replies are unsaved again
        setStatus(tr("The new song was not stored: %1").arg(notStored_) + QLatin1Char(' ') + songGone());
        announce(this, AlertLevel::Assertive, statusText());  // MG-4866
    }
    updateButtons();
    emit songChanged();
    return true;
}

void ProofEPanel::cancelResult() {
    if (sending_) return;
    const bool offline = offline_.has_value();
    if (offline) {
        offline_.reset();
    } else if (run_) {
        for (AiAnswerBox* box : answerBoxes_)  // MG-4260
            if (box && !box->mayDrop(AiAnswerBox::Leave::Cancel)) {
                setStatus(tr("Nothing was discarded: the answer is still here."));
                return;
            }
        dropBoxes();
        se::cancelRun(*run_);
    }
    result_->clear();
    const QString draft = offline ? QString() : draftText();
    setStatus(offline           ? tr("Discarded. The main line is unchanged.")
              : draft.isEmpty() ? tr("Discarded. The main line is unchanged; the draft branch keeps the send records.")
                                : tr("Discarded. The main line is unchanged.") + QLatin1Char(' ') + draft);
    updateButtons();
}

}  // namespace mg::gui
