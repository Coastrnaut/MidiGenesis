// MG-4850: see factory_batch_close.h.
#include "factory_batch_close.h"

#include <QCoreApplication>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>

#include <algorithm>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace mg::gui {

namespace fac = mg::ai::factory;

namespace {
QString words(const char* text) { return QCoreApplication::translate("mg::gui::FactoryBatchClose", text); }

QString leftText(const BatchLeft& l) {
    if (!l.known)
        return words("How many songs of this batch are not made yet can't be read (%1). They may go on being sent to Claude Code.").arg(l.code);
    const QString later = l.later == 0   ? QString()
                          : l.later == 1 ? words("1 more song waits for your Release.")
                                         : words("%1 more songs wait for your Release.").arg(l.later);
    const QString now = l.waiting == 0   ? words("No other song of this batch waits to be sent.")
                        : l.waiting == 1 ? words("1 song of this batch is not made yet. It will go on being sent to Claude Code.")
                                         : words("%1 songs of this batch are not made yet. They will go on being sent to Claude Code.").arg(l.waiting);
    if (later.isEmpty()) return now;
    return l.waiting == 0 ? later : now + QLatin1Char(' ') + later;
}
}  // namespace

BatchLeft batchLeft(const std::filesystem::path& run, int going) {
    BatchLeft l;
    l.going = going;
    const auto unknown = [&l](const QString& code) {
        l.known = false;
        l.code = code;
        return l;
    };
    const auto states = fac::cellStates(run, true);
    if (!states.ok()) return unknown(QString::fromStdString(states.error().code));
    const auto text = platform::readLimited(run / "run.json", std::size_t{64} << 20);
    if (!text.ok()) return unknown(QString::fromStdString(text.error().code));
    const auto plan = Json::parse(text.value());
    if (!plan.ok()) return unknown(QString::fromStdString(plan.error().code));
    std::error_code ec;
    const auto pilot = static_cast<std::size_t>(std::max<std::int64_t>(0, plan.value()["pilot"].asInt(0)));
    const bool pilotOnly = pilot > 0 && !std::filesystem::exists(run / "release.json", ec);
    l.total = static_cast<int>(states.value().size());
    int tried = 0;
    for (std::size_t i = 0; i < states.value().size(); ++i) {
        if (states.value()[i].attempt > 0) ++tried;
        else if (pilotOnly && i >= pilot) ++l.later;
        else ++l.waiting;
    }
    l.ended = std::max(0, tried - going);
    return l;
}

QString batchStartedText(int going) {
    if (going <= 0) return words("No song is under way.");
    if (going == 1) return words("1 song has already started; it finishes first and can still cost.");
    return words("%1 songs have already started; they finish first and can still cost.").arg(going);
}

BatchCloseAnswer askBatchClose(QWidget* parent, const std::vector<BatchLeft>& batches, bool wholeProgram) {
    QStringList text;
    int going = 0;
    for (const auto& l : batches) {
        text << leftText(l);
        going += l.going;
    }
    QMessageBox box(QMessageBox::Question, words("A batch of songs is being made"), text.join(QLatin1Char('\n')), QMessageBox::NoButton, parent);
    box.setObjectName(QStringLiteral("factoryBatchCloseBox"));
    box.setInformativeText(wholeProgram ? batchStartedText(going) + QLatin1Char(' ') + words("If you stop the batch, the studio closes when they have ended.")
                                        : batchStartedText(going));
    auto* stopIt = box.addButton(words("&Stop after the current song"), QMessageBox::DestructiveRole);
    auto* keep = wholeProgram ? nullptr : box.addButton(words("&Keep going"), QMessageBox::AcceptRole);
    auto* back = box.addButton(words("&Back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);  // ruling 299: Enter and Esc neither stop nor go on with paid work
    box.setEscapeButton(back);
    box.exec();
    if (box.clickedButton() == stopIt) return BatchCloseAnswer::StopAfterCurrent;
    return keep && box.clickedButton() == keep ? BatchCloseAnswer::KeepGoing : BatchCloseAnswer::Back;
}

}  // namespace mg::gui
