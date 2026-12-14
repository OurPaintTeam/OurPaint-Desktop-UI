#include "ConsolePanel.h"

#include "../../Appearance/Metrics.h"

#include "../../Appearance/AppTheme.h"
#include "../../Controls/WidgetName.h"

#include <QPlainTextEdit>
#include <QVBoxLayout>

UI::ConsolePanel::ConsolePanel(QWidget *parent)
    : BaseFramelessPanel(TextId::EditorConsoleTooltip, parent) {
    setWidgetName(*this, WidgetName::ConsolePanel);
    resize(Metrics::CONSOLE_PANEL_WIDTH, Metrics::CONSOLE_PANEL_HEIGHT);

    auto *console = new QPlainTextEdit(this);
    setWidgetName(*console, WidgetName::Console);
    console->setFrameShape(QFrame::NoFrame);
    centralLayout()->addWidget(console);
}
