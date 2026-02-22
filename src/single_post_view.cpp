#include "single_post_view.h"

#include <QEventLoop>
#include <QKeyEvent>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QQueue>
#include <QThread>
#include <QTimer>

#include "pixmap_cache.h"

namespace {

auto _deleteReplyLater(QNetworkReply* const p_reply) -> void {
  p_reply->deleteLater();
}

class LoadPixmapThread final : public QThread {
  Q_OBJECT

 private:
  QQueue<quint64> m_ids;
  QQueue<QUrl> m_urls;
  QMutex m_mutex;

 signals:
  auto pixmapLoaded(quint64 _t1) const -> void;

 public:
  Q_DISABLE_COPY_MOVE(LoadPixmapThread)
  ~LoadPixmapThread() final = default;

  LoadPixmapThread(QObject* const p_parent = {})
      : QThread{p_parent} {}

  auto append(const quint64 p_post_id, const QUrl& p_url) -> void {
    {
      const QMutexLocker _l{&this->m_mutex};
      if (m_ids.contains(p_post_id)) return;

      m_ids.enqueue(p_post_id);
      m_urls.enqueue(p_url);
    }

    this->start();
  }

 private:
  auto run() -> void final {
    QNetworkAccessManager _manager;
    QEventLoop _ev;

    _manager.setTransferTimeout(10'000);

    QObject::connect(&_manager, &QNetworkAccessManager::finished, &_ev, &QEventLoop::quit);

    while (true) {
      quint64 _id{};
      QUrl _url;

      {
        const QMutexLocker _l{&this->m_mutex};
        if (this->m_ids.isEmpty()) break;

        _id = this->m_ids.dequeue();
        _url = this->m_urls.dequeue();
      }

      if (_id == 0) continue;

      QNetworkRequest _req{_url};
      _req.setHeader(QNetworkRequest::KnownHeaders::UserAgentHeader, QStringLiteral("Mozilla/5.0 (X11; Linux x86_64; rv:147.0) Gecko/20100101 Firefox/147.0"));

      auto* const _reply{_manager.get(_req)};
      std::unique_ptr<QNetworkReply, decltype(&_deleteReplyLater)> _p{_reply, _deleteReplyLater};

      _ev.exec();

      QImage _image{QImage::fromData(_reply->readAll())};
      if (_image.isNull()) {
        qDebug() << "geapgkpae";
        continue;
      }

      const auto _size{_image.sizeInBytes()};
      const QPixmap _pixmap{QPixmap::fromImage(std::move(_image))};

      Karton::PixmapCache::insertLargeFile(_id, _pixmap, _size);
      emit this->pixmapLoaded(_id);
    }
  }
};

#include "single_post_view.moc"

}  // namespace

Karton::SinglePostView::SinglePostView(const QList<Karton::Post>& p_posts, const int p_starting_row, QWidget* const p_parent)
    : QGraphicsView{p_parent},
      m_posts{p_posts},
      m_current_row{p_starting_row},
      m_load_pixmap_thread{new LoadPixmapThread{this}} {
  this->setAlignment(Qt::AlignCenter);
  this->setCacheMode(QGraphicsView::CacheNone);
  this->setDragMode(QGraphicsView::ScrollHandDrag);
  this->setRenderHints(QPainter::SmoothPixmapTransform);
  this->setScene(&this->m_scene);
  this->setWindowTitle(QStringLiteral("Posts"));
  this->resize({800, 600});

  this->m_pixmap_item = this->m_scene.addPixmap({});

  auto* const _t{static_cast<LoadPixmapThread*>(this->m_load_pixmap_thread)};

  QObject::connect(_t, &LoadPixmapThread::pixmapLoaded, this, &SinglePostView::_loadPixmapFromThread);
  QObject::connect(&this->m_escape_key_shortcut, &QShortcut::activated, this, &SinglePostView::close);

  QTimer::singleShot(0, [this]() -> void {
    this->_loadCurrentPost(this->m_current_row);
  });
}

auto Karton::SinglePostView::keyPressEvent(QKeyEvent* const p_event) -> void {
  const auto _k{p_event->key()};
  switch (_k) {
    case Qt::Key_Left:
    case Qt::Key_Right:;
      break;
    default:
      return;
  }

  if (this->m_posts.size() <= 1) return;

  auto _current{this->m_current_row};

  switch (_k) {
    case Qt::Key_Left:
      if (_current == 0) {
        _current = static_cast<int>(this->m_posts.size()) - 1;
      } else {
        _current -= 1;
      }
      break;
    case Qt::Key_Right:
      if (_current == this->m_posts.size() - 1) {
        _current = 0;
      } else {
        _current += 1;
      }
      break;
    default:
      Q_UNREACHABLE();
  }

  this->m_current_row = _current;
  this->_loadCurrentPost(this->m_current_row);
}

auto Karton::SinglePostView::resizeEvent(QResizeEvent* const p_event) -> void {
  QGraphicsView::resizeEvent(p_event);

  // auto _size{p_event->size()};
  // this->fitInView(QRectF{0, 0, static_cast<qreal>(_size.width()), static_cast<qreal>(_size.height())}, Qt::KeepAspectRatio);

  // p_event->oldSize();
  // const auto _old_size{p_event->oldSize()};
  // _size -= _old_size;
  // this->setSceneRect(0, 0, _size.width(), _size.height());
}

auto Karton::SinglePostView::_loadCurrentPost(const int p_row) -> void {
  const auto& _post{this->m_posts.at(p_row)};
  const auto _pixmap{PixmapCache::getLargeFile(_post.id())};

  this->m_current_post_id = _post.id();
  auto* const _t{static_cast<LoadPixmapThread*>(this->m_load_pixmap_thread)};

  if (_pixmap.isNull()) {
    this->m_pixmap_item->setPixmap({});
    _t->append(_post.id(), _post.largeFileUrl());
  } else {
    this->m_pixmap_item->setPixmap(_pixmap);
    this->setSceneRect(_pixmap.rect());
    this->fitInView(this->m_pixmap_item, Qt::KeepAspectRatio);
  }
}

auto Karton::SinglePostView::_loadPixmapFromThread(const quint64 p_post_id) -> void {
  if (this->m_current_post_id != p_post_id) return;

  const auto _pixmap{PixmapCache::getLargeFile(p_post_id)};
  if (_pixmap.isNull()) return;

  this->m_pixmap_item->setPixmap(_pixmap);
  this->setSceneRect(_pixmap.rect());
  this->fitInView(this->m_pixmap_item, Qt::KeepAspectRatio);
}
