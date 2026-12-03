#include <QObject>
#include <QTest>

#include "actionguard.h"

class ActionGuardTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void normalizesValidLocalPathsAndRejectsUnsafeInputs()
    {
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QStringLiteral("/usr/share/applications/org.kde.dolphin.desktop")),
                 QStringLiteral("/usr/share/applications/org.kde.dolphin.desktop"));
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QStringLiteral("file:///home/cesar/My%20App's/app.desktop")),
                 QStringLiteral("/home/cesar/My App's/app.desktop"));
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QStringLiteral("  /tmp//a/./b.txt  ")),
                 QStringLiteral("/tmp/a/b.txt"));

        // Rejected inputs
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QString()), QString());
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QStringLiteral("   ")), QString());
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QStringLiteral("relative/path.desktop")), QString());
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QStringLiteral("/usr/../etc/passwd")), QString());
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QStringLiteral("https://example.com")), QString());
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QStringLiteral("javascript:alert(1)")), QString());
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QStringLiteral("applications:firefox.desktop")), QString());
        QCOMPARE(ActionGuard::normalizeLocalFilePath(QStringLiteral("/tmp/bad\npath")), QString());
    }

    void detectsLocalFileUrlAndPrimaryActionLabel()
    {
        QCOMPARE(ActionGuard::isLocalFileUrl(QStringLiteral("/usr/share/applications/kate.desktop")), true);
        QCOMPARE(ActionGuard::isLocalFileUrl(QStringLiteral("file:///tmp/test.txt")), true);
        QCOMPARE(ActionGuard::isLocalFileUrl(QStringLiteral("https://kde.org")), false);
        QCOMPARE(ActionGuard::isLocalFileUrl(QStringLiteral("42")), false);

        QCOMPARE(ActionGuard::primaryActionLabel(true, false), QStringLiteral("Abrir"));
        QCOMPARE(ActionGuard::primaryActionLabel(false, true), QStringLiteral("Abrir"));
        QCOMPARE(ActionGuard::primaryActionLabel(false, false), QStringLiteral("Ejecutar"));
    }

    void handlesStorageIdAndDesktopActionPrefix()
    {
        QCOMPARE(ActionGuard::extractStorageId(QStringLiteral("applications:org.kde.kate.desktop")),
                 QStringLiteral("org.kde.kate.desktop"));
        QCOMPARE(ActionGuard::extractStorageId(QStringLiteral("file:///home/u/.local/share/applications/My App.desktop")),
                 QStringLiteral("My App.desktop"));
        QCOMPARE(ActionGuard::extractStorageId(QStringLiteral("/usr/share/applications/firefox.desktop")),
                 QStringLiteral("firefox.desktop"));
        QCOMPARE(ActionGuard::extractStorageId(QStringLiteral("  ")), QString());

        const QString prefixed = ActionGuard::makeDesktopActionId(QStringLiteral("new-window"));
        QCOMPARE(prefixed, QStringLiteral("_desktop_action:new-window"));
        QCOMPARE(ActionGuard::parseDesktopActionId(prefixed), QStringLiteral("new-window"));
        QCOMPARE(ActionGuard::parseDesktopActionId(QStringLiteral("copy")), QString());
        QCOMPARE(ActionGuard::makeDesktopActionId(QStringLiteral("  ")), QString());
    }
};

QTEST_GUILESS_MAIN(ActionGuardTest)
#include "test_action_guard.moc"
