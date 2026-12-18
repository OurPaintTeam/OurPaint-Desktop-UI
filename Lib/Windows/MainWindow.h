#ifndef OURPAINT_UI_MAINWINDOW_H
#define OURPAINT_UI_MAINWINDOW_H

#include "BaseWindow.h"
#include "../Actions/ActionTypes.h"
#include "../Application/UIControlTypes.h"
#ifndef OURPAINT_WASM
#include "../Documents/DocumentFileInfo.h"
#endif
#include "../Documents/DocumentInfo.h"
#include "../Settings/SettingsData.h"
#include "../Widgets/NotificationSeverity.h"

#ifdef OURPAINT_WASM
#include <QByteArray>
#endif
#include <QVector>
#include <QPointer>
#ifndef OURPAINT_WASM
#include <QTimer>
#endif

class QCloseEvent;
class QMoveEvent;
class QResizeEvent;
class QWindow;

namespace UI {
    class ActionSystem;
    class EditorPage;
#ifndef OURPAINT_WASM
    class StartPage;
#endif
    class NotificationToast;

    class MainWindow final : public BaseWindow {
        Q_OBJECT

    public:
        explicit MainWindow(QWidget *parent = nullptr);
#ifdef OURPAINT_WASM
        ~MainWindow() override;
        void acceptBrowserFile(const QString& name, const QByteArray& contents);
        void acceptBrowserScript(const QString& name, const QByteArray& contents);
#endif

        void dispatchAction(ActionRequest request);
#ifdef OURPAINT_WASM
        void showEditor();
#else
        void showStartPage();
        void showEditorPage();
#endif
        bool activateDocumentTab(DocumentID documentId);
#ifndef OURPAINT_WASM
        void setStartPageDocuments(const QVector<DocumentFileInfo>& documents);
        void renameStartPageDocument(const QString& path, const QString& newName);
#endif
        void showDocument(const DocumentInfo& document);
        void createDocumentTab(const DocumentInfo& document);
        void updateDocumentTabInfo(const DocumentInfo& document);
        void renameDocumentTab(DocumentID documentId, const QString& newName);
        void closeDocumentTab(DocumentID documentId);
        void setConstraintButtonsVisible(const QVector<ConstraintType>& constraints, bool visible);
        void setToolButtonsHighlighted(const QVector<SketchAction>& actions, bool highlighted);
        void setActionEnabled(ActionId actionId, bool enabled);
        void setActionActive(ActionId actionId, bool active);
        void setActionVisible(ActionId actionId, bool visible);
        void setMenuEnabled(ActionId menuAction, bool enabled);
        void setMenuVisible(ActionId menuAction, bool visible);
        void setEditorPanelVisible(EditorPanel panel, bool visible);
        void setDocumentTabCreationEnabled(bool enabled);
        void setDocumentTabCreationVisible(bool visible);
        void setSketchActionsEnabled(const QVector<SketchAction>& actions, bool enabled);
        void setSketchActionsVisible(const QVector<SketchAction>& actions, bool visible);
        void setSketchActionsActive(const QVector<SketchAction>& actions, bool active);
        void setToolNavigationButtonEnabled(ToolStackPage page, bool enabled);
        void setToolNavigationButtonVisible(ToolStackPage page, bool visible);
        void setToolNavigationPage(ToolStackPage page);
        void setSettings(const SettingsData& settings);
        void setMainEditorWindowRender(QWindow *renderWindow);
        void clearMainEditorRender();
        void setDofValue(quint64 value);
        void showNotification(const QString& message, NotificationSeverity severity);
        void hideNotification();
        bool isNotificationPresentationReady() const;
        void setDocumentActionEnabled(DocumentID documentId, ActionId actionId, bool enabled);
        void approveClose();
#ifdef OURPAINT_WASM
        DocumentID activeDocumentId() const;
#endif

    protected:
        void closeEvent(QCloseEvent *event) override;
        void moveEvent(QMoveEvent *event) override;
        void resizeEvent(QResizeEvent *event) override;

    signals:
        void actionRequested(UI::ActionRequest request);
#ifdef OURPAINT_WASM
        void documentFileOpenRequested(const QString& name, const QByteArray& contents);
        void scriptFileOpenRequested(const QString& name, const QByteArray& contents);
#endif
#ifndef OURPAINT_WASM
        void startPageShown();
#endif
        void activeDocumentChanged(UI::DocumentID documentId);
        void closeRequested();
        void editorWindowClosed();
        void notificationPresentationReady();

    private:
        void positionNotification();
        void routeAction(const ActionRequest& request);
        void presentEditor();
#ifndef OURPAINT_WASM
        void revealEditorPage();
        void updateNotificationPresentationReadiness();
#endif

        ActionSystem *actions_{nullptr};
#ifndef OURPAINT_WASM
        QString projectsDirectory_;
        QString scriptsDirectory_;
#endif

#ifndef OURPAINT_WASM
        StartPage *startPage_{nullptr};
#endif
        EditorPage *editorPage_{nullptr};
        QPointer<NotificationToast> notificationToast_;
#ifndef OURPAINT_WASM
        QPointer<QWindow> mainEditorRender_;
        QTimer editorRevealTimeout_;
        bool editorRevealPending_{false};
        bool editorPageTransitionPending_{false};
        bool editorWindowRevealPending_{false};
        bool notificationPresentationReady_{true};
#endif
        bool closeApproved_{false};
#ifndef OURPAINT_WASM
        bool closeAnimationRunning_{false};
#endif
    };
}

#endif // OURPAINT_UI_MAINWINDOW_H
