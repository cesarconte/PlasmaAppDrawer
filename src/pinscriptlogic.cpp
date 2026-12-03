#include "pinscriptlogic.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>
#include <QUrl>

namespace PinScriptLogic {

namespace {

bool hasForbiddenCharacters(const QString &value)
{
    for (const QChar ch : value) {
        const ushort code = ch.unicode();
        if (code < 0x20 || code == 0x7f) {
            return true;
        }
        switch (ch.toLatin1()) {
        case ',':
        case '\'':
        case '"':
        case '`':
        case ';':
        case '(':
        case ')':
        case '{':
        case '}':
        case '$':
        case '\\':
            return true;
        default:
            break;
        }
    }
    return false;
}

QString panelLocationName(int panelLocation)
{
    switch (panelLocation) {
    case 3:
        return QStringLiteral("top");
    case 4:
        return QStringLiteral("bottom");
    case 5:
        return QStringLiteral("left");
    case 6:
        return QStringLiteral("right");
    default:
        return {};
    }
}

QString panelSelectionJs(int screenId, int panelLocation)
{
    const QString locationName = panelLocationName(panelLocation);
    return QStringLiteral(
               "var targetScreen = %1;\n"
               "var targetLocationName = \"%2\";\n"
               "var best = null;\n"
               "var bestScore = -1;\n"
               "var ps = panels();\n"
               "for (var i = 0; i < ps.length; ++i) {\n"
               "  var p = ps[i];\n"
               "  var ws = p.widgets();\n"
               "  for (var j = 0; j < ws.length; ++j) {\n"
               "    var w = ws[j];\n"
               "    if (w.type === \"org.kde.plasma.icontasks\" || w.type === \"org.kde.plasma.taskmanager\") {\n"
               "      var score = 0;\n"
               "      if (targetScreen >= 0 && p.screen === targetScreen) score += 2;\n"
               "      if (targetLocationName.length > 0 && String(p.location) === targetLocationName) score += 1;\n"
               "      if (score > bestScore) { bestScore = score; best = w; }\n"
               "    }\n"
               "  }\n"
               "}\n")
        .arg(screenId)
        .arg(locationName);
}

QString stripApplicationsPrefix(const QString &entry)
{
    QString s = entry.trimmed();
    if (s.startsWith(QStringLiteral("applications:"), Qt::CaseInsensitive)) {
        s = s.mid(QStringLiteral("applications:").size());
    }
    if (s.contains(QLatin1Char('/'))) {
        s = QFileInfo(s).fileName();
    }
    return s;
}

QString readLaunchersJs()
{
    return QStringLiteral(
        "  best.currentConfigGroup = [\"General\"];\n"
        "  var rawVal = best.readConfig(\"launchers\", []);\n"
        "  var rawChunks = [];\n"
        "  if (typeof rawVal === \"string\") {\n"
        "    if (rawVal.length > 0) rawChunks = rawVal.split(\",\");\n"
        "  } else if (rawVal !== null && rawVal !== undefined && typeof rawVal.length === \"number\") {\n"
        "    for (var idx = 0; idx < rawVal.length; ++idx) {\n"
        "      var sub = String(rawVal[idx] || \"\").split(\",\");\n"
        "      for (var subIdx = 0; subIdx < sub.length; ++subIdx) {\n"
        "        rawChunks.push(sub[subIdx]);\n"
        "      }\n"
        "    }\n"
        "  }\n"
        "  var parts = [];\n"
        "  for (var k = 0; k < rawChunks.length; ++k) {\n"
        "    var item = String(rawChunks[k] || \"\").trim();\n"
        "    if (item.length > 0) parts.push(item);\n"
        "  }\n");
}

} // namespace

QString normalizeLauncherId(const QString &appIdOrUrl)
{
    const QString trimmed = appIdOrUrl.trimmed();
    if (trimmed.isEmpty() || hasForbiddenCharacters(trimmed)) {
        return {};
    }

    QString candidate = trimmed;
    if (candidate.startsWith(QStringLiteral("applications:"), Qt::CaseInsensitive)) {
        candidate = candidate.mid(QStringLiteral("applications:").size());
    } else if (candidate.startsWith(QStringLiteral("file://"), Qt::CaseInsensitive)) {
        const QUrl url(candidate);
        if (!url.isValid() || !url.isLocalFile()) {
            return {};
        }
        candidate = QFileInfo(url.toLocalFile()).fileName();
    } else if (candidate.contains(QStringLiteral("://"))) {
        return {};
    } else if (candidate.contains(QLatin1Char('/'))) {
        candidate = QFileInfo(candidate).fileName();
    }

    if (candidate.isEmpty() || candidate.contains(QStringLiteral(".."))) {
        return {};
    }

    if (!candidate.endsWith(QStringLiteral(".desktop"), Qt::CaseInsensitive)) {
        candidate += QStringLiteral(".desktop");
    }

    static const QRegularExpression validIdRegex(QStringLiteral("^[A-Za-z0-9._ +-]+$"));
    if (!validIdRegex.match(candidate).hasMatch()) {
        return {};
    }

    return QStringLiteral("applications:") + candidate;
}

bool containsLauncher(const QStringList &launchers, const QString &appIdOrUrl)
{
    const QString normalized = normalizeLauncherId(appIdOrUrl);
    if (normalized.isEmpty()) {
        return false;
    }

    const QString targetTail = stripApplicationsPrefix(normalized).toLower();
    for (const QString &entry : launchers) {
        const QString entryTail = stripApplicationsPrefix(entry).toLower();
        if (!entryTail.isEmpty() && entryTail == targetTail) {
            return true;
        }
    }
    return false;
}

QString buildReadScript(int screenId, int panelLocation)
{
    return panelSelectionJs(screenId, panelLocation)
        + QStringLiteral(
            "if (!best) {\n"
            "  print(JSON.stringify({ available: false, launchers: [] }));\n"
            "} else {\n")
        + readLaunchersJs()
        + QStringLiteral(
            "  print(JSON.stringify({ available: true, launchers: parts }));\n"
            "}\n");
}

QString buildToggleScript(const QString &appIdOrUrl, int screenId, int panelLocation)
{
    const QString normalized = normalizeLauncherId(appIdOrUrl);
    if (normalized.isEmpty()) {
        return {};
    }

    const QString jsonArrayLiteral = QString::fromUtf8(QJsonDocument(QJsonArray{normalized}).toJson(QJsonDocument::Compact));

    return panelSelectionJs(screenId, panelLocation)
        + QStringLiteral("var target = %1[0];\n").arg(jsonArrayLiteral)
        + QStringLiteral(
            "if (!best) {\n"
            "  print(JSON.stringify({ available: false, launchers: [] }));\n"
            "} else {\n")
        + readLaunchersJs()
        + QStringLiteral(
            "  var targetLower = target.replace(/^applications:/i, \"\").toLowerCase();\n"
            "  var next = [];\n"
            "  var removed = false;\n"
            "  for (var n = 0; n < parts.length; ++n) {\n"
            "    var cur = parts[n];\n"
            "    var curLower = cur.replace(/^applications:/i, \"\").toLowerCase();\n"
            "    if (curLower === targetLower) {\n"
            "      removed = true;\n"
            "    } else {\n"
            "      next.push(cur);\n"
            "    }\n"
            "  }\n"
            "  if (!removed) {\n"
            "    next.push(target);\n"
            "  }\n"
            "  best.writeConfig(\"launchers\", next);\n"
            "  best.reloadConfig();\n"
            "  print(JSON.stringify({ available: true, launchers: next }));\n"
            "}\n");
}

PinState parseScriptOutput(const QString &rawOutput)
{
    const QByteArray bytes = rawOutput.trimmed().toUtf8();
    if (bytes.isEmpty()) {
        return {};
    }

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return {};
    }

    const QJsonObject obj = doc.object();
    if (!obj.value(QStringLiteral("available")).toBool(false)) {
        return {};
    }

    PinState state;
    state.available = true;
    const QJsonArray arr = obj.value(QStringLiteral("launchers")).toArray();
    for (const auto &val : arr) {
        const QString s = val.toString().trimmed();
        if (!s.isEmpty()) {
            state.launchers.append(s);
        }
    }
    return state;
}

} // namespace PinScriptLogic
