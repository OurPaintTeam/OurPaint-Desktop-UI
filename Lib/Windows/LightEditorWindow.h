#ifndef OURPAINT_UI_LIGHTEDITORWINDOW_H
#define OURPAINT_UI_LIGHTEDITORWINDOW_H

#include "BaseWindow.h"
#include "../Actions/ActionTypes.h"
#include "../Documents/DocumentInfo.h"

class QCloseEvent;
class QWindow;

namespace UI {
    class ActionSystem;
    class LightEditorPage;

    class LightEditorWindow final : public BaseWindow {
        Q_OBJECT

    public:
        explicit LightEditorWindow(const DocumentInfo& document, QWidget *parent = nullptr);
        bool isClosing() const;
        void approveClose();
        void setQWindowRender(QWindow *renderWindow);
        void setDofValue(quint64 value);
        void setDocumentName(const QString& name);
        void setDocumentActionEnabled(ActionId actionId, bool enabled);
        void setDocumentActionActive(ActionId actionId, bool active);
        void setDocumentActionVisible(ActionId actionId, bool visible);

    signals:
        void closeRequested(UI::DocumentID documentId);
        void closedRequested(UI::DocumentID documentId);
        void actionRequested(UI::ActionRequest request);

    protected:
        void closeEvent(QCloseEvent *event) override;
        bool acceptsProjectFileDrops() const override;

    private:
        DocumentID documentId_{0};
        LightEditorPage *page_{nullptr};
        bool closing_{false};
        bool closeApproved_{false};
        ActionSystem *actions_{nullptr};
    };
}

#endif // OURPAINT_UI_LIGHTEDITORWINDOW_H
