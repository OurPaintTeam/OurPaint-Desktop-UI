#ifndef OURPAINT_UI_DOCUMENTFILEINFO_H
#define OURPAINT_UI_DOCUMENTFILEINFO_H

#include <QString>
#ifdef OURPAINT_WASM
#include "DocumentInfo.h"
#endif

namespace UI {
    struct DocumentFileInfo {
        QString name;
#ifdef OURPAINT_WASM
        DocumentID id{0};
#else
        QString path;
#endif
    };
}

#endif // OURPAINT_UI_DOCUMENTFILEINFO_H
