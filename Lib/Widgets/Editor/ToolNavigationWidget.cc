#include "ToolNavigationWidget.h"

#include <QButtonGroup>
#include <QEvent>
#include <QHBoxLayout>
#include <QPainter>
#include <QResizeEvent>
#include <QToolButton>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/ToolMetrics.h"
#include "../../Appearance/NavigationSurface.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"
#include "../../Resources/ResourceInitializer.h"

UI::ToolNavigationWidget::ToolNavigationWidget(QWidget *parent)
    : ThemePanelWidget(ThemeColorRole::ToolNavigationBackground, parent),
      buttonGroup_(new QButtonGroup(this)),
      sketchingButton_(new QToolButton(this)),
      appearanceButton_(new QToolButton(this)),
      snapButton_(new QToolButton(this)) {
    initializeResources();
    setWidgetName(*this, WidgetName::ToolNavigation);
    setAutoFillBackground(false);
    layer_ = Detail::createNavigationLayer(this);
    refreshSurface();
    buttonGroup_->setExclusive(true);

    setWidgetName(*sketchingButton_, WidgetName::SketchingNavigationButton);
    setWidgetName(*appearanceButton_, WidgetName::AppearanceNavigationButton);
    setWidgetName(*snapButton_, WidgetName::ConstraintNavigationButton);
    sketchingButton_->setCheckable(true);
    appearanceButton_->setCheckable(true);
    snapButton_->setCheckable(true);
    sketchingButton_->setAutoRaise(true);
    appearanceButton_->setAutoRaise(true);
    snapButton_->setAutoRaise(true);
    sketchingButton_->setProperty("uiNavigationButton", true);
    appearanceButton_->setProperty("uiNavigationButton", true);
    snapButton_->setProperty("uiNavigationButton", true);
    sketchingButton_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    appearanceButton_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    snapButton_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    sketchingButton_->setFont(AppTheme::font(TypographyRole::NavigationLabel));
    appearanceButton_->setFont(AppTheme::font(TypographyRole::NavigationLabel));
    snapButton_->setFont(AppTheme::font(TypographyRole::NavigationLabel));
    sketchingButton_->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    appearanceButton_->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    snapButton_->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    sketchingButton_->setFixedHeight(Metrics::Tools::TOOL_NAVIGATION_BUTTON_HEIGHT);
    appearanceButton_->setFixedHeight(Metrics::Tools::TOOL_NAVIGATION_BUTTON_HEIGHT);
    snapButton_->setFixedHeight(Metrics::Tools::TOOL_NAVIGATION_BUTTON_HEIGHT);
    TranslationManager::instance().registerButtonText(*sketchingButton_, TextId::SketchingTools);
    TranslationManager::instance().registerButtonText(*appearanceButton_, TextId::AppearanceTools);
    TranslationManager::instance().registerButtonText(*snapButton_, TextId::SnapTools);
    TranslationManager::instance().registerToolTip(*sketchingButton_, TextId::SketchingTools);
    TranslationManager::instance().registerToolTip(*appearanceButton_, TextId::AppearanceTools);
    TranslationManager::instance().registerToolTip(*snapButton_, TextId::SnapTools);

    buttonGroup_->addButton(sketchingButton_, static_cast<int>(ToolStackPage::Sketching));
    buttonGroup_->addButton(appearanceButton_, static_cast<int>(ToolStackPage::Appearance));
    buttonGroup_->addButton(snapButton_, static_cast<int>(ToolStackPage::Snap));
    sketchingButton_->setChecked(true);

    auto *navigationLayout = new QHBoxLayout;
    navigationLayout->setContentsMargins(Metrics::Tools::TOOL_NAVIGATION_HORIZONTAL_INSET, Metrics::Tools::TOOL_NAVIGATION_TOP_INSET,
                                         Metrics::Tools::TOOL_NAVIGATION_HORIZONTAL_INSET, 0);
    navigationLayout->setSpacing(Metrics::Geometry::ZERO_SPACING);
    navigationLayout->addWidget(sketchingButton_);
    navigationLayout->addWidget(snapButton_);
    navigationLayout->addWidget(appearanceButton_);
    navigationLayout->addStretch(1);
    contentLayout()->addLayout(navigationLayout);

    connect(sketchingButton_, &QToolButton::clicked, this, [this]() { emit pageRequested(ToolStackPage::Sketching); });
    connect(appearanceButton_, &QToolButton::clicked, this, [this]() { emit pageRequested(ToolStackPage::Appearance); });
    connect(snapButton_, &QToolButton::clicked, this, [this]() { emit pageRequested(ToolStackPage::Snap); });
}

void UI::ToolNavigationWidget::setDocumentTabsPanelVisible(const bool visible) {
    if (documentTabsPanelVisible_ == visible) {
        return;
    }

    documentTabsPanelVisible_ = visible;
    refreshSurface();
}

void UI::ToolNavigationWidget::setPageButtonEnabled(const ToolStackPage page, const bool enabled) {
    switch (page) {
        case ToolStackPage::Sketching:
            sketchingButton_->setEnabled(enabled);
            break;
        case ToolStackPage::Appearance:
            appearanceButton_->setEnabled(enabled);
            break;
        case ToolStackPage::Snap:
            snapButton_->setEnabled(enabled);
            break;
        default:
            break;
    }
}

void UI::ToolNavigationWidget::setPageButtonVisible(const ToolStackPage page, const bool visible) {
    switch (page) {
        case ToolStackPage::Sketching:
            sketchingButton_->setVisible(visible);
            break;
        case ToolStackPage::Appearance:
            appearanceButton_->setVisible(visible);
            break;
        case ToolStackPage::Snap:
            snapButton_->setVisible(visible);
            break;
        default:
            break;
    }
}

UI::Detail::NavigationSurface UI::ToolNavigationWidget::surface() const {
    const auto &colors = AppTheme::currentPalette();
    return {size(), documentTabsPanelVisible_ ? colors.toolNavigationWithTabsBackground : colors.toolNavigationBackground,
            Metrics::Tools::TOOL_NAVIGATION_CORNER_RADIUS, documentTabsPanelVisible_};
}

void UI::ToolNavigationWidget::refreshSurface() {
    if (layer_ && layer_->active()) {
        layer_->synchronize(surface());
    } else {
        update();
    }
}

void UI::ToolNavigationWidget::resizeEvent(QResizeEvent *event) {
    ThemePanelWidget::resizeEvent(event);
    if (layer_ && layer_->active()) {
        layer_->synchronize(surface());
    }
}

void UI::ToolNavigationWidget::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    if (!layer_ || !layer_->active()) {
        QPainter painter(this);
        surface().paint(painter);
    }
}

void UI::ToolNavigationWidget::changeEvent(QEvent *event) {
    ThemePanelWidget::changeEvent(event);
    if (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::StyleChange || event->type() == QEvent::PaletteChange) {
        setAutoFillBackground(false);
        refreshSurface();
    }
}

void UI::ToolNavigationWidget::setCurrentPage(const ToolStackPage page) {
    switch (page) {
        case ToolStackPage::Sketching:
            sketchingButton_->setChecked(true);
            break;
        case ToolStackPage::Appearance:
            appearanceButton_->setChecked(true);
            break;
        case ToolStackPage::Snap:
            snapButton_->setChecked(true);
            break;
        default:
            break;
    }
}
