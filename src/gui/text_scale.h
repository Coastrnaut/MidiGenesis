#pragma once
// MG-535 resizable text. Windows "Text size" (Settings > Accessibility, 100-225 %) does not reach Qt Widgets text by
// itself (Win32 support covers menus, icons and toolbars only, S712), so the studio applies it: the application font
// is the platform font scaled by the effective percentage. The person chooses "Follow Windows text size" (default) or
// a fixed size in View > Text size; the choice is a per-user preference in QSettings ("ui/textScale": 0 = follow
// Windows, else 100..225), never song data. Layout reflows from size hints; the prompt, notices and the save status
// grow with the text (no fixed pixel heights). GUI layer only.
#include <QFont>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

class QAction;
class QActionGroup;
class QMenu;
class QPlainTextEdit;
class QStatusBar;
class QWidget;

namespace mg::gui {

inline constexpr int kMinTextScale = 100;  // Windows text size range (S712)
inline constexpr int kMaxTextScale = 225;
inline constexpr int kTextScaleFollowSystem = 0;

int clampTextScale(int percent);  // 0 stays 0 (follow); otherwise clamped to 100..225
// Windows: HKCU\Software\Microsoft\Accessibility\TextScaleFactor (100 when absent or out of range); other systems 100.
// 100 while the test suite pins system preferences (system_prefs.h, MIDIGENESIS_TEST_SYSTEM_PREFS=neutral).
int systemTextScalePercent();

class TextScaleController : public QObject {
    Q_OBJECT
public:
    // `settingsFile` empty: default QSettings. The base font is the application font at construction.
    explicit TextScaleController(const QString& settingsFile, QObject* parent = nullptr);
    ~TextScaleController() override;  // restores the base application font
    int preference() const { return preference_; }  // 0 = follow Windows
    int effectivePercent() const;
    void setPreference(int percent);   // clamps, stores at once, applies, emits changed
    void setSystemPercentForTest(int percent);  // replaces the registry reading (tests)
    void load();                       // reads the stored preference and applies it
    // View > Text si&ze submenu: "Follow Windows text size (N %)" then 100 %, 125 %, ..., 225 % (checkable, exclusive).
    QMenu* buildMenu(QWidget* parent);
    QFont baseFont() const { return base_; }

signals:
    void changed(int effectivePercent);

private:
    QString settingsFile_;
    QFont base_;
    int preference_ = kTextScaleFollowSystem;
    int systemOverride_ = -1;
    QActionGroup* group_ = nullptr;
    QAction* followAction_ = nullptr;
    void apply();
    void syncMenu();
};

// Minimum height of `lines` text lines (plus frame and document margins) in the edit's current font, recomputed on
// every font change, so a larger text size never shows fewer lines.
void keepMinimumLines(QPlainTextEdit* edit, int lines);
// The current status bar message (a notice) is also the bar's tooltip and accessible description, so a notice longer
// than the single-line bar stays available in full.
void mirrorStatusMessage(QStatusBar* bar);

// Text that does not fit its widget: QLabel without word wrap wider than its contents rectangle, a word-wrapped
// QLabel taller than its height, a QPlainTextEdit / QTextEdit shorter than one line plus frame. "objectName: reason"
// for visible widgets under root (hidden ones are skipped).
QStringList clippedText(QWidget* root);

}  // namespace mg::gui
