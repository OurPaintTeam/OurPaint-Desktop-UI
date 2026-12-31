#include "ConstructionTreeModel.h"

#include <QCoreApplication>
#include <cmath>

namespace {
constexpr qint32 DECIMAL_PLACES = 2;

QString formattedNumber(const double value) { return QString::number(value, 'f', DECIMAL_PLACES); }
}  // namespace

UI::ConstructionTreeModel::ConstructionTreeModel(QObject *parent) : QStandardItemModel(parent) {
    setColumnCount(ColumnCount);
    setHorizontalHeaderLabels({QCoreApplication::translate("UI", "Name"), QCoreApplication::translate("UI", "Value")});
}

bool UI::ConstructionTreeModel::setData(const QModelIndex &index, const QVariant &value, const int role) {
    const int numericValueKind = index.data(NumericValueRole).toInt();
    if (role == Qt::EditRole && numericValueKind != NotNumericValue) {
        bool isNumber = false;
        const double numericValue = value.toDouble(&isNumber);
        const double minimum = numericValueKind == ParameterValue ? MINIMUM_EDITABLE_PARAMETER : MINIMUM_EDITABLE_VALUE;
        if (!isNumber || !std::isfinite(numericValue) || numericValue < minimum || numericValue > MAXIMUM_EDITABLE_VALUE) {
            return false;
        }
        return QStandardItemModel::setData(index, formattedNumber(numericValue), role);
    }
    return QStandardItemModel::setData(index, value, role);
}
