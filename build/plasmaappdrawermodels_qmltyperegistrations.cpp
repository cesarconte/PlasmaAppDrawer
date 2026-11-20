/****************************************************************************
** Generated QML type registration code
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <QtQml/qqml.h>
#include <QtQml/qqmlmoduleregistration.h>

#if __has_include(<appmodel.h>)
#  include <appmodel.h>
#endif
#if __has_include(<runnersmodel.h>)
#  include <runnersmodel.h>
#endif


#if !defined(QT_STATIC)
#define Q_QMLTYPE_EXPORT Q_DECL_EXPORT
#else
#define Q_QMLTYPE_EXPORT
#endif
Q_QMLTYPE_EXPORT void qml_register_types_org_cesar_plasmaappdrawer()
{
    QT_WARNING_PUSH QT_WARNING_DISABLE_DEPRECATED
    qmlRegisterTypesAndRevisions<AppModel>("org.cesar.plasmaappdrawer", 1);
    qmlRegisterTypesAndRevisions<AppsModel>("org.cesar.plasmaappdrawer", 1);
    qmlRegisterEnum<AppsModel::Roles>("AppsModel::Roles");
    qmlRegisterTypesAndRevisions<FavoritesModel>("org.cesar.plasmaappdrawer", 1);
    QMetaType::fromType<QAbstractItemModel *>().id();
    qmlRegisterEnum<QAbstractItemModel::LayoutChangeHint>("QAbstractItemModel::LayoutChangeHint");
    qmlRegisterEnum<QAbstractItemModel::CheckIndexOption>("QAbstractItemModel::CheckIndexOption");
    QMetaType::fromType<QAbstractListModel *>().id();
    qmlRegisterTypesAndRevisions<RunnersModel>("org.cesar.plasmaappdrawer", 1);
    QT_WARNING_POP
    qmlRegisterModule("org.cesar.plasmaappdrawer", 1, 0);
}

static const QQmlModuleRegistration orgcesarplasmaappdrawerRegistration("org.cesar.plasmaappdrawer", qml_register_types_org_cesar_plasmaappdrawer);
