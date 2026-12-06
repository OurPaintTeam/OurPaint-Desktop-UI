#ifndef OURPAINT_DESKTOP_UI_TOPBARTAB_H
#define OURPAINT_DESKTOP_UI_TOPBARTAB_H

#include <QLabel>
#include <QString>
#include <QPushButton>

#include "BaseEditorTopBar.h"
#include <QPointer>
#include <QMetaObject>

namespace UI {
    class SideTool;
    class SettingsWidget;

    // Top bar for detached Tab
    class TopBarLightEditor final : public BaseEditorTopBar {
        Q_OBJECT

    public:
        explicit TopBarLightEditor(QWidget *parent = nullptr);
        ~TopBarLightEditor() override = default;

        void setLeftTool(SideTool *tool);
        void setRightTool(SideTool *tool);
        void setConsole(QWidget *console);
        void setSettingsWidget(SettingsWidget* widget);
        void setDisplayName(const QString& name);
        SettingsWidget* getSettingsWidget() const;

        signals:
            void returnLightEditorWindowTriggered();
    
    protected:
        void changeEvent(QEvent *e) override;

    private:
        QLabel *title_{nullptr};
        QPushButton *returnBtn_{nullptr};
        QPushButton *btnSettings_{nullptr};
        QPointer<SettingsWidget> settingsWidget_;
        QMetaObject::Connection settingsConnection_;
        QString displayName_;

        void createLightEditorWidgets();
        void setupSettings();
        void updateTitle() const;
        void translate() const;
    };
} // namespace UI

#endif // OURPAINT_DESKTOP_UI_TOPBARTAB_H
