#ifndef OURPAINT_UI_MAINWINDOW_H
#define OURPAINT_UI_MAINWINDOW_H

#include "BaseWindow.h"
#include "../Actions/ActionTypes.h"
#include "../Documents/DocumentInfo.h"
#include "../Settings/SettingsData.h"
#include "../Widgets/NotificationSeverity.h"

#include <QVector>
#include <QPointer>
#include <QTimer>

class QCloseEvent;
#ifndef OURPAINT_WASM
class QOpenGLWidget;
#endif
class QResizeEvent;
class QWindow;

namespace UI {
    class ActionSystem;
    class EditorPage;
    class StartPage;
    class NotificationToast;

    class MainWindow final : public BaseWindow {
        Q_OBJECT

    public:
        explicit MainWindow(QWidget *parent = nullptr);

        void dispatchAction(ActionRequest request);
        void showStartPage();
        void showEditorPage();
        void setStartPageDocuments(const QVector<DocumentInfo>& documents);
        void renameStartPageDocument(DocumentID documentId, const QString& newName);
        void showDocument(const DocumentInfo& document);
        void createDocumentTab(const DocumentInfo& document);
        void updateDocumentTabInfo(const DocumentInfo& document);
        void renameDocumentTab(DocumentID documentId, const QString& newName);
        void closeDocumentTab(DocumentID documentId);
        void setConstraintButtonsVisible(const QVector<ConstraintType>& constraints, bool visible);
        void setToolButtonsHighlighted(const QVector<SketchAction>& actions, bool highlighted);
        void setSettings(const SettingsData& settings);
#ifndef OURPAINT_WASM
        void setMainEditorRender(QOpenGLWidget *renderWidget);
#endif
        void setMainEditorWindowRender(QWindow *renderWindow);
        void clearMainEditorRender();
        void setDofValue(quint64 value);
        void showNotification(const QString& message, NotificationSeverity severity);
        void hideNotification();
        void setDocumentActionEnabled(DocumentID documentId, ActionId actionId, bool enabled);
        void approveClose();

    protected:
        void closeEvent(QCloseEvent *event) override;
        void resizeEvent(QResizeEvent *event) override;

    signals:
        void actionRequested(UI::ActionRequest request);
        void startPageShown();
        void activeDocumentChanged(UI::DocumentID documentId);
        void closeRequested();
        void editorWindowClosed();

    private:
        void positionNotification();
        void routeAction(const ActionRequest& request);
        void presentEditorPage();
        void revealEditorPage();

        ActionSystem *actions_{nullptr};
        QString projectsDirectory_;
        QString scriptsDirectory_;

        StartPage *startPage_{nullptr};
        EditorPage *editorPage_{nullptr};
#ifndef OURPAINT_WASM
        QPointer<QOpenGLWidget> mainEditorRender_;
#endif
        QPointer<NotificationToast> notificationToast_;
        QTimer editorRevealTimeout_;
        bool editorRevealPending_{false};
        bool closeApproved_{false};
        bool closeAnimationRunning_{false};
    };
}

#endif // OURPAINT_UI_MAINWINDOW_H
