#ifndef OURPAINT_WINDOW_MANAGER_H
#define OURPAINT_WINDOW_MANAGER_H

#include "DocumentTypes.h"
#include <QMap>
#include <QPointer>
#include <QVector>

namespace UI {
    class LightEditorWindow;


    // Owns floating editor windows. UIManager remains responsible for public API events.
    class WindowManager final {
    public:
        WindowManager() = default;
        ~WindowManager();
        WindowManager(const WindowManager&) = delete;
        WindowManager& operator=(const WindowManager&) = delete;

        LightEditorWindow* find(DocumentId documentId) const;
        LightEditorWindow* create(const ProjectData& project, bool *wasCreated = nullptr);
        void remove(DocumentId documentId);
        QVector<LightEditorWindow*> all() const;
        void clear();

    private:
        QMap<DocumentId, QPointer<LightEditorWindow> > windows_;
    };
} // namespace UI

#endif // OURPAINT_WINDOW_MANAGER_H
