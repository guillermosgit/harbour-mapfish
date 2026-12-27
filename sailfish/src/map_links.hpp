#pragma once

// Qt 5.6's moc can't parse the C++23 in CoMaps' headers: keep them out of this one.
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

class Framework;

namespace sailfish
{
// Opens the geo: links other apps hand to the system. The system passes them on over D-Bus, as
// declared in harbour-mapfish-open-url.desktop, starting Mapfish first if it isn't running.
// Exposed to QML as "links".
class MapLinks : public QObject
{
  Q_OBJECT
  // Must match X-Maemo-Method in harbour-mapfish-open-url.desktop.
  Q_CLASSINFO("D-Bus Interface", "app.mapfish.mapfish")
  // True from when a link arrives until the user leaves the app after seeing it.
  Q_PROPERTY(bool pending READ Pending NOTIFY pendingChanged)

public:
  explicit MapLinks(Framework & framework, QObject * parent = nullptr);

  bool Pending() const { return !m_url.isEmpty(); }

  // Starts taking links. The object must be ready by then: a link that started the app is
  // already waiting.
  void RegisterService();

  // QML calls this each time the map is created, since links can only be shown on it from then on.
  Q_INVOKABLE void mapReady();

public slots:
  // The D-Bus method. The system passes the links as one list.
  Q_SCRIPTABLE void openUrl(QStringList const & urls);

signals:
  void pendingChanged();
  // The app was asked to come to the foreground.
  void activated();
  // The link is a point, which is now selected on the map.
  void pointShown();
  // The link is an address or a name to look for.
  void searchRequested(QString const & query);

private slots:
  void OnApplicationStateChanged(Qt::ApplicationState state);

private:
  void Show();
  void SetUrl(QString const & url);

  Framework & m_framework;
  QString m_url;
  bool m_mapReady = false;
  bool m_shown = false;
  // Whether the app has been in the foreground since the link arrived.
  bool m_seen = false;
};
}  // namespace sailfish
