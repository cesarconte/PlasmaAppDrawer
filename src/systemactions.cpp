#include "systemactions.h"

#include "actionguard.h"
#include "logging.h"

#include <KIO/OpenFileManagerWindowJob>
#include <KService>

#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>

SystemActions::SystemActions(QObject *parent)
    : QObject(parent)
{
}

bool SystemActions::canEditApplications() const
{
    return !QStandardPaths::findExecutable(QStringLiteral("kmenuedit")).isEmpty();
}

bool SystemActions::isLocalFileUrl(const QString &urlOrPath) const
{
    return ActionGuard::isLocalFileUrl(urlOrPath);
}

QString SystemActions::resolveDesktopPath(const QString &appIdOrUrl) const
{
    const QString directPath = ActionGuard::normalizeLocalFilePath(appIdOrUrl);
    if (!directPath.isEmpty() && QFileInfo::exists(directPath)) {
        return directPath;
    }

    const QString storageId = ActionGuard::extractStorageId(appIdOrUrl);
    if (storageId.isEmpty()) {
        return {};
    }

    KService::Ptr service = KService::serviceByDesktopPath(storageId);
    if (!service || !service->isValid()) {
        service = KService::serviceByStorageId(storageId);
    }
    if (service && service->isValid() && !service->entryPath().isEmpty()) {
        const QString servicePath = ActionGuard::normalizeLocalFilePath(service->entryPath());
        if (!servicePath.isEmpty() && QFileInfo::exists(servicePath)) {
            return servicePath;
        }
    }

    if (storageId.endsWith(QStringLiteral(".desktop"), Qt::CaseInsensitive)) {
        const QString located = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, storageId);
        const QString normalized = ActionGuard::normalizeLocalFilePath(located);
        if (!normalized.isEmpty() && QFileInfo::exists(normalized)) {
            return normalized;
        }
    }

    return {};
}

bool SystemActions::showInFileManager(const QString &pathOrUrl) const
{
    const QString resolved = resolveDesktopPath(pathOrUrl);
    if (resolved.isEmpty() || !QFileInfo::exists(resolved)) {
        qCWarning(lcAppDrawer) << "No se encontró archivo local para resaltar en el gestor de archivos";
        return false;
    }

    KIO::highlightInFileManager({QUrl::fromLocalFile(resolved)});
    return true;
}

bool SystemActions::openMenuEditor() const
{
    const QString exe = QStandardPaths::findExecutable(QStringLiteral("kmenuedit"));
    if (exe.isEmpty()) {
        qCWarning(lcAppDrawer) << "kmenuedit no está disponible en el sistema";
        return false;
    }

    const bool started = QProcess::startDetached(exe, {});
    if (!started) {
        qCWarning(lcAppDrawer) << "Error al iniciar kmenuedit";
    }
    return started;
}

void SystemActions::logPerfMetric(const QString &metricName, double elapsedMs) const
{
    qCDebug(lcAppDrawer) << "Métrica" << metricName << ":" << elapsedMs << "ms";
}
