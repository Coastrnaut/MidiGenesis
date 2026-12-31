#include "mgl_editor.h"

#include "midigenesis/workspace/mgl_compile_guard.h"

#include <QAbstractItemView>
#include <QCompleter>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSpinBox>
#include <QSplitter>
#include <QStringListModel>
#include <QTextBlock>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <climits>
#include <sstream>
#include <tuple>

#include "midigenesis/core/key_text.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/counterexamples.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/renamed_parts.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/orchestration/fix_preview.h"
#include "midigenesis/orchestration/lock_check.h"
#ifdef Q_OS_MACOS
#include "mac_enter_activates.h"  // MAC-RUN-011
#endif

namespace mg::gui {

namespace {

// MG-1544: what the pad and bass guard repaired, one sentence each; empty without the guard.
QString repairedLines(const std::vector<gen::PadBassRepair>& repairs) {
    QString text;
    for (const auto& r : repairs) text += QStringLiteral(" ") + QString::fromStdString(gen::padBassRepairText(r)) + QStringLiteral(".");
    return text;
}

// MG-4278: which engine played where the asked one could not; empty without a swap.
QString swapNotice(const std::vector<gen::EngineSwap>& swaps) {
    return swaps.empty() ? QString() : QLatin1Char(' ') + QString::fromStdString(gen::engineSwapNotice(swaps));
}

// MG-4818: a sentence when the plan has no TUNING and the song kept its own, else "".
QString tuningNotice(const std::string& kept) { return kept.empty() ? QString() : QLatin1Char(' ') + QString::fromStdString(kept) + QLatin1Char('.'); }

// MG-3546 amendment 001: a sentence when instruments share a channel of the MIDI file, else "".
QString sharedChannels(const Composition& song) {
    const std::string text = exporter::channelConflictText(song);
    return text.empty() ? QString() : QLatin1Char(' ') + QString::fromStdString(text);
}


// UTF-8 bytes of `s` and, for every byte offset 0..size, the UTF-16 index of the code point containing it.
std::vector<int> utf16Index(const QString& s, std::string& utf8) {
    utf8 = s.toUtf8().toStdString();
    std::vector<int> map(utf8.size() + 1, static_cast<int>(s.size()));
    std::size_t b = 0;
    for (int i = 0; i < s.size() && b < utf8.size();) {
        const bool pair = s[i].isHighSurrogate() && i + 1 < s.size() && s[i + 1].isLowSurrogate();
        const char32_t cp = pair ? QChar::surrogateToUcs4(s[i], s[i + 1]) : static_cast<char32_t>(s[i].unicode());
        const std::size_t nb = cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
        for (std::size_t k = 0; k < nb && b + k < utf8.size(); ++k) map[b + k] = i;
        b += nb;
        i += pair ? 2 : 1;
    }
    map[utf8.size()] = static_cast<int>(s.size());
    return map;
}

std::size_t byteOffsetOf(const std::vector<int>& map, int u16) {
    for (std::size_t b = 0; b < map.size(); ++b)
        if (map[b] >= u16) return b;
    return map.empty() ? 0 : map.size() - 1;
}

QString describe(const mgl::PreviewReport& p) {
    const auto& e = p.estimate;
    std::ostringstream o;
    o << "bars: " << e.bars << "\n"
      << "seconds: " << e.seconds << "\n"
      << "tracks: " << e.tracks << ", sections: " << e.sections << "\n"
      << "cells: " << e.activeCells << " active (" << e.engineCells << " engine, " << e.themeCells << " theme, " << e.mutedCells << " muted)\n"
      << "chords: " << e.chords << ", patch operations: " << e.patchOps << "\n"
      << "note upper bound: " << e.noteUpperBound << (e.withinLimits ? " (within limits)" : " (exceeds the note limit)") << "\n";
    o << "planned changes: " << p.changes.size() << "\n";
    for (const auto& c : p.changes) {
        o << "  " << c.kind;
        if (!c.detail.empty()) o << " " << c.detail;
        if (!c.track.empty()) o << " track=" << c.track;
        if (!c.section.empty()) o << " section=" << c.section;
        if (!c.engine.empty()) o << " engine=" << c.engine;
        if (c.count) o << " count=" << c.count;
        o << "\n";
    }
    if (!p.ok) o << "refused: the compile would fail (see diagnostics)\n";
    return QString::fromStdString(o.str());
}

}  // namespace

// ---------------- highlighter ----------------

MglHighlighter::MglHighlighter(QTextDocument* doc) : QSyntaxHighlighter(doc) {}

QTextCharFormat MglHighlighter::formatFor(mgl::HighlightKind k) {
    QTextCharFormat f;
    switch (k) {
        case mgl::HighlightKind::Keyword: f.setForeground(QColor("#1f4e9e")); f.setFontWeight(QFont::Bold); break;
        case mgl::HighlightKind::Identifier: f.setForeground(QColor("#202020")); break;
        case mgl::HighlightKind::Number: f.setForeground(QColor("#a0522d")); break;
        case mgl::HighlightKind::String: f.setForeground(QColor("#2e7d32")); break;
        case mgl::HighlightKind::Symbol: f.setForeground(QColor("#8e24aa")); break;
        case mgl::HighlightKind::Punctuation: f.setForeground(QColor("#606060")); break;
        case mgl::HighlightKind::Comment: f.setForeground(QColor("#808080")); f.setFontItalic(true); break;
    }
    return f;
}

void MglHighlighter::highlightBlock(const QString& text) {
    std::string utf8;
    const auto map = utf16Index(text, utf8);
    const auto h = mgl::highlightLine(utf8, previousBlockState() == 1);
    for (const auto& s : h.spans) {
        const int a = map[s.start];
        const int b = map[std::min(s.start + s.length, utf8.size())];
        if (b > a) setFormat(a, b - a, formatFor(s.kind));
    }
    setCurrentBlockState(h.endsInBlockComment ? 1 : 0);
}

// ---------------- panel ----------------

MglEditorPanel::MglEditorPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("mglEditor");
    setAccessibleName(tr("MGL plan editor"));
    auto* lay = new QVBoxLayout(this);
    auto* bar = new QHBoxLayout;
    auto button = [this, bar](const QString& text, const QString& name, const QString& acc) {
        auto* b = new QPushButton(text, this);
        b->setObjectName(name);
        b->setAccessibleName(acc);
        bar->addWidget(b);
        return b;
    };
    checkBtn_ = button(tr("Check"), "mglCheck", tr("Check plan"));
    formatBtn_ = button(tr("Format"), "mglFormat", tr("Format plan"));
    previewBtn_ = button(tr("Dry run"), "mglPreviewButton", tr("Dry run plan"));  // MG-464: the MG-160 generator-free preview
    previewBtn_->setAccessibleDescription(tr("Shows what compiling this plan would change in the current song, without changing it"));
    applyBtn_ = button(tr("Apply"), "mglApply", tr("Apply plan"));
    applyBtn_->setAccessibleDescription(
        tr("Compiles the plan into a new version after a current dry run. If the song has notes edited by hand since the last "
           "compile, music without an accepted plan, or words fitted to the melody, press Apply a second time to confirm; Undo returns to the previous version"));
    completeBtn_ = button(tr("Complete"), "mglComplete", tr("Complete word"));
    saveDraftBtn_ = button(tr("Save draft"), "mglSaveDraft", tr("Save plan draft"));  // MG-328: workspace draft, not the plan
    fixBtn_ = button(tr("Apply fix"), "mglApplyFix", tr("Apply fix"));  // MG-1397: the MG-750 fix of the selected problem
    fixBtn_->setAccessibleDescription(
        tr("Replaces only the marked text of the selected problem with its offered fix and checks the plan again; Undo restores the text"));
    previewFixBtn_ = button(tr("Preview fix"), "mglPreviewFix", tr("Preview fix"));  // MG-2708
    previewFixBtn_->setAccessibleDescription(
        tr("Shows what the fix of the selected problem would change: the lines, the metre, locked music and the notes. Nothing is changed"));
    auto* seedLabel = new QLabel(tr("Seed"), this);
    bar->addWidget(seedLabel);
    seed_ = new QSpinBox(this);
    seed_->setObjectName("mglSeed");
    seed_->setAccessibleDescription(tr("The same seed compiles the plan to the same notes."));  // MG-608
    seed_->setAccessibleName(tr("Compile seed"));
    seed_->setRange(0, INT_MAX);
    seed_->setValue(1);
    seedLabel->setBuddy(seed_);
    bar->addWidget(seed_);
    bar->addStretch();
    lay->addLayout(bar);

    auto* split = new QSplitter(Qt::Vertical, this);
    text_ = new QPlainTextEdit(split);
    text_->setObjectName("mglText");
    text_->setAccessibleName(tr("MGL plan text"));
    text_->setAccessibleDescription(tr("Plan in Music Genesis Language. Ctrl+Space completes the word at the caret."));
    text_->setLineWrapMode(QPlainTextEdit::NoWrap);
    QFont mono("Consolas");
    mono.setStyleHint(QFont::Monospace);
    text_->setFont(mono);
    list_ = new QListWidget(split);
    list_->setObjectName("mglDiagnostics");
    list_->setAccessibleDescription(tr("Problems found in the plan; choose one to move the caret to it."));  // MG-608
    list_->setAccessibleName(tr("MGL diagnostics"));
    preview_ = new QPlainTextEdit(split);
    preview_->setObjectName("mglPreview");
    preview_->setAccessibleDescription(tr("Read-only view of the plan as the studio understands it."));  // MG-608
    preview_->setAccessibleName(tr("MGL plan preview"));
    preview_->setReadOnly(true);
    split->addWidget(text_);
    split->addWidget(list_);
    split->addWidget(preview_);
    split->setStretchFactor(0, 4);
    lay->addWidget(split, 1);
    status_ = new QLabel(tr("No plan checked yet."), this);
    status_->setObjectName("mglStatus");
    status_->setAccessibleName(tr("MGL status"));
    status_->setTextFormat(Qt::PlainText);  // MG-4123: it can quote the person's own words
    lay->addWidget(status_);
    planState_ = new QLabel(this);  // MG-328: accepted plan / detached / draft, as text (not colour)
    planState_->setObjectName("mglPlanState");
    planState_->setAccessibleName(tr("Plan state"));
    lay->addWidget(planState_);
    asideText_ = new QLabel(this);  // MG-4469
    asideText_->setObjectName("mglAside");
    asideText_->setWordWrap(true);
    asideText_->setTextFormat(Qt::PlainText);
    lay->addWidget(asideText_);
    asideUse_ = new QPushButton(tr("Use that text here"), this);
    asideUse_->setObjectName("mglAsideUse");
    asideUse_->setAccessibleName(tr("Use that text here"));
    asideUse_->setAccessibleDescription(tr("Makes it the plan text of this branch; the text shown now is offered in its place"));
    lay->addWidget(asideUse_);
    showAside();

    highlighter_ = new MglHighlighter(text_->document());
    completionModel_ = new QStringListModel(this);
    completer_ = new QCompleter(completionModel_, this);
    completer_->setWidget(text_);
    completer_->setCompletionMode(QCompleter::UnfilteredPopupCompletion);
    completer_->setCaseSensitivity(Qt::CaseInsensitive);
    completer_->popup()->setAccessibleName(tr("Completion candidates"));
    connect(completer_, qOverload<const QString&>(&QCompleter::activated), this, &MglEditorPanel::insertCompletion);
    text_->installEventFilter(this);

    debounce_ = new QTimer(this);
    debounce_->setSingleShot(true);
    debounce_->setInterval(debounceMs());
    connect(debounce_, &QTimer::timeout, this, [this] { check(); });
    connect(text_, &QPlainTextEdit::textChanged, debounce_, qOverload<>(&QTimer::start));
    connect(checkBtn_, &QPushButton::clicked, this, [this] { check(); });
    connect(formatBtn_, &QPushButton::clicked, this, [this] { formatPlan(); });
    connect(previewBtn_, &QPushButton::clicked, this, [this] { previewPlan(); });
    connect(applyBtn_, &QPushButton::clicked, this, [this] { applyPlan(); });
    connect(completeBtn_, &QPushButton::clicked, this, [this] { completeAtCursor(); });
    connect(saveDraftBtn_, &QPushButton::clicked, this, [this] { saveDraft(); });
    connect(asideUse_, &QPushButton::clicked, this, &MglEditorPanel::useAside);
    connect(doc_, &StudioDocument::changed, this, &MglEditorPanel::refreshPlanState);
    connect(text_, &QPlainTextEdit::textChanged, this, &MglEditorPanel::refreshPlanState);
    connect(text_, &QPlainTextEdit::textChanged, this, [this] { armedKey_.clear(); });  // MG-464: an edit needs a new confirmation
    // MG-343: the editor text is a draft kept by the periodic checkpoint (nothing is written per keystroke).
    connect(text_, &QPlainTextEdit::textChanged, this, &MglEditorPanel::offerDraft);
#ifdef Q_OS_MACOS
    enterActivates(list_);  // MAC-RUN-011
#endif
    connect(list_, &QListWidget::itemActivated, this, [this](QListWidgetItem* it) { activateDiagnostic(list_->row(it)); });
    connect(list_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* it) { activateDiagnostic(list_->row(it)); });
    connect(list_, &QListWidget::currentRowChanged, this, [this](int) { refreshFixButton(); });  // MG-1397
    connect(text_, &QPlainTextEdit::textChanged, this, &MglEditorPanel::refreshFixButton);
    connect(fixBtn_, &QPushButton::clicked, this, [this] { applyFix(list_->currentRow()); });
    connect(previewFixBtn_, &QPushButton::clicked, this, [this] { previewFix(list_->currentRow()); });
    applyBtn_->setEnabled(false);
    fixBtn_->setEnabled(false);
    previewFixBtn_->setEnabled(false);
    refreshPlanState();
}

// ---------------- MG-328 plan state and drafts ----------------

QString MglEditorPanel::planStateText() const { return planState_->text(); }

void MglEditorPanel::refreshPlanState() {
    const auto s = doc_->planStatus();
    QString text;
    if (s.state == "attached") text = tr("Accepted plan (compiled into this version).");
    else if (s.state == "detached") text = tr("Detached: %1. The plan is kept for reference; compile to attach it again.").arg(s.detachReason);
    else if (s.state == "legacy") text = tr("Plan stored with the piece (no song workspace).");
    else text = tr("No accepted plan.");
    const QString draft = planText().trimmed();
    if (!draft.isEmpty() && (s.state != "attached" || draft != s.planText.trimmed()))
        text += doc_->attached() && draft == appliedText_ ? tr(" Editor text: already compiled into a version of this song.") : tr(" Editor text: draft (not compiled).");
    if (!refusal_.isEmpty()) text += tr(" Not stored with the song: %1. This text is only in this window.").arg(refusal_);
    planState_->setText(text);
    saveDraftBtn_->setEnabled(doc_->attached() && !doc_->workspaceReadOnly());
}

void MglEditorPanel::offerDraft() {
    if (filling_) return;
    if (!doc_->attached() || doc_->workspaceReadOnly()) {
        unstored_ = !showing_;
        return;
    }
    const auto taken = doc_->setDraftDirty(QStringLiteral("mgl.source"), planText());
    unstored_ = !taken.ok();
    QString refusal = taken.ok() ? QString() : QString::fromStdString(taken.error().message);
    if (refusal.endsWith(QLatin1Char('.'))) refusal.chop(1);  // the sentence around it has its own
    if (refusal == refusal_) return;
    refusal_ = refusal;  // said at once, and as long as it is true
    refreshPlanState();
}

std::optional<QString> MglEditorPanel::textOnlyHere() const {
    const QString text = planText();
    if (!unstored_ || text.trimmed().isEmpty() || text.trimmed() == doc_->planStatus().planText.trimmed()) return std::nullopt;
    return text;
}

bool MglEditorPanel::saveDraft() {
    auto st = doc_->saveDraft(QStringLiteral("mgl.source"), planText());
    if (!st.ok()) {
        refuse(st.error().code, "draft not saved: " + st.error().message);
        return false;
    }
    setStatus(tr("Draft saved in the song workspace (not compiled; the accepted plan is unchanged)."));
    unstored_ = false;
    return true;
}

void MglEditorPanel::setPlanText(const QString& text) {
    const QScopedValueRollback showing(showing_, true);
    text_->setPlainText(text);
}
void MglEditorPanel::setAppliedText(const QString& text) {
    appliedText_ = text.trimmed();
    refreshPlanState();
}

// ---------------- MG-4469 the text of the branch in the window ----------------

void MglEditorPanel::showStored(const QString& text, bool keepShown) {
    // A text that waits already has no other place, so nothing takes its place here.
    if (const QString shown = planText(); keepShown && aside_.isEmpty() && !shown.trimmed().isEmpty()) aside_ = shown;
    refusal_.clear();  // MG-5018: the song has this text
    unstored_ = false;
    filling_ = true;
    text_->setPlainText(text);  // this also empties the editor's own undo steps
    filling_ = false;
    previewRevision_.clear();
    previewToken_.clear();
    armedKey_.clear();
    lastOk_ = false;
    completer_->popup()->hide();
    completionModel_->setStringList({});
    preview_->clear();
    showDiagnostics({});
    applyBtn_->setEnabled(false);
    setStatus(tr("No plan checked yet."));
    if (text.isEmpty()) debounce_->stop();  // else the check after the short pause runs, as after typing
    refreshPlanState();
    showAside();
}

void MglEditorPanel::showAside() {
    if (aside_ == planText()) aside_.clear();
    asideText_->setVisible(!aside_.isEmpty());
    asideUse_->setVisible(!aside_.isEmpty());
    if (aside_.isEmpty()) return asideText_->clear();
    const QString line = aside_.left(1000).simplified();
    asideText_->setText(tr("Not in this song: \"%1\". This plan text was typed before the song was opened, or another text took its place. "
                           "It is kept until this window is closed.")
                            .arg(line.left(60) + (line.size() > 60 ? QStringLiteral("...") : QString())));
}

void MglEditorPanel::useAside() {
    const QString chosen = aside_, replaced = planText();
    aside_ = replaced.trimmed().isEmpty() ? QString() : replaced;
    text_->setPlainText(chosen);  // the way of typing: the song takes it, or it counts as typed (MG-4942)
    showAside();
}

void MglEditorPanel::forgetTextUndo() { text_->document()->clearUndoRedoStacks(); }
QString MglEditorPanel::planText() const { return text_->toPlainText(); }
void MglEditorPanel::setSeed(int seed) { seed_->setValue(seed); }
std::uint64_t MglEditorPanel::seed() const { return static_cast<std::uint64_t>(seed_->value()); }
QString MglEditorPanel::statusText() const { return status_->text(); }
void MglEditorPanel::setStatus(const QString& s) { status_->setText(s); }

const Composition* MglEditorPanel::lockBase() const { return mgl::compositionHasLocks(doc_->comp()) ? &doc_->comp() : nullptr; }

std::optional<std::string> MglEditorPanel::currentRevision() const {
    auto l = mgl::loadPlanSource(planText().toStdString());
    if (!l.document) return std::nullopt;
    return mgl::revisionOf(mgl::Project{*l.document, doc_->comp()});
}

bool MglEditorPanel::hasCurrentPreview() const {
    if (previewRevision_.empty()) return false;
    auto r = currentRevision();
    return r && *r == previewRevision_;
}

void MglEditorPanel::showDiagnostics(const std::vector<mgl::Diagnostic>& ds) {
    diags_ = ds;
    checkedText_ = planText();  // MG-1397
    list_->clear();
    QList<QTextEdit::ExtraSelection> marks;
    for (const auto& d : diags_) {
        auto* item = new QListWidgetItem(QString::fromStdString(mgl::formatDiagnostic(d)), list_);
        item->setToolTip(QString::fromStdString(d.hint));
        if (d.severity == mgl::Severity::Note || !d.location.known()) continue;
        QTextBlock block = text_->document()->findBlockByNumber(d.location.line - 1);
        if (!block.isValid()) continue;
        QTextCursor c(block);
        const QString t = block.text();
        int idx = 0;
        for (int col = 1; col < d.location.column && idx < t.size(); ++col) idx += t[idx].isHighSurrogate() ? 2 : 1;
        c.setPosition(block.position() + std::min(idx, static_cast<int>(t.size())));
        c.movePosition(QTextCursor::EndOfWord, QTextCursor::KeepAnchor);
        if (!c.hasSelection()) c.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
        QTextEdit::ExtraSelection sel;
        sel.cursor = c;
        sel.format.setUnderlineStyle(QTextCharFormat::SpellCheckUnderline);
        sel.format.setUnderlineColor(d.severity == mgl::Severity::Error ? QColor(Qt::red) : QColor("#c07000"));
        marks.push_back(sel);
    }
    text_->setExtraSelections(marks);
    refreshFixButton();
}

// ---------------- MG-1397 apply a fix ----------------

const mgl::Fix* MglEditorPanel::textFixOf(int row) const {
    if (row < 0 || row >= static_cast<int>(diags_.size())) return nullptr;
    const auto& fixes = diags_[static_cast<std::size_t>(row)].fixes;
    if (fixes.empty() || fixes.front().edits.empty()) return nullptr;
    for (const auto& e : fixes.front().edits)
        if (!e.pointer.empty()) return nullptr;  // a JSON-pointer fix is not offered in the text editor
    return &fixes.front();
}

void MglEditorPanel::refreshFixButton() {
    const mgl::Fix* f = textFixOf(list_->currentRow());
    fixBtn_->setEnabled(f && planText() == checkedText_);
    fixBtn_->setToolTip(f ? QString::fromStdString(f->rationale) : QString());
    previewFixBtn_->setEnabled(fixBtn_->isEnabled());
}

std::pair<int, int> MglEditorPanel::barsAtCaret() const {
    const std::string plan = planText().toStdString();
    const auto loaded = mgl::loadPlanSource(plan);
    if (!loaded.document) return {0, 0};
    const int line = text_->textCursor().blockNumber() + 1;
    for (const auto& statement : mgl::planStatements(plan)) {
        if (line < statement.firstLine || line > statement.lastLine) continue;
        int first = loaded.document->pickup ? 2 : 1;  // the pickup bar is bar 1
        for (const auto& section : loaded.document->sections) {
            if (section.loc.line == statement.firstLine) return {first, first + section.bars - 1};
            first += section.bars;
        }
    }
    return {0, 0};
}

bool MglEditorPanel::previewFix(int row) {
    const mgl::Fix* f = textFixOf(row);
    if (!f) {
        setStatus(tr("No fix to preview: choose a problem that offers one."));
        return false;
    }
    if (planText() != checkedText_) {
        setStatus(tr("Refused: the plan changed since it was checked; check the plan again (mgl.editor.stale_fix)."));
        return false;
    }
    orch::FixPreviewOptions options;
    if (!doc_->comp().tracks.empty()) options.base = &doc_->comp();
    options.seed = seed();
    std::tie(options.firstBar, options.lastBar) = barsAtCaret();
    auto made = orch::previewFixOf(planText().toStdString(), diags_[static_cast<std::size_t>(row)], *f, options);
    if (!made.ok()) {
        setStatus(tr("Refused: %1 (%2).").arg(QString::fromStdString(made.error().message), QString::fromStdString(made.error().code)));
        return false;
    }
    made.value().number = static_cast<std::size_t>(row) + 1;
    preview_->setPlainText(QString::fromStdString(orch::fixPreviewText(made.value())));
    setStatus(made.value().safe() ? tr("Preview of the fix: safe to apply. Nothing was changed.")
                                  : tr("Preview of the fix: not safe (%1). Nothing was changed.").arg(QString::fromStdString(made.value().reasons.front().code)));
    return true;
}

bool MglEditorPanel::applyFix(int row) {
    const mgl::Fix* f = textFixOf(row);
    if (!f) {
        setStatus(tr("No fix to apply: choose a problem that offers one."));
        return false;
    }
    const QString before = planText();
    if (before != checkedText_) {
        setStatus(tr("Refused: the plan changed since it was checked; check the plan again (mgl.editor.stale_fix)."));
        return false;
    }
    std::string utf8;
    const auto map = utf16Index(before, utf8);
    const mgl::Fix fix = *f;  // copied: check() below replaces diags_
    auto fixed = mgl::applyFix(utf8, fix);  // the core's own checks: ranges inside the text, no overlap, text edits only
    if (!fixed.ok()) {
        setStatus(tr("Refused: %1 (%2).").arg(QString::fromStdString(fixed.error().message), QString::fromStdString(fixed.error().code)));
        return false;
    }
    std::vector<mgl::FixEdit> edits = fix.edits;
    std::sort(edits.begin(), edits.end(), [](const auto& a, const auto& b) { return a.start > b.start; });
    QTextCursor c(text_->document());
    c.beginEditBlock();  // one undo step for every edit of the fix
    for (const auto& e : edits) {
        c.setPosition(map[e.start]);
        c.setPosition(map[e.end], QTextCursor::KeepAnchor);
        c.insertText(QString::fromStdString(e.replacement));
    }
    c.endEditBlock();
    if (planText().toStdString() != fixed.value()) {  // the editor and the core must agree byte for byte
        text_->undo();
        setStatus(tr("Refused: the fix did not land on the expected text; nothing changed."));
        return false;
    }
    check();  // at once, not after the typing delay
    setStatus(tr("Applied fix: %1. %2 Edit > Undo restores the text.").arg(QString::fromStdString(fix.rationale), statusText()));
    return true;
}

void MglEditorPanel::refuse(const std::string& code, const std::string& message, const std::string& hint) {
    mgl::Diagnostic d;
    d.code = code;
    d.message = message;
    d.hint = hint;
    auto ds = diags_;
    ds.push_back(d);
    showDiagnostics(ds);
    setStatus(tr("Refused: %1").arg(QString::fromStdString(message)));
}

bool MglEditorPanel::check() {
    debounce_->stop();
    const auto c = mgl::checkPlan(planText().toStdString(), lockBase());
    showDiagnostics(c.diagnostics);
    lastOk_ = c.ok();
    std::size_t errors = 0, warnings = 0, notes = 0;
    for (const auto& d : c.diagnostics) {
        errors += d.severity == mgl::Severity::Error;
        warnings += d.severity == mgl::Severity::Warning;
        notes += d.severity == mgl::Severity::Note;
    }
    applyBtn_->setEnabled(lastOk_);
    if (lastOk_) setStatus(tr("Plan is valid (%1 warning(s), %2 note(s)).").arg(warnings).arg(notes));
    else {
        setStatus(tr("%1 error(s), %2 warning(s).").arg(errors).arg(warnings));
    }
    emit checked(lastOk_);
    return lastOk_;
}

bool MglEditorPanel::formatPlan() {
    const std::string src = planText().toStdString();
    if (!check()) {
        refuse("mgl.editor.invalid_plan", "format refused: the plan has errors", "fix the listed errors first");
        return false;
    }
    auto f = mgl::formatSource(src, mgl::OutputForm::Text);
    if (!f.ok()) {
        showDiagnostics(f.diagnostics);
        refuse("mgl.editor.invalid_plan", "format refused: the plan cannot be printed canonically");
        return false;
    }
    QTextCursor c(text_->document());
    c.select(QTextCursor::Document);
    c.insertText(QString::fromStdString(*f.text));  // one step in the editor's own undo stack
    check();
    auto ds = diags_;
    ds.insert(ds.end(), f.diagnostics.begin(), f.diagnostics.end());  // e.g. mgl.fmt.comments_dropped
    showDiagnostics(ds);
    setStatus(tr("Formatted to the canonical layout."));
    return true;
}

mgl::CompileResult MglEditorPanel::compileChecked(const mgl::Document& plan) const {
    mgl::CompileOptions o;
    o.seed = seed();
    o.base = lockBase();  // locks present: the compiler keeps them exactly or refuses
    const gen::PadBassGuard guard = gen::padBassGuardFor(&doc_->comp(), doc_->stepGuard(), {});  // MG-1544
    o.guardPadBass = guard.on;
    o.oneNoteRiff = guard.oneNoteRiff;
    auto made = mgl::compile(plan, o);
    if (made.ok()) keepSongRights(*made.composition, doc_->comp());  // MG-4351: a song without a folder is replaced by this one
    if (!o.base || !made.ok()) return made;
    const auto kept = orch::checkLocksBeforeSaving(*o.base, *made.composition, orch::ControllerSource::PlanOnly);
    if (!kept.ok()) {
        mgl::Diagnostic d;
        d.code = kept.error().code;
        d.message = kept.error().message;
        made.diagnostics.push_back(std::move(d));
        made.composition.reset();
    }
    return made;
}

// MG-5374: a plan that renames or replaces a part of the song says so in the first line of its preview.
static QString previewText(const mgl::PlanCheck& c, const Composition& song) {
    const QString notice = QString::fromStdString(mgl::renamedPartsNotice(mgl::renamedParts(song, *c.document)));
    return (notice.isEmpty() ? notice : notice + QLatin1Char('\n')) + describe(*c.preview);
}

bool MglEditorPanel::previewPlan() {
    debounce_->stop();
    const auto c = mgl::checkPlan(planText().toStdString(), lockBase());
    showDiagnostics(c.diagnostics);
    lastOk_ = c.ok();
    applyBtn_->setEnabled(lastOk_);
    if (!c.document) {
        previewRevision_.clear();
        preview_->setPlainText(tr("No preview: the plan does not load (see diagnostics)."));
        setStatus(tr("Preview unavailable."));
        return false;
    }
    preview_->setPlainText(previewText(c, doc_->comp()));
    previewRevision_ = mgl::revisionOf(mgl::Project{*c.document, doc_->comp()});
    previewToken_ = doc_->revisionToken();  // MG-328: the compile is prepared against exactly this version
    if (c.ok() && lockBase()) {  // MG-3933: say now what Apply would refuse
        if (const auto made = compileChecked(*c.document); !made.ok()) {
            lastOk_ = false;
            applyBtn_->setEnabled(false);
            showDiagnostics(made.diagnostics);
            setStatus(tr("Preview shows refusals; Apply is not possible."));
            return false;
        }
    }
    setStatus(c.ok() ? tr("Preview ready; Apply replaces the composition (undoable).") : tr("Preview shows refusals; Apply is not possible."));
    return c.ok();
}

bool MglEditorPanel::applyPlan() {
    debounce_->stop();
    if (planTextHoldsKey(planText().toStdString())) {  // MG-5023: also without a song folder, where the recovery file keeps the plan
        refuse("mgl.editor.key_text", "apply refused: " + keyIssueText("plan text"));
        return false;
    }
    const auto c = mgl::checkPlan(planText().toStdString(), lockBase());
    showDiagnostics(c.diagnostics);
    lastOk_ = c.ok();
    applyBtn_->setEnabled(lastOk_);
    if (!c.ok()) {
        refuse("mgl.editor.invalid_plan", "apply refused: the plan has errors or the compile would be refused", "fix the listed errors first");
        return false;
    }
    const std::string rev = mgl::revisionOf(mgl::Project{*c.document, doc_->comp()});
    if (rev != previewRevision_) {
        previewRevision_ = rev;
        preview_->setPlainText(previewText(c, doc_->comp()));
        refuse("mgl.editor.stale_preview", "apply refused: no current preview for this plan and composition; a fresh preview is shown",
               "review the preview, then apply again");
        return false;
    }
    // MG-3933: made and checked before the song or a version changes; a song folder without locks is compiled by commitPlan only
    mgl::CompileResult made;
    if (!doc_->attached() || lockBase()) {
        made = compileChecked(*c.document);
        if (!made.ok()) {
            showDiagnostics(made.diagnostics);
            applyBtn_->setEnabled(false);
            refuse("mgl.editor.compile_refused", "apply refused; the composition is unchanged");
            return false;
        }
    }
    if (doc_->attached()) {  // MG-328: one explicit mgl_compile version through the workspace (stale and lock checks)
        // MG-464: never replace hand-edited music (or music without an accepted plan) without a second Apply bound to
        // exactly this dry run, song version and seed.
        const auto ps = doc_->planStatus().state;
        ws::CompileGuardInput gi;
        gi.planState = ps == "attached" ? ws::PlanState::Attached : ps == "detached" ? ws::PlanState::Detached : ws::PlanState::None;
        for (const auto& t : doc_->comp().tracks) gi.songHasNotes = gi.songHasNotes || !t.notes.empty();
        gi.planValid = true;      // checked above
        gi.dryRunCurrent = true;  // checked above
        gi.fittedWords = midi::fittedWordsText(doc_->comp());  // MG-4123: the compile drops them, so it asks first
        const std::string key = ws::confirmationKey(previewRevision_, doc_->revisionToken().toStdString(), seed());
        gi.confirmed = !armedKey_.empty() && armedKey_ == key;
        const auto guard = ws::compileGuard(gi);
        if (guard.outcome == ws::CompileGuardOutcome::NeedsConfirmation) {
            armedKey_ = key;
            const std::size_t changes = c.preview ? c.preview->changes.size() : 0;
            refuse(guard.code, guard.message + " Dry run: " + std::to_string(changes) + " planned change(s).",
                   "review the dry run, then press Apply again");
            return false;
        }
        armedKey_.clear();
        QString why;
        if (!doc_->commitPlan(planText(), seed(), previewToken_, tr("Apply MGL plan"), &why, true)) {  // MG-4378: pressed by the person
            refuse(doc_->lastErrorCode().toStdString(), "apply refused: " + why.toStdString(), "preview again, then apply");
            return false;
        }
        std::size_t notes = 0;
        for (const auto& t : doc_->comp().tracks) notes += t.notes.size();
        setStatus(tr("Applied (seed %1): %2 track(s), %3 note(s); the plan is attached. Edit > Undo reverts.")
                      .arg(seed()).arg(doc_->comp().tracks.size()).arg(notes) + sharedChannels(doc_->comp()) +
                  repairedLines(doc_->padBassRepairs()) + swapNotice(doc_->engineSwaps()) + tuningNotice(doc_->tuningKept()));
        emit applied();
        return true;
    }
    QString err;
    const std::string droppedWords = midi::droppedWordsText(midi::fittedWordsText(doc_->comp()));  // MG-4123: no question here, so it is said after
    const Composition next = *made.composition;
    if (!doc_->apply(tr("Apply MGL plan"), [&next](Composition& x) { x = next; return okStatus(); }, &err)) {
        refuse("mgl.editor.compile_refused", err.toStdString());
        return false;
    }
    std::size_t notes = 0;
    for (const auto& t : next.tracks) notes += t.notes.size();
    setStatus(tr("Applied (seed %1): %2 track(s), %3 note(s). Edit > Undo reverts.").arg(seed()).arg(next.tracks.size()).arg(notes) +
              (droppedWords.empty() ? QString() : QLatin1Char(' ') + QString::fromStdString(droppedWords)) + sharedChannels(next) +
              repairedLines(made.padBassRepairs) + swapNotice(mgl::engineSwaps(made)) + tuningNotice(mgl::tuningKeptText(made.diagnostics)));
    emit applied();
    return true;
}

QStringList MglEditorPanel::completeAtCursor() {
    std::string utf8;
    const QString all = planText();
    const auto map = utf16Index(all, utf8);
    const std::size_t off = byteOffsetOf(map, text_->textCursor().position());
    const auto r = mgl::completeAt(utf8, off);
    completionFrom_ = static_cast<std::size_t>(map[r.replaceFrom]);
    completionTo_ = static_cast<std::size_t>(map[r.replaceTo]);
    QStringList items;
    for (const auto& i : r.items) items << QString::fromStdString(i.text);
    completionModel_->setStringList(items);
    if (items.isEmpty()) {
        completer_->popup()->hide();
        setStatus(tr("No completion here."));
        return items;
    }
    completer_->setCompletionPrefix(QString());
    QRect rect = text_->cursorRect();
    rect.setWidth(240);
    completer_->complete(rect);
    return items;
}

void MglEditorPanel::insertCompletion(const QString& text) {
    QTextCursor c = text_->textCursor();
    const int size = static_cast<int>(planText().size());
    c.setPosition(std::min(static_cast<int>(completionFrom_), size));
    c.setPosition(std::min(static_cast<int>(completionTo_), size), QTextCursor::KeepAnchor);
    c.insertText(text);
    text_->setTextCursor(c);
}

void MglEditorPanel::activateDiagnostic(int row) {
    if (row < 0 || row >= static_cast<int>(diags_.size())) return;
    const auto& d = diags_[static_cast<std::size_t>(row)];
    if (!d.location.known()) return;
    QTextBlock block = text_->document()->findBlockByNumber(d.location.line - 1);
    if (!block.isValid()) return;
    const QString t = block.text();
    int idx = 0;
    for (int col = 1; col < d.location.column && idx < t.size(); ++col) idx += t[idx].isHighSurrogate() ? 2 : 1;
    QTextCursor c(block);
    c.setPosition(block.position() + std::min(idx, static_cast<int>(t.size())));
    text_->setTextCursor(c);
    text_->setFocus();
}

bool MglEditorPanel::eventFilter(QObject* obj, QEvent* ev) {
    if (obj == text_ && ev->type() == QEvent::KeyPress) {
        auto* k = static_cast<QKeyEvent*>(ev);
        if (k->key() == Qt::Key_Space && (k->modifiers() & Qt::ControlModifier)) {
            completeAtCursor();
            return true;
        }
    }
    return QWidget::eventFilter(obj, ev);
}

}  // namespace mg::gui
