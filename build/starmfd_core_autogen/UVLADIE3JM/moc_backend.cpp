/****************************************************************************
** Meta object code from reading C++ file 'backend.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.12.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/backend.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'backend.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.12.1. It"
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
struct qt_meta_tag_ZN7BackendE_t {};
} // unnamed namespace

template <> constexpr inline auto Backend::qt_create_metaobjectdata<qt_meta_tag_ZN7BackendE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "Backend",
        "settingsChanged",
        "",
        "connectionChanged",
        "telemetryChanged",
        "connectLive",
        "endpoint",
        "passphrase",
        "reconnect",
        "disconnectLive",
        "toggleDemo",
        "setDemoScenario",
        "scenario",
        "togglePause",
        "toggleDebugBar",
        "demoMode",
        "demoScenario",
        "paused",
        "showDebugBar",
        "connectionState",
        "errorDetail",
        "activeMode",
        "hasFrame",
        "sequence",
        "frameRateHz",
        "gameMenuOpen",
        "gameState",
        "gameMode",
        "actor",
        "QVariantMap",
        "contract",
        "vehicle",
        "weapons",
        "turret",
        "debugInfo",
        "recentEvents",
        "QVariantList"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'settingsChanged'
        QtMocHelpers::SignalData<void()>(1, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'connectionChanged'
        QtMocHelpers::SignalData<void()>(3, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'telemetryChanged'
        QtMocHelpers::SignalData<void()>(4, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'connectLive'
        QtMocHelpers::MethodData<QString(const QString &, const QString &)>(5, 2, QMC::AccessPublic, QMetaType::QString, {{
            { QMetaType::QString, 6 }, { QMetaType::QString, 7 },
        }}),
        // Method 'reconnect'
        QtMocHelpers::MethodData<void()>(8, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'disconnectLive'
        QtMocHelpers::MethodData<void()>(9, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'toggleDemo'
        QtMocHelpers::MethodData<void()>(10, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'setDemoScenario'
        QtMocHelpers::MethodData<void(int)>(11, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 12 },
        }}),
        // Method 'togglePause'
        QtMocHelpers::MethodData<void()>(13, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'toggleDebugBar'
        QtMocHelpers::MethodData<void()>(14, 2, QMC::AccessPublic, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'endpoint'
        QtMocHelpers::PropertyData<QString>(6, QMetaType::QString, QMC::DefaultPropertyFlags, 0),
        // property 'passphrase'
        QtMocHelpers::PropertyData<QString>(7, QMetaType::QString, QMC::DefaultPropertyFlags, 0),
        // property 'demoMode'
        QtMocHelpers::PropertyData<bool>(15, QMetaType::Bool, QMC::DefaultPropertyFlags, 1),
        // property 'demoScenario'
        QtMocHelpers::PropertyData<int>(16, QMetaType::Int, QMC::DefaultPropertyFlags, 1),
        // property 'paused'
        QtMocHelpers::PropertyData<bool>(17, QMetaType::Bool, QMC::DefaultPropertyFlags, 1),
        // property 'showDebugBar'
        QtMocHelpers::PropertyData<bool>(18, QMetaType::Bool, QMC::DefaultPropertyFlags, 1),
        // property 'connectionState'
        QtMocHelpers::PropertyData<QString>(19, QMetaType::QString, QMC::DefaultPropertyFlags, 1),
        // property 'errorDetail'
        QtMocHelpers::PropertyData<QString>(20, QMetaType::QString, QMC::DefaultPropertyFlags, 1),
        // property 'activeMode'
        QtMocHelpers::PropertyData<QString>(21, QMetaType::QString, QMC::DefaultPropertyFlags, 2),
        // property 'hasFrame'
        QtMocHelpers::PropertyData<bool>(22, QMetaType::Bool, QMC::DefaultPropertyFlags, 2),
        // property 'sequence'
        QtMocHelpers::PropertyData<qulonglong>(23, QMetaType::ULongLong, QMC::DefaultPropertyFlags, 2),
        // property 'frameRateHz'
        QtMocHelpers::PropertyData<double>(24, QMetaType::Double, QMC::DefaultPropertyFlags, 2),
        // property 'gameMenuOpen'
        QtMocHelpers::PropertyData<bool>(25, QMetaType::Bool, QMC::DefaultPropertyFlags, 2),
        // property 'gameState'
        QtMocHelpers::PropertyData<QString>(26, QMetaType::QString, QMC::DefaultPropertyFlags, 2),
        // property 'gameMode'
        QtMocHelpers::PropertyData<QString>(27, QMetaType::QString, QMC::DefaultPropertyFlags, 2),
        // property 'actor'
        QtMocHelpers::PropertyData<QVariantMap>(28, 0x80000000 | 29, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 2),
        // property 'contract'
        QtMocHelpers::PropertyData<QVariantMap>(30, 0x80000000 | 29, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 2),
        // property 'vehicle'
        QtMocHelpers::PropertyData<QVariantMap>(31, 0x80000000 | 29, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 2),
        // property 'weapons'
        QtMocHelpers::PropertyData<QVariantMap>(32, 0x80000000 | 29, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 2),
        // property 'turret'
        QtMocHelpers::PropertyData<QVariantMap>(33, 0x80000000 | 29, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 2),
        // property 'debugInfo'
        QtMocHelpers::PropertyData<QVariantMap>(34, 0x80000000 | 29, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 2),
        // property 'recentEvents'
        QtMocHelpers::PropertyData<QVariantList>(35, 0x80000000 | 36, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 2),
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<Backend, qt_meta_tag_ZN7BackendE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject Backend::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN7BackendE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN7BackendE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN7BackendE_t>.metaTypes,
    nullptr
} };

void Backend::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<Backend *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->settingsChanged(); break;
        case 1: _t->connectionChanged(); break;
        case 2: _t->telemetryChanged(); break;
        case 3: { QString _r = _t->connectLive((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])));
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 4: _t->reconnect(); break;
        case 5: _t->disconnectLive(); break;
        case 6: _t->toggleDemo(); break;
        case 7: _t->setDemoScenario((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 8: _t->togglePause(); break;
        case 9: _t->toggleDebugBar(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (Backend::*)()>(_a, &Backend::settingsChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (Backend::*)()>(_a, &Backend::connectionChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (Backend::*)()>(_a, &Backend::telemetryChanged, 2))
            return;
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<QString*>(_v) = _t->endpoint(); break;
        case 1: *reinterpret_cast<QString*>(_v) = _t->passphrase(); break;
        case 2: *reinterpret_cast<bool*>(_v) = _t->demoMode(); break;
        case 3: *reinterpret_cast<int*>(_v) = _t->demoScenario(); break;
        case 4: *reinterpret_cast<bool*>(_v) = _t->paused(); break;
        case 5: *reinterpret_cast<bool*>(_v) = _t->showDebugBar(); break;
        case 6: *reinterpret_cast<QString*>(_v) = _t->connectionState(); break;
        case 7: *reinterpret_cast<QString*>(_v) = _t->errorDetail(); break;
        case 8: *reinterpret_cast<QString*>(_v) = _t->activeMode(); break;
        case 9: *reinterpret_cast<bool*>(_v) = _t->hasFrame(); break;
        case 10: *reinterpret_cast<qulonglong*>(_v) = _t->sequence(); break;
        case 11: *reinterpret_cast<double*>(_v) = _t->frameRateHz(); break;
        case 12: *reinterpret_cast<bool*>(_v) = _t->gameMenuOpen(); break;
        case 13: *reinterpret_cast<QString*>(_v) = _t->gameState(); break;
        case 14: *reinterpret_cast<QString*>(_v) = _t->gameMode(); break;
        case 15: *reinterpret_cast<QVariantMap*>(_v) = _t->actor(); break;
        case 16: *reinterpret_cast<QVariantMap*>(_v) = _t->contract(); break;
        case 17: *reinterpret_cast<QVariantMap*>(_v) = _t->vehicle(); break;
        case 18: *reinterpret_cast<QVariantMap*>(_v) = _t->weapons(); break;
        case 19: *reinterpret_cast<QVariantMap*>(_v) = _t->turret(); break;
        case 20: *reinterpret_cast<QVariantMap*>(_v) = _t->debugInfo(); break;
        case 21: *reinterpret_cast<QVariantList*>(_v) = _t->recentEvents(); break;
        default: break;
        }
    }
}

const QMetaObject *Backend::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Backend::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN7BackendE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int Backend::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 10)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 10;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 10)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 10;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 22;
    }
    return _id;
}

// SIGNAL 0
void Backend::settingsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void Backend::connectionChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void Backend::telemetryChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}
QT_WARNING_POP
