#include "ConstructionTreeModel.h"

#include "../Controls/SketchToolTypes.h"

#include <QCoreApplication>
#include <QHash>
#include <QRandomGenerator>
#include <QStandardItem>

#include <cmath>
#include <cstddef>

namespace {
    constexpr int MINIMUM_SKETCH_COUNT = 2;
    constexpr int MAXIMUM_SKETCH_COUNT_EXCLUSIVE = 5;
    constexpr int MINIMUM_PRIMITIVE_COUNT = 3;
    constexpr int MAXIMUM_PRIMITIVE_COUNT_EXCLUSIVE = 7;
    constexpr int MINIMUM_CONSTRAINT_COUNT = 2;
    constexpr int MAXIMUM_CONSTRAINT_COUNT_EXCLUSIVE = 6;
    constexpr int MINIMUM_RANDOM_ID = 1000;
    constexpr int MAXIMUM_RANDOM_ID_EXCLUSIVE = 1000000;
    constexpr double MINIMUM_COORDINATE = -100.0;
    constexpr double MAXIMUM_COORDINATE = 100.0;
    constexpr double MINIMUM_PARAMETER = 1.0;
    constexpr double MAXIMUM_PARAMETER = 100.0;
    constexpr double MINIMUM_ANGLE_PARAMETER = 0.0;
    constexpr double MAXIMUM_ANGLE_PARAMETER = 180.0;
    constexpr int DECIMAL_PLACES = 2;
    constexpr int FIRST_SKETCH_NUMBER = 1;

    QStandardItem *makeItem(const QString& text, const bool editable = false) {
        auto *item = new QStandardItem(text);
        item->setEditable(editable);
        return item;
    }

    double randomValue(const double minimum, const double maximum) {
        const double unitValue = QRandomGenerator::global()->generateDouble();
        return minimum + unitValue * (maximum - minimum);
    }

    QString formattedNumber(const double value) {
        return QString::number(value, 'f', DECIMAL_PLACES);
    }

    bool hasParameter(const UI::ConstraintType type) {
        switch (type) {
        case UI::ConstraintType::Angle:
        case UI::ConstraintType::Distance:
        case UI::ConstraintType::Diameter:
        case UI::ConstraintType::HorizontalDistance:
        case UI::ConstraintType::Radius:
        case UI::ConstraintType::VerticalDistance:
            return true;
        default:
            return false;
        }
    }

    double randomParameter(const UI::ConstraintType type) {
        if (type == UI::ConstraintType::Angle) {
            return randomValue(MINIMUM_ANGLE_PARAMETER, MAXIMUM_ANGLE_PARAMETER);
        }
        return randomValue(MINIMUM_PARAMETER, MAXIMUM_PARAMETER);
    }
}

UI::ConstructionTreeModel::ConstructionTreeModel(QObject *parent)
    : QStandardItemModel(parent) {
    setColumnCount(ColumnCount);
    setHorizontalHeaderLabels({QCoreApplication::translate("UI", "Name"),
                               QCoreApplication::translate("UI", "Value")});

    const int sketchCount = QRandomGenerator::global()->bounded(MINIMUM_SKETCH_COUNT,
                                                                 MAXIMUM_SKETCH_COUNT_EXCLUSIVE);
    for (int sketchNumber = FIRST_SKETCH_NUMBER; sketchNumber <= sketchCount; ++sketchNumber) {
        addSketch(sketchNumber);
    }
}

bool UI::ConstructionTreeModel::setData(const QModelIndex& index, const QVariant& value,
                                        const int role) {
    const int numericValueKind = index.data(NumericValueRole).toInt();
    if (role == Qt::EditRole && numericValueKind != NotNumericValue) {
        bool isNumber = false;
        const double numericValue = value.toDouble(&isNumber);
        const double minimum = numericValueKind == ParameterValue
                                   ? MINIMUM_EDITABLE_PARAMETER
                                   : MINIMUM_EDITABLE_VALUE;
        if (!isNumber || !std::isfinite(numericValue) || numericValue < minimum ||
            numericValue > MAXIMUM_EDITABLE_VALUE) {
            return false;
        }
        return QStandardItemModel::setData(index, formattedNumber(numericValue), role);
    }
    return QStandardItemModel::setData(index, value, role);
}

void UI::ConstructionTreeModel::addSketch(const qint32 sketchNumber) {
    auto *sketch = makeItem(QCoreApplication::translate("UI", "Sketch %1").arg(sketchNumber), true);
    auto *sketchValue = makeItem(QString());
    appendRow({sketch, sketchValue});

    auto *primitives = makeItem(QCoreApplication::translate("UI", "Primitives"));
    auto *primitiveValue = makeItem(QString());
    sketch->appendRow({primitives, primitiveValue});

    auto *constraints = makeItem(QCoreApplication::translate("UI", "Constraints"));
    auto *constraintValue = makeItem(QString());
    sketch->appendRow({constraints, constraintValue});

    QHash<int, int> primitiveNameCounts;
    const int primitiveCount = QRandomGenerator::global()->bounded(MINIMUM_PRIMITIVE_COUNT,
                                                                     MAXIMUM_PRIMITIVE_COUNT_EXCLUSIVE);
    for (int index = 0; index < primitiveCount; ++index) {
        const int typeIndex = QRandomGenerator::global()->bounded(static_cast<int>(PRIMITIVE_TYPES.size()));
        const PrimitiveType type = PRIMITIVE_TYPES.at(static_cast<std::size_t>(typeIndex));
        const QString typeName = displayName(type);
        const int typeCount = ++primitiveNameCounts[static_cast<int>(type)];

        auto *primitive = makeItem(QStringLiteral("%1 %2").arg(typeName).arg(typeCount), true);
        auto *primitiveValue = makeItem(QString());
        primitives->appendRow({primitive, primitiveValue});

        addProperty(primitive, QCoreApplication::translate("UI", "Type"), typeName);
        addProperty(primitive, QCoreApplication::translate("UI", "ID"),
                    QString::number(QRandomGenerator::global()->bounded(MINIMUM_RANDOM_ID,
                                                                         MAXIMUM_RANDOM_ID_EXCLUSIVE)));
        addNumericProperty(primitive, QCoreApplication::translate("UI", "X"),
                           randomValue(MINIMUM_COORDINATE, MAXIMUM_COORDINATE));
        addNumericProperty(primitive, QCoreApplication::translate("UI", "Y"),
                           randomValue(MINIMUM_COORDINATE, MAXIMUM_COORDINATE));
    }

    QHash<int, int> constraintNameCounts;
    const int constraintCount = QRandomGenerator::global()->bounded(MINIMUM_CONSTRAINT_COUNT,
                                                                      MAXIMUM_CONSTRAINT_COUNT_EXCLUSIVE);
    for (int index = 0; index < constraintCount; ++index) {
        const int typeIndex = QRandomGenerator::global()->bounded(static_cast<int>(CONSTRAINT_TYPES.size()));
        const ConstraintType type = CONSTRAINT_TYPES.at(static_cast<std::size_t>(typeIndex));
        const QString typeName = displayName(type);
        const int typeCount = ++constraintNameCounts[static_cast<int>(type)];

        auto *constraint = makeItem(QStringLiteral("%1 %2").arg(typeName).arg(typeCount), true);
        auto *constraintValue = makeItem(QString());
        constraints->appendRow({constraint, constraintValue});

        addProperty(constraint, QCoreApplication::translate("UI", "Type"), typeName);
        addProperty(constraint, QCoreApplication::translate("UI", "ID"),
                    QString::number(QRandomGenerator::global()->bounded(MINIMUM_RANDOM_ID,
                                                                         MAXIMUM_RANDOM_ID_EXCLUSIVE)));
        if (hasParameter(type)) {
            addNumericProperty(constraint, QCoreApplication::translate("UI", "Parameter"),
                               randomParameter(type), true);
        }
    }
}

void UI::ConstructionTreeModel::addProperty(QStandardItem *parent, const QString& name,
                                            const QString& value) {
    auto *property = makeItem(name);
    auto *propertyValue = makeItem(value);
    parent->appendRow({property, propertyValue});
}

void UI::ConstructionTreeModel::addNumericProperty(QStandardItem *parent, const QString& name,
                                                    const double value, const bool isParameter) {
    auto *property = makeItem(name);
    auto *propertyValue = makeItem(formattedNumber(value), true);
    propertyValue->setData(isParameter ? ParameterValue : CoordinateValue, NumericValueRole);
    parent->appendRow({property, propertyValue});
}
