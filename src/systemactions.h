#pragma once

#include <QObject>
#include <QString>
#include <qqmlregistration.h>

class SystemActions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool canEditApplications READ canEditApplications CONSTANT)

public:
    explicit SystemActions(QObject *parent = nullptr);

    bool canEditApplications() const;

    Q_INVOKABLE bool isLocalFileUrl(const QString &urlOrPath) const;
    Q_INVOKABLE QString resolveDesktopPath(const QString &appIdOrUrl) const;
    Q_INVOKABLE bool showInFileManager(const QString &pathOrUrl) const;
    Q_INVOKABLE bool openMenuEditor() const;
    Q_INVOKABLE void logPerfMetric(const QString &metricName, double elapsedMs) const;
};
