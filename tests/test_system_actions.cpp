#include <QDir>
#include <QFile>
#include <QObject>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include "systemactions.h"

class SystemActionsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void resolvesExistingDesktopFilesIncludingSpacesAndQuotes()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString filePath = dir.filePath(QStringLiteral("My 'App' Test.desktop"));
        QFile file(filePath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write("[Desktop Entry]\nType=Application\nName=Test\nExec=true\n");
        file.close();

        SystemActions actions;
        QCOMPARE(actions.isLocalFileUrl(filePath), true);
        QCOMPARE(actions.isLocalFileUrl(QUrl::fromLocalFile(filePath).toString()), true);
        QCOMPARE(actions.isLocalFileUrl(QStringLiteral("https://example.org")), false);

        QCOMPARE(actions.resolveDesktopPath(filePath), QDir::cleanPath(filePath));
        QCOMPARE(actions.resolveDesktopPath(QUrl::fromLocalFile(filePath).toString()), QDir::cleanPath(filePath));

        // Non-existent or non-local paths must fail cleanly without invoking file manager
        QCOMPARE(actions.resolveDesktopPath(dir.filePath(QStringLiteral("missing.desktop"))), QString());
        QCOMPARE(actions.showInFileManager(dir.filePath(QStringLiteral("missing.desktop"))), false);
        QCOMPARE(actions.showInFileManager(QStringLiteral("https://kde.org")), false);
        QCOMPARE(actions.showInFileManager(QStringLiteral("$(whoami)")), false);
    }
};

QTEST_GUILESS_MAIN(SystemActionsTest)
#include "test_system_actions.moc"
