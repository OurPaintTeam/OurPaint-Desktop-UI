#include "ExportMenu.h"

#include "../Actions/ActionCatalog.h"
#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"
#include "FileMenu.h"

#include <QMenu>
#include <QShowEvent>

UI::ExportMenu::ExportMenu(ActionSystem& actionSystem, QWidget *parent) : BaseMenu(parent) {
    setWidgetName(*this, WidgetName::ExportMenu);
    for (const auto& entry : actionDefinitions()) {
        if (entry.exportAction) {
            addAction(actionSystem.action(entry.id));
        }
    }
}

void UI::ExportMenu::showEvent(QShowEvent *event) {
    BaseMenu::showEvent(event);
    auto *parentMenu = qobject_cast<QMenu *>(parentWidget());
    if (!parentMenu || !parentMenu->isVisible()) {
        return;
    }

    const auto *fileMenu = dynamic_cast<const FileMenu *>(parentMenu);
    const int parentPanelWidth = fileMenu ? fileMenu->panelWidth(fileMenu->font()) : parentMenu->width();
    const QRect parentFrame = parentMenu->frameGeometry();
    const QRect menuFrame = frameGeometry();
    const int panelRight = parentFrame.left() + parentPanelWidth - Metrics::ONE_PIXEL;
    const bool opensToLeft = menuFrame.center().x() < panelRight;
    const int targetX = opensToLeft ? parentFrame.left() - menuFrame.width()
                                    : panelRight + Metrics::ONE_PIXEL;
    move(targetX, menuFrame.top());
}
