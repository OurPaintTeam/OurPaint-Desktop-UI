#ifndef OURPAINT_UI_LIGHTEDITORPAGE_H
#define OURPAINT_UI_LIGHTEDITORPAGE_H

#include "../Documents/DocumentInfo.h"
#include "BaseEditorPage.h"

namespace UI {
class ActionSystem;
class TopBarLight;
class LightEditorPage final : public BaseEditorPage {
    Q_OBJECT

public:
    LightEditorPage(const DocumentInfo& document, ActionSystem& actions, QWidget* parent = nullptr);
    void setDocumentName(const QString& name);

private:
    TopBarLight* topBar_{nullptr};
};
}  // namespace UI

#endif  // OURPAINT_UI_LIGHTEDITORPAGE_H
