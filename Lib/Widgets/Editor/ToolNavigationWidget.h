#ifndef OURPAINT_UI_TOOLNAVIGATIONWIDGET_H
#define OURPAINT_UI_TOOLNAVIGATIONWIDGET_H

#include "../../Controls/SketchToolTypes.h"
#include "../ThemePanelWidget.h"

class QButtonGroup;
class QEvent;
class QPaintEvent;
class QToolButton;

namespace UI {
namespace Detail {
class NavigationLayer;
struct NavigationSurface;
}  // namespace Detail

class ToolNavigationWidget final : public ThemePanelWidget {
    Q_OBJECT

public:
    explicit ToolNavigationWidget(QWidget *parent = nullptr);
    void setDocumentTabsPanelVisible(bool visible);
    void setPageButtonEnabled(ToolStackPage page, bool enabled);
    void setPageButtonVisible(ToolStackPage page, bool visible);
    void setCurrentPage(ToolStackPage page);

signals:
    void pageRequested(ToolStackPage page);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    Detail::NavigationSurface surface() const;
    void refreshSurface();
    Detail::NavigationLayer *layer_{};  // Owned by this widget, when enabled.
    QButtonGroup *buttonGroup_{nullptr};
    QToolButton *sketchingButton_{nullptr};
    QToolButton *appearanceButton_{nullptr};
    QToolButton *snapButton_{nullptr};
    bool documentTabsPanelVisible_{true};
};
}  // namespace UI

#endif  // OURPAINT_UI_TOOLNAVIGATIONWIDGET_H
