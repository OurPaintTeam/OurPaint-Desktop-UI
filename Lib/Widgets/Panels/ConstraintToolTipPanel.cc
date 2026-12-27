#include "ConstraintToolTipPanel.h"

#include <QEnterEvent>
#include <QFont>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMovie>
#include <QPainter>
#include <QScreen>
#include <QTimer>
#include <QVBoxLayout>

#include "../../Actions/ActionCatalog.h"
#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/MenuMetrics.h"
#include "../../Appearance/Metrics/TimingMetrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"
#include "../../Resources/ResourceInitializer.h"

UI::ConstraintToolTipPanel::ConstraintToolTipPanel(QWidget *parent) : QWidget(parent, Qt::ToolTip | Qt::FramelessWindowHint) {
    initializeResources();
    setWidgetName(*this, WidgetName::ConstraintToolTipPanel);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setMouseTracking(true);
    setFixedSize(Metrics::Menus::CONSTRAINT_TOOLTIP_WIDTH, Metrics::Menus::CONSTRAINT_TOOLTIP_HEIGHT);

    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(Metrics::Geometry::ITEM_SPACING, Metrics::Geometry::ITEM_SPACING, Metrics::Geometry::ITEM_SPACING,
                                   Metrics::Geometry::ITEM_SPACING);
    mainLayout->setSpacing(Metrics::Geometry::ITEM_SPACING);

    animationLabel_ = new QLabel(this);
    setWidgetName(*animationLabel_, WidgetName::ConstraintToolTipPreview);
    animationLabel_->setFixedSize(Metrics::Menus::CONSTRAINT_TOOLTIP_PREVIEW_WIDTH, Metrics::Menus::CONSTRAINT_TOOLTIP_PREVIEW_HEIGHT);
    animationLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(animationLabel_);

    textFrame_ = new QFrame(this);
    setWidgetName(*textFrame_, WidgetName::ConstraintToolTipContent);
    auto *textLayout = new QVBoxLayout(textFrame_);
    textLayout->setContentsMargins(Metrics::Geometry::SIX_PIXELS, Metrics::Geometry::SIX_PIXELS, Metrics::Geometry::SIX_PIXELS, Metrics::Geometry::SIX_PIXELS);
    textLayout->setSpacing(Metrics::Geometry::FOUR_PIXELS);

    nameLabel_ = new QLabel(textFrame_);
    setWidgetName(*nameLabel_, WidgetName::ConstraintToolTipName);
    QFont nameFont = AppTheme::font(TypographyRole::Body);
    nameFont.setWeight(QFont::DemiBold);
    nameLabel_->setFont(nameFont);
    nameLabel_->setWordWrap(true);
    nameLabel_->setTextFormat(Qt::PlainText);
    textLayout->addWidget(nameLabel_);

    descriptionLabel_ = new QLabel(textFrame_);
    setWidgetName(*descriptionLabel_, WidgetName::ConstraintToolTipDescription);
    descriptionLabel_->setFont(AppTheme::font(TypographyRole::ToolTip));
    descriptionLabel_->setWordWrap(true);
    descriptionLabel_->setTextFormat(Qt::PlainText);
    descriptionLabel_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    textLayout->addWidget(descriptionLabel_);

    shortcutTitleLabel_ = new QLabel(textFrame_);
    setWidgetName(*shortcutTitleLabel_, WidgetName::ConstraintToolTipShortcutTitle);
    TranslationManager::instance().registerLabel(*shortcutTitleLabel_, TextId::ConstraintShortcut);
    shortcutTitleLabel_->setFont(AppTheme::font(TypographyRole::ToolTip));
    shortcutValueLabel_ = new QLabel(textFrame_);
    setWidgetName(*shortcutValueLabel_, WidgetName::ConstraintToolTipShortcutValue);
    shortcutValueLabel_->setFont(AppTheme::font(TypographyRole::ToolTip));

    auto *shortcutLayout = new QHBoxLayout;
    shortcutLayout->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                       Metrics::Geometry::ZERO_INSET);
    shortcutLayout->setSpacing(Metrics::Geometry::FOUR_PIXELS);
    shortcutLayout->addWidget(shortcutTitleLabel_);
    shortcutLayout->addWidget(shortcutValueLabel_);
    shortcutLayout->addStretch(1);
    textLayout->addLayout(shortcutLayout);

    mainLayout->addWidget(textFrame_, 1);
    mainLayout->setAlignment(textFrame_, Qt::AlignVCenter);
    updatePaletteColors();

    hideTimer_ = new QTimer(this);
    hideTimer_->setSingleShot(true);
    hideTimer_->setInterval(Metrics::Timing::CONSTRAINT_TOOLTIP_HIDE_DELAY_MS);
    connect(hideTimer_, &QTimer::timeout, this, &QWidget::hide);
}

void UI::ConstraintToolTipPanel::showFor(const ConstraintType constraint, QWidget *anchor) {
    if (!anchor) {
        return;
    }
    option_.reset();
    constraint_ = constraint;
    updateContent();
    updatePosition(anchor);
    cancelHide();
    show();
    raise();
}

void UI::ConstraintToolTipPanel::showFor(const SnapTool option, QWidget *anchor) {
    if (!anchor) {
        return;
    }
    option_ = option;
    updateContent();
    updatePosition(anchor);
    cancelHide();
    show();
    raise();
}

void UI::ConstraintToolTipPanel::showForMenuAction(const ConstraintType constraint, const QRect &menuGlobalRect, const QRect &actionGlobalRect) {
    option_.reset();
    constraint_ = constraint;
    updateContent();
    updateMenuActionPosition(menuGlobalRect, actionGlobalRect);
    cancelHide();
    show();
    raise();
}

void UI::ConstraintToolTipPanel::scheduleHide() { hideTimer_->start(); }

void UI::ConstraintToolTipPanel::cancelHide() { hideTimer_->stop(); }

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
    painter.drawRoundedRect(
        rect().adjusted(Metrics::Geometry::ONE_PIXEL, Metrics::Geometry::ONE_PIXEL, -Metrics::Geometry::ONE_PIXEL, -Metrics::Geometry::ONE_PIXEL),
        Metrics::Geometry::EIGHT_PIXELS, Metrics::Geometry::EIGHT_PIXELS);
}

void UI::ConstraintToolTipPanel::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange && isVisible()) {
        updateContent();
    } else if (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::StyleChange) {
        updatePaletteColors();
    }
}

void UI::ConstraintToolTipPanel::updatePaletteColors() {
    const auto &colors = AppTheme::currentPalette();
    textFrame_->setStyleSheet(QStringLiteral("QFrame[objectName=\"ui.tooltip.constraint.content\"] { "
                                             "background-color: %1; border: 1px solid %2; border-radius: %3px; }")
                                  .arg(colors.mainWidgetBackground.name(), colors.panelBorder.name())
                                  .arg(Metrics::Geometry::SIX_PIXELS));

    auto palette = shortcutTitleLabel_->palette();
    palette.setColor(QPalette::WindowText, colors.secondaryText);
    shortcutTitleLabel_->setPalette(palette);

    palette = shortcutValueLabel_->palette();
    palette.setColor(QPalette::WindowText, colors.accent);
    shortcutValueLabel_->setPalette(palette);
}

void UI::ConstraintToolTipPanel::updateContent() {
    nameLabel_->setText(option_ ? displayName(*option_) : displayName(constraint_));
    descriptionLabel_->setText(option_ ? snapToolDescription(*option_) : constraintDescription(constraint_));
    const QString shortcut = option_ ? snapToolShortcutLabel(*option_) : constraintShortcutLabel(constraint_);
    shortcutTitleLabel_->setVisible(!shortcut.isEmpty());
    shortcutValueLabel_->setVisible(!shortcut.isEmpty());
    shortcutValueLabel_->setText(shortcut);

    updatePreview(option_ ? videoResourcePath(*option_) : videoResourcePath(constraint_), option_ ? iconResourcePath(*option_) : iconResourcePath(constraint_));
}

void UI::ConstraintToolTipPanel::updatePreview(const QString &videoPath, const QString &iconPath) {
    const auto size = animationLabel_->size();
    if (movie_ && movie_->fileName() == videoPath && movie_->scaledSize() == size) {
        if (isVisible() && movie_->state() != QMovie::Running) {
            movie_->start();
        }
        return;
    }
    animationLabel_->clear();
    if (movie_) {
        movie_->stop();
        delete movie_;
        movie_ = nullptr;
    }
    auto *movie = new QMovie(videoPath, QByteArrayLiteral("gif"), this);
    if (!movie->isValid()) {
        delete movie;
        const QSize iconSize(Metrics::Menus::CONSTRAINT_TOOLTIP_ICON_SIZE, Metrics::Menus::CONSTRAINT_TOOLTIP_ICON_SIZE);
        animationLabel_->setPixmap(QIcon(iconPath).pixmap(iconSize, devicePixelRatioF()));
        return;
    }
    movie_ = movie;
    movie_->setScaledSize(size);
    animationLabel_->setMovie(movie_);
    if (isVisible()) {
        movie_->start();
    }
}

void UI::ConstraintToolTipPanel::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    if (movie_) {
        movie_->start();
    }
}

void UI::ConstraintToolTipPanel::updatePosition(QWidget *anchor) {
    const QPoint anchorBottomLeft = anchor->mapToGlobal(QPoint(Metrics::Geometry::ZERO_COORDINATE, anchor->height()));
    QPoint targetPosition = anchorBottomLeft + QPoint(Metrics::Geometry::ZERO_COORDINATE, Metrics::Menus::CONSTRAINT_TOOLTIP_OFFSET);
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
            targetPosition.setY(anchor->mapToGlobal(QPoint(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET)).y() - height() -
                                Metrics::Menus::CONSTRAINT_TOOLTIP_OFFSET);
        }
        targetPosition.setY(qMax(bounds.top(), targetPosition.y()));
    }
    move(targetPosition);
}

void UI::ConstraintToolTipPanel::updateMenuActionPosition(const QRect &menuGlobalRect, const QRect &actionGlobalRect) {
    QPoint targetPosition(menuGlobalRect.right() + Metrics::Menus::CONSTRAINT_TOOLTIP_OFFSET,
                          actionGlobalRect.center().y() - height() / Metrics::Geometry::VERTICAL_CENTER_DIVISOR);
    QScreen *screen = QGuiApplication::screenAt(actionGlobalRect.center());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    if (screen) {
        const QRect bounds = screen->availableGeometry();
        if (targetPosition.x() + width() > bounds.right()) {
            targetPosition.setX(menuGlobalRect.left() - width() - Metrics::Menus::CONSTRAINT_TOOLTIP_OFFSET);
        }
        targetPosition.setX(qBound(bounds.left(), targetPosition.x(), qMax(bounds.left(), bounds.right() - width())));
        targetPosition.setY(qBound(bounds.top(), targetPosition.y(), qMax(bounds.top(), bounds.bottom() - height())));
    }
    move(targetPosition);
}
