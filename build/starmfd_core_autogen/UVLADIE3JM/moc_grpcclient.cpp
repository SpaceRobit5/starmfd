/****************************************************************************
** Meta object code from reading C++ file 'grpcclient.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.12.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/grpcclient.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'grpcclient.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN19GrpcTelemetryClientE_t {};
} // unnamed namespace

template <> constexpr inline auto GrpcTelemetryClient::qt_create_metaobjectdata<qt_meta_tag_ZN19GrpcTelemetryClientE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "GrpcTelemetryClient",
        "streamOpened",
        "",
        "frameReceived",
        "protobufPayload",
        "streamClosed",
        "GrpcTelemetryClient::Status",
        "status",
        "message",
        "Status",
        "Ok",
        "Cancelled",
        "Unknown",
        "InvalidArgument",
        "DeadlineExceeded",
        "NotFound",
        "PermissionDenied",
        "ResourceExhausted",
        "Unimplemented",
        "Internal",
        "Unavailable",
        "Unauthenticated"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'streamOpened'
        QtMocHelpers::SignalData<void()>(1, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'frameReceived'
        QtMocHelpers::SignalData<void(const QByteArray &)>(3, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QByteArray, 4 },
        }}),
        // Signal 'streamClosed'
        QtMocHelpers::SignalData<void(GrpcTelemetryClient::Status, const QString &)>(5, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 7 }, { QMetaType::QString, 8 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
        // enum 'Status'
        QtMocHelpers::EnumData<enum Status>(9, 9, QMC::EnumIsScoped).add({
            {   10, Status::Ok },
            {   11, Status::Cancelled },
            {   12, Status::Unknown },
            {   13, Status::InvalidArgument },
            {   14, Status::DeadlineExceeded },
            {   15, Status::NotFound },
            {   16, Status::PermissionDenied },
            {   17, Status::ResourceExhausted },
            {   18, Status::Unimplemented },
            {   19, Status::Internal },
            {   20, Status::Unavailable },
            {   21, Status::Unauthenticated },
        }),
    };
    return QtMocHelpers::metaObjectData<GrpcTelemetryClient, qt_meta_tag_ZN19GrpcTelemetryClientE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject GrpcTelemetryClient::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN19GrpcTelemetryClientE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN19GrpcTelemetryClientE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN19GrpcTelemetryClientE_t>.metaTypes,
    nullptr
} };

void GrpcTelemetryClient::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<GrpcTelemetryClient *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->streamOpened(); break;
        case 1: _t->frameReceived((*reinterpret_cast<std::add_pointer_t<QByteArray>>(_a[1]))); break;
        case 2: _t->streamClosed((*reinterpret_cast<std::add_pointer_t<GrpcTelemetryClient::Status>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (GrpcTelemetryClient::*)()>(_a, &GrpcTelemetryClient::streamOpened, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (GrpcTelemetryClient::*)(const QByteArray & )>(_a, &GrpcTelemetryClient::frameReceived, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (GrpcTelemetryClient::*)(GrpcTelemetryClient::Status , const QString & )>(_a, &GrpcTelemetryClient::streamClosed, 2))
            return;
    }
}

const QMetaObject *GrpcTelemetryClient::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *GrpcTelemetryClient::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN19GrpcTelemetryClientE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int GrpcTelemetryClient::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 3)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 3;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 3)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 3;
    }
    return _id;
}

// SIGNAL 0
void GrpcTelemetryClient::streamOpened()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void GrpcTelemetryClient::frameReceived(const QByteArray & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 1, nullptr, _t1);
}

// SIGNAL 2
void GrpcTelemetryClient::streamClosed(GrpcTelemetryClient::Status _t1, const QString & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1, _t2);
}
QT_WARNING_POP
