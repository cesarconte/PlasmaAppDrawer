#include "actionguard.h"

#include <QDir>
#include <QFileInfo>
#include <QUrl>

namespace ActionGuard {

namespace {

bool hasControlCharacters(const QString &value)
{
    for (const QChar ch : value) {
        const ushort code = ch.unicode();
        if (code < 0x20 || code == 0x7f) {
            return true;
        }
    }
    return false;
}

bool containsParentTraversal(const QString &path)
{
    const QStringList segments = path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    return segments.contains(QStringLiteral(".."));
}

} // namespace

QString normalizeLocalFilePath(const QString &input)
{
    const QString trimmed = input.trimmed();
    if (trimmed.isEmpty() || hasControlCharacters(trimmed)) {
        return {};
    }

    QString path;
    if (trimmed.startsWith(QStringLiteral("file://"), Qt::CaseInsensitive)) {
        const QUrl url(trimmed);
        if (!url.isValid() || !url.isLocalFile()) {
            return {};
        }
        path = url.toLocalFile();
    } else if (trimmed.contains(QStringLiteral("://")) || trimmed.startsWith(QStringLiteral("applications:"), Qt::CaseInsensitive)
               || trimmed.startsWith(QStringLiteral("javascript:"), Qt::CaseInsensitive)) {
        return {};
    } else {
        path = trimmed;
    }

    if (path.isEmpty() || hasControlCharacters(path) || !QFileInfo(path).isAbsolute() || containsParentTraversal(path)) {
        return {};
    }

    return QDir::cleanPath(path);
}

bool isLocalFileUrl(const QString &input)
{
    return !normalizeLocalFilePath(input).isEmpty();
}

QString primaryActionLabel(bool isApp, bool hasLocalFile)
{
    if (isApp || hasLocalFile) {
        return QStringLiteral("Abrir");
    }
    return QStringLiteral("Ejecutar");
}

QString extractStorageId(const QString &dataOrUrl)
{
    QString trimmed = dataOrUrl.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }

    if (trimmed.startsWith(QStringLiteral("applications:"), Qt::CaseInsensitive)) {
        trimmed = trimmed.mid(QStringLiteral("applications:").size());
    } else if (trimmed.startsWith(QStringLiteral("file://"), Qt::CaseInsensitive)) {
        const QString local = normalizeLocalFilePath(trimmed);
        if (local.isEmpty()) {
            return {};
        }
        trimmed = local;
    }

    if (trimmed.contains(QLatin1Char('/'))) {
        return QFileInfo(trimmed).fileName();
    }
    return trimmed;
}

QString desktopActionPrefix()
{
    return QStringLiteral("_desktop_action:");
}

QString makeDesktopActionId(const QString &actionName)
{
    const QString trimmed = actionName.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    return desktopActionPrefix() + trimmed;
}

QString parseDesktopActionId(const QString &actionId)
{
    const QString prefix = desktopActionPrefix();
    if (!actionId.startsWith(prefix)) {
        return {};
    }
    return actionId.mid(prefix.size());
}

} // namespace ActionGuard
