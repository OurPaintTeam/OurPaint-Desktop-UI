#ifndef OURPAINT_UI_CONSTRUCTIONTREEMODEL_H
#define OURPAINT_UI_CONSTRUCTIONTREEMODEL_H

#include <QStandardItemModel>
#include <QtGlobal>
#include <QVariant>

namespace UI {
    class ConstructionTreeModel final : public QStandardItemModel {
        Q_OBJECT

    public:
        static constexpr int NotNumericValue = 0;
        static constexpr int NumericValueRole = Qt::UserRole + 1;
        static constexpr int CoordinateValue = 1;
        static constexpr int ParameterValue = 2;
        static constexpr int NameColumn = 0;
        static constexpr int ValueColumn = 1;
        static constexpr int ColumnCount = 2;
        static constexpr int PrimitivesCategoryRow = 0;
        static constexpr int ConstraintsCategoryRow = 1;
        static constexpr double MINIMUM_EDITABLE_VALUE = -1000000.0;
        static constexpr double MINIMUM_EDITABLE_PARAMETER = 0.0;
        static constexpr double MAXIMUM_EDITABLE_VALUE = 1000000.0;

        explicit ConstructionTreeModel(QObject *parent = nullptr);
        bool setData(const QModelIndex& index, const QVariant& value,
                     int role = Qt::EditRole) override;

    private:
        void addSketch(qint32 sketchNumber);
        void addProperty(QStandardItem *parent, const QString& name, const QString& value);
        void addNumericProperty(QStandardItem *parent, const QString& name, double value,
                                bool isParameter = false);
    };
}

#endif // OURPAINT_UI_CONSTRUCTIONTREEMODEL_H
