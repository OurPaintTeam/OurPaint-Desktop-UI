#include "ConstraintToolTipPanel.h"

#include "../../Actions/ActionCatalog.h"
#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"
#include "../../Resources/ResourceInitializer.h"

#include <QEnterEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QIcon>
#include <QMovie>
#include <QPainter>
#include <QScreen>
#include <QTimer>
#include <QVBoxLayout>

UI::ConstraintToolTipPanel::ConstraintToolTipPanel(QWidget *parent)
    : QWidget(parent, Qt::ToolTip | Qt::FramelessWindowHint) {
    initializeResources();
    setWidgetName(*this, WidgetName::ConstraintToolTipPanel);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setMouseTracking(true);
    setFixedSize(Metrics::CONSTRAINT_TOOLTIP_WIDTH, Metrics::CONSTRAINT_TOOLTIP_HEIGHT);

    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(Metrics::ITEM_SPACING + Metrics::FOUR_PIXELS,
                                  Metrics::ITEM_SPACING + Metrics::FOUR_PIXELS,
                                  Metrics::ITEM_SPACING + Metrics::FOUR_PIXELS,
                                  Metrics::ITEM_SPACING + Metrics::FOUR_PIXELS);
    mainLayout->setSpacing(Metrics::ITEM_SPACING + Metrics::FOUR_PIXELS);

    animationLabel_ = new QLabel(this);
    setWidgetName(*animationLabel_, WidgetName::ConstraintToolTipPreview);
    animationLabel_->setFixedSize(Metrics::CONSTRAINT_TOOLTIP_PREVIEW_WIDTH,
                                  Metrics::CONSTRAINT_TOOLTIP_PREVIEW_HEIGHT);
    animationLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(animationLabel_);

    auto *textLayout = new QVBoxLayout;
    textLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                   Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    textLayout->setSpacing(Metrics::ITEM_SPACING);

    nameLabel_ = new QLabel(this);
    setWidgetName(*nameLabel_, WidgetName::ConstraintToolTipName);
    nameLabel_->setFont(AppTheme::font(TypographyRole::SectionTitle));
    nameLabel_->setWordWrap(true);
    nameLabel_->setTextFormat(Qt::PlainText);
    textLayout->addWidget(nameLabel_);

    descriptionLabel_ = new QLabel(this);
    setWidgetName(*descriptionLabel_, WidgetName::ConstraintToolTipDescription);
    descriptionLabel_->setFont(AppTheme::font(TypographyRole::Body));
    descriptionLabel_->setWordWrap(true);
    descriptionLabel_->setTextFormat(Qt::PlainText);
    descriptionLabel_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    textLayout->addWidget(descriptionLabel_, 1);

    shortcutTitleLabel_ = new QLabel(this);
    setWidgetName(*shortcutTitleLabel_, WidgetName::ConstraintToolTipShortcutTitle);
    TranslationManager::instance().registerLabel(*shortcutTitleLabel_, TextId::ConstraintShortcut);
    shortcutTitleLabel_->setFont(AppTheme::font(TypographyRole::ToolTip));
    textLayout->addWidget(shortcutTitleLabel_);

    shortcutValueLabel_ = new QLabel(this);
    setWidgetName(*shortcutValueLabel_, WidgetName::ConstraintToolTipShortcutValue);
    shortcutValueLabel_->setFont(AppTheme::font(TypographyRole::ToolTip));
    textLayout->addWidget(shortcutValueLabel_);

    mainLayout->addLayout(textLayout, 1);
    updateShortcutColors();

    hideTimer_ = new QTimer(this);
    hideTimer_->setSingleShot(true);
    hideTimer_->setInterval(Metrics::CONSTRAINT_TOOLTIP_HIDE_DELAY_MS);
    connect(hideTimer_, &QTimer::timeout, this, &QWidget::hide);
}

void UI::ConstraintToolTipPanel::showFor(const ConstraintType constraint, QWidget *anchor) {
    if (!anchor) {
        return;
    }
    constraint_ = constraint;
    updateContent();
    updatePosition(anchor);
    cancelHide();
    show();
    raise();
}

void UI::ConstraintToolTipPanel::showForMenuAction(const ConstraintType constraint,
                                                   const QRect& menuGlobalRect,
                                                   const QRect& actionGlobalRect) {
    constraint_ = constraint;
    updateContent();
    updateMenuActionPosition(menuGlobalRect, actionGlobalRect);
    cancelHide();
    show();
    raise();
}

void UI::ConstraintToolTipPanel::scheduleHide() {
    hideTimer_->start();
}

void UI::ConstraintToolTipPanel::cancelHide() {
    hideTimer_->stop();
}

void UI::ConstraintToolTipPanel::enterEvent(QEnterEvent *event) {
    cancelHide();
    QWidget::enterEvent(event);
}

void UI::ConstraintToolTipPanel::leaveEvent(QEvent *event) {
    scheduleHide();
    QWidget::leaveEvent(event);
}

void UI::ConstraintToolTipPanel::hideEvent(QHideEvent *event) {
    cancelHide();
    if (movie_) {
        movie_->stop();
    }
    QWidget::hideEvent(event);
}

void UI::ConstraintToolTipPanel::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(AppTheme::currentPalette().panelBorder);
    painter.setBrush(AppTheme::currentPalette().panelBackground);
    painter.drawRoundedRect(rect().adjusted(Metrics::ONE_PIXEL, Metrics::ONE_PIXEL,
                                            -Metrics::ONE_PIXEL, -Metrics::ONE_PIXEL), Metrics::MENU_RADIUS, Metrics::MENU_RADIUS);
}

void UI::ConstraintToolTipPanel::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        updateContent();
    } else if (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::StyleChange) {
        updateShortcutColors();
    }
}

void UI::ConstraintToolTipPanel::updateShortcutColors() {
    auto palette = shortcutTitleLabel_->palette();
    palette.setColor(QPalette::WindowText, AppTheme::currentPalette().accent);
    shortcutTitleLabel_->setPalette(palette);

    palette = shortcutValueLabel_->palette();
    palette.setColor(QPalette::WindowText, AppTheme::currentPalette().secondaryText);
    shortcutValueLabel_->setPalette(palette);
}

void UI::ConstraintToolTipPanel::updateContent() {
    nameLabel_->setText(displayName(constraint_));
    descriptionLabel_->setText(constraintDescription(constraint_));
    shortcutValueLabel_->setText(constraintShortcutLabel(constraint_));

    if (movie_) {
        animationLabel_->setMovie(nullptr);
        movie_->stop();
        delete movie_;
        movie_ = nullptr;
    }
    animationLabel_->clear();

    auto *movie = new QMovie(videoResourcePath(constraint_), QByteArrayLiteral("gif"), this);
    if (movie->isValid()) {
        movie->setScaledSize(QSize(Metrics::CONSTRAINT_TOOLTIP_PREVIEW_WIDTH,
                                Metrics::CONSTRAINT_TOOLTIP_PREVIEW_HEIGHT));
        movie_ = movie;
        animationLabel_->setMovie(movie_);
        movie_->start();
    } else {
        delete movie;
        animationLabel_->setPixmap(QIcon(iconResourcePath(constraint_)).pixmap(Metrics::CONSTRAINT_TOOLTIP_ICON_SIZE, Metrics::CONSTRAINT_TOOLTIP_ICON_SIZE));
    }
}

void UI::ConstraintToolTipPanel::updatePosition(QWidget *anchor) {
    const QPoint anchorBottomLeft = anchor->mapToGlobal(QPoint(Metrics::ZERO_COORDINATE, anchor->height()));
    QPoint targetPosition = anchorBottomLeft + QPoint(Metrics::ZERO_COORDINATE, Metrics::CONSTRAINT_TOOLTIP_OFFSET);
    QScreen *screen = QGuiApplication::screenAt(anchor->mapToGlobal(anchor->rect().center()));
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    if (screen) {
        const QRect bounds = screen->availableGeometry();
        if (targetPosition.x() + width() > bounds.right()) {
            targetPosition.setX(bounds.right() - width());
        }
        targetPosition.setX(qMax(bounds.left(), targetPosition.x()));
        if (targetPosition.y() + height() > bounds.bottom()) {
            targetPosition.setY(anchor->mapToGlobal(QPoint(Metrics::ZERO_INSET, Metrics::ZERO_INSET)).y() - height() - Metrics::CONSTRAINT_TOOLTIP_OFFSET);
        }
        targetPosition.setY(qMax(bounds.top(), targetPosition.y()));
    }
    move(targetPosition);
}

void UI::ConstraintToolTipPanel::updateMenuActionPosition(const QRect& menuGlobalRect,
                                                          const QRect& actionGlobalRect) {
    QPoint targetPosition(menuGlobalRect.right() + Metrics::CONSTRAINT_TOOLTIP_OFFSET,
                          actionGlobalRect.center().y() - height() / Metrics::VERTICAL_CENTER_DIVISOR);
    QScreen *screen = QGuiApplication::screenAt(actionGlobalRect.center());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    if (screen) {
        const QRect bounds = screen->availableGeometry();
        if (targetPosition.x() + width() > bounds.right()) {
            targetPosition.setX(menuGlobalRect.left() - width() - Metrics::CONSTRAINT_TOOLTIP_OFFSET);
        }
        targetPosition.setX(qBound(bounds.left(), targetPosition.x(), bounds.right() - width()));
        targetPosition.setY(qBound(bounds.top(), targetPosition.y(), bounds.bottom() - height()));
    }
    move(targetPosition);
}
