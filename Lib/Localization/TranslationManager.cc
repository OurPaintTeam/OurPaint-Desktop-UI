#include "TranslationManager.h"

#include "../Controls/WidgetName.h"
#include "../Resources/ResourceInitializer.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QToolTip>
#include <QToolButton>
#include <QVariant>

namespace UI {
    namespace {
        constexpr char LABEL_TEXT[] = "uiLabelTextId";
        constexpr char BUTTON_TEXT[] = "uiButtonTextId";
        constexpr char ACTION_TEXT[] = "uiActionTextId";
        constexpr char TOOL_TIP[] = "uiToolTipId";
        constexpr char LINE_EDIT_PLACEHOLDER[] = "uiLineEditPlaceholderId";
        constexpr char WINDOW_TITLE[] = "uiWindowTitleId";
        constexpr char COMBO_BOX_ITEM_TEXT_IDS[] = "uiComboBoxItemTextIds";
    }

    TranslationManager& TranslationManager::instance() {
        auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
        if (!application) {
            qFatal("OurPaint UI requires a QApplication");
        }
        auto *manager = application->findChild<TranslationManager *>(QString(), Qt::FindDirectChildrenOnly);
        if (!manager) {
            manager = new TranslationManager(*application);
        }
        return *manager;
    }

    TranslationManager::TranslationManager(QApplication& application) : QObject(&application) {
        assignObjectName(*this, QStringLiteral("ui.translations"));
        initializeResources();
        const QLocale::Language systemLanguage = QLocale::system().language();
        if (systemLanguage == QLocale::Russian && !setLanguage(UiLanguage::Russian)) {
            qWarning("Could not load the Russian UI translation. Using English.");
        } else if (systemLanguage == QLocale::Belarusian && !setLanguage(UiLanguage::Belarusian)) {
            qWarning("Could not load the Belarusian UI translation. Using English.");
        }
    }

    bool TranslationManager::setLanguage(const UiLanguage language) {
        if (language_ == language) {
            return true;
        }

        std::unique_ptr<QTranslator> next;
        if (language != UiLanguage::English) {
            if (language != UiLanguage::Russian && language != UiLanguage::Belarusian) {
                return false;
            }
            const auto path = language == UiLanguage::Russian
                                  ? QStringLiteral(":/OurPaint/Translations/OurPaint_ru.qm")
                                  : QStringLiteral(":/OurPaint/Translations/OurPaint_be.qm");
            next = std::make_unique<QTranslator>();
            assignObjectName(*next, QStringLiteral("ui.translations.catalog"));
            if (!next->load(path) || !QCoreApplication::installTranslator(next.get())) {
                return false;
            }
        }
        if (translator_ && !QCoreApplication::removeTranslator(translator_.get())) {
            if (next) {
                QCoreApplication::removeTranslator(next.get());
            }
            return false;
        }
        translator_ = std::move(next);
        language_ = language;
        QToolTip::hideText();
        emit languageChanged();
        return true;
    }

    UiLanguage TranslationManager::language() const {
        return language_;
    }

    void TranslationManager::registerLabel(QLabel& label, const TextId textId) {
        label.setTextFormat(Qt::PlainText);
        bind(label, LABEL_TEXT, textId);
    }

    void TranslationManager::registerPlaceholder(QLineEdit& lineEdit, const TextId textId) {
        bind(lineEdit, LINE_EDIT_PLACEHOLDER, textId);
    }

    void TranslationManager::registerButtonText(QAbstractButton& button, const TextId textId) {
        bind(button, BUTTON_TEXT, textId);
    }

    void TranslationManager::registerComboBoxItem(QComboBox& comboBox, const int index,
                                                  const TextId textId) {
        if (index < 0 || index >= comboBox.count()) {
            return;
        }
        QVariantList itemTextIds = comboBox.property(COMBO_BOX_ITEM_TEXT_IDS).toList();
        while (itemTextIds.size() < comboBox.count()) {
            itemTextIds.append(QVariant());
        }
        itemTextIds[index] = static_cast<int>(textId);
        comboBox.setProperty(COMBO_BOX_ITEM_TEXT_IDS, itemTextIds);
        comboBox.setItemText(index, translatedText(textId));
        comboBox.installEventFilter(this);
    }

    void TranslationManager::registerActionText(QAction& action, const TextId textId) {
        if (!action.property(ACTION_TEXT).isValid()) {
            connect(this, &TranslationManager::languageChanged, &action, [&action]() {
                action.setText(translatedText(action.property(ACTION_TEXT).value<TextId>()));
            });
        }
        action.setProperty(ACTION_TEXT, QVariant::fromValue(textId));
        action.setText(translatedText(textId));
    }

    void TranslationManager::registerToolTip(QWidget& widget, const TextId textId) {
        bind(widget, TOOL_TIP, textId);
    }

    void TranslationManager::registerWindowTitle(QWidget& window, const TextId textId) {
        bind(window, WINDOW_TITLE, textId);
    }

    void TranslationManager::bind(QWidget& widget, const char *property, const TextId textId) {
        widget.setProperty(property, QVariant::fromValue(textId));
        widget.installEventFilter(this);
        retranslate(widget);
    }

    bool TranslationManager::eventFilter(QObject *watched, QEvent *event) {
        if (event->type() == QEvent::LanguageChange) {
            if (auto *widget = qobject_cast<QWidget *>(watched)) {
                retranslate(*widget);
            }
        }
        return false;
    }

    void TranslationManager::retranslate(QWidget& widget) {
        const auto labelText = widget.property(LABEL_TEXT);
        if (labelText.isValid()) {
            if (auto *label = qobject_cast<QLabel *>(&widget)) {
                label->setText(translatedText(labelText.value<TextId>()));
            }
        }

        const auto buttonText = widget.property(BUTTON_TEXT);
        if (buttonText.isValid()) {
            if (auto *button = qobject_cast<QAbstractButton *>(&widget)) {
                button->setText(translatedText(buttonText.value<TextId>()));
            }
        }

        const auto toolTip = widget.property(TOOL_TIP);
        if (toolTip.isValid()) {
            const auto text = translatedText(toolTip.value<TextId>());
            widget.setToolTip(text);
            if (auto *button = qobject_cast<QAbstractButton *>(&widget)) {
                const auto *toolButton = qobject_cast<QToolButton *>(button);
                if (button->text().isEmpty() ||
                    (toolButton && toolButton->toolButtonStyle() == Qt::ToolButtonIconOnly)) {
                    button->setAccessibleName(text);
                }
            }
        }

        const auto placeholder = widget.property(LINE_EDIT_PLACEHOLDER);
        if (placeholder.isValid()) {
            if (auto *lineEdit = qobject_cast<QLineEdit *>(&widget)) {
                lineEdit->setPlaceholderText(translatedText(placeholder.value<TextId>()));
            }
        }

        const auto windowTitle = widget.property(WINDOW_TITLE);
        if (windowTitle.isValid()) {
            widget.setWindowTitle(translatedText(windowTitle.value<TextId>()));
        }

        if (auto *comboBox = qobject_cast<QComboBox *>(&widget)) {
            const QVariantList itemTextIds = widget.property(COMBO_BOX_ITEM_TEXT_IDS).toList();
            const qsizetype itemCount = qMin(itemTextIds.size(), comboBox->count());
            for (qsizetype index = 0; index < itemCount; ++index) {
                if (itemTextIds.at(index).isValid()) {
                    comboBox->setItemText(index, translatedText(
                        static_cast<TextId>(itemTextIds.at(index).toInt())));
                }
            }
        }
    }

    QString TranslationManager::translatedText(const TextId textId) {
        switch (textId) {
        case TextId::ApplicationName:
            return QCoreApplication::translate("UI", "OurPaint");
        case TextId::AboutApplicationTagline:
            return QCoreApplication::translate("UI", "OurPaint - the best CAD system in the world");
#ifndef OURPAINT_WASM
        case TextId::LightEditorTitle:
            return QCoreApplication::translate("UI", "OurPaint Light Editor");
#endif
#ifndef OURPAINT_WASM
        case TextId::RecentProjects:
            return QCoreApplication::translate("UI", "Projects");
        case TextId::ProjectSearchPlaceholder:
            return QCoreApplication::translate("UI", "Search projects");
#endif
        case TextId::InvalidDocumentName:
            return QCoreApplication::translate("UI", "Choose a valid, unique document name.");
        case TextId::DocumentNamePlaceholder:
            return QCoreApplication::translate("UI", "Enter file name");
#ifndef OURPAINT_WASM
        case TextId::OpenProjectTitle:
            return QCoreApplication::translate("UI", "Open OurPaint file");
#endif
        case TextId::ProjectFileFilter:
            return QCoreApplication::translate("UI", "OurPaint files (*.ourp)");
#ifndef OURPAINT_WASM
        case TextId::OpenScriptTitle:
            return QCoreApplication::translate("UI", "Open script file");
#endif
        case TextId::ScriptFileFilter:
            return QCoreApplication::translate("UI", "Text scripts (*.txt)");
#ifndef OURPAINT_WASM
        case TextId::OpenDirectoryTooltip:
            return QCoreApplication::translate("UI", "Open directory");
        case TextId::DeleteDocumentTooltip:
            return QCoreApplication::translate("UI", "Delete document");
        case TextId::EditDocumentTooltip:
            return QCoreApplication::translate("UI", "Rename document");
        case TextId::DeleteDocumentConfirmationTitle:
            return QCoreApplication::translate("UI", "Delete document");
        case TextId::DeleteDocumentConfirmationPrompt:
            return QCoreApplication::translate("UI", "Are you sure you want to delete %1?");
        case TextId::SaveDocumentConfirmationTitle:
            return QCoreApplication::translate("UI", "Save document");
        case TextId::SaveDocumentConfirmationPrompt:
            return QCoreApplication::translate("UI", "Save document:");
        case TextId::UnsavedChangesTitle:
            return QCoreApplication::translate("UI", "Unsaved changes");
        case TextId::UnsavedChangesPrompt:
            return QCoreApplication::translate("UI", "Save changes before closing?");
        case TextId::DiscardChanges:
            return QCoreApplication::translate("UI", "Discard");
        case TextId::DocumentSaveFailed:
            return QCoreApplication::translate("UI", "The document could not be saved.");
        case TextId::SaveDocumentPathLabel:
            return QCoreApplication::translate("UI", "Full path");
        case TextId::InvalidSaveDocumentPath:
            return QCoreApplication::translate("UI", "Enter a valid writable .ourp file path.");
#endif
        case TextId::ParameterTitle:
            return QCoreApplication::translate("UI", "Parameter");
        case TextId::ParameterApply:
            return QCoreApplication::translate("UI", "Apply");
        case TextId::ParameterCancel:
            return QCoreApplication::translate("UI", "Cancel");
        case TextId::ConstraintShortcut:
            return QCoreApplication::translate("UI", "Shortcut");
        case TextId::OverflowButtonsTooltip:
            return QCoreApplication::translate("UI", "Show hidden buttons");
        case TextId::ConfirmYes:
            return QCoreApplication::translate("UI", "Yes");
        case TextId::ConfirmNo:
            return QCoreApplication::translate("UI", "No");
#ifndef OURPAINT_WASM
        case TextId::EmptyDocumentList:
            return QCoreApplication::translate("UI", "No projects");
#endif
#ifndef OURPAINT_WASM
        case TextId::NoMatchingProjects:
            return QCoreApplication::translate("UI", "No matching projects");
#endif
#ifndef OURPAINT_WASM
        case TextId::MinimizeTooltip:
            return QCoreApplication::translate("UI", "Minimize");
        case TextId::MaximizeTooltip:
            return QCoreApplication::translate("UI", "Maximize");
        case TextId::RestoreTooltip:
            return QCoreApplication::translate("UI", "Restore");
#endif
        case TextId::CloseTooltip:
            return QCoreApplication::translate("UI", "Close");
        case TextId::EditorFileTooltip:
            return QCoreApplication::translate("UI", "File");
        case TextId::EditorUndoTooltip:
            return QCoreApplication::translate("UI", "Undo");
        case TextId::EditorRedoTooltip:
            return QCoreApplication::translate("UI", "Redo");
        case TextId::EditorDocumentTabsTooltip:
            return QCoreApplication::translate("UI", "Document tabs");
        case TextId::EditorConsoleTooltip:
            return QCoreApplication::translate("UI", "Console");
        case TextId::EditorConstructionTreeTooltip:
            return QCoreApplication::translate("UI", "Construction tree");
        case TextId::EditorSettingsTooltip:
            return QCoreApplication::translate("UI", "Settings");
        case TextId::NewTabTooltip:
            return QCoreApplication::translate("UI", "New tab");
#ifndef OURPAINT_WASM
        case TextId::ReturnToMainTooltip:
            return QCoreApplication::translate("UI", "Return to main window");
#endif
        case TextId::TabRename:
            return QCoreApplication::translate("UI", "Rename");
#ifndef OURPAINT_WASM
        case TextId::TabDelete:
            return QCoreApplication::translate("UI", "Delete tab");
#endif
        case TextId::TabClose:
            return QCoreApplication::translate("UI", "Close tab");
        case TextId::TabCloseOthers:
            return QCoreApplication::translate("UI", "Close other tabs");
        case TextId::TabCloseLeft:
            return QCoreApplication::translate("UI", "Close tabs to the left");
        case TextId::TabCloseRight:
            return QCoreApplication::translate("UI", "Close tabs to the right");
        case TextId::TabCloseAll:
            return QCoreApplication::translate("UI", "Close all tabs");
#ifndef OURPAINT_WASM
        case TextId::TabDetach:
            return QCoreApplication::translate("UI", "Detach");
#endif
        case TextId::SketchingTools:
            return QCoreApplication::translate("UI", "Sketching");
        case TextId::AppearanceTools:
            return QCoreApplication::translate("UI", "Appearance");
        case TextId::SettingsGeneralCategory:
            return QCoreApplication::translate("UI", "General");
        case TextId::SettingsSnapCategory:
            return QCoreApplication::translate("UI", "Snap");
        case TextId::SettingsNotifications:
            return QCoreApplication::translate("UI", "Notifications");
        case TextId::SettingsHideConstraintRendering:
            return QCoreApplication::translate("UI", "Hide constraint rendering");
        case TextId::SettingsSolver:
            return QCoreApplication::translate("UI", "Solver");
        case TextId::SolverNewton:
            return QCoreApplication::translate("UI", "Newton");
        case TextId::SolverNewtonGauss:
            return QCoreApplication::translate("UI", "Newton-Gauss");
        case TextId::DegreesOfFreedom:
            return QCoreApplication::translate("UI", "DOF:");
        case TextId::SettingsLanguage:
            return QCoreApplication::translate("UI", "Language");
        case TextId::SettingsTheme:
            return QCoreApplication::translate("UI", "Theme");
        case TextId::SettingsThemeMain:
            return QCoreApplication::translate("UI", "Main");
        case TextId::SettingsThemeDark:
            return QCoreApplication::translate("UI", "Dark");
        case TextId::SettingsThemeLight:
            return QCoreApplication::translate("UI", "Light");
#ifndef OURPAINT_WASM
        case TextId::SettingsDefaultScriptsDirectory:
            return QCoreApplication::translate("UI", "Default scripts directory");
        case TextId::SettingsDefaultProjectsDirectory:
            return QCoreApplication::translate("UI", "Default projects directory");
#endif
        case TextId::SettingsGrid:
            return QCoreApplication::translate("UI", "Grid");
        case TextId::SettingsSnap:
            return QCoreApplication::translate("UI", "Snap");
        case TextId::SettingsGridStep:
            return QCoreApplication::translate("UI", "Grid step");
        case TextId::SettingsSnapStep:
            return QCoreApplication::translate("UI", "Snap step");
        case TextId::SettingsAutoConstraints:
            return QCoreApplication::translate("UI", "Automatic constraints");
        case TextId::SettingsCoincident:
            return QCoreApplication::translate("UI", "Coincident");
        case TextId::SettingsRays:
            return QCoreApplication::translate("UI", "Rays");
        case TextId::SettingsParallel:
            return QCoreApplication::translate("UI", "Parallel");
        case TextId::SettingsPerpendicular:
            return QCoreApplication::translate("UI", "Perpendicular");
        case TextId::SettingsTangent:
            return QCoreApplication::translate("UI", "Tangent");
        case TextId::SettingsConcentric:
            return QCoreApplication::translate("UI", "Concentric");
        case TextId::SettingsCollinear:
            return QCoreApplication::translate("UI", "Collinear");
        case TextId::SettingsMidpoint:
            return QCoreApplication::translate("UI", "Midpoint");
        case TextId::SettingsQuadrants:
            return QCoreApplication::translate("UI", "Quadrants");
        case TextId::SettingsHorizontal:
            return QCoreApplication::translate("UI", "Horizontal");
        case TextId::SettingsVertical:
            return QCoreApplication::translate("UI", "Vertical");
#ifndef OURPAINT_WASM
        case TextId::SettingsSelectDirectory:
            return QCoreApplication::translate("UI", "Select directory");
#endif
        case TextId::FileOpen:
            return QCoreApplication::translate("UI", "Open file");
        case TextId::FileCreate:
            return QCoreApplication::translate("UI", "Create file");
        case TextId::FileExport:
            return QCoreApplication::translate("UI", "Export");
        case TextId::FileScript:
            return QCoreApplication::translate("UI", "Open script");
#ifndef OURPAINT_WASM
        case TextId::FileSave:
            return QCoreApplication::translate("UI", "Save");
        case TextId::FileSaveAll:
            return QCoreApplication::translate("UI", "Save all");
#else
        case TextId::FileDownload:
            return QCoreApplication::translate("UI", "Download");
        case TextId::FileDownloadAll:
            return QCoreApplication::translate("UI", "Download all");
        case TextId::DownloadDocumentPrompt:
            return QCoreApplication::translate("UI", "Download this file?");
        case TextId::DownloadAllDocumentsPrompt:
            return QCoreApplication::translate("UI", "Download all open files?");
#endif
        case TextId::ExportPng:
            return QCoreApplication::translate("UI", "PNG (*.png)");
        case TextId::ExportJpg:
            return QCoreApplication::translate("UI", "JPG (*.jpg)");
        case TextId::ExportPdf:
            return QCoreApplication::translate("UI", "PDF (*.pdf)");
        case TextId::ExportSvg:
            return QCoreApplication::translate("UI", "SVG (*.svg)");
        case TextId::ExportOurPaint:
            return QCoreApplication::translate("UI", "OurPaint (*.ourp)");
        case TextId::AboutApplication:
            return QCoreApplication::translate("UI", "About application");
        case TextId::InDevelopmentPlaceholder:
            return QCoreApplication::translate("UI", "In development...");
        case TextId::NotificationToolSelected:
            return QCoreApplication::translate("UI", "Tool selected: %1");
        case TextId::NotificationDocumentOpened:
            return QCoreApplication::translate("UI", "Opened document: %1");
        case TextId::NotificationDocumentCreated:
            return QCoreApplication::translate("UI", "Created document: %1");
#ifndef OURPAINT_WASM
        case TextId::NotificationDocumentRemoved:
            return QCoreApplication::translate("UI", "Removed document: %1");
#endif
        case TextId::NotificationDocumentRenamed:
            return QCoreApplication::translate("UI", "Renamed document: %1");
        case TextId::NotificationDocumentClosed:
            return QCoreApplication::translate("UI", "Closed tab: %1");
        case TextId::NotificationUndoRequested:
            return QCoreApplication::translate("UI", "Undo requested");
        case TextId::NotificationRedoRequested:
            return QCoreApplication::translate("UI", "Redo requested");
#ifndef OURPAINT_WASM
        case TextId::FileAssociationTitle:
            return QCoreApplication::translate("UI", "File association");
        case TextId::FileAssociationPrompt:
            return QCoreApplication::translate("UI", "Associate %1 files with this application?");
        case TextId::FileAssociationDontAskAgain:
            return QCoreApplication::translate("UI", "Don't ask again");
        case TextId::FileAssociationRegister:
            return QCoreApplication::translate("UI", "Register");
        case TextId::FileAssociationNotNow:
            return QCoreApplication::translate("UI", "Not now");
        case TextId::FileAssociationFailed:
            return QCoreApplication::translate("UI", "Could not register this file association.");
#endif
        }

        return {};
    }
}
