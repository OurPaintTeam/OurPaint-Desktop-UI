#ifndef OURPAINT_DESKTOP_UI_TOOLBAR_H
#define OURPAINT_DESKTOP_UI_TOOLBAR_H

#include <QWidget>
#include <QHash>
#include <QSet>
#include <QPair>

class QHBoxLayout;
class QPushButton;
class QStackedWidget;
class QWheelEvent;
class QLabel;
class QFrame;
class QPropertyAnimation;
class QFrame;
class QVBoxLayout;

namespace UI {
    enum class WorkspaceMode;
    enum class ToolsType;
    enum class ConstraintType;
    enum class PrimitiveType;
    class MenuButton;
} // namespace UI

namespace UI {
    class SlotWidget;
    class ContainerWidget;
    class LineMenu;
    class CircleMenu;
    class ArcMenu;


    class ToolBar final : public QWidget {
        Q_OBJECT

    public:
        explicit ToolBar(QWidget *parent = nullptr);

        void showAllElements();
        void hideAllElements();

        void setDOF(int value);

        void setMode(UI::WorkspaceMode mode);
        UI::WorkspaceMode mode() const;

        void setActiveTool(ToolsType tool);
        void setActiveTool(PrimitiveType tool);
        void takeOffHint();
        void clearActiveTool();
        void setActiveTool(ConstraintType vecTools);
        void setHintConstraintTools(const QVector<ConstraintType>& vecTools);
        void setHintTool(ToolsType tool);
        void setHintTool(PrimitiveType tool);
        void setHintTool(ConstraintType tool);
        void setHintTools(const QVector<ToolsType>& tools);
        void setHintTools(const QVector<PrimitiveType>& tools);
        void setHintTools(const QVector<ConstraintType>& tools);
        void setHintAllTools();
        QLabel* getStatisticsField() const;

    signals:
        void primitiveTriggered(PrimitiveType type);
        void constraintTriggered(ConstraintType type);
        void toolsTriggered(ToolsType type);

    protected:
        void changeEvent(QEvent *e) override;
        void wheelEvent(QWheelEvent *event) override;
        void resizeEvent(QResizeEvent *event) override;

    private slots:
        void handlePrimitiveActionSlot(const QAction *action);

    private:
        void translate() const;
        void updateResponsiveVisibility();
        void setButtonVisibleAnimated(QPushButton *button, bool visible);
        void showOverflowMenu();
        void restoreOverflowButtons();

        void initLayout();
        void initFiguresLane();
        void initConstraintsLane();
        void initSignals();
        void setActiveTool(QPushButton *tool);
        void addHintButton(QPushButton *button);

    private:
        // MENUS
        ArcMenu *arcMenu_{nullptr};
        CircleMenu *circleMenu_{nullptr};
        LineMenu *lineMenu_{nullptr};

        // TOOLS
        ContainerWidget *constructionContainer_{nullptr};
        QPushButton *constructionTool_{nullptr};

        // PRIMITIVES
        QPushButton *pointPrimitive_{nullptr};
        MenuButton *linePrimitive_{nullptr};
        MenuButton *circlePrimitive_{nullptr};
        MenuButton *arcPrimitive_{nullptr};
        QPushButton *cubicBezierPrimitive_{nullptr};

        // STATISTICS
        ContainerWidget *statisticsContainer_{nullptr};
        QFrame *statisticsSeparator_{nullptr};
        QLabel *statisticsField_{nullptr};

        QPushButton *activeTool_{nullptr};
        QVector<QPushButton*> hints_;


        // CONSTRAINTS
        struct ConstraintConfig {
            QString icon;
            QAction *action;
            QPushButton *button;
            ConstraintType type;
        };


        QVector<ConstraintConfig> constraints_;

        // LAYOUT
        QStackedWidget *stack_{nullptr};
        QHBoxLayout *mainLayout_{nullptr};
        QPushButton *overflowButton_{nullptr};
        QFrame *overflowPopup_{nullptr};
        QHBoxLayout *overflowLayout_{nullptr};
        QHash<QPushButton*, QPair<ContainerWidget*, int> > overflowOrigins_;
        QSet<QPushButton*> responsiveHiddenButtons_;

        QWidget *firstLaneWidget_{nullptr};
        QHBoxLayout *firstLayout_{nullptr};

        QWidget *secondLaneWidget_{nullptr};
        QHBoxLayout *secondLayout_{nullptr};

        SlotWidget *figuresSlot_{nullptr};
        ContainerWidget *figuresContainer_{nullptr};

        SlotWidget *reqsSlot_{nullptr};
        ContainerWidget *reqsContainer_{nullptr};

        bool isFirstLaneVisible_{true};
        int dofValue_{0};

        QHash<QPushButton*, QPropertyAnimation*> visibilityAnimations_;
        QHash<QPushButton*, bool> visibilityTargets_;
    };
} // namespace UI

#endif // OURPAINT_DESKTOP_UI_TOOLBAR_H
