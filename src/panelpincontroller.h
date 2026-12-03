#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <qqmlregistration.h>

#include <functional>
#include <memory>

class IPlasmaScriptTransport
{
public:
    virtual ~IPlasmaScriptTransport() = default;
    virtual void evaluateScript(const QString &script, std::function<void(bool ok, const QString &output)> callback) = 0;
};

class PanelPinController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(QStringList pinnedLaunchers READ pinnedLaunchers NOTIFY pinnedLaunchersChanged)

public:
    explicit PanelPinController(QObject *parent = nullptr);
    explicit PanelPinController(std::unique_ptr<IPlasmaScriptTransport> transport, QObject *parent = nullptr);
    ~PanelPinController() override;

    bool available() const { return m_available; }
    QStringList pinnedLaunchers() const { return m_pinnedLaunchers; }

    Q_INVOKABLE void refreshForContext(int screenId = -1, int panelLocation = -1);
    Q_INVOKABLE bool isPinned(const QString &appIdOrUrl) const;
    Q_INVOKABLE bool togglePin(const QString &appIdOrUrl, int screenId = -1, int panelLocation = -1);

Q_SIGNALS:
    void availableChanged();
    void pinnedLaunchersChanged();

private:
    void applyScriptResult(bool ok, const QString &output);

    std::unique_ptr<IPlasmaScriptTransport> m_transport;
    bool m_available = false;
    QStringList m_pinnedLaunchers;
};
