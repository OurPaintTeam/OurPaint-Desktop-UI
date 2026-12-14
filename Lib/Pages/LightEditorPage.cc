#include "LightEditorPage.h"

#include "../Controls/WidgetName.h"
#include "../Windows/Chrome/TopBarLight.h"

UI::LightEditorPage::LightEditorPage(const DocumentInfo& document, ActionSystem& actions, QWidget *parent)
    : BaseEditorPage(WidgetName::LightEditorPage, parent), topBar_(new TopBarLight(document, actions, this)) {
    setWindowTitleBar(topBar_);
}

void UI::LightEditorPage::setDocumentName(const QString& name) {
    topBar_->setDocumentName(name);
}
