#include "posts_view.h"

#include <QAbstractListModel>
#include <QGuiApplication>
#include <QImageReader>
#include <QMutex>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPainter>
#include <QQueue>
#include <QStyledItemDelegate>
#include <QThread>

#include "pixmap_cache.h"
#include "post.h"
#include "single_post_view.h"

namespace {

auto _deleteReplyLater(QNetworkReply* const p_reply) -> void {
  p_reply->deleteLater();
}

auto _centerRect(const QRect& p_rect, const QSize& p_size) -> QRect {
  const auto _size{p_rect.size().boundedTo(p_size)};
  const auto _foo{(p_rect.width() - _size.width()) / 2};
  const auto _top_left{p_rect.topLeft() + QPoint{_foo, 0}};

  return {_top_left, _size};
}

class LoadPixmapThread final : public QThread {
  Q_OBJECT

 public:
  Q_DISABLE_COPY_MOVE(LoadPixmapThread)

  explicit LoadPixmapThread(QObject* const p_parent = {})
      : QThread{p_parent} {
  }

  ~LoadPixmapThread() final {
    this->m_abort = true;
    this->wait();
  };

  auto append(quint64 p_id, const QUrl& p_url) -> void {
    {
      const QMutexLocker _l{&this->m_mutex};

      if (this->m_ids.contains(p_id))
        return;

      this->m_ids.enqueue(p_id);
      this->m_urls.enqueue(p_url);
    }

    this->start();
  }

 signals:
  auto pixmapLoaded() const -> void;

 private:
  QQueue<quint64> m_ids;
  QQueue<QUrl> m_urls;
  QMutex m_mutex;
  bool m_abort{};

  auto run() -> void final {
    QNetworkAccessManager _manager;
    _manager.setTransferTimeout(10'000);

    QEventLoop _loop;
    QObject::connect(&_manager, &QNetworkAccessManager::finished, &_loop, &QEventLoop::quit);

    while (true) {
      quint64 _id{};
      QUrl _url;

      {
        const QMutexLocker _l{&this->m_mutex};

        if (this->m_ids.isEmpty())
          break;

        _id = this->m_ids.dequeue();
        _url = this->m_urls.dequeue();
      }

      QNetworkRequest _req{_url};
      _req.setHeader(QNetworkRequest::KnownHeaders::UserAgentHeader, QStringLiteral("Mozilla/5.0 (X11; Linux x86_64; rv:147.0) Gecko/20100101 Firefox/147.0"));

      auto* const _reply{_manager.get(_req)};
      std::unique_ptr<QNetworkReply, decltype(&_deleteReplyLater)> _p{_reply, _deleteReplyLater};

      _loop.exec();

      if (_reply->error() != 0) {
        qDebug() << _reply->errorString();
        continue;
      }

      QImageReader _reader{_reply};
      const auto _pixmap{QPixmap::fromImageReader(&_reader)};

      if (_pixmap.isNull())
        return;

      Karton::PixmapCache::insertThumbnail(_id, _pixmap);
      emit this->pixmapLoaded();
    }
  }
};

class Delegate final : public QStyledItemDelegate {
  Q_OBJECT

 private:
  QBrush m_selected_brush;
  QBrush m_hovered_brush;

 signals:
  auto requestPixmap(quint64 _t1, const QUrl& _t2) const -> void;

 public:
  explicit Delegate(QObject* const p_parent) : QStyledItemDelegate{p_parent} {
    const auto _palette{qGuiApp->palette()};

    auto _color{_palette.color(QPalette::Highlight)};
    _color.setAlpha(128);

    this->m_selected_brush = _color;

    _color.setAlpha(64);
    this->m_hovered_brush = _color;
  }

  ~Delegate() final = default;
  Q_DISABLE_COPY_MOVE(Delegate)

  auto paint(QPainter* const p_painter, const QStyleOptionViewItem& p_option, const QModelIndex& p_index) const -> void final {
    auto _opt{p_option};
    this->initStyleOption(&_opt, p_index);

    const auto _post{p_index.data(Qt::DecorationRole).value<Karton::Post>()};
    const auto _pixmap{Karton::PixmapCache::getThumbnail(_post.id())};

    if (_pixmap.isNull())
      emit this->requestPixmap(_post.id(), _post.thumbnailUrl());
    else {
      const auto _rect{_centerRect(_opt.rect, _post.thumbnailSize())};
      p_painter->drawPixmap(_rect, _pixmap);
    }

    if (_opt.state.testFlag(QStyle::State_Selected))
      p_painter->fillRect(_opt.rect, this->m_selected_brush);
  }

  auto sizeHint(const QStyleOptionViewItem& p_option, const QModelIndex& p_index) const -> QSize final {
    (void)p_option;
    (void)p_index;
    return {180, 180};
  }
};

class Model final : public QAbstractListModel {
  Q_OBJECT

 public:
  explicit Model(QObject* const parent) : QAbstractListModel{parent} {}
  ~Model() final = default;
  Q_DISABLE_COPY_MOVE(Model)

  auto clear() -> void {
    this->beginResetModel();
    m_posts.clear();
    this->endResetModel();
  }

  auto data(const QModelIndex& p_index, int p_role = Qt::DisplayRole) const -> QVariant final {
    if (p_role != Qt::DecorationRole)
      return {};

    if (not p_index.isValid())
      return {};

    const auto _r{p_index.row()};
    return QVariant::fromValue(this->m_posts.at(_r));
  }

  auto posts() const -> QList<Karton::Post> {
    return m_posts;
  }

  auto setPosts(const QList<Karton::Post>& p_posts) -> void {
    this->beginResetModel();
    m_posts = p_posts;
    this->endResetModel();
  }

  auto rowCount(const QModelIndex& /*p_parent = {} */) const -> int final {
    return static_cast<int>(this->m_posts.size());
  }

 private:
  QList<Karton::Post> m_posts;
};

#include "posts_view.moc"
}  // namespace

Karton::PostsView::PostsView(QWidget* const p_parent)
    : QListView{p_parent},
      m_load_pixmap_thread{new LoadPixmapThread{this}} {
  this->setViewMode(ViewMode::IconMode);
  this->setSelectionRectVisible(true);
  this->setMovement(QListView::Static);
  this->setHorizontalScrollMode(ScrollMode::ScrollPerPixel);
  this->setVerticalScrollMode(ScrollMode::ScrollPerPixel);
  this->setSelectionBehavior(QAbstractItemView::SelectItems);
  this->setSelectionMode(QAbstractItemView::ExtendedSelection);
  this->setWrapping(true);
  this->setResizeMode(QListView::Adjust);

  this->setModel(new Model{this});
  this->setItemDelegate(new Delegate{this});

  auto* const _d{dynamic_cast<Delegate*>(this->itemDelegate())};
  auto* const _t{static_cast<LoadPixmapThread*>(this->m_load_pixmap_thread)};
  // auto* const _m{dynamic_cast<Model*>(this->model())};

  QObject::connect(_d, &Delegate::requestPixmap, _t, &LoadPixmapThread::append);
  QObject::connect(_t, &LoadPixmapThread::pixmapLoaded, this, &PostsView::scheduleDelayedItemsLayout);
  QObject::connect(this, &PostsView::activated, this, &PostsView::_onActivated);
}

auto Karton::PostsView::clear() -> void {
  auto* const _m{dynamic_cast<Model*>(this->model())};
  _m->clear();
}

auto Karton::PostsView::setPosts(const QList<Karton::Post>& p_posts) -> void {
  auto* const _m{dynamic_cast<Model*>(this->model())};
  _m->setPosts(p_posts);
}

auto Karton::PostsView::_onActivated(const QModelIndex& p_index) -> void {
  (void)p_index;

  const auto _indexes{this->selectedIndexes()};
  if (_indexes.isEmpty()) return;

  auto* const _m{dynamic_cast<Model*>(this->model())};

  auto* const _w{new SinglePostView{_m->posts(), _indexes.at(0).row()}};
  _w->setAttribute(Qt::WA_DeleteOnClose);
  _w->show();
}
