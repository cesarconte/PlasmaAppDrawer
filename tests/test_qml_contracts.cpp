/*
    SPDX-FileCopyrightText: 2026 PlasmaAppDrawer contributors
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include <QDir>
#include <QFile>
#include <QJSEngine>
#include <QJSValue>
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

    static QString extractSlotSourceComponentBody(const QString &src, const QString &loaderId)
    {
        const QRegularExpression idRe(QStringLiteral(R"(id\s*:\s*%1\b)").arg(QRegularExpression::escape(loaderId)));
        const QRegularExpressionMatch idMatch = idRe.match(src);
        if (!idMatch.hasMatch()) {
            return {};
        }

        const int propPos = src.indexOf(QStringLiteral("sourceComponent:"), idMatch.capturedEnd());
        if (propPos < 0) {
            return {};
        }

        int pos = propPos + QStringLiteral("sourceComponent:").length();
        while (pos < src.length() && src.at(pos).isSpace()) {
            ++pos;
        }
        if (pos >= src.length()) {
            return {};
        }

        if (src.at(pos) == QLatin1Char('{')) {
            int depth = 1;
            const int bodyStart = pos + 1;
            ++pos;
            while (pos < src.length() && depth > 0) {
                if (src.at(pos) == QLatin1Char('{')) {
                    ++depth;
                } else if (src.at(pos) == QLatin1Char('}')) {
                    --depth;
                }
                ++pos;
            }
            if (depth != 0) {
                return {};
            }
            return src.mid(bodyStart, pos - bodyStart - 1);
        }

        const int lineEnd = src.indexOf(QLatin1Char('\n'), pos);
        const QString expr = (lineEnd >= 0 ? src.mid(pos, lineEnd - pos) : src.mid(pos)).trimmed();
        if (expr.isEmpty()) {
            return {};
        }
        return QStringLiteral("return (%1);").arg(expr);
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

    void categoryCardEmptySlotsStayNonInteractive()
    {
        const QString categoryCardSrc = readUiFile(QStringLiteral("CategoryCard.qml"));
        QVERIFY(!categoryCardSrc.isEmpty());

        QVERIFY(categoryCardSrc.contains(QRegularExpression(
            QStringLiteral(R"(Component\s*\{\s*id:\s*emptySlotComponent\s*Item\s*\{\s*\}\s*\})"))));

        const QStringList loaderIds{
            QStringLiteral("slot0Loader"),
            QStringLiteral("slot1Loader"),
            QStringLiteral("slot2Loader"),
            QStringLiteral("slot3Loader"),
        };

        QStringList bodies;
        for (const QString &loaderId : loaderIds) {
            const QString body = extractSlotSourceComponentBody(categoryCardSrc, loaderId);
            QVERIFY2(!body.isEmpty(), qPrintable(QStringLiteral("Missing sourceComponent in ") + loaderId));
            bodies.append(body);
        }

        struct Expectation {
            int totalCount;
            QStringList expectedSlots;
        };
        const QList<Expectation> cases{
            { 0, { QStringLiteral("empty"), QStringLiteral("empty"), QStringLiteral("empty"), QStringLiteral("empty") } },
            { 1, { QStringLiteral("app"),   QStringLiteral("empty"), QStringLiteral("empty"), QStringLiteral("empty") } },
            { 2, { QStringLiteral("app"),   QStringLiteral("app"),   QStringLiteral("empty"), QStringLiteral("empty") } },
            { 3, { QStringLiteral("app"),   QStringLiteral("app"),   QStringLiteral("app"),   QStringLiteral("empty") } },
            { 4, { QStringLiteral("app"),   QStringLiteral("app"),   QStringLiteral("app"),   QStringLiteral("app")   } },
            { 5, { QStringLiteral("app"),   QStringLiteral("app"),   QStringLiteral("app"),   QStringLiteral("folder") } },
            { 13, { QStringLiteral("app"),  QStringLiteral("app"),   QStringLiteral("app"),   QStringLiteral("folder") } },
        };

        QJSEngine engine;
        for (const auto &c : cases) {
            for (int slot = 0; slot < 4; ++slot) {
                const QString script = QStringLiteral(
                    "(function(totalCount) {\n"
                    "    const categoryCard = { totalCount: totalCount };\n"
                    "    const emptySlotComponent = \"empty\";\n"
                    "    const appSlotComponent = \"app\";\n"
                    "    const miniFolderComponent = \"folder\";\n"
                    "    %1\n"
                    "})(%2)")
                    .arg(bodies.at(slot))
                    .arg(c.totalCount);
                const QJSValue result = engine.evaluate(script);
                QVERIFY2(!result.isError(), qPrintable(result.toString()));
                QCOMPARE(result.toString(), c.expectedSlots.at(slot));
            }
        }
    }
};

QTEST_MAIN(TestQmlContracts)
#include "test_qml_contracts.moc"
