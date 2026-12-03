#include <QObject>
#include <QTest>
#include <QVariantList>
#include <QVariantMap>

#include "cataloglogic.h"

class CatalogLogicTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void flattensSubgroupsAndFiltersVisibility()
    {
        CatalogLogic::RawAppEntry validRootApp{
            QStringLiteral("Zed"), QStringLiteral("Editor"), QStringLiteral("/usr/share/applications/zed.desktop"),
            QString(), QStringLiteral("zed.desktop"), true, false, true, {}};
        CatalogLogic::RawAppEntry nestedApp{
            QStringLiteral("Alpha"), QStringLiteral("Sub app"), QStringLiteral("/usr/share/applications/alpha.desktop"),
            QStringLiteral("alpha-icon"), QStringLiteral("alpha.desktop"), true, false, true, {}};
        CatalogLogic::RawAppEntry hiddenApp{
            QStringLiteral("Hidden"), QString(), QStringLiteral("/usr/share/applications/hidden.desktop"),
            QStringLiteral("h"), QStringLiteral("hidden.desktop"), true, true, true, {}};
        CatalogLogic::RawAppEntry wrongDesktopApp{
            QStringLiteral("GnomeOnly"), QString(), QStringLiteral("/usr/share/applications/gnome.desktop"),
            QStringLiteral("g"), QStringLiteral("gnome.desktop"), true, false, false, {}};
        CatalogLogic::RawAppEntry nonAppEntry{
            QStringLiteral("Service"), QString(), QStringLiteral("/usr/share/applications/svc.desktop"),
            QStringLiteral("s"), QStringLiteral("svc.desktop"), false, false, true, {}};

        CatalogLogic::RawGroupNode hiddenSubgroup{
            QStringLiteral("Oculto"), QStringLiteral("folder"), true, {nestedApp}, {}};
        CatalogLogic::RawGroupNode visibleSubgroup{
            QStringLiteral("Sub"), QStringLiteral("folder"), false, {nestedApp, hiddenApp, wrongDesktopApp, nonAppEntry}, {}};

        CatalogLogic::RawGroupNode devGroup{
            QStringLiteral("Desarrollo"), QString(), false, {validRootApp}, {hiddenSubgroup, visibleSubgroup}};
        CatalogLogic::RawGroupNode noDisplayGroup{
            QStringLiteral("SistemaOculto"), QStringLiteral("folder"), true, {validRootApp}, {}};
        CatalogLogic::RawGroupNode emptyGroup{
            QStringLiteral("Vacia"), QStringLiteral("folder"), false, {hiddenApp}, {}};
        CatalogLogic::RawGroupNode powerNameGroup{
            QStringLiteral("Inicio y apagado"), QStringLiteral("system-shutdown"), false, {validRootApp}, {}};

        const QList<CatalogLogic::CategoryEntry> result =
            CatalogLogic::buildCatalog({devGroup, noDisplayGroup, emptyGroup, powerNameGroup});

        QCOMPARE(result.size(), 2);
        QCOMPARE(result.at(0).name, QStringLiteral("Desarrollo"));
        QCOMPARE(result.at(0).icon, QStringLiteral("folder"));
        QCOMPARE(result.at(1).name, QStringLiteral("Inicio y apagado"));

        const auto &devApps = result.at(0).apps;
        QCOMPARE(devApps.size(), 2);
        QCOMPARE(devApps.at(0).name, QStringLiteral("Alpha"));
        QCOMPARE(devApps.at(0).icon, QStringLiteral("alpha-icon"));
        QCOMPARE(devApps.at(1).name, QStringLiteral("Zed"));
        QCOMPARE(devApps.at(1).icon, QStringLiteral("application-x-executable"));
    }

    void deduplicatesIntraCategoryButAllowsInterCategory()
    {
        CatalogLogic::RawAppEntry firefox{
            QStringLiteral("Firefox"), QStringLiteral("Web"), QStringLiteral("/usr/share/applications/firefox.desktop"),
            QStringLiteral("firefox"), QStringLiteral("firefox.desktop"), true, false, true,
            {{QStringLiteral("private-window"), QStringLiteral("Nueva ventana privada"), QStringLiteral("view-private")},
             {QString(), QStringLiteral("Sin id"), QString()}}};
        CatalogLogic::RawAppEntry firefoxDup = firefox;
        CatalogLogic::RawAppEntry noIdByPath{
            QStringLiteral("LocalTool"), QString(), QStringLiteral("/home/user/.local/share/applications/tool.desktop"),
            QStringLiteral("tool"), QString(), true, false, true, {}};
        CatalogLogic::RawAppEntry noIdByPathDup = noIdByPath;

        CatalogLogic::RawGroupNode internet{
            QStringLiteral("Internet"), QStringLiteral("applications-internet"), false,
            {firefox, firefoxDup, noIdByPath, noIdByPathDup}, {}};
        CatalogLogic::RawGroupNode office{
            QStringLiteral("Oficina"), QStringLiteral("applications-office"), false,
            {firefox}, {}};

        const auto result = CatalogLogic::buildCatalog({office, internet});
        QCOMPARE(result.size(), 2);
        QCOMPARE(result.at(0).name, QStringLiteral("Internet"));
        QCOMPARE(result.at(0).apps.size(), 2);
        QCOMPARE(result.at(0).apps.at(0).actions.size(), 1);

        const QVariantList actionsVar = CatalogLogic::toActionVariantList(result.at(0).apps.at(0).actions);
        QCOMPARE(actionsVar.size(), 1);
        const QVariantMap first = actionsVar.at(0).toMap();
        QCOMPARE(first.value(QStringLiteral("text")).toString(), QStringLiteral("Nueva ventana privada"));
        QCOMPARE(first.value(QStringLiteral("icon")).toString(), QStringLiteral("view-private"));
        QCOMPARE(first.value(QStringLiteral("actionId")).toString(), QStringLiteral("private-window"));

        QCOMPARE(result.at(1).name, QStringLiteral("Oficina"));
        QCOMPARE(result.at(1).apps.size(), 1);
    }

    void skipsEmptyGroupNamesAndNormalizesIcons()
    {
        CatalogLogic::RawAppEntry app{
            QStringLiteral("App"), QString(), QStringLiteral("/usr/share/applications/app.desktop"),
            QStringLiteral("  "), QStringLiteral("app.desktop"), true, false, true, {}};
        CatalogLogic::RawGroupNode nameless{
            QStringLiteral("   "), QStringLiteral("folder"), false, {app}, {}};

        QCOMPARE(CatalogLogic::buildCatalog({nameless}).size(), 0);
        QCOMPARE(CatalogLogic::normalizeIconName(QStringLiteral("  "), QStringLiteral("fallback")), QStringLiteral("fallback"));
        QCOMPARE(CatalogLogic::normalizeIconName(QStringLiteral(" firefox "), QStringLiteral("fallback")), QStringLiteral("firefox"));
    }
};

QTEST_GUILESS_MAIN(CatalogLogicTest)
#include "test_catalog_logic.moc"
