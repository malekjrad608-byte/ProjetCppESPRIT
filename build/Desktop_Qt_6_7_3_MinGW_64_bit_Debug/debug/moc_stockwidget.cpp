/****************************************************************************
** Meta object code from reading C++ file 'stockwidget.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.7.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/stock/stockwidget.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'stockwidget.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 68
#error "This file was generated using the moc from 6.7.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {

#ifdef QT_MOC_HAS_STRINGDATA
struct qt_meta_stringdata_CLASSStockWidgetENDCLASS_t {};
constexpr auto qt_meta_stringdata_CLASSStockWidgetENDCLASS = QtMocHelpers::stringData(
    "StockWidget",
    "systemAlertRequested",
    "",
    "message",
    "openMovementDialog",
    "showMovementHistory",
    "addWeighedArticle",
    "kg",
    "existing",
    "exportInventory",
    "editSelectedItem",
    "editArticle",
    "index",
    "deleteSelectedItem",
    "showStatistics",
    "openPurchasesModule",
    "openAlertsModule",
    "openReplenishmentModule"
);
#else  // !QT_MOC_HAS_STRINGDATA
#error "qtmochelpers.h not found or too old."
#endif // !QT_MOC_HAS_STRINGDATA
} // unnamed namespace

Q_CONSTINIT static const uint qt_meta_data_CLASSStockWidgetENDCLASS[] = {

 // content:
      12,       // revision
       0,       // classname
       0,    0, // classinfo
      14,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    1,   98,    2, 0x06,    1 /* Public */,

 // slots: name, argc, parameters, tag, flags, initial metatype offsets
       4,    0,  101,    2, 0x0a,    3 /* Public */,
       5,    0,  102,    2, 0x0a,    4 /* Public */,
       6,    2,  103,    2, 0x0a,    5 /* Public */,
       6,    1,  108,    2, 0x2a,    8 /* Public | MethodCloned */,
       9,    0,  111,    2, 0x08,   10 /* Private */,
      10,    0,  112,    2, 0x08,   11 /* Private */,
      11,    2,  113,    2, 0x08,   12 /* Private */,
      11,    1,  118,    2, 0x28,   15 /* Private | MethodCloned */,
      13,    0,  121,    2, 0x08,   17 /* Private */,
      14,    0,  122,    2, 0x08,   18 /* Private */,
      15,    0,  123,    2, 0x08,   19 /* Private */,
      16,    0,  124,    2, 0x08,   20 /* Private */,
      17,    0,  125,    2, 0x08,   21 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Double, QMetaType::Bool,    7,    8,
    QMetaType::Void, QMetaType::Double,    7,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, QMetaType::Double,   12,    7,
    QMetaType::Void, QMetaType::Int,   12,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

Q_CONSTINIT const QMetaObject StockWidget::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_CLASSStockWidgetENDCLASS.offsetsAndSizes,
    qt_meta_data_CLASSStockWidgetENDCLASS,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_stringdata_CLASSStockWidgetENDCLASS_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<StockWidget, std::true_type>,
        // method 'systemAlertRequested'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'openMovementDialog'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'showMovementHistory'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'addWeighedArticle'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<double, std::false_type>,
        QtPrivate::TypeAndForceComplete<bool, std::false_type>,
        // method 'addWeighedArticle'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<double, std::false_type>,
        // method 'exportInventory'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'editSelectedItem'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'editArticle'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        QtPrivate::TypeAndForceComplete<double, std::false_type>,
        // method 'editArticle'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'deleteSelectedItem'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'showStatistics'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'openPurchasesModule'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'openAlertsModule'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'openReplenishmentModule'
        QtPrivate::TypeAndForceComplete<void, std::false_type>
    >,
    nullptr
} };

void StockWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<StockWidget *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->systemAlertRequested((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 1: _t->openMovementDialog(); break;
        case 2: _t->showMovementHistory(); break;
        case 3: _t->addWeighedArticle((*reinterpret_cast< std::add_pointer_t<double>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<bool>>(_a[2]))); break;
        case 4: _t->addWeighedArticle((*reinterpret_cast< std::add_pointer_t<double>>(_a[1]))); break;
        case 5: _t->exportInventory(); break;
        case 6: _t->editSelectedItem(); break;
        case 7: _t->editArticle((*reinterpret_cast< std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<double>>(_a[2]))); break;
        case 8: _t->editArticle((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 9: _t->deleteSelectedItem(); break;
        case 10: _t->showStatistics(); break;
        case 11: _t->openPurchasesModule(); break;
        case 12: _t->openAlertsModule(); break;
        case 13: _t->openReplenishmentModule(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (StockWidget::*)(const QString & );
            if (_t _q_method = &StockWidget::systemAlertRequested; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
    }
}

const QMetaObject *StockWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *StockWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_CLASSStockWidgetENDCLASS.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int StockWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 14)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 14;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 14)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 14;
    }
    return _id;
}

// SIGNAL 0
void StockWidget::systemAlertRequested(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
QT_WARNING_POP
