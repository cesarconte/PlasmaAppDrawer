#pragma once

#include <QString>

namespace ActionGuard {

QString normalizeLocalFilePath(const QString &input);
bool isLocalFileUrl(const QString &input);
QString primaryActionLabel(bool isApp, bool hasLocalFile);
QString extractStorageId(const QString &dataOrUrl);
QString desktopActionPrefix();
QString makeDesktopActionId(const QString &actionName);
QString parseDesktopActionId(const QString &actionId);

} // namespace ActionGuard
