#include "ToolBar.h"

#include <utility>
#include <functional>
#include <algorithm>

#include <QHBoxLayout>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QSet>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QLayout>
#include <QSize>
#include <QStackedWidget>
#include <QStyle>
#include <QWheelEvent>
#include <QBoxLayout>
#include <QHideEvent>
#include <QIcon>

#include "ArcMenu.h"
#include "CircleMenu.h"
#include "ContainerWidget.h"
#include "LineMenu.h"
#include "MenuButton.h"
#include "SlotWidget.h"
#include "ToolTypes.h"

namespace {
    class OverflowPopup final : public QFrame {
    public:
        explicit OverflowPopup(QWidget *parent = nullptr) : QFrame(parent) {
            setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
            setFrameShape(QFrame::StyledPanel);
            setAttribute(Qt::WA_StyledBackground, true);
            setObjectName("OverflowPopup");
        }


        std::function<void()> onHide;

    protected:
        void hideEvent(QHideEvent *event) override {
            QFrame::hideEvent(event);
            if (onHide) { onHide(); }
        }
    };


    constexpr int K_TOOLBAR_HEIGHT_DIP = 48;
    constexpr int K_TOOL_BUTTON_SIZE_DIP = 40;
    constexpr int K_TOOL_ICON_SIZE_DIP = 32;


    void configureToolButton(QPushButton *button) {
        button->setFixedSize(K_TOOL_BUTTON_SIZE_DIP, K_TOOL_BUTTON_SIZE_DIP);
        button->setIconSize(QSize(K_TOOL_ICON_SIZE_DIP, K_TOOL_ICON_SIZE_DIP));
    }
} // namespace


UI::ToolBar::ToolBar(QWidget *parent)
    : QWidget(parent),
      arcMenu_(new ArcMenu(this)),
      circleMenu_(new CircleMenu(this)),
      lineMenu_(new LineMenu(this)),
      stack_(new QStackedWidget(this)),
      mainLayout_(new QHBoxLayout(this)),
      firstLaneWidget_(new QWidget(this)),
      firstLayout_(new QHBoxLayout(firstLaneWidget_)),
      secondLaneWidget_(new QWidget(this)),
      secondLayout_(new QHBoxLayout(secondLaneWidget_)),
      figuresSlot_(new SlotWidget({ContainerType::Tools}, Qt::Horizontal)),
      figuresContainer_(new ContainerWidget(ContainerType::Tools, Qt::Horizontal)),
      reqsContainer_(new ContainerWidget(ContainerType::Tools, Qt::Horizontal)) {
    setObjectName("ToolBar");
    setFixedHeight(K_TOOLBAR_HEIGHT_DIP);
    setAttribute(Qt::WA_StyledBackground, true);

    overflowButton_ = new QPushButton(this);
    overflowButton_->setIcon(QIcon(QStringLiteral(":/Assets/icons/tools/overflow.svg")));
    overflowButton_->setIconSize(QSize(20, 20));
    overflowButton_->setObjectName(QStringLiteral("NoActiveTool"));
    overflowButton_->setFixedSize(K_TOOL_BUTTON_SIZE_DIP, K_TOOL_BUTTON_SIZE_DIP);
    overflowButton_->setCursor(Qt::PointingHandCursor);
    overflowButton_->hide();

    auto *popup = new OverflowPopup(this);
    overflowPopup_ = popup;
    overflowLayout_ = new QHBoxLayout(overflowPopup_);
    overflowLayout_->setContentsMargins(6, 6, 6, 6);
    overflowLayout_->setSpacing(4);
    popup->onHide = [this]() { restoreOverflowButtons(); };

    connect(overflowButton_, &QPushButton::clicked, this, &ToolBar::showOverflowMenu);

    initLayout();
    initFiguresLane();
    initConstraintsLane();
    initSignals();
    translate();

    stack_->setCurrentIndex(0);
    updateResponsiveVisibility();
}


// VISIBILITY
void UI::ToolBar::showAllElements() {
    reqsContainer_->show();
    figuresContainer_->show();
    show();
    updateResponsiveVisibility();
}


void UI::ToolBar::hideAllElements() {
    if (overflowPopup_) {
        overflowPopup_->hide();
    }
    if (overflowButton_) {
        overflowButton_->hide();
    }
    reqsContainer_->hide();
    figuresContainer_->hide();
    hide();
}


void UI::ToolBar::setDOF(const int value) {
    dofValue_ = value;
    if (statisticsField_) {
        statisticsField_->setText(UI::ToolBar::tr("DOF: %1").arg(dofValue_));
    }
}


void UI::ToolBar::setMode(const WorkspaceMode mode) {
    if (!stack_) {
        return;
    }

    const bool sketch = (mode == WorkspaceMode::Sketching);
    const int targetPage = sketch ? 0 : 1;

    if (stack_->currentIndex() != targetPage) {
        stack_->setCurrentIndex(targetPage);
    }

    if (statisticsSeparator_) { statisticsSeparator_->setVisible(sketch); }
    if (statisticsContainer_) { statisticsContainer_->setVisible(sketch); }

    if (overflowButton_) {
        const bool overflowHasHidden =
                sketch && !responsiveHiddenButtons_.isEmpty();
        overflowButton_->setVisible(overflowHasHidden);

        if (!sketch && overflowPopup_ && overflowPopup_->isVisible()) {
            overflowPopup_->hide();
        }
    }
}


UI::WorkspaceMode UI::ToolBar::mode() const {
    if (stack_ && stack_->currentIndex() == 1) {
        return WorkspaceMode::Appearance;
    }
    return WorkspaceMode::Sketching;
}


// EVENTS
void UI::ToolBar::wheelEvent(QWheelEvent *event) {
    event->accept();
}


void UI::ToolBar::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    updateResponsiveVisibility();
}


void UI::ToolBar::changeEvent(QEvent *e) {
    if (e && e->type() == QEvent::LanguageChange) {
        translate();
    }
    QWidget::changeEvent(e);
}


// INIT
void UI::ToolBar::initLayout() {
    mainLayout_->setContentsMargins(0, 0, 0, 0);
    mainLayout_->setSpacing(0);
    mainLayout_->addWidget(stack_, 0);
    mainLayout_->addWidget(overflowButton_, 0, Qt::AlignVCenter);
    statisticsField_ = new QLabel(this);
    statisticsField_->setObjectName(QStringLiteral("StatisticsField"));
    statisticsField_->setAlignment(Qt::AlignVCenter | Qt::AlignRight);
    figuresSlot_->setSeparatorsVisible(true);

    firstLaneWidget_->setAttribute(Qt::WA_StyledBackground, true);
    secondLaneWidget_->setAttribute(Qt::WA_StyledBackground, true);
}


// FIGURES
void UI::ToolBar::initFiguresLane() {
    constexpr int spacing = 10;

    firstLayout_->setContentsMargins(0, 0, 0, 0);
    firstLayout_->setSpacing(0);
    firstLayout_->addSpacing(spacing);

    // === PRIMITIVES ===
    pointPrimitive_ = figuresContainer_->addButton(QIcon(":/Assets/icons/primitives/point.svg"));
    configureToolButton(pointPrimitive_);
    pointPrimitive_->setObjectName("NoActiveTool");

    linePrimitive_ = figuresContainer_->addMenuButton("", lineMenu_);
    circlePrimitive_ = figuresContainer_->addMenuButton("", circleMenu_);
    arcPrimitive_ = figuresContainer_->addMenuButton("", arcMenu_);

    for (auto *btn: {linePrimitive_, circlePrimitive_, arcPrimitive_}) {
        configureToolButton(btn);
        btn->setOpenLeftClick(false);
        btn->setChange(true);
        btn->setObjectName("NoActiveTool");
    }

    cubicBezierPrimitive_ = figuresContainer_->addButton(QIcon(":/Assets/icons/primitives/beze.svg"));
    configureToolButton(cubicBezierPrimitive_);
    cubicBezierPrimitive_->setObjectName("NoActiveTool");

    constructionContainer_ = new ContainerWidget(ContainerType::Tools, Qt::Horizontal);
    constructionTool_ = constructionContainer_->addButton(QIcon(":/Assets/icons/tools/construction.svg"));
    configureToolButton(constructionTool_);
    constructionTool_->setObjectName("NoActiveTool");
    constructionTool_->setCursor(Qt::PointingHandCursor);

    // LAYOUT
    firstLayout_->addWidget(figuresSlot_);
    firstLayout_->addSpacing(spacing);

    figuresSlot_->insert(constructionContainer_);
    figuresSlot_->insert(figuresContainer_);

    stack_->addWidget(firstLaneWidget_);
}


// CONSTRAINTS
void UI::ToolBar::initConstraintsLane() {
    secondLayout_->setContentsMargins(0, 0, 0, 0);
    secondLayout_->setSpacing(0);

    reqsSlot_ = new SlotWidget({ContainerType::Tools}, Qt::Horizontal);
    figuresSlot_->insert(reqsContainer_);

    // A dedicated divider separates the constraints lane from the statistics.
    statisticsSeparator_ = new QFrame(this);
    statisticsSeparator_->setObjectName(QStringLiteral("StatisticsSeparator"));
    statisticsSeparator_->setFrameShape(QFrame::VLine);
    statisticsSeparator_->setFrameShadow(QFrame::Plain);
    statisticsSeparator_->setFixedSize(1, 28);
    mainLayout_->addWidget(statisticsSeparator_, 0, Qt::AlignVCenter);

    statisticsContainer_ = new ContainerWidget(ContainerType::Tools, Qt::Horizontal);
    statisticsContainer_->layout()->setContentsMargins(10, 0, 10, 0);
    statisticsContainer_->layout()->addWidget(statisticsField_);
    // Statistics are anchored to the right edge, outside the draggable tool slot.
    mainLayout_->addWidget(statisticsContainer_, 0, Qt::AlignVCenter);
    mainLayout_->addStretch(1);
    stack_->addWidget(secondLaneWidget_);
}


// SIGNALS
void UI::ToolBar::initSignals() {
    // CONSTRAINTS
    constraints_ = {
        {.icon = ":/Assets/icons/constraints/Distance.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Distance},
        {.icon = ":/Assets/icons/constraints/VDistance.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::VDistance},
        {.icon = ":/Assets/icons/constraints/HDistance.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::HDistance},
        {.icon = ":/Assets/icons/constraints/Angle.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Angle},
        {.icon = ":/Assets/icons/constraints/Coincident.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Coincident},
        {.icon = ":/Assets/icons/constraints/Horizontal.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Horizontal},
        {.icon = ":/Assets/icons/constraints/Vertical.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Vertical},
        {.icon = ":/Assets/icons/constraints/Parallel.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Parallel},
        {.icon = ":/Assets/icons/constraints/Perpendicular.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Perpendicular},
        {.icon = ":/Assets/icons/constraints/Tangent.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Tangent},
        {.icon = ":/Assets/icons/constraints/Equal.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Equal},
        {.icon = ":/Assets/icons/constraints/FixUnfix.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Fix},
        {.icon = ":/Assets/icons/constraints/Concentric.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Concentric},
        {.icon = ":/Assets/icons/constraints/Collinear.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Collinear},
        {.icon = ":/Assets/icons/constraints/Midpoint.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Midpoint},
        {.icon = ":/Assets/icons/constraints/Symmetric.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Symmetric},
        {.icon = ":/Assets/icons/constraints/Curvature.svg", .action = new QAction("", this), .button = nullptr, .type = ConstraintType::Curvature},
    };

    for (auto& item: constraints_) {
        auto *btn = reqsContainer_->addButton(QIcon(item.icon));
        configureToolButton(btn);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setObjectName("NoActiveTool");

        item.button = btn;

        const auto type = item.type;

        connect(btn, &QPushButton::clicked, this, [this, btn, type]() {
            setActiveTool(btn);
            emit constraintTriggered(type);
        });
    }

    // PRIMITIVES
    connect(pointPrimitive_, &QPushButton::clicked, this, [this]() {
        emit primitiveTriggered(PrimitiveType::Point);
        setActiveTool(pointPrimitive_);
    });

    connect(cubicBezierPrimitive_, &QPushButton::clicked, this, [this]() {
        emit primitiveTriggered(PrimitiveType::CubicBezier);
        setActiveTool(cubicBezierPrimitive_);
    });

    connect(constructionTool_, &QPushButton::clicked, this, [this]() {
        emit toolsTriggered(ToolsType::Construction);
        setActiveTool(constructionTool_);
    });

    // MENU BUTTONS
    auto connectMenu = [this](MenuButton *btn) {
        connect(btn, &MenuButton::leftClickedTriggered, this,
                [this, btn](const QAction *a) {
                    handlePrimitiveActionSlot(a);
                    setActiveTool(btn);
                });
    };

    connectMenu(linePrimitive_);
    connectMenu(circlePrimitive_);
    connectMenu(arcPrimitive_);

    // MENU SIGNALS
    auto connectMenuSignal = [this](const CustomMenu *menu, MenuButton *btn) {
        connect(menu, &CustomMenu::actionSelected, this,
                [this, btn](const QAction *a) {
                    handlePrimitiveActionSlot(a);
                    setActiveTool(btn);
                });
    };

    connectMenuSignal(lineMenu_, linePrimitive_);
    connectMenuSignal(circleMenu_, circlePrimitive_);
    connectMenuSignal(arcMenu_, arcPrimitive_);
    connect(lineMenu_, &CustomMenu::actionSelected, overflowPopup_, &QWidget::hide);
    connect(circleMenu_, &CustomMenu::actionSelected, overflowPopup_, &QWidget::hide);
    connect(arcMenu_, &CustomMenu::actionSelected, overflowPopup_, &QWidget::hide);
}


void UI::ToolBar::setActiveTool(const ConstraintType type) {
    for (const auto& item: constraints_) {
        if (!item.button) {
            continue;
        }

        if (item.type == type) {
            setActiveTool(item.button);
            break;
        }
    }
}


void UI::ToolBar::handlePrimitiveActionSlot(const QAction *action) {
    if (!action) { return; }

    const auto type = action->data().value<PrimitiveType>();
    emit primitiveTriggered(type);
}


// ACTIVE TOOL
void UI::ToolBar::setActiveTool(const ToolsType tool) {
    switch (tool) {
        case ToolsType::None:
        case ToolsType::Size:
            clearActiveTool();
            break;
        case ToolsType::Construction:
            setActiveTool(constructionTool_);
            break;
        default: break;
    }
}


void UI::ToolBar::setActiveTool(const PrimitiveType tool) {
    switch (tool) {
        case PrimitiveType::Point:
            setActiveTool(pointPrimitive_);
            return;
        case PrimitiveType::CubicBezier:
            setActiveTool(cubicBezierPrimitive_);
            return;
        default:
            break;
    }

    const std::pair<const CustomMenu*, MenuButton*> menus[] = {
        {lineMenu_, linePrimitive_},
        {circleMenu_, circlePrimitive_},
        {arcMenu_, arcPrimitive_},
    };
    for (const auto& [menu, button]: menus) {
        for (const auto *action: menu->actions()) {
            if (!action->isSeparator() && action->data().value<PrimitiveType>() == tool) {
                button->applyAction(action);
                setActiveTool(button);
                return;
            }
        }
    }
}


void UI::ToolBar::takeOffHint() {
    for (auto *btn: hints_) {
        if (!btn) {
            continue;
        }

        if (btn->objectName() != "ActiveTool") {
            btn->setObjectName("NoActiveTool");
        }

        btn->style()->unpolish(btn);
        btn->style()->polish(btn);
    }

    hints_.clear();
}


void UI::ToolBar::clearActiveTool() {
    if (!activeTool_) {
        return;
    }

    activeTool_->setObjectName("NoActiveTool");
    activeTool_->style()->unpolish(activeTool_);
    activeTool_->style()->polish(activeTool_);
    activeTool_->update();

    activeTool_ = nullptr;
    update();
}


void UI::ToolBar::addHintButton(QPushButton *button) {
    if (!button || hints_.contains(button)) {
        return;
    }
    button->setObjectName("HintConstraint");
    hints_.push_back(button);
    button->style()->unpolish(button);
    button->style()->polish(button);
    button->update();
}


void UI::ToolBar::setHintTool(const ToolsType tool) { setHintTools(QVector<ToolsType>{tool}); }
void UI::ToolBar::setHintTool(const PrimitiveType tool) { setHintTools(QVector<PrimitiveType>{tool}); }
void UI::ToolBar::setHintTool(const ConstraintType tool) { setHintTools(QVector<ConstraintType>{tool}); }


void UI::ToolBar::setHintTools(const QVector<ToolsType>& tools) {
    takeOffHint();
    for (const auto tool: tools) {
        if (tool == ToolsType::Construction) {
            addHintButton(constructionTool_);
        }
    }
}


void UI::ToolBar::setHintTools(const QVector<PrimitiveType>& tools) {
    takeOffHint();
    for (const auto tool: tools) {
        switch (tool) {
            case PrimitiveType::Point:
                addHintButton(pointPrimitive_);
                break;
            case PrimitiveType::CubicBezier:
                addHintButton(cubicBezierPrimitive_);
                break;
            case PrimitiveType::Line:
                addHintButton(linePrimitive_);
                break;
            case PrimitiveType::CircleByRadius:
            case PrimitiveType::CircleByDiameter:
            case PrimitiveType::CircleByTwoPoints:
            case PrimitiveType::CircleByThreePoints:
            case PrimitiveType::CircleTangentTwoLines:
            case PrimitiveType::CircleTangentThreeLines:
                addHintButton(circlePrimitive_);
                break;
            case PrimitiveType::ArcByRadius:
            case PrimitiveType::ArcByDiameter:
                addHintButton(arcPrimitive_);
                break;
            case PrimitiveType::Polyline:
                break;
            case PrimitiveType::ArcThreePoints:
                break;
        }
    }
}


void UI::ToolBar::setHintTools(const QVector<ConstraintType>& tools) {
    takeOffHint();
    for (const auto tool: tools) {
        for (const auto& item: constraints_) {
            if (item.type == tool) {
                addHintButton(item.button);
                break;
            }
        }
    }
}


void UI::ToolBar::setHintAllTools() {
    takeOffHint();
    addHintButton(pointPrimitive_);
    addHintButton(linePrimitive_);
    addHintButton(circlePrimitive_);
    addHintButton(arcPrimitive_);
    addHintButton(cubicBezierPrimitive_);
    addHintButton(constructionTool_);
    for (const auto& item: constraints_) {
        addHintButton(item.button);
    }
}


void UI::ToolBar::setHintConstraintTools(const QVector<ConstraintType>& vecTools) {
    setHintTools(vecTools);
}


void UI::ToolBar::setActiveTool(QPushButton *tool) {
    if (activeTool_ == tool) {
        return;
    }


    takeOffHint();

    clearActiveTool();

    activeTool_ = tool;
    tool->setObjectName("ActiveTool");

    tool->style()->unpolish(tool);
    tool->style()->polish(tool);
    tool->update();

    update();
}


// RESPONSIVE TOOLBAR
void UI::ToolBar::setButtonVisibleAnimated(QPushButton *button, bool visible) {
    if (!button) {
        return;
    }

    // Ignore repeated resize events while the button is already moving
    // towards the requested state.
    if (visibilityTargets_.contains(button) && visibilityTargets_.value(button) == visible) {
        const auto animation = visibilityAnimations_.value(button, nullptr);
        if (animation && animation->state() == QAbstractAnimation::Running) {
            return;
        }
        if (button->isHidden() == !visible) {
            return;
        }
    }

    auto *effect = qobject_cast<QGraphicsOpacityEffect*>(button->graphicsEffect());
    if (!effect) {
        effect = new QGraphicsOpacityEffect(button);
        effect->setOpacity(button->isVisible() ? 1.0 : 0.0);
        button->setGraphicsEffect(effect);
    }

    auto *animation = visibilityAnimations_.value(button, nullptr);
    if (!animation) {
        animation = new QPropertyAnimation(effect, "opacity", this);
        animation->setDuration(150);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        visibilityAnimations_.insert(button, animation);
        connect(animation, &QPropertyAnimation::finished, this, [this, button, effect]() {
            if (const bool shouldBeVisible = visibilityTargets_.value(button, true); !shouldBeVisible) {
                button->hide();
            }
            effect->setOpacity(1.0);
        });
    } else {
        animation->stop();
    }

    visibilityTargets_.insert(button, visible);
    if (visible && button->isHidden()) {
        effect->setOpacity(0.0);
        button->show();
    }

    animation->setStartValue(effect->opacity());
    animation->setEndValue(visible ? 1.0 : 0.0);
    animation->start();
}


void UI::ToolBar::restoreOverflowButtons() {
    if (overflowOrigins_.isEmpty()) {
        return;
    }

    const auto origins = overflowOrigins_;
    overflowOrigins_.clear();
    while (overflowLayout_ && overflowLayout_->count()) {
        QLayoutItem *item = overflowLayout_->takeAt(0);
        delete item;
    }

    QList<QPushButton*> buttons = origins.keys();
    std::sort(buttons.begin(), buttons.end(), [&origins](const QPushButton *lhs, const QPushButton *rhs) {
        const auto leftOrigin = origins.value(const_cast<QPushButton*>(lhs));
        const auto rightOrigin = origins.value(const_cast<QPushButton*>(rhs));
        if (leftOrigin.first != rightOrigin.first) {
            return reinterpret_cast<quintptr>(leftOrigin.first) < reinterpret_cast<quintptr>(rightOrigin.first);
        }
        return leftOrigin.second < rightOrigin.second;
    });

    for (auto *button: buttons) {
        const auto origin = origins.value(button);
        auto *container = origin.first;
        const int index = origin.second;
        if (!button || !container || !container->layout()) {
            continue;
        }
        button->setParent(container);
        auto *boxLayout = qobject_cast<QBoxLayout*>(container->layout());
        if (boxLayout) {
            boxLayout->insertWidget(qBound(0, index, boxLayout->count()), button, 0, Qt::AlignCenter);
        }
        button->hide();
    }
}


void UI::ToolBar::showOverflowMenu() {
    if (!overflowPopup_ || responsiveHiddenButtons_.isEmpty()) {
        return;
    }

    restoreOverflowButtons();


    const QList<QPushButton*> displayOrder = {
        pointPrimitive_, linePrimitive_, circlePrimitive_, arcPrimitive_,
        cubicBezierPrimitive_, constructionTool_
    };
    auto orderedButtons = displayOrder;
    for (const auto& item: constraints_) {
        orderedButtons.push_back(item.button);
    }

    // Capture every original index before removing anything from the layouts.
    for (auto *button: orderedButtons) {
        if (!button || !responsiveHiddenButtons_.contains(button)) {
            continue;
        }
        auto *container = qobject_cast<ContainerWidget*>(button->parentWidget());
        if (!container || !container->layout()) {
            continue;
        }
        if (const int index = container->layout()->indexOf(button); index >= 0) {
            overflowOrigins_.insert(button, qMakePair(container, index));
        }
    }

    for (auto *button: orderedButtons) {
        if (!button || !overflowOrigins_.contains(button)) {
            continue;
        }
        const auto *container = overflowOrigins_.value(button).first;
        container->layout()->removeWidget(button);
        button->setParent(overflowPopup_);
        overflowLayout_->addWidget(button, 0, Qt::AlignCenter);
        button->show();

        connect(button, &QPushButton::clicked, overflowPopup_, &QWidget::hide, Qt::UniqueConnection);
        if (auto *menuButton = qobject_cast<MenuButton*>(button)) {
            connect(menuButton, &MenuButton::leftClickedTriggered,
                    overflowPopup_, &QWidget::hide, Qt::UniqueConnection);
        }
    }

    if (overflowLayout_->count() == 0) {
        restoreOverflowButtons();
        return;
    }

    const QPoint globalPosition = overflowButton_->mapToGlobal(QPoint(0, overflowButton_->height()));
    overflowPopup_->adjustSize();
    overflowPopup_->move(globalPosition);
    overflowPopup_->show();
}


void UI::ToolBar::updateResponsiveVisibility() {
    if (!pointPrimitive_ || !statisticsContainer_ || !statisticsSeparator_ || !stack_) {
        return;
    }

    if (overflowPopup_ && overflowPopup_->isVisible()) {
        overflowPopup_->hide();
    }

    // Buttons are removed from right to left. The first items in this list
    // are the first ones to disappear when the available area gets smaller.
    const QList<QPushButton*> hideOrder = {
        constraints_.size() > 16 ? constraints_[16].button : nullptr,
        constraints_.size() > 15 ? constraints_[15].button : nullptr,
        constraints_.size() > 14 ? constraints_[14].button : nullptr,
        constraints_.size() > 13 ? constraints_[13].button : nullptr,
        constraints_.size() > 12 ? constraints_[12].button : nullptr,
        constraints_.size() > 11 ? constraints_[11].button : nullptr,
        constraints_.size() > 10 ? constraints_[10].button : nullptr,
        constraints_.size() > 9 ? constraints_[9].button : nullptr,
        constraints_.size() > 8 ? constraints_[8].button : nullptr,
        constraints_.size() > 7 ? constraints_[7].button : nullptr,
        constraints_.size() > 6 ? constraints_[6].button : nullptr,
        constraints_.size() > 5 ? constraints_[5].button : nullptr,
        constraints_.size() > 4 ? constraints_[4].button : nullptr,
        constraints_.size() > 3 ? constraints_[3].button : nullptr,
        constraints_.size() > 2 ? constraints_[2].button : nullptr,
        constraints_.size() > 1 ? constraints_[1].button : nullptr,
        constraints_.size() > 0 ? constraints_[0].button : nullptr,
        cubicBezierPrimitive_, arcPrimitive_, circlePrimitive_, linePrimitive_, pointPrimitive_
    };

    constexpr int buttonWidth = K_TOOL_BUTTON_SIZE_DIP;
    constexpr int buttonSpacing = 4;
    constexpr int separatorWidth = 17;
    constexpr int outerSpacing = 10;
    constexpr int restoreHysteresis = 14;

    // The statistics width is measured from the real widget, not estimated
    // with a hard-coded constant. Its sizeHint includes the 10 px left inset.
    const int statisticsWidth = statisticsContainer_->sizeHint().width();
    const int dividerWidth = statisticsSeparator_->sizeHint().width();
    const int availableApplicationsWidth = qMax(0, width() - statisticsWidth - dividerWidth);

    // Work out the target set independently from the currently animated
    // visibility, so consecutive resize events cannot make buttons flicker.
    QSet<QPushButton*> hiddenButtons;
    auto requiredWidth = [&]() {
        int visibleButtons = 0;
        const QList<QPushButton*> allButtons = {
            pointPrimitive_, linePrimitive_, circlePrimitive_, arcPrimitive_,
            cubicBezierPrimitive_, constructionTool_
        };
        for (auto *button: allButtons) {
            if (button && !hiddenButtons.contains(button)) {
                ++visibleButtons;
            }
        }
        for (const auto& item: constraints_) {
            if (item.button && !hiddenButtons.contains(item.button)) {
                ++visibleButtons;
            }
        }
        const int groupSpacing = qMax(0, visibleButtons - 3) * buttonSpacing;
        return visibleButtons * buttonWidth + groupSpacing + 3 * separatorWidth + outerSpacing;
    };

    auto totalRequiredWidth = [&]() {
        return requiredWidth() + (hiddenButtons.isEmpty() ? 0 : K_TOOL_BUTTON_SIZE_DIP + buttonSpacing);
    };

    int targetWidth = totalRequiredWidth();
    for (auto *button: hideOrder) {
        if (targetWidth <= availableApplicationsWidth) {
            break;
        }
        if (button && !hiddenButtons.contains(button)) {
            hiddenButtons.insert(button);
            targetWidth = totalRequiredWidth();
        }
    }

    // Restore in the reverse order, but only when the complete resulting
    // toolbar (including the measured statistics area) still fits.
    for (auto it = hideOrder.crbegin(); it != hideOrder.crend(); ++it) {
        auto *button = *it;
        if (!button || !hiddenButtons.contains(button)) {
            continue;
        }
        hiddenButtons.remove(button);
        if (totalRequiredWidth() + restoreHysteresis > availableApplicationsWidth) {
            hiddenButtons.insert(button);
            break;
        }
    }

    responsiveHiddenButtons_ = hiddenButtons;
    overflowButton_->setVisible(!hiddenButtons.isEmpty());

    for (auto *button: hideOrder) {
        if (button) {
            setButtonVisibleAnimated(button, !hiddenButtons.contains(button));
        }
    }
}


// TRANSLATE
void UI::ToolBar::translate() const {
    if (pointPrimitive_) {
        pointPrimitive_->setToolTip(UI::ToolBar::tr("Point"));
    }
    if (cubicBezierPrimitive_) {
        cubicBezierPrimitive_->setToolTip(UI::ToolBar::tr("CubicBezier"));
    }
    if (constructionTool_) {
        constructionTool_->setToolTip(UI::ToolBar::tr("Construction"));
    }
    if (statisticsField_) {
        statisticsField_->setToolTip(UI::ToolBar::tr("Statistics"));
        statisticsField_->setText(UI::ToolBar::tr("DOF: %1").arg(dofValue_));
    }
    if (overflowButton_) {
        overflowButton_->setToolTip(UI::ToolBar::tr("More tools"));
    }

    // CONSTRAINTS
    if (constraints_.size() >= 15) {
        constraints_[0].button->setToolTip(UI::ToolBar::tr("Distance"));
        constraints_[1].button->setToolTip(UI::ToolBar::tr("Vertical Distance"));
        constraints_[2].button->setToolTip(UI::ToolBar::tr("Horizontal Distance"));
        constraints_[3].button->setToolTip(UI::ToolBar::tr("Angle"));
        constraints_[4].button->setToolTip(UI::ToolBar::tr("Coincident"));
        constraints_[5].button->setToolTip(UI::ToolBar::tr("Horizontal"));
        constraints_[6].button->setToolTip(UI::ToolBar::tr("Vertical"));
        constraints_[7].button->setToolTip(UI::ToolBar::tr("Parallel"));
        constraints_[8].button->setToolTip(UI::ToolBar::tr("Perpendicular"));
        constraints_[9].button->setToolTip(UI::ToolBar::tr("Tangent"));
        constraints_[10].button->setToolTip(UI::ToolBar::tr("Equal"));
        constraints_[11].button->setToolTip(UI::ToolBar::tr("FixUnfix"));
        constraints_[12].button->setToolTip(UI::ToolBar::tr("Concentric"));
        constraints_[13].button->setToolTip(UI::ToolBar::tr("Collinear"));
        constraints_[14].button->setToolTip(UI::ToolBar::tr("Midpoint"));
        constraints_[15].button->setToolTip(UI::ToolBar::tr("Symmetric"));
        constraints_[16].button->setToolTip(UI::ToolBar::tr("Curvature"));
    }
}


QLabel* UI::ToolBar::getStatisticsField() const { return statisticsField_; }
