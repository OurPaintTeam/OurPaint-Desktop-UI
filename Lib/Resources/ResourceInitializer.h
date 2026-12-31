#ifndef OURPAINT_UI_RESOURCEINITIALIZER_H
#define OURPAINT_UI_RESOURCEINITIALIZER_H

#include <QIcon>

namespace UI {
void initializeResources();
QIcon maskIcon(const QString &resourcePath);
}  // namespace UI

#endif  // OURPAINT_UI_RESOURCEINITIALIZER_H
