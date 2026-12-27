#pragma once

// Qt 5.6's moc can't parse the C++23 in CoMaps' headers: keep them out of this one.
#include <QtQuick/QQuickItem>

#include <atomic>
#include <memory>

class Framework;

namespace dp
{
class ThreadSafeFactory;
}  // namespace dp

namespace sailfish
{
class EglContextFactory;

class MapItem : public QQuickItem
{
  Q_OBJECT
  // Set when a link opened the app, so that the map stays on it instead of moving to the device's
  // position once that is found. Only matters until the map is created.
  Q_PROPERTY(bool openedByLink MEMBER m_openedByLink NOTIFY openedByLinkChanged)

public:
  explicit MapItem(QQuickItem * parent = nullptr);
  ~MapItem() override;

  // The QML engine constructs map items, so the framework is handed over before QML loads.
  static void SetFramework(Framework * framework);

signals:
  // The map exists and can be moved, also after having been replaced.
  void engineCreated();
  void openedByLinkChanged();

protected:
  QSGNode * updatePaintNode(QSGNode * oldNode, UpdatePaintNodeData *) override;
  void geometryChanged(QRectF const & newGeometry, QRectF const & oldGeometry) override;
  void touchEvent(QTouchEvent * event) override;

private slots:
  void CreateEngine();
  void RecreateEngine();
  void OnApplicationStateChanged(Qt::ApplicationState state);

private:
  QSize PixelSize() const;

  Framework & m_framework;
  // Owned here, but built on the render thread: it must share Qt Quick's EGL context.
  std::unique_ptr<dp::ThreadSafeFactory> m_contextFactory;
  EglContextFactory * m_eglFactory = nullptr;
  bool m_engineCreated = false;
  bool m_openedByLink = false;
  // Set on the render thread when Qt's own context no longer matches what m_eglFactory was built
  // against (e.g. the window was hidden and shown again, and Qt Quick rebuilt its context); cleared
  // once RecreateEngine has run on the GUI thread. Guards against queuing it more than once.
  std::atomic<bool> m_recreatePending{false};
};
}  // namespace sailfish
