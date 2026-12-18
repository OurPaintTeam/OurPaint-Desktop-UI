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
        OpenScriptFile,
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
        SaveDocument,
        SaveAllDocuments,
        Undo,
        Redo,
        ToggleDocumentTabs,
        ToggleConsole,
        ToggleConstructionTree,
        ToggleSettings,
        SelectDocument,
        RenameDocument,
        CloseDocument,
        DeleteDocument,
#ifndef OURPAINT_WASM
        DetachDocument,
        ReturnDocumentToMain,
#endif
        ActivateSketchAction,
        UpdateSettings,
        OpenRecentFilesMenu,
        DownloadDocument,
        DownloadAllDocuments,
        ToggleCoincidentConstraintOption,
        ToggleRaysConstraintOption,
        ToggleConcentricConstraintOption,
        ToggleCollinearConstraintOption,
        ToggleMidpointConstraintOption,
        ToggleQuadrantsConstraintOption,
        ToggleParallelConstraintOption,
        TogglePerpendicularConstraintOption,
        ToggleTangentConstraintOption,
        ToggleHorizontalConstraintOption,
        ToggleVerticalConstraintOption
    };

    struct DocumentRenamePayload {
        DocumentRenamePayload(DocumentID documentId, const QString& name)
            : documentId(documentId), name(name) {
        }

        DocumentID documentId;
        QString name;
    };

    struct DocumentRenameByPathPayload {
        DocumentRenameByPathPayload(const QString& documentPath, const QString& documentName)
            : path(documentPath), name(documentName) {
        }

        QString path;
        QString name;
    };

    struct DocumentSketchPayload {
        DocumentID documentId{0};
        SketchAction action;
    };

    struct SettingsChangePayload {
        SettingsCategory category{SettingsCategory::General};
        SettingsField field{SettingsField::DefaultProjectsDirectory};
        QVariant value;
    };

    using ActionPayload = std::variant<std::monostate, QString, DocumentID,
                                       DocumentRenamePayload, DocumentRenameByPathPayload,
                                       DocumentSketchPayload, SettingsChangePayload, SketchAction, bool>;

    struct ActionRequest {
        ActionId id{ActionId::OpenDocumentFile};
        ActionPayload payload;
    };
}

Q_DECLARE_METATYPE(UI::ActionId)
Q_DECLARE_METATYPE(UI::ActionRequest)

#endif // OURPAINT_UI_ACTIONS_ACTIONTYPES_H
