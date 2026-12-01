#pragma once
// MG-536 reduced motion and playhead following (GUI layer only).
//
// Reduced motion turns off every Qt widget effect (animated and faded menus, combo popups, animated and faded
// tooltips, tool boxes) and dock animation. Without a studio preference it follows "Show animations in Windows"
// (SystemParametersInfo SPI_GETCLIENTAREAANIMATION, read only, S713). Follow playhead decides whether the Studio 2.0
// shared playhead and every layered roll page along during playback (a jump, not an animation; separate from reduced
// motion). Both are per-user preferences in the studio settings file ("ui/reducedMotion", "ui/followPlayhead"),
// written at the moment of the change, never song or workspace data.
#include <QString>
#include <QStringList>
#include <optional>

class QMainWindow;
class QWidget;

namespace mg::tl {
class SharedPlayhead;
}

namespace mg::gui {

inline constexpr Qt::UIEffect kMotionEffects[] = {Qt::UI_AnimateMenu,    Qt::UI_FadeMenu,    Qt::UI_AnimateCombo,
                                                  Qt::UI_AnimateTooltip, Qt::UI_FadeTooltip, Qt::UI_AnimateToolBox};

// "Show animations in Windows"; true when unknown or not on Windows. A test value replaces the system reading; true
// while the test suite pins system preferences (system_prefs.h, MIDIGENESIS_TEST_SYSTEM_PREFS=neutral).
bool systemAnimationsEnabled();
void setSystemAnimationsForTest(std::optional<bool> value);

// All effects off (reduce) or on, and the window's dock animation; window may be null.
void applyMotion(QMainWindow* window, bool reduce);
QStringList enabledMotionEffects();  // names of the effects still on

class MotionPreferences {
public:
    explicit MotionPreferences(const QString& settingsFile) : file_(settingsFile) {}
    bool reduceMotion() const;  // stored choice, else !systemAnimationsEnabled()
    void setReduceMotion(bool on) const;
    bool followPlayhead() const;  // default true
    void setFollowPlayhead(bool on) const;

private:
    QString file_;
};

// The Studio 2.0 shell's shared playhead (null in the classic window) and every layered roll under root.
void applyFollow(QWidget* root, mg::tl::SharedPlayhead* shared, bool on);

// Motion that would carry feedback: running or stopped animation objects, indeterminate progress bars, animated
// images. "objectName: reason" for each one under root.
QStringList animationFindings(QWidget* root);

}  // namespace mg::gui
