/*
    SPDX-FileCopyrightText: 2026 PlasmaAppDrawer contributors
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTest>

class TestQmlContracts : public QObject
{
    Q_OBJECT

private:
    static QString readUiFile(const QString &fileName)
    {
        const QString path = QDir(QStringLiteral(PLASMAAPPDRAWER_UI_DIR)).filePath(fileName);
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return {};
        }
        return QString::fromUtf8(file.readAll());
    }

private Q_SLOTS:
    void mainQmlUsesInlineFullRepresentationWithoutPlasmaPopup()
    {
        const QString src = readUiFile(QStringLiteral("main.qml"));
        QVERIFY(!src.isEmpty());
        QVERIFY(src.contains(QRegularExpression(QStringLiteral(R"(preferredRepresentation\s*:\s*fullRepresentation)"))));
        QVERIFY(src.contains(QRegularExpression(QStringLiteral(R"(activationTogglesExpanded\s*:\s*false)"))));
        QVERIFY(src.contains(QRegularExpression(QStringLiteral(R"(function\s+onActivated\s*\(\s*\)\s*\{[\s\S]*toggleDrawer\()"))));
        QVERIFY(src.contains(QRegularExpression(QStringLiteral(R"(function\s+noteDrawerDeactivated\s*\(\s*\))"))));
    }

    void compactRepresentationSignalsPointerVsKeyboardToggle()
    {
        const QString src = readUiFile(QStringLiteral("CompactRepresentation.qml"));
        QVERIFY(!src.isEmpty());
        QVERIFY(src.contains(QRegularExpression(QStringLiteral(R"(onTapped\s*:[\s\S]*toggleDrawer\s*\(\s*true\s*\))"))));
        QVERIFY(src.contains(QRegularExpression(QStringLiteral(R"(toggleDrawer\s*\(\s*false\s*\))"))));
    }

    void menuRepresentationUsesNativeWindowDeactivateAndPreShowPositioning()
    {
        const QString src = readUiFile(QStringLiteral("MenuRepresentation.qml"));
        QVERIFY(!src.isEmpty());
        QVERIFY(src.contains(QRegularExpression(QStringLiteral(R"(hideOnWindowDeactivate\s*:\s*true)"))));
        QVERIFY(src.contains(QRegularExpression(QStringLiteral(R"(onWindowDeactivated\s*:[\s\S]*noteDrawerDeactivated\s*\(\s*\))"))));
        QVERIFY(!src.contains(QRegularExpression(QStringLiteral(R"(onActiveChanged\s*:[\s\S]*visible\s*=\s*false)"))));
        QVERIFY(src.contains(QRegularExpression(QStringLiteral(R"(function\s+updatePosition\s*\(\s*force\s*\))"))));
    }
};

QTEST_MAIN(TestQmlContracts)
#include "test_qml_contracts.moc"
