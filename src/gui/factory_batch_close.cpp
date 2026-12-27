// MG-4850: see factory_batch_close.h.
#include "factory_batch_close.h"

#include <QCoreApplication>
#include <QDir>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>

#include <algorithm>
#include <ctime>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace mg::gui {

namespace fac = mg::ai::factory;

namespace {
QString words(const char* text) { return QCoreApplication::translate("mg::gui::FactoryBatchClose", text); }

// The songs that no Resume sends again.
QString othersText(const BatchLeft& l, const QString& button) {
    QStringList out;
    if (l.without == 1) out << words("1 other song ended without a song; %1 doesn't send it again.").arg(button);
    if (l.without > 1) out << words("%1 other songs ended without a song; %2 doesn't send them again.").arg(l.without).arg(button);
    if (l.kept == 1) out << words("1 other song is held: Claude refused it or its reply isn't complete. %1 doesn't send it again.").arg(button);
    if (l.kept > 1) out << words("%1 other songs are held: Claude refused them or their reply isn't complete. %2 doesn't send them again.").arg(l.kept).arg(button);
    if (l.uncertain == 1) out << words("1 other song has no certain outcome; %1 doesn't send it again.").arg(button);
    if (l.uncertain > 1) out << words("%1 other songs have no certain outcome; %2 doesn't send them again.").arg(l.uncertain).arg(button);
    return out.join(QLatin1Char(' '));
}

QString leftText(const BatchLeft& l) {
    const QString button = l.startsLater ? words("Continue") : words("Resume");  // the Run page and the batch window name it differently
    if (l.idle && l.elsewhere) return elsewhereText();
    if (!l.known && l.held)
        return words("How many songs of this batch are not made yet can't be read (%1). Pause was asked, so none is sent until you press %2.").arg(l.code, button);
    if (!l.known && l.idle)
        return words("How many songs of this batch are not made yet can't be read (%1). None is sent until you press %2.").arg(l.code, button);
    if (!l.known)
        return words("How many songs of this batch are not made yet can't be read (%1). They may go on being sent to Claude Code.").arg(l.code);
    QString later = l.later == 0   ? QString()
                    : l.later == 1 ? words("1 more song waits for your Release.")
                                   : words("%1 more songs wait for your Release.").arg(l.later);
    if (!later.isEmpty() && l.resumeFirst) later += QLatin1Char(' ') + words("Press %1 first, then Release.").arg(button);
    if (l.idle) {
        QStringList text;
        if (l.waiting == 1) text << words("1 song of this batch was never tried. It isn't sent until you press %1.").arg(button);
        if (l.waiting > 1) text << words("%1 songs of this batch were never tried. They aren't sent until you press %2.").arg(l.waiting).arg(button);
        text << later << othersText(l, button);
        text.removeAll(QString());
        return text.join(QLatin1Char(' '));
    }
    if (l.held && l.waiting > 0) {
        const QString waits = l.waiting == 1 ? words("1 song of this batch is not made yet. Pause was asked, so it isn't sent until you press %1.").arg(button)
                                             : words("%1 songs of this batch are not made yet. Pause was asked, so they aren't sent until you press %2.").arg(l.waiting).arg(button);
        return later.isEmpty() ? waits : waits + QLatin1Char(' ') + later;
    }
    const QString now = l.waiting == 0   ? words("No other song of this batch waits to be sent.")
                        : l.waiting == 1 ? words("1 song of this batch is not made yet. It will go on being sent to Claude Code.")
                                         : words("%1 songs of this batch are not made yet. They will go on being sent to Claude Code.").arg(l.waiting);
    if (later.isEmpty()) return now;
    return l.waiting == 0 ? later : now + QLatin1Char(' ') + later;
}
}  // namespace

QString elsewhereText() { return words("The Run page or another program is making this batch. It may go on sending songs to Claude Code."); }

QString onRunPageText() {
    return words("The Run page can: choose the batch's folder in the Song factory, then press Continue and then Start on the Run page.");
}

QString songsStayText(const QString& folder) { return words("The songs made so far stay in %1.").arg(folder); }

std::filesystem::path songAttemptFolder(const std::filesystem::path& run, int cell, int attempt) {
    const std::string number = std::to_string(cell);
    return run / "cells" / (std::string(number.size() < 3 ? 3 - number.size() : 0, '0') + number) / ("attempt-" + std::to_string(attempt));
}

bool songCanBeOpened(const std::filesystem::path& run, const fac::CellState& s) {
    std::error_code ec;
    return s.state == "replied" || (s.state == "held" && std::filesystem::exists(songAttemptFolder(run, s.number, s.attempt) / "acceptance.json", ec));
}

BatchLeft batchLeft(const std::filesystem::path& run, int going) {
    BatchLeft l;
    l.folder = QDir::toNativeSeparators(QString::fromStdString(pathToUtf8(run)));
    l.going = going;
    l.elsewhere = fac::runnerAlive(run, static_cast<std::int64_t>(std::time(nullptr))).value_or(false);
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
        const auto& s = states.value()[i];
        if (s.state == "refused" || s.state == "failed" || s.state == "incomplete") ++l.without;
        if (s.state == "refused" && s.code == fac::kRunStoppingCode) ++l.heldBack;
        if (s.state == "held" && !songCanBeOpened(run, s)) ++l.kept;
        if (s.state == "uncertain" || (going == 0 && !l.elsewhere && s.state == "sending")) ++l.uncertain;
        if (s.attempt > 0) ++tried;
        else if (pilotOnly && i >= pilot) ++l.later;
        else ++l.waiting;
    }
    l.ended = std::max(0, tried - going);
    l.onRunPage = l.waiting > 0 && l.later == 0 && std::filesystem::exists(run / "ask.json", ec) && std::filesystem::exists(run / "arm.json", ec) &&
                  std::filesystem::exists(run / "cells.json", ec);
    return l;
}

QString heldBackText(const std::filesystem::path& run, int songs) {
    if (songs == 0) return QString();
    const QString what = songs == 1 ? words("1 song was held right before Claude Code started. Nothing was sent for it, and Resume doesn't make it.")
                                    : words("%1 songs were held right before Claude Code started. Nothing was sent for them, and Resume doesn't make them.").arg(songs);
    std::error_code ec;
    return what + QLatin1Char(' ') +
           (std::filesystem::exists(run / "arm.json", ec)
                ? words("To make such a song, choose the folder of this batch in the Song factory, press Continue on the Run page, choose the song and press Rerun this cell.")
                : words("To make such a song, use the command factory rerun."));
}

QString batchStartedText(int going) {
    if (going <= 0) return words("No song is under way.");
    if (going == 1) return words("1 song has already started; it finishes first and can still cost.");
    return words("%1 songs have already started; they finish first and can still cost.").arg(going);
}

BatchCloseAnswer askBatchClose(QWidget* parent, const std::vector<BatchLeft>& batches, bool wholeProgram) {
    QStringList text;
    int going = 0;
    bool onRunPage = false;
    QStringList endsHere;  // the folders: the batch window opens no earlier batch yet
    for (const auto& l : batches) {
        if (!l.startsLater) {
            endsHere << l.folder;
            onRunPage = l.onRunPage;
        }
        text << leftText(l);
        going += l.going;
    }
    QMessageBox box(QMessageBox::Question, words("A batch of songs is being made"), text.join(QLatin1Char('\n')), QMessageBox::NoButton, parent);
    box.setObjectName(QStringLiteral("factoryBatchCloseBox"));
    QString info = batchStartedText(going);
    if (wholeProgram) info += QLatin1Char(' ') + words("If you stop the batch, the studio closes when they have ended.");
    if (!endsHere.isEmpty())
        info += QLatin1Char(' ') + (wholeProgram ? words("After that, the batch window can't go on with a stopped batch.")
                                                 : words("A stopped batch can go on with Resume, but only until the studio closes."));
    if (wholeProgram && onRunPage) info += QLatin1Char(' ') + onRunPageText();
    if (!endsHere.isEmpty() && !wholeProgram && going > 0)
        info += QLatin1Char(' ') + words("Songs that Claude Code hasn't begun may be held; Resume doesn't send those again.");
    for (const QString& folder : endsHere) info += QLatin1Char(' ') + songsStayText(folder);
    box.setInformativeText(info);
    // No letters: a message box takes a bare letter as its button.
    auto* stopIt = box.addButton(words("Stop after the current song"), QMessageBox::DestructiveRole);
    auto* keep = wholeProgram ? nullptr : box.addButton(words("Keep going"), QMessageBox::AcceptRole);
    auto* back = box.addButton(words("Back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);  // ruling 299: Enter and Esc neither stop nor go on with paid work
    box.setEscapeButton(back);
    box.exec();
    if (box.clickedButton() == stopIt) return BatchCloseAnswer::StopAfterCurrent;
    return keep && box.clickedButton() == keep ? BatchCloseAnswer::KeepGoing : BatchCloseAnswer::Back;
}

bool askWaitingBatchClose(QWidget* parent, const BatchLeft& batch, const QString& folder) {
    QMessageBox box(QMessageBox::Question, words("A batch of songs isn't finished"), leftText(batch), QMessageBox::NoButton, parent);
    box.setObjectName(QStringLiteral("factoryBatchWaitsBox"));
    box.setInformativeText(words("If you close the studio now, the batch window can't go on with this batch later.") + QLatin1Char(' ') +
                           (batch.onRunPage ? onRunPageText() + QLatin1Char(' ') : QString()) +
                           (batch.heldBack > 0 ? heldBackText(pathFromUtf8(folder.toStdString()), batch.heldBack) + QLatin1Char(' ') : QString()) + songsStayText(folder));
    auto* closeIt = box.addButton(words("Close the studio"), QMessageBox::DestructiveRole);
    auto* back = box.addButton(words("Back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);
    box.setEscapeButton(back);
    box.exec();
    return box.clickedButton() == closeIt;
}

}  // namespace mg::gui
