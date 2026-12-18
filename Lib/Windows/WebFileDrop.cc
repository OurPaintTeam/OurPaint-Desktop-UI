#include "WebFileDrop.h"

#include "MainWindow.h"

#include <emscripten/bind.h>
#include <emscripten/emscripten.h>

namespace {
    // Match the native document codec's input limit.
    constexpr int MAX_DOCUMENT_BYTES = 64 * 1024 * 1024;
    QPointer<UI::MainWindow> dropWindow;

    void openDroppedDocument(const std::string& name, const emscripten::val& source) {
        const auto window = dropWindow;
        const auto size = source["byteLength"].as<unsigned>();
        if (!window || size > MAX_DOCUMENT_BYTES) {
            return;
        }
        QByteArray contents(size, Qt::Uninitialized);
        if (size != 0) {
            auto *data = reinterpret_cast<unsigned char *>(contents.data());
            emscripten::val(emscripten::typed_memory_view(size, data)).call<void>("set", source);
        }
        window->acceptBrowserFile(QString::fromStdString(name), contents);
    }

    EMSCRIPTEN_BINDINGS(ourpaint_web_file_drop) {
        emscripten::function("ourpaintOpenDroppedDocument", &openDroppedDocument);
    }
}

// Qt 6.4's WASM drop handler doesn't retain each file's name and treats
// generic file bytes as C strings. Intercept only OS file drags before they
// reach Qt; text drags and internal tab drags keep their existing behavior.
EM_JS(void, installDropListeners, (int maximumBytes), {
    const targets = Module["qtContainerElements"] || (Module["canvas"] ? [Module["canvas"]] : []);
    const state = {};
    const hasFilesInApp = (event) => {
        if (!event.dataTransfer || !Array.from(event.dataTransfer.types).includes("Files")) {
            return false;
        }
        const path = event.composedPath();
        return Array.from(targets).some((target) => path.includes(target));
    };
    state.dragover = (event) => {
        if (hasFilesInApp(event)) {
            event.preventDefault();
            event.stopImmediatePropagation();
            event.dataTransfer.dropEffect = "copy";
        }
    };
    state.drop = async (event) => {
        if (!hasFilesInApp(event)) {
            return;
        }
        event.preventDefault();
        event.stopImmediatePropagation();
        const files = Array.from(event.dataTransfer.files);
        for (const file of files) {
            if (Module["ourpaintFileDrop"] !== state) {
                return;
            }
            if (!file.name.toLowerCase().endsWith(".ourp") || file.size > maximumBytes) {
                continue;
            }
            try {
                const bytes = new Uint8Array(await file.arrayBuffer());
                if (Module["ourpaintFileDrop"] === state) {
                    Module["ourpaintOpenDroppedDocument"](file.name, bytes);
                }
            } catch (error) {
                console.warn("Could not read the dropped OurPaint document.", error);
            }
        }
    };
    Module["ourpaintFileDrop"] = state;
    window.addEventListener("dragover", state.dragover, true);
    window.addEventListener("drop", state.drop, true);
});

EM_JS(void, removeDropListeners, (), {
    const state = Module["ourpaintFileDrop"];
    if (state) {
        window.removeEventListener("dragover", state.dragover, true);
        window.removeEventListener("drop", state.drop, true);
        delete Module["ourpaintFileDrop"];
    }
});

void UI::installWebFileDrop(MainWindow& window) {
    removeDropListeners();
    dropWindow = &window;
    installDropListeners(MAX_DOCUMENT_BYTES);
}

void UI::removeWebFileDrop(MainWindow& window) {
    if (dropWindow == &window) {
        dropWindow.clear();
        removeDropListeners();
    }
}
