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

    void uiViewsFollowLayoutAndContrastContracts()
    {
        const QString categoryCardSrc = readUiFile(QStringLiteral("CategoryCard.qml"));
        QVERIFY(!categoryCardSrc.isEmpty());
        QVERIFY(categoryCardSrc.contains(QRegularExpression(QStringLiteral(R"(uniformCellWidths\s*:\s*true)"))));
        QVERIFY(categoryCardSrc.contains(QRegularExpression(QStringLiteral(R"(uniformCellHeights\s*:\s*true)"))));

        const QString delegateSrc = readUiFile(QStringLiteral("AppGridViewDelegate.qml"));
        QVERIFY(!delegateSrc.isEmpty());
        QVERIFY(delegateSrc.contains(QRegularExpression(QStringLiteral(R"(elide\s*:\s*Text\.ElideRight)"))));
        QVERIFY(!delegateSrc.contains(QStringLiteral("Text.ElideMiddle")));
        QVERIFY(delegateSrc.contains(QRegularExpression(QStringLiteral(R"(bottom\s*:\s*cardBg\.bottom)"))));

        const QString categorizedSrc = readUiFile(QStringLiteral("AppsCategorized.qml"));
        QVERIFY(!categorizedSrc.isEmpty());
        QVERIFY(categorizedSrc.contains(QStringLiteral("expandedScroll")));
        QVERIFY(categorizedSrc.contains(QRegularExpression(QStringLiteral(R"(cellWidth\s*:\s*Math\.floor\()"))));

        const QStringList hoverCheckedFiles{
            QStringLiteral("AppGridViewDelegate.qml"),
            QStringLiteral("CategoryCard.qml"),
            QStringLiteral("CompactRepresentation.qml"),
            QStringLiteral("MenuRepresentation.qml"),
            QStringLiteral("SearchList.qml"),
        };
        for (const QString &fileName : hoverCheckedFiles) {
            const QString content = readUiFile(fileName);
            QVERIFY(!content.isEmpty());
            QVERIFY2(!content.contains(QStringLiteral("Kirigami.Theme.hoverColor")),
                     qPrintable(QStringLiteral("Opaque hoverColor still present in ") + fileName));
        }
    }
};

QTEST_MAIN(TestQmlContracts)
#include "test_qml_contracts.moc"
