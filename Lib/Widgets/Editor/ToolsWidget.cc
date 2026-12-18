#include "ToolsWidget.h"

#include "../../Appearance/Metrics.h"
#include "../../Appearance/AppTheme.h"
#include "../../Controls/ConstraintMenuButton.h"
#include "../../Controls/ToolActionButton.h"
#include "../../Actions/ActionCatalog.h"
#include "../../Controls/ToolMenuButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Menus/ArcMenu.h"
#include "../../Menus/CircleMenu.h"
#include "../../Menus/CurvatureMenu.h"
#include "../../Menus/DistanceMenu.h"
#include "../../Menus/LineMenu.h"
#include "../../Menus/OrientationMenu.h"
#include "../../Resources/ResourceInitializer.h"
#include "../ResponsiveToolStrip.h"

#include <QButtonGroup>
#include <QAbstractButton>
#include <QHBoxLayout>
#include "../../Localization/TranslationManager.h"
#include <QLabel>
#include <QStackedWidget>

namespace {
    void setButtonChecked(QButtonGroup *group, QAbstractButton *button, const bool checked) {
        if (!group || !button) {
            return;
        }
        const bool exclusive = group->exclusive();
        group->setExclusive(false);
        button->setChecked(checked);
        group->setExclusive(exclusive);
    }

    void clearButtonGroup(QButtonGroup *group) {
        if (!group) {
            return;
        }
        const bool exclusive = group->exclusive();
        group->setExclusive(false);
        for (QAbstractButton *button : group->buttons()) {
            button->setChecked(false);
        }
        group->setExclusive(exclusive);
    }

    QWidget *createSketchingPage(QWidget *parent, UI::ToolsWidget *toolsWidget,
                                  QButtonGroup *buttonGroup, UI::ResponsiveToolStrip **stripOutput) {
        auto *page = new UI::ThemePanelWidget(UI::ThemeColorRole::ToolsBackground, parent);
        UI::setWidgetName(*page, UI::WidgetName::SketchingToolsPage);

        auto *pageLayout = page->contentLayout();
        auto *toolStrip = new UI::ResponsiveToolStrip(UI::Metrics::TOOLS_BAR_HEIGHT,
                                                      UI::Metrics::TOOL_ACTION_BUTTON_SIZE, page);
        if (stripOutput) {
            *stripOutput = toolStrip;
        }
        pageLayout->addWidget(toolStrip);
        buttonGroup->setExclusive(true);

        const auto addActionButton = [toolStrip, buttonGroup, toolsWidget](UI::ToolActionButton *button) {
            button->setCheckable(true);
            buttonGroup->addButton(button);
            toolStrip->addItem(button);
            QObject::connect(button, &UI::ToolActionButton::actionActivated,
                             toolsWidget, &UI::ToolsWidget::toolActivated);
        };

        addActionButton(new UI::ToolActionButton(UI::PrimitiveType::Point, toolStrip));
        addActionButton(new UI::ToolMenuButton(UI::PrimitiveType::Line, new UI::LineMenu, toolStrip));
        addActionButton(new UI::ToolMenuButton(UI::PrimitiveType::CircleByRadius,
                                                new UI::CircleMenu, toolStrip));
        addActionButton(new UI::ToolMenuButton(UI::PrimitiveType::ArcByRadius,
                                                new UI::ArcMenu, toolStrip));
        addActionButton(new UI::ToolActionButton(UI::PrimitiveType::Ellipse, toolStrip));
        addActionButton(new UI::ToolActionButton(UI::PrimitiveType::Nurbs, toolStrip));

        toolStrip->addSeparator(UI::Metrics::TOOL_ACTION_SEPARATOR_HEIGHT);

        addActionButton(new UI::ConstraintMenuButton(UI::ConstraintType::Distance,
                                                     new UI::DistanceMenu, toolStrip));
        for (const UI::ConstraintType type : UI::PRE_ORIENTATION_CONSTRAINT_TYPES) {
            addActionButton(new UI::ToolActionButton(type, toolStrip));
        }
        addActionButton(new UI::ConstraintMenuButton(UI::ConstraintType::Horizontal,
                                                     new UI::OrientationMenu, toolStrip));
        for (const UI::ConstraintType type : UI::POST_ORIENTATION_CONSTRAINT_TYPES) {
            addActionButton(new UI::ToolActionButton(type, toolStrip));
        }
        addActionButton(new UI::ConstraintMenuButton(UI::ConstraintType::CurvatureG1,
                                                     new UI::CurvatureMenu, toolStrip));

        toolStrip->addSeparator(UI::Metrics::TOOL_ACTION_SEPARATOR_HEIGHT);

        for (const UI::SketchToolType type : UI::SKETCH_TOOL_TYPES) {
            addActionButton(new UI::ToolActionButton(type, toolStrip));
        }

        return page;
    }
}

UI::ToolsWidget::ToolsWidget(QWidget *parent) : ThemePanelWidget(ThemeColorRole::ToolsBackground, parent) {
    initializeResources();
    setWidgetName(*this, WidgetName::Tools);

    pageStack_ = new QStackedWidget(this);
    setWidgetName(*pageStack_, WidgetName::ToolStack);
    pageStack_->setAutoFillBackground(false);
    buttonGroup_ = new QButtonGroup(this);
    pageStack_->addWidget(createSketchingPage(pageStack_, this, buttonGroup_, &sketchingToolStrip_));

    auto *appearancePage = new ThemePanelWidget(ThemeColorRole::ToolsBackground, pageStack_);
    auto *message = new QLabel(appearancePage);
    message->setAlignment(Qt::AlignCenter);
    TranslationManager::instance().registerLabel(*message, TextId::InDevelopmentPlaceholder);
    appearancePage->contentLayout()->addWidget(message);
    setWidgetName(*appearancePage, WidgetName::AppearanceToolsPage);
    pageStack_->addWidget(appearancePage);

    auto *constraintOptionsPage = new ThemePanelWidget(ThemeColorRole::ToolsBackground, pageStack_);
    setWidgetName(*constraintOptionsPage, WidgetName::ConstraintOptionsToolsPage);
    auto *constraintOptionsStrip = new ResponsiveToolStrip(Metrics::TOOLS_BAR_HEIGHT,
                                                            Metrics::TOOL_ACTION_BUTTON_SIZE,
                                                            constraintOptionsPage);
    constraintOptionsPage->contentLayout()->addWidget(constraintOptionsStrip);
    for (const ConstraintOption option : CONSTRAINT_OPTIONS) {
        auto *button = new ConstraintOptionToolButton(option, constraintOptionsStrip);
        constraintOptionButtons_.append(button);
        constraintOptionsStrip->addItem(button);
        connect(button, &ConstraintOptionToolButton::optionToggled,
                this, &ToolsWidget::constraintOptionToggled);
    }
    pageStack_->addWidget(constraintOptionsPage);
    contentLayout()->addWidget(pageStack_);
}

void UI::ToolsWidget::setConstraintButtonsVisible(const QVector<ConstraintType>& constraints,
                                                   const bool visible) {
    if (!sketchingToolStrip_) {
        return;
    }
    for (const ConstraintType constraint : constraints) {
        for (QAbstractButton *item : buttonGroup_->buttons()) {
            auto *button = qobject_cast<ToolActionButton *>(item);
            if (!button) {
                continue;
            }
            if (auto *menuButton = qobject_cast<ConstraintMenuButton *>(button)) {
                const auto *selectedConstraint = std::get_if<ConstraintType>(&menuButton->action());
                const bool clearHighlight = !visible && selectedConstraint &&
                                            *selectedConstraint == constraint && menuButton->isChecked();
                if (menuButton->setConstraintVisible(constraint, visible)) {
                    if (clearHighlight) {
                        setButtonChecked(buttonGroup_, menuButton, false);
                    }
                    sketchingToolStrip_->setItemAvailable(menuButton, menuButton->hasVisibleConstraints());
                }
                continue;
            }
            if (button->action() == SketchAction{constraint}) {
                if (!visible) {
                    setButtonChecked(buttonGroup_, button, false);
                }
                sketchingToolStrip_->setItemAvailable(button, visible);
            }
        }
    }
}

void UI::ToolsWidget::setToolButtonsHighlighted(const QVector<SketchAction>& actions,
                                                const bool highlighted) {
    const auto buttons = buttonGroup_->buttons();
    if (highlighted) {
        clearButtonGroup(buttonGroup_);
        for (const SketchAction& action : actions) {
            for (QAbstractButton *item : buttons) {
                auto *button = qobject_cast<ToolActionButton *>(item);
                if (button && !button->isHidden() && button->setActiveAction(action)) {
                    setStackPage(ToolStackPage::Sketching);
                    break;
                }
            }
        }
        return;
    }

    for (QAbstractButton *item : buttons) {
        auto *button = qobject_cast<ToolActionButton *>(item);
        if (!button) {
            continue;
        }
        for (const SketchAction& action : actions) {
            if (button->action() == action) {
                setButtonChecked(buttonGroup_, button, false);
                break;
            }
        }
    }
}

void UI::ToolsWidget::setSketchActionsEnabled(const QVector<SketchAction>& actions,
                                              const bool enabled) {
    for (const SketchAction& action : actions) {
        for (QAbstractButton *item : buttonGroup_->buttons()) {
            auto *button = qobject_cast<ToolActionButton *>(item);
            if (!button) {
                continue;
            }
            if (const auto *primitive = std::get_if<PrimitiveType>(&action)) {
                auto *menuButton = qobject_cast<ToolMenuButton *>(button);
                const bool disablesCurrent = !enabled && menuButton &&
                                             button->action() == action && button->isChecked();
                if (menuButton && menuButton->setPrimitiveEnabled(*primitive, enabled)) {
                    if (disablesCurrent) {
                        setButtonChecked(buttonGroup_, menuButton, false);
                    }
                    continue;
                }
            } else if (const auto *constraint = std::get_if<ConstraintType>(&action)) {
                auto *menuButton = qobject_cast<ConstraintMenuButton *>(button);
                const bool disablesCurrent = !enabled && menuButton &&
                                             button->action() == action && button->isChecked();
                if (menuButton && menuButton->setConstraintEnabled(*constraint, enabled)) {
                    if (disablesCurrent) {
                        setButtonChecked(buttonGroup_, menuButton, false);
                    }
                    continue;
                }
            }
            if (button->action() == action) {
                button->setEnabled(enabled);
            }
        }
    }
}

void UI::ToolsWidget::setSketchActionsVisible(const QVector<SketchAction>& actions,
                                              const bool visible) {
    for (const SketchAction& action : actions) {
        if (const auto *constraint = std::get_if<ConstraintType>(&action)) {
            setConstraintButtonsVisible({*constraint}, visible);
            continue;
        }

        for (QAbstractButton *item : buttonGroup_->buttons()) {
            auto *button = qobject_cast<ToolActionButton *>(item);
            if (!button) {
                continue;
            }
            if (const auto *primitive = std::get_if<PrimitiveType>(&action)) {
                const bool wasCurrentAction = button->action() == action;
                if (auto *menuButton = qobject_cast<ToolMenuButton *>(button);
                    menuButton && menuButton->setPrimitiveVisible(*primitive, visible)) {
                    if (!visible && wasCurrentAction) {
                        setButtonChecked(buttonGroup_, button, false);
                    }
                    sketchingToolStrip_->setItemAvailable(menuButton,
                                                          menuButton->hasVisiblePrimitives());
                    continue;
                }
            }
            if (button->action() == action) {
                if (!visible) {
                    setButtonChecked(buttonGroup_, button, false);
                }
                sketchingToolStrip_->setItemAvailable(button, visible);
            }
        }
    }
}

void UI::ToolsWidget::setSketchActionsActive(const QVector<SketchAction>& actions,
                                             const bool active) {
    setToolButtonsHighlighted(actions, active);
}

void UI::ToolsWidget::setConstraintOptionActive(const ConstraintOption option,
                                                 const bool active) {
    for (ConstraintOptionToolButton *button : constraintOptionButtons_) {
        if (button->option() == option) {
            button->setOptionEnabled(active);
            return;
        }
    }
}

void UI::ToolsWidget::setConstraintOptionsEnabled(const bool enabled) {
    for (ConstraintOptionToolButton *button : constraintOptionButtons_) {
        button->setEnabled(enabled);
    }
}
void UI::ToolsWidget::setStackPage(const ToolStackPage page) {
    switch (page) {
    case ToolStackPage::Sketching:
        if (pageStack_->currentIndex() == 0) {
            return;
        }
        pageStack_->setCurrentIndex(0);
        break;
    case ToolStackPage::Appearance:
        if (pageStack_->currentIndex() == 1) {
            return;
        }
        pageStack_->setCurrentIndex(1);
        break;
    case ToolStackPage::Constraints:
        if (pageStack_->currentIndex() == 2) {
            return;
        }
        pageStack_->setCurrentIndex(2);
        break;
    default:
        return;
    }
    emit stackPageChanged(page);
}

UI::ToolStackPage UI::ToolsWidget::stackPage() const {
    if (pageStack_->currentIndex() == 1) {
        return ToolStackPage::Appearance;
    }
    return pageStack_->currentIndex() == 2 ? ToolStackPage::Constraints : ToolStackPage::Sketching;
}
