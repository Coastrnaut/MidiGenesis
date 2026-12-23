// MG-3943: see reasoning_verdict_text.h. Wording per specs/3943-mg-3943-studio-verdict-display/data-model.md.
#include "reasoning_verdict_text.h"

#include <QCoreApplication>

namespace mg::gui {

namespace {
QString tr(const char* s) { return QCoreApplication::translate("ReasoningVerdict", s); }

QString settingPhrase(const std::string& sent) {
    if (sent == "off") return tr("Thinking was off");
    return tr("Reasoning was %1").arg(QString::fromStdString(sent));
}
}  // namespace

QString noCallYetLine() { return tr("Reasoning setting: not audited. No call has been made from this window yet."); }

QString reasoningVerdictLine(const mg::ai::AuditRecord& r) {
    const std::string& word = r.effortAccepted;
    if (word.empty()) return tr("Reasoning setting: not audited. This call handed no reasoning setting to a local server.");
    const QString setting = settingPhrase(r.effortSent);
    const QString count = QString::number(r.usage.reasoningTokens);
    QString reasons;
    if (!r.usage.reasoningReported) {
        reasons = word == "unknown"
                      ? tr("%1, and the local server did not report how many reasoning tokens it used.").arg(setting)
                      : tr("%1; the record does not say what the local server reported.").arg(setting);
    } else if (word == "ignored") {
        reasons = tr("%1, but the local server reported %2 reasoning tokens.").arg(setting, count);
    } else if (word == "honoured") {
        reasons = tr("%1 and the local server reported %2 reasoning tokens.").arg(setting, count);
    } else {
        reasons = tr("%1 and the local server reported %2 reasoning tokens, which does not show whether the setting was followed.")
                      .arg(setting, count);
    }
    return tr("Reasoning setting: %1. %2").arg(QString::fromStdString(word), reasons);
}

}  // namespace mg::gui
