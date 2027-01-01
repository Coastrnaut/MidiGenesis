#pragma once
// MG-537 accessible alerts: save failures, provider and network problems, and the approval state reach assistive
// technology without moving keyboard focus or opening a window (WCAG 4.1.3 via A11Y-15/A11Y-17).
//
// Every alert is shown as status text (the window's status bar, which mirrors it into its tooltip and accessible
// description, MG-535) and, while an accessibility client is active, raised as an announcement on the source object
// (QAccessibleAnnouncementEvent, Qt 6.8+, S714; assertive for errors, polite for information), or as a name change of
// the source on older Qt. An alert equal to the previous alert of the same kind is dropped. The last kAlertHistory
// alerts are kept in memory; nothing is logged or persisted. Alert texts come from the already redacted save badge and
// composer status texts and counts only.
#include <QDateTime>
#include <QObject>
#include <QString>
#include <cstddef>
#include <deque>
#include <functional>
#include <optional>

#include "midigenesis/workspace/autosave.h"

class QWidget;

namespace mg::gui {

// MG-549: Rendering = drawing fell back to software. MG-2430: AiChange = an AI role's change was applied or refused
// (each decision is announced, also with the same words as the previous one). MG-2522: Edit = a piano roll edit was
// refused (each refusal is announced; focus, selection and note cursor stay as they are).
enum class AlertKind { Save, Provider, Approval, Rendering, AiChange, Edit };
enum class AlertLevel { Polite, Assertive };
inline constexpr std::size_t kAlertHistory = 20;

struct Alert {
    AlertKind kind = AlertKind::Save;
    AlertLevel level = AlertLevel::Polite;
    QString text;
    QDateTime time;
};

// MG-2522: what the person can do after the roll refused an edit with `code` (pianoroll.* codes): unlock the track, the
// note or region, choose an editable track, or (any other refusal) another note.
QString rollRefusalNextStep(const QString& code, const QString& message);
// "<message> Selected: <note words>. <next step>"; no Selected part when `noteWords` is empty.
QString rollRefusalAnnouncement(const QString& code, const QString& message, const QString& noteWords);

// Composer session status texts that are provider, network or run errors (assertive); nullopt for other texts.
std::optional<AlertLevel> composerAlertLevel(const QString& status);

// MG-4866: raises `text` as an announcement on `source` while an accessibility client is active, for a status line that a
// window shows itself. A source that isn't visible speaks through the window in use. Never moves the focus.
void announce(QWidget* source, AlertLevel level, const QString& text);

class AlertCenter : public QObject {
    Q_OBJECT
public:
    AlertCenter(QWidget* source, std::function<void(const QString&)> showStatus, QObject* parent = nullptr);
    // Returns false when the alert repeated the previous alert of its kind (nothing shown or announced).
    // `show` false: kept and announced, the status line stays as it is (MG-2559).
    bool post(AlertKind kind, AlertLevel level, const QString& text, bool show = true);
    const std::deque<Alert>& history() const { return history_; }

    // Save badge transitions: Failed (from any other state) -> assertive; Saved after Failed -> polite.
    void onSaveBadge(const mg::ws::SaveBadge& badge);
    // Composer session: `providerNotice` (why a requested provider is not used), the status text (errors), and the
    // number of changes awaiting approval (polite when it changes). MG-4866: `refusals` counts what the session refused so
    // far; when it has grown, the status text is that refusal and is announced, whatever its first words are.
    void onComposer(const QString& status, const QString& providerNotice, int awaitingApproval, int refusals = 0,
                    const QString& refusal = {});

private:
    QWidget* source_;
    std::function<void(const QString&)> show_;
    std::deque<Alert> history_;
    QString last_[6];
    mg::ws::BadgeState lastBadge_ = mg::ws::BadgeState::Clean;
    int lastAwaiting_ = 0;
    int lastRefusals_ = 0;
    QString lastNotice_, lastStatus_;
};

}  // namespace mg::gui
