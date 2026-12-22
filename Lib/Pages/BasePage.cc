#include "BasePage.h"

#include <QVBoxLayout>

#include "../Appearance/Metrics/GeometryMetrics.h"
#include "../Controls/WidgetName.h"
#include "../Windows/Chrome/WindowTitleBar.h"

UI::BasePage::BasePage(const WidgetName name, QWidget *parent) : QWidget(parent) {
    setWidgetName(*this, name);
    setBackgroundRole(QPalette::Window);
    setAutoFillBackground(true);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET);
    auto *mainWidget = new QWidget(this);
    setWidgetName(*mainWidget, WidgetName::PageMainWidget);
    mainWidget->setBackgroundRole(QPalette::Window);
    mainWidget->setAutoFillBackground(true);
    mainLayout->addWidget(mainWidget);

    auto *pageLayout = new QVBoxLayout(mainWidget);
    pageLayout->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET);
    pageLayout->setSpacing(Metrics::Geometry::ZERO_SPACING);
    topBarLayout_ = new QHBoxLayout;
    pageLayout->addLayout(topBarLayout_);
    titleBar_ = new WindowTitleBar(mainWidget);
    topBarLayout_->addWidget(titleBar_);

    centerLayout_ = new QVBoxLayout;
    centerLayout_->setSpacing(Metrics::Geometry::ZERO_SPACING);
    pageLayout->addLayout(centerLayout_, 1);
}

UI::IWindowChrome *UI::BasePage::windowChrome() const { return titleBar_; }

QVBoxLayout *UI::BasePage::centerLayout() const { return centerLayout_; }

void UI::BasePage::setWindowTitleBar(WindowTitleBar *titleBar) {
    if (!titleBar || titleBar == titleBar_) {
        return;
    }
    topBarLayout_->removeWidget(titleBar_);
    delete titleBar_;
    titleBar_ = titleBar;
    topBarLayout_->addWidget(titleBar_);
}
