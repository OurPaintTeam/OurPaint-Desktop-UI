#include "WindowTitleBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>

#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/WindowMetrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"

UI::WindowTitleBar::WindowTitleBar(QWidget *parent) : QWidget(parent) {
    setWidgetName(*this, WidgetName::WindowTitleBar);
    setFixedHeight(Metrics::Window::TITLE_BAR_HEIGHT);
    setAutoFillBackground(false);

    mainLayout_ = new QHBoxLayout(this);
    mainLayout_->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET);
    mainLayout_->setSpacing(Metrics::Geometry::ZERO_SPACING);
    leftLayout_ = new QHBoxLayout;
    leftLayout_->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET);
    leftLayout_->setSpacing(Metrics::Window::TITLE_BAR_BUTTON_SPACING);
    rightLayout_ = new QHBoxLayout;
    rightLayout_->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                     Metrics::Geometry::ZERO_INSET);
    rightLayout_->setSpacing(Metrics::Geometry::ZERO_SPACING);
    mainLayout_->addLayout(leftLayout_);
    leftSpacer_ = new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum);
    mainLayout_->addItem(leftSpacer_);
    mainLayout_->addLayout(rightLayout_);

    title_ = new QLabel(this);
    setWidgetName(*title_, WidgetName::WindowTitle);
    title_->setTextFormat(Qt::PlainText);
    title_->setAttribute(Qt::WA_TransparentForMouseEvents);
    title_->setContentsMargins(Metrics::Window::TITLE_BAR_LEFT_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                               Metrics::Geometry::ZERO_INSET);
    title_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    leftLayout_->addWidget(title_, 1);

#ifndef OURPAINT_WASM
    const auto addButton = [this](ButtonName name) {
        auto *button = new ToolButton(name, this);
        button->setFixedSize(Metrics::Window::WINDOW_BUTTON_WIDTH, Metrics::Window::TITLE_BAR_HEIGHT);
        button->setFocusPolicy(Qt::NoFocus);
        button->setProperty("uiSquareButton", true);
        rightLayout_->addWidget(button);
        return button;
    };
    auto *minimizeButton = addButton(ButtonName::MinimizeWindow);
    maximizeButton_ = addButton(ButtonName::MaximizeWindow);
    auto *closeButton = addButton(ButtonName::CloseWindow);
    connect(minimizeButton, &ToolButton::clicked, this, [this]() { window()->showMinimized(); });
    connect(maximizeButton_, &ToolButton::clicked, this, &WindowTitleBar::toggleMaximized);
    connect(closeButton, &ToolButton::clicked, this, [this]() { window()->close(); });
#endif
}

QHBoxLayout *UI::WindowTitleBar::leftLayout() const { return leftLayout_; }

QHBoxLayout *UI::WindowTitleBar::rightLayout() const { return rightLayout_; }

void UI::WindowTitleBar::setLeftLayoutExpanding(const bool expanding) {
    if (expanding) {
        if (leftSpacer_) {
            mainLayout_->removeItem(leftSpacer_);
            delete leftSpacer_;
            leftSpacer_ = nullptr;
        }
        mainLayout_->setStretch(0, 1);
        return;
    }
    mainLayout_->setStretch(0, 0);
    if (!leftSpacer_) {
        leftSpacer_ = new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum);
        mainLayout_->insertItem(1, leftSpacer_);
    }
}

void UI::WindowTitleBar::clearTitle() {
    if (!title_) {
        return;
    }
    disconnect(titleConnection_);
    leftLayout_->removeWidget(title_);
    delete title_;
    title_ = nullptr;
}

void UI::WindowTitleBar::setStaticTitle(const TextId textId) {
    if (!title_) {
        return;
    }
    followsWindowTitle_ = false;
    disconnect(titleConnection_);
    TranslationManager::instance().registerLabel(*title_, textId);
    title_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

void UI::WindowTitleBar::setTitleText(const QString &title) {
    if (!title_) {
        return;
    }
    followsWindowTitle_ = false;
    disconnect(titleConnection_);
    title_->setText(title);
    title_->setAccessibleName(title);
    title_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

UI::IWindowChrome::HitTest UI::WindowTitleBar::hitTest(const QPoint &posInWindow) const {
    const QPoint local = mapFrom(window(), posInWindow);
    if (!rect().contains(local)) {
        return HitTest::None;
    }
    QWidget *child = childAt(local);
    if (!child) {
        return HitTest::Caption;
    }
    QWidget *target = child;
    while (QWidget *descendant = target->childAt(target->mapFrom(this, local))) {
        target = descendant;
    }
    if (maximizeButton_ && target == maximizeButton_) {
        return HitTest::Maximize;
    }
    if (target == child && child->property("uiCaptionPassthrough").toBool()) {
        return HitTest::Caption;
    }
    return HitTest::Client;
}

void UI::WindowTitleBar::toggleMaximized() {
#ifndef OURPAINT_WASM
    if (window()->isMaximized()) {
        window()->showNormal();
    } else {
        window()->showMaximized();
    }
#endif
}

void UI::WindowTitleBar::setMaximizeHovered(const bool hovered) {
    if (maximizeButton_) {
        maximizeButton_->setNativeHover(hovered);
    }
}

void UI::WindowTitleBar::setMaximizedState(const bool maximized) {
    if (!maximizeButton_) {
        return;
    }
    const auto name = maximized ? ButtonName::RestoreWindow : ButtonName::MaximizeWindow;
    if (maximizeButton_->buttonName() != name) {
        maximizeButton_->setButtonName(name);
    }
}

void UI::WindowTitleBar::mouseDoubleClickEvent(QMouseEvent *event) {
#ifndef OURPAINT_WASM
    if (event->button() == Qt::LeftButton) {
        toggleMaximized();
        event->accept();
        return;
    }
#endif
    QWidget::mouseDoubleClickEvent(event);
}

void UI::WindowTitleBar::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    auto *host = window();
    if (title_ && followsWindowTitle_) {
        title_->setText(host->windowTitle());
        titleConnection_ = connect(host, &QWidget::windowTitleChanged, title_, &QLabel::setText, Qt::UniqueConnection);
    }
}

void UI::WindowTitleBar::hideEvent(QHideEvent *event) {
    disconnect(titleConnection_);
    setMaximizeHovered(false);
    QWidget::hideEvent(event);
}
