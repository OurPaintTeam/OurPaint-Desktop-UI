#ifndef OURPAINT_UI_BASETOOLSMENU_H
#define OURPAINT_UI_BASETOOLSMENU_H

#include "BaseMenu.h"
#include "../Controls/SketchToolTypes.h"

#include <QHash>
#include <QList>
#include <optional>

class QAction;
class QEvent;

namespace UI {
    class BaseToolsMenu : public BaseMenu {
        Q_OBJECT

    public:
        explicit BaseToolsMenu(const QList<PrimitiveType>& tools, QWidget *parent = nullptr);
        void setCurrentPrimitive(PrimitiveType type);
        bool containsPrimitive(PrimitiveType type) const;
        bool isPrimitiveEnabled(PrimitiveType type) const;
        bool isPrimitiveVisible(PrimitiveType type) const;
        bool setPrimitiveEnabled(PrimitiveType type, bool enabled);
        bool setPrimitiveVisible(PrimitiveType type, bool visible);
        bool hasVisiblePrimitives() const;
        std::optional<PrimitiveType> firstVisiblePrimitive() const;

    signals:
        void primitiveSelected(PrimitiveType type);

    protected:
        void changeEvent(QEvent *event) override;

    private:
        QHash<QAction *, PrimitiveType> actions_;
    };
}

#endif // OURPAINT_UI_BASETOOLSMENU_H
