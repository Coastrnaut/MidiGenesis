#pragma once
// MG-2557 AC-4 (specs/2557-mg-2557-extends-mg-533-contrast-validation): the AI composer dock's tab bar showed no
// selected tab in the light theme (the style drew the current tab's face at 1.18:1 against the others). A tab widget
// whose bar marks the current tab with a 3 px line in the palette's highlight role (the `focus` token, MG-533), drawn
// over the style's own tab, at the edge facing the page. Presentation only.
#include <QTabBar>
#include <QTabWidget>

namespace mg::gui {

class MarkedTabBar final : public QTabBar {
public:
    using QTabBar::QTabBar;
    static constexpr int kMarkWidth = 3;

protected:
    void paintEvent(QPaintEvent* e) override;
};

class MarkedTabWidget final : public QTabWidget {
public:
    explicit MarkedTabWidget(QWidget* parent = nullptr);
};

}  // namespace mg::gui
