#include "ToolButton.h"
#include "WidgetName.h"

#include "../Appearance/Metrics.h"
#include "../Localization/TranslationManager.h"
#include "../Resources/ResourceInitializer.h"

#include <QStyleOptionToolButton>
#include <QFile>

namespace UI {
    namespace {
        struct ButtonDefinition {
            const char *objectName;
            const char *iconPath;
            TextId toolTip;
            char16_t fallback;
        };

        ButtonDefinition definitionFor(const ButtonName name) {
            switch (name) {
#ifndef OURPAINT_WASM
            case ButtonName::MinimizeWindow:
                return {"ui.button.minimizeWindow", ":/OurPaint/Icons/WindowControls/Minimize.svg",
                        TextId::MinimizeTooltip, u'\u2212'};
            case ButtonName::MaximizeWindow:
                return {"ui.button.maximizeWindow", ":/OurPaint/Icons/WindowControls/Maximize.svg",
                        TextId::MaximizeTooltip, u'\u25A1'};
            case ButtonName::RestoreWindow:
                return {"ui.button.restoreWindow", ":/OurPaint/Icons/WindowControls/Restore.svg",
                        TextId::RestoreTooltip, u'\u2750'};
#endif
            case ButtonName::CloseWindow:
                return {"ui.button.closeWindow", ":/OurPaint/Icons/WindowControls/Close.svg",
                        TextId::CloseTooltip, u'\u00D7'};
            case ButtonName::EditorLogo:
                return {"ui.button.editor.logo", ":/OurPaint/Icons/EditorTopBar/Logo.svg",
                        TextId::ApplicationName, u'O'};
            case ButtonName::EditorFile:
                return {"ui.button.editor.file", ":/OurPaint/Icons/EditorTopBar/File.svg",
                        TextId::EditorFileTooltip, u'F'};
            case ButtonName::EditorUndo:
                return {"ui.button.editor.undo", ":/OurPaint/Icons/EditorTopBar/Undo.svg",
                        TextId::EditorUndoTooltip, u'\u21B6'};
            case ButtonName::EditorRedo:
                return {"ui.button.editor.redo", ":/OurPaint/Icons/EditorTopBar/Redo.svg",
                        TextId::EditorRedoTooltip, u'\u21B7'};
            case ButtonName::EditorDocumentTabs:
                return {"ui.button.editor.documentTabs", ":/OurPaint/Icons/EditorTopBar/DocumentTabs.svg",
                        TextId::EditorDocumentTabsTooltip, u'\u25A4'};
            case ButtonName::EditorConsole:
                return {"ui.button.editor.console", ":/OurPaint/Icons/EditorTopBar/Console.svg",
                        TextId::EditorConsoleTooltip, u'\u203A'};
            case ButtonName::EditorConstructionTree:
                return {"ui.button.editor.constructionTree", ":/OurPaint/Icons/EditorTopBar/ConstructionTree.svg",
                        TextId::EditorConstructionTreeTooltip, u'\u2637'};
            case ButtonName::EditorSettings:
                return {"ui.button.editor.settings", ":/OurPaint/Icons/EditorTopBar/Settings.svg",
                        TextId::EditorSettingsTooltip, u'\u2699'};
            case ButtonName::NewDocumentTab:
                return {"ui.button.documentTabs.add", ":/OurPaint/Icons/DocumentTabs/Add.svg",
                        TextId::NewTabTooltip, u'+'};
#ifndef OURPAINT_WASM
            case ButtonName::LightEditorHome:
                return {"ui.button.lightEditor.home", ":/OurPaint/Icons/LightEditor/Home.svg",
                        TextId::ReturnToMainTooltip, u'\u2302'};
#endif
            case ButtonName::CreateDocument:
                return {"ui.button.start.createDocument", ":/OurPaint/Icons/StartPage/CreateDocument.svg",
                        TextId::FileCreate, u'+'};
            case ButtonName::OpenDirectory:
#ifdef OURPAINT_WASM
                return {"ui.button.start.openDirectory", ":/OurPaint/Icons/StartPage/OpenDirectory.svg",
                        TextId::OpenProjectTitle, u'\u25A3'};
#else
                return {"ui.button.start.openDirectory", ":/OurPaint/Icons/StartPage/OpenDirectory.svg",
                        TextId::OpenDirectoryTooltip, u'\u25A3'};
#endif
#ifndef OURPAINT_WASM
            case ButtonName::SettingsScriptsDirectory:
                return {"ui.button.settings.scriptsDirectory", ":/OurPaint/Icons/StartPage/OpenDirectory.svg",
                        TextId::SettingsSelectDirectory, u'\u25A3'};
            case ButtonName::SettingsProjectsDirectory:
                return {"ui.button.settings.projectsDirectory", ":/OurPaint/Icons/StartPage/OpenDirectory.svg",
                        TextId::SettingsSelectDirectory, u'\u25A3'};
            case ButtonName::DeleteDocument:
                return {"ui.button.document.delete", ":/OurPaint/Icons/StartPage/DeleteDocument.svg",
                        TextId::DeleteDocumentTooltip, u'\u232B'};
            case ButtonName::EditDocument:
                return {"ui.button.document.edit", ":/OurPaint/Icons/StartPage/EditDocument.svg",
                        TextId::EditDocumentTooltip, u'\u270E'};
#endif
            case ButtonName::OverflowButtons:
                return {"ui.button.overflow", ":/OurPaint/Icons/Controls/Overflow.svg",
                        TextId::OverflowButtonsTooltip, u'\u203A'};
            }
            qFatal("Unknown button name");
        }
    }

    QString objectNameFor(const ButtonName name) {
        return QString::fromLatin1(definitionFor(name).objectName);
    }

    QString buttonIconResourcePath(const ButtonName name) {
        return QString::fromLatin1(definitionFor(name).iconPath);
    }

    ToolButton::ToolButton(const ButtonName name, QWidget *parent) : QToolButton(parent), name_(name) {
        initializeResources();
        setAutoRaise(true);
        setAttribute(Qt::WA_Hover);
        setIconSize(QSize(Metrics::ICON_SIZE, Metrics::ICON_SIZE));
        setButtonName(name);
    }

    ButtonName ToolButton::buttonName() const {
        return name_;
    }

    void ToolButton::setButtonName(const ButtonName name) {
        const auto definition = definitionFor(name);
        name_ = name;
        assignObjectName(*this, objectNameFor(name));
        const QString iconPath = QString::fromLatin1(definition.iconPath);
        QIcon icon;
        if (!iconPath.isEmpty()) {
            QFile iconFile(iconPath);
            if (iconFile.open(QIODevice::ReadOnly) && iconFile.size() > 0) {
                icon = QIcon(iconPath);
            }
        }
        if (icon.pixmap(iconSize()).isNull()) {
            setIcon(QIcon());
            setText(QString(QChar(definition.fallback)));
        } else {
            setIcon(icon);
            setText(QString());
        }
        TranslationManager::instance().registerToolTip(*this, definition.toolTip);
    }

    void ToolButton::setNativeHover(const bool hovered) {
        if (nativeHover_ != hovered) {
            nativeHover_ = hovered;
            update();
        }
    }

    void ToolButton::initStyleOption(QStyleOptionToolButton *option) const {
        if (!option) {
            return;
        }
        QToolButton::initStyleOption(option);
        if (nativeHover_) {
            option->state |= QStyle::State_MouseOver;
        }
    }
}
