#include "LineMenu.h"

#include "ToolTypes.h"

#include <QEvent>


UI::LineMenu::LineMenu(QWidget *parent)
    : UI::CustomMenu(parent) {
    line_ = addAction(QIcon(":/Assets/icons/primitives/line.svg"), "");
    line_->setData(QVariant::fromValue(PrimitiveType::Line));

    polyLine_ = addAction(QIcon(":/Assets/icons/primitives/polyline.svg"), "");
    polyLine_->setData(QVariant::fromValue(PrimitiveType::Polyline));

    for (auto *a: actions()) {
        if (!a->isSeparator()) {
            connect(a, &QAction::triggered, this, [this, a]() { emit actionSelected(a); });
        }
    }

    setObjectName(QStringLiteral("LineMenu"));
    setAttribute(Qt::WA_StyledBackground, true);

    translate();
}


QAction* UI::LineMenu::line() const {
    return line_;
}


QAction* UI::LineMenu::polyLine() const {
    return polyLine_;
}


void UI::LineMenu::translate() const {
    if (line_) {
        line_->setText(UI::LineMenu::tr("Line"));
    }
    if (polyLine_) {
        polyLine_->setText(UI::LineMenu::tr("Polyline"));
    }
}
