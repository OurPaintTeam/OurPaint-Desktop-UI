#include "BaseEditorPage.h"

#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"
#include "../Widgets/Editor/StatisticsWidget.h"
#include "../Widgets/WorkspaceWidget.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

UI::BaseEditorPage::BaseEditorPage(const WidgetName name, QWidget *parent) : BasePage(name, parent) {
    auto *editorLayout = new QVBoxLayout;
    editorLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                     Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    editorLayout->setSpacing(Metrics::ZERO_SPACING);
    centerLayout()->addLayout(editorLayout);

    auto *workspaceLayout = new QVBoxLayout;
    constexpr int INSET = Metrics::WORKSPACE_PAGE_INSET;
    workspaceLayout->setContentsMargins(INSET, Metrics::ZERO_INSET, INSET, Metrics::ZERO_INSET);
    editorLayout->addLayout(workspaceLayout, 1);
    workspaceWidget_ = new WorkspaceWidget(this);
    workspaceControlsLayout_ = workspaceWidget_->controlsLayout();
    workspaceLayout->addWidget(workspaceWidget_);

    auto *statisticsLayout = new QHBoxLayout;
    statisticsLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                         Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    statisticsLayout->setSpacing(Metrics::ZERO_SPACING);
    editorLayout->addLayout(statisticsLayout);
    statisticsWidget_ = new StatisticsWidget(this);
    statisticsLayout->addWidget(statisticsWidget_);
}

void UI::BaseEditorPage::setDofValue(const quint64 value) {
    statisticsWidget_->setDofValue(value);
}

#ifndef OURPAINT_WASM
void UI::BaseEditorPage::setQOpenGLRender(QOpenGLWidget *renderWidget) {
    workspaceWidget_->setQOpenGLRender(renderWidget);
}
#endif

void UI::BaseEditorPage::clearRender() {
    workspaceWidget_->clearRender();
}

void UI::BaseEditorPage::setQWindowRender(QWindow *renderWindow) {
    workspaceWidget_->setQWindowRender(renderWindow);
}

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
    controlLayout->setContentsMargins(horizontalInset, Metrics::ZERO_INSET,
                                      horizontalInset, Metrics::ZERO_INSET);
    controlLayout->addWidget(widget);
    workspaceControlsLayout_->addLayout(controlLayout);
}
