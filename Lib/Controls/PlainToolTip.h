#pragma once

#include <QTextDocument>

namespace UI::Detail {
// Never let document names and paths select Qt's rich text renderer.
inline QString plainToolTip(const QString &text) { return Qt::mightBeRichText(text) ? Qt::convertFromPlainText(text) : text; }
}  // namespace UI::Detail
