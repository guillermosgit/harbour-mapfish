#include "sailfish/src/map_links.hpp"

#include "map/framework.hpp"
#include "map/mwm_url.hpp"

#include "geometry/mercator.hpp"

#include "base/logging.hpp"

#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusError>
#include <QtGui/QGuiApplication>

namespace sailfish
{
namespace
{
// The sandbox lets the app own just this name, built from the desktop file's [X-Sailjail] section.
char constexpr kService[] = "app.mapfish.mapfish";
char constexpr kObjectPath[] = "/app/mapfish/mapfish";

// Close enough to tell the streets around the point apart, as on Android.
int constexpr kSearchZoom = 16;
}  // namespace

MapLinks::MapLinks(Framework & framework, QObject * parent) : QObject(parent), m_framework(framework)
{
  connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, &MapLinks::OnApplicationStateChanged);
}

void MapLinks::RegisterService()
{
  auto bus = QDBusConnection::sessionBus();
  // The object goes first: calls are delivered as soon as the name is taken.
  if (!bus.registerObject(kObjectPath, this, QDBusConnection::ExportScriptableSlots) || !bus.registerService(kService))
    LOG(LWARNING, ("Can't receive map links:", bus.lastError().message().toStdString()));
}

void MapLinks::openUrl(QStringList const & urls)
{
  emit activated();
  if (urls.isEmpty())
    return;

  m_shown = false;
  m_seen = QGuiApplication::applicationState() == Qt::ApplicationActive;
  SetUrl(urls.first());
  if (m_mapReady)
    Show();
}

void MapLinks::mapReady()
{
  m_mapReady = true;
  // Bringing the app back from the background can replace the map right after a link was shown on
  // it, and the new one starts where the user last left off: show the link again.
  if (Pending())
    Show();
}

void MapLinks::OnApplicationStateChanged(Qt::ApplicationState state)
{
  if (state == Qt::ApplicationActive)
    m_seen = true;
  else if (m_seen && m_shown)
    SetUrl({});
}

void MapLinks::SetUrl(QString const & url)
{
  if (url == m_url)
    return;
  m_url = url;
  emit pendingChanged();
}

void MapLinks::Show()
{
  using url_scheme::ParsedMapApi;

  bool const again = m_shown;
  m_shown = true;

  auto type = m_framework.ParseAndSetApiURL(m_url.toStdString());
  // Contacts writes a position as a link within the link: geo:0,0?q=geo:48.1,11.5.
  if (type == ParsedMapApi::UrlType::Search)
  {
    std::string const query = m_framework.GetApiDataHolder().GetSearchRequest().m_query;
    if (query.starts_with("geo:"))
      type = m_framework.ParseAndSetApiURL(query);
  }

  if (type == ParsedMapApi::UrlType::Map)
  {
    m_framework.ExecuteMapApiRequest();
    if (!again)
      emit pointShown();
  }
  else if (type == ParsedMapApi::UrlType::Search)
  {
    auto const & request = m_framework.GetApiDataHolder();
    // The search favours what is near the point the link gives, if any.
    if (auto const center = request.GetCenterLatLon(); center.IsValid())
    {
      m_framework.StopLocationFollow();
      m_framework.SetViewportCenter(mercator::FromLatLon(center), kSearchZoom, false /* isAnim */);
    }
    if (!again)
      emit searchRequested(QString::fromStdString(request.GetSearchRequest().m_query));
  }
  else
  {
    // Not the link itself: it says where the user is going.
    LOG(LWARNING, ("Can't open a map link"));
    SetUrl({});
  }
}
}  // namespace sailfish
