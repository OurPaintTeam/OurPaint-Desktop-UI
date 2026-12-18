#include "BaseFramelessPanel.h"

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"
#ifndef OURPAINT_WASM
#include "../../Windows/Chrome/FramelessBehavior.h"
#endif

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QPainter>
#include <QRegion>
#include <QResizeEvent>
#include <QShowEvent>
#include <QToolButton>
#include <QVBoxLayout>

UI::BaseFramelessPanel::BaseFramelessPanel(const TextId title, QWidget *parent)
    : QWidget(parent, Qt::Tool | Qt::FramelessWindowHint) {
#ifndef OURPAINT_WASM
    framelessBehavior_ = new FramelessBehavior(this, FramelessBehavior::ResizeMode::Manual,
                                               false, Metrics::FRAMELESS_PANEL_RESIZE_BORDER, this);
    setMouseTracking(true);
#endif
    setWidgetName(*this, WidgetName::BaseFramelessPanel);
    setProperty("uiFramelessPanel", true);
    setAttribute(Qt::WA_TranslucentBackground);
    setMinimumSize(Metrics::FRAMELESS_PANEL_MINIMUM_WIDTH, Metrics::FRAMELESS_PANEL_MINIMUM_HEIGHT);
    resize(Metrics::FRAMELESS_PANEL_DEFAULT_WIDTH, Metrics::FRAMELESS_PANEL_DEFAULT_HEIGHT);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(Metrics::FRAMELESS_PANEL_LAYOUT_INSET,
                                   Metrics::FRAMELESS_PANEL_LAYOUT_INSET,
                                   Metrics::FRAMELESS_PANEL_LAYOUT_INSET,
                                   Metrics::FRAMELESS_PANEL_LAYOUT_INSET);
    mainLayout->setSpacing(Metrics::ZERO_SPACING);

    titleBar_ = new QWidget(this);
    setWidgetName(*titleBar_, WidgetName::PanelTitleBar);
    titleBar_->setFixedHeight(Metrics::FRAMELESS_PANEL_TITLE_BAR_HEIGHT);
    auto *titleLayout = new QHBoxLayout(titleBar_);
    titleLayout->setContentsMargins(Metrics::FRAMELESS_PANEL_TITLE_LEFT_INSET, Metrics::ZERO_INSET,
                                    Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    titleLayout->setSpacing(Metrics::FRAMELESS_PANEL_TITLE_SPACING);

    titleLabel_ = new QLabel(titleBar_);
    setWidgetName(*titleLabel_, WidgetName::PanelTitle);
    titleLabel_->setAttribute(Qt::WA_TransparentForMouseEvents);
    titleLabel_->setFont(AppTheme::font(TypographyRole::SectionTitle));
    TranslationManager::instance().registerLabel(*titleLabel_, title);
    titleLayout->addWidget(titleLabel_, 1);

    closeButton_ = new ToolButton(ButtonName::CloseWindow, titleBar_);
    setWidgetName(*closeButton_, WidgetName::PanelCloseButton);
    closeButton_->setFixedSize(Metrics::FRAMELESS_PANEL_CLOSE_BUTTON_SIZE,
                               Metrics::FRAMELESS_PANEL_CLOSE_BUTTON_SIZE);
    closeButton_->setIconSize(QSize(Metrics::ICON_SIZE, Metrics::ICON_SIZE));
    closeButton_->setFocusPolicy(Qt::NoFocus);
    titleLayout->addWidget(closeButton_);
    connect(closeButton_, &QToolButton::clicked, this, &QWidget::close);

    mainLayout->addWidget(titleBar_);
    auto *titleSeparator = new QFrame(this);
    setWidgetName(*titleSeparator, WidgetName::PanelTitleSeparator);
    titleSeparator->setFrameShape(QFrame::HLine);
    titleSeparator->setFrameShadow(QFrame::Plain);
    titleSeparator->setFixedHeight(Metrics::FRAMELESS_PANEL_SEPARATOR_HEIGHT);
    titleSeparator->setForegroundRole(QPalette::Midlight);
    mainLayout->addWidget(titleSeparator);

    auto *centralWidget = new QWidget(this);
    setWidgetName(*centralWidget, WidgetName::PanelCentralWidget);
    centralLayout_ = new QVBoxLayout(centralWidget);
    centralLayout_->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                       Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    centralLayout_->setSpacing(Metrics::ZERO_SPACING);
    mainLayout->addWidget(centralWidget, 1);

#ifndef OURPAINT_WASM
    framelessBehavior_->setChromeProvider([this]() { return this; });
    framelessBehavior_->setMoveArea(titleBar_);
#endif
}

QVBoxLayout *UI::BaseFramelessPanel::centralLayout() const {
    return centralLayout_;
}

#ifndef OURPAINT_WASM
void UI::BaseFramelessPanel::setResizeEnabled(const bool enabled) {
    framelessBehavior_->setResizeEnabled(enabled);
}

bool UI::BaseFramelessPanel::isResizeEnabled() const {
    return framelessBehavior_->isResizeEnabled();
}

UI::IWindowChrome::HitTest UI::BaseFramelessPanel::hitTest(const QPoint& posInWindow) const {
    if (!titleBar_) {
        return HitTest::None;
    }
    const QPoint local = mapFrom(window(), posInWindow);
    if (!titleBar_->geometry().contains(local)) {
        return HitTest::None;
    }
    const QWidget *target = childAt(local);
    if (target && closeButton_ && (target == closeButton_ || closeButton_->isAncestorOf(target))) {
        return HitTest::Client;
    }
    return HitTest::Caption;
}

void UI::BaseFramelessPanel::toggleMaximized() {
}

void UI::BaseFramelessPanel::setMaximizeHovered(const bool hovered) {
    static_cast<void>(hovered);
}

void UI::BaseFramelessPanel::setMaximizedState(const bool isMaximized) {
    static_cast<void>(isMaximized);
}

#endif
void UI::BaseFramelessPanel::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(AppTheme::currentPalette().panelBorder);
    painter.setBrush(AppTheme::currentPalette().panelBackground);
    painter.drawRoundedRect(rect().adjusted(Metrics::ONE_PIXEL, Metrics::ONE_PIXEL,
                                            -Metrics::ONE_PIXEL, -Metrics::ONE_PIXEL),
                            Metrics::FRAMELESS_PANEL_RADIUS, Metrics::FRAMELESS_PANEL_RADIUS);
}

void UI::BaseFramelessPanel::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
#ifdef Q_OS_LINUX
    setMask(QRegion(rect()));
#endif
}

void UI::BaseFramelessPanel::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
#ifdef Q_OS_LINUX
    setMask(QRegion(rect()));
#endif
#ifndef OURPAINT_WASM
    framelessBehavior_->handleShowEvent();
#endif
}

#ifndef OURPAINT_WASM
void UI::BaseFramelessPanel::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    framelessBehavior_->handleChangeEvent(event);
}

bool UI::BaseFramelessPanel::nativeEvent(const QByteArray& eventType, void *message, qintptr *result) {
    if (framelessBehavior_->handleNativeEvent(eventType, message, result)) {
        return true;
    }
    return QWidget::nativeEvent(eventType, message, result);
}
#endif
