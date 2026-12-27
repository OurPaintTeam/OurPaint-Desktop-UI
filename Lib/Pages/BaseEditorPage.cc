#include "BaseEditorPage.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

#include "../Appearance/Metrics/GeometryMetrics.h"
#include "../Appearance/Metrics/WorkspaceMetrics.h"
#include "../Controls/WidgetName.h"
#include "../Widgets/Editor/StatisticsWidget.h"
#include "../Widgets/WorkspaceWidget.h"

UI::BaseEditorPage::BaseEditorPage(const WidgetName name, QWidget *parent) : BasePage(name, parent) {
    auto *editorLayout = new QVBoxLayout;
    editorLayout->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                     Metrics::Geometry::ZERO_INSET);
    editorLayout->setSpacing(Metrics::Geometry::ZERO_SPACING);
    centerLayout()->addLayout(editorLayout);

    auto *workspaceLayout = new QVBoxLayout;
    constexpr int INSET = Metrics::Workspace::WORKSPACE_PAGE_INSET;
    workspaceLayout->setContentsMargins(INSET, Metrics::Geometry::ZERO_INSET, INSET, Metrics::Geometry::ZERO_INSET);
    editorLayout->addLayout(workspaceLayout, 1);
    workspaceWidget_ = new WorkspaceWidget(this);
    workspaceControlsLayout_ = workspaceWidget_->controlsLayout();
    workspaceLayout->addWidget(workspaceWidget_);

    auto *statisticsLayout = new QHBoxLayout;
    statisticsLayout->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                         Metrics::Geometry::ZERO_INSET);
    statisticsLayout->setSpacing(Metrics::Geometry::ZERO_SPACING);
    editorLayout->addLayout(statisticsLayout);
    statisticsWidget_ = new StatisticsWidget(this);
    statisticsLayout->addWidget(statisticsWidget_);
}

void UI::BaseEditorPage::setFramePending(bool pending) { statisticsWidget_->setFramePending(pending); }

void UI::BaseEditorPage::setDofValue(const quint64 value) { statisticsWidget_->setDofValue(value); }

void UI::BaseEditorPage::clearRender() { workspaceWidget_->clearRender(); }

void UI::BaseEditorPage::setQWindowRender(QWindow *renderWindow) { workspaceWidget_->setQWindowRender(renderWindow); }

void UI::BaseEditorPage::setRenderVisible(const bool visible) { workspaceWidget_->setRenderVisible(visible); }

void UI::BaseEditorPage::addWorkspaceHeaderWidget(QWidget *widget) {
    if (!widget) {
        return;
    }
    workspaceWidget_->headerLayout()->addWidget(widget);
}

void UI::BaseEditorPage::addWorkspaceControl(QWidget *widget, const int horizontalInset) {
    if (!widget) {
        return;
    }
    auto *controlLayout = new QHBoxLayout;
    controlLayout->setContentsMargins(horizontalInset, Metrics::Geometry::ZERO_INSET, horizontalInset, Metrics::Geometry::ZERO_INSET);
    controlLayout->addWidget(widget);
    workspaceControlsLayout_->addLayout(controlLayout);
}
