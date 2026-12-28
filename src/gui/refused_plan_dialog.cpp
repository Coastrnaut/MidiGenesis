// Refused plan view (MG-624). See refused_plan_dialog.h.
#include "refused_plan_dialog.h"

#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "ai_song_flow.h"

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }

QString reasonsText(const std::vector<orch::PlanReason>& rs) {
    if (rs.empty()) return RefusedPlanDialog::tr("No reason was stored.");
    QStringList lines;
    for (const auto& r : rs)
        lines << (r.where.empty() ? RefusedPlanDialog::tr("- %1: %2").arg(qs(r.code), qs(r.message))
                                  : RefusedPlanDialog::tr("- %1 at %2: %3").arg(qs(r.code), qs(r.where), qs(r.message)));
    return lines.join(QLatin1Char('\n'));
}
}  // namespace

RefusedPlanDialog::RefusedPlanDialog(AiSongFlow* flow, QWidget* parent) : QDialog(parent), flow_(flow) {
    setObjectName(QStringLiteral("refusedPlanDialog"));
    setWindowTitle(tr("Refused plan"));
    setAccessibleName(tr("Refused plan"));
    auto* lay = new QVBoxLayout(this);
    intro_ = new QLabel(this);
    intro_->setObjectName(QStringLiteral("refusedPlanIntro"));
    intro_->setWordWrap(true);
    lay->addWidget(intro_);
    reasons_ = new QLabel(this);
    reasons_->setObjectName(QStringLiteral("refusedPlanReasons"));
    reasons_->setAccessibleName(tr("Refusal reasons"));
    reasons_->setTextFormat(Qt::PlainText);
    reasons_->setWordWrap(true);
    reasons_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    reasons_->setFocusPolicy(Qt::StrongFocus);
    lay->addWidget(reasons_);
    editor_ = new QPlainTextEdit(this);
    editor_->setObjectName(QStringLiteral("refusedPlanText"));
    editor_->setAccessibleName(tr("Refused plan text (MGL)"));
    editor_->setTabChangesFocus(true);
    editor_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    editor_->setLineWrapMode(QPlainTextEdit::NoWrap);
    lay->addWidget(editor_, 1);
    result_ = new QLabel(this);
    result_->setObjectName(QStringLiteral("refusedPlanResult"));
    result_->setAccessibleName(tr("Check result"));
    result_->setTextFormat(Qt::PlainText);
    result_->setWordWrap(true);
    lay->addWidget(result_);
    auto* row = new QHBoxLayout;
    check_ = new QPushButton(tr("Check again"), this);
    check_->setObjectName(QStringLiteral("refusedPlanCheck"));
    check_->setAccessibleName(tr("Check the edited plan again (local, nothing is sent)"));
    auto* close = new QPushButton(tr("Close"), this);
    close->setObjectName(QStringLiteral("refusedPlanClose"));
    close->setAccessibleName(tr("Close the refused plan"));
    row->addWidget(check_);
    row->addStretch(1);
    row->addWidget(close);
    lay->addLayout(row);
    connect(check_, &QPushButton::clicked, this, [this] { (void)checkAgain(); });
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    resize(720, 520);
    reload();
}

void RefusedPlanDialog::reload() {
    const auto v = flow_->refusedAttempt();
    const bool failed = v && v->status == orch::LlmPlanStatus::ProviderFailed;  // MG-5293
    intro_->setText(failed ? tr("The plan request ended without a usable plan. Its text is kept only in this song (portable archives leave it "
                                "out). Positions are line:column in the text below. Edit it and choose Check again; "
                                "nothing is sent to any model.")
                           : tr("The model's plan was refused. Its text is kept only in this song (portable archives leave it "
                                "out). Positions are line:column in the text below. Edit it and choose Check again; "
                                "nothing is sent to any model."));
    if (!v) {
        reasons_->setText(tr("There is no refused plan in this song."));
        editor_->clear();
        check_->setEnabled(false);
        return;
    }
    check_->setEnabled(true);
    // MG-5293: which answer the text below is from; not after the person's own edit.
    QStringList said;
    const bool earlier = v->keptPart == orch::kKeptEarlierPlan;
    if (failed && v->repairs == 0)
        said << (earlier ? tr("The repair request brought no usable answer (%1, %2). This is the plan that came before it.")
                         : tr("The plan request failed (%1, %2). This is the text that had come."))
                    .arg(qs(v->failureKind), qs(v->failureCode));
    else if (earlier)
        said << tr("The second answer could not be used as a plan. This is the plan that came before it. The reasons are those of the second answer.");
    if (!failed || !v->reasons.empty()) said << reasonsText(v->reasons);
    reasons_->setText(said.join(QLatin1Char('\n')));
    if (v->refusedMglMissing)
        result_->setText(tr("The refused text is not in this copy (portable archives leave it out). You can type a plan here."));
    else if (v->refusedMgl.empty())
        result_->setText(tr("The reply held no MGL text, so nothing was kept. You can type a plan here."));
    editor_->setPlainText(qs(v->refusedMgl));
}

bool RefusedPlanDialog::checkAgain() {
    auto out = flow_->saveRepair(editor_->toPlainText());
    if (!out.ok()) {
        result_->setText(tr("Not saved: %1").arg(qs(out.error().message)));
        return false;
    }
    if (out.value().status == orch::LlmPlanStatus::Proposed) {
        result_->setText(tr("The plan is valid and saved; it is now in the plan review."));
        accept();
        return true;
    }
    reasons_->setText(reasonsText(out.value().reasons));
    result_->setText(tr("The edited plan is not valid yet; it is saved with the reasons above."));
    return false;
}

}  // namespace mg::gui
