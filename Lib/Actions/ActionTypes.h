#ifndef OURPAINT_UI_ACTIONS_ACTIONTYPES_H
#define OURPAINT_UI_ACTIONS_ACTIONTYPES_H

#include "../Controls/SketchToolTypes.h"
#include "../Documents/DocumentInfo.h"
#include "../Settings/SettingsData.h"

#include <QMetaType>
#include <QString>

#include <variant>

namespace UI {
    enum class ActionId {
        OpenDocumentFile,
#ifndef OURPAINT_WASM
        OpenScriptFile,
#endif
        OpenFileMenu,
        OpenAboutMenu,
        CreateDocument,
        OpenExportMenu,
        ShowAboutApplication,
        ExportPng,
        ExportJpg,
        ExportPdf,
        ExportSvg,
        ExportOurPaint,
#ifdef OURPAINT_WASM
        DownloadDocument,
        DownloadAllDocuments,
#else
        SaveDocument,
        SaveAllDocuments,
#endif
        Undo,
        Redo,
        ToggleDocumentTabs,
        ToggleConsole,
        ToggleConstructionTree,
        ToggleSettings,
        SelectDocument,
        RenameDocument,
        CloseDocument,
#ifndef OURPAINT_WASM
        DeleteDocument,
        DetachDocument,
        ReturnDocumentToMain,
#endif
        ActivateSketchAction,
        UpdateSettings
    };

    struct DocumentRenamePayload {
        DocumentRenamePayload(DocumentID documentId, const QString& name)
            : documentId(documentId), name(name) {
        }

        DocumentID documentId;
        QString name;
    };

#ifndef OURPAINT_WASM
    struct DocumentRenameByPathPayload {
        DocumentRenameByPathPayload(const QString& documentPath, const QString& documentName)
            : path(documentPath), name(documentName) {
        }

        QString path;
        QString name;
    };
#endif

    struct DocumentSketchPayload {
        DocumentID documentId{0};
        SketchAction action;
    };

    struct SettingsChangePayload {
        SettingsCategory category{SettingsCategory::General};
#ifdef OURPAINT_WASM
        SettingsField field{SettingsField::NotificationsEnabled};
#else
        SettingsField field{SettingsField::DefaultProjectsDirectory};
#endif
        QVariant value;
    };

    using ActionPayload = std::variant<std::monostate, QString, DocumentID,
                                       DocumentRenamePayload,
#ifndef OURPAINT_WASM
                                       DocumentRenameByPathPayload,
#endif
                                       DocumentSketchPayload, SettingsChangePayload, SketchAction>;

    struct ActionRequest {
        ActionId id{ActionId::OpenDocumentFile};
        ActionPayload payload;
    };
}

Q_DECLARE_METATYPE(UI::ActionId)
Q_DECLARE_METATYPE(UI::ActionRequest)

#endif // OURPAINT_UI_ACTIONS_ACTIONTYPES_H
