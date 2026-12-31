#ifndef OURPAINT_UI_TOPBARLIGHT_H
#define OURPAINT_UI_TOPBARLIGHT_H

#include "../../Documents/DocumentInfo.h"
#include "WindowTitleBar.h"

namespace UI {
class ActionSystem;

class TopBarLight final : public WindowTitleBar {
    Q_OBJECT

public:
    TopBarLight(const DocumentInfo& document, ActionSystem& actions, QWidget* parent = nullptr);
    void setDocumentName(const QString& name) { setTitleText(name); }
};
}  // namespace UI

#endif  // OURPAINT_UI_TOPBARLIGHT_H
