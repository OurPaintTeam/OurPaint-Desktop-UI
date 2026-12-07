#include "WindowManager.h"
#include "LightEditorWindow.h"

namespace UI {
    WindowManager::~WindowManager() {
        clear();
    }


    LightEditorWindow* WindowManager::find(DocumentId documentId) const {
        return windows_.value(documentId).data();
    }


    LightEditorWindow* WindowManager::create(const ProjectData& project, bool *wasCreated) {
        if (wasCreated) {
            *wasCreated = false;
        }
        if (project.id < 0) {
            return nullptr;
        }

        if (LightEditorWindow *existing = find(project.id)) {
            if (wasCreated) {
                *wasCreated = false;
            }
            return existing;
        }

        auto *window = new LightEditorWindow(project);
        windows_.insert(project.id, window);
        if (wasCreated) {
            *wasCreated = true;
        }
        return window;
    }


    void WindowManager::remove(DocumentId documentId) {
        QPointer<LightEditorWindow> window = windows_.take(documentId);
        if (!window) {
            return;
        }
        window->deleteLater();
    }


    QVector<LightEditorWindow*> WindowManager::all() const {
        QVector<LightEditorWindow*> result;
        result.reserve(windows_.size());
        for (auto it = windows_.cbegin(); it != windows_.cend(); ++it) {
            if (it.value()) { result.push_back(it.value().data()); }
        }
        return result;
    }


    void WindowManager::clear() {
        const auto windows = windows_;
        windows_.clear();
        for (const auto& window: windows) {
            if (window) { delete window.data(); }
        }
    }
} // namespace UI
