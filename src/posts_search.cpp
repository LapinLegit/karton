#include "posts_search.h"

#include <QBoxLayout>
#include <QGroupBox>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QMutex>
#include <QPainter>
#include <QScrollArea>
#include <QStyledItemDelegate>
#include <QThread>
#include <QTimer>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>

namespace {
constexpr std::u16string_view host{u"https://safebooru.donmai.us/posts.json"};

class JsonToPostsThread final : public QThread {
  Q_OBJECT

 public:
  Q_DISABLE_COPY_MOVE(JsonToPostsThread)

  explicit JsonToPostsThread(QObject* const parent) : QThread{parent} {}

  ~JsonToPostsThread() final {
    this->m_abort = true;
    wait();
  }

 signals:
  auto error(const QString& _t1) const -> void;
  auto foundPosts(const QList<Karton::Post>& _t1) const -> void;

 public:
  auto fetchPosts(const QByteArray& p_json) -> void {
    if (p_json.isEmpty())
      return;

    {
      const QMutexLocker _l{&this->m_mutex};
      this->m_raw_json_text = p_json;
      this->m_start_over = true;
    }

    start();
  }

 private:
  QMutex m_mutex;
  QByteArray m_raw_json_text;
  bool m_start_over{};
  bool m_abort{};

  auto run() -> void final {
    while (true) {
      QJsonParseError _json_error;
      QJsonValue _json;

      {
        const QMutexLocker _l{&this->m_mutex};
        this->m_start_over = false;

        if (this->m_raw_json_text.isEmpty())
          break;

        _json = QJsonValue::fromJson(this->m_raw_json_text, &_json_error);
        this->m_raw_json_text.clear();
        this->m_raw_json_text.squeeze();
      }

      if (_json_error.error != 0) {
        emit this->error(_json_error.errorString());
        return;
      }

      if (not _json.isArray()) {
        emit this->error(QStringLiteral("Invalid JSON type"));
        return;
      }

      auto _array{_json.toArray()};
      _array = _array.at(0).toArray();

      QList<Karton::Post> _list;

      for (const auto& _e : std::as_const(_array)) {
        if (not _e.isObject())
          continue;

        const auto _obj{_e.toObject()};
        Karton::Post _post{_obj};

        if (_post.thumbnailUrl().isEmpty() or
            not _post.thumbnailSize().isValid())
          continue;

        _list.append(std::move(_post));
      }

      if (not _list.isEmpty())
        emit this->foundPosts(_list);

      break;
    }
  }
};

class RatingDelegate final : public QStyledItemDelegate {
  Q_OBJECT

 private:
  QBrush m_selected_brush;

 public:
  Q_DISABLE_COPY_MOVE(RatingDelegate)
  ~RatingDelegate() final = default;

  explicit RatingDelegate(QObject* const p_parent = {}) : QStyledItemDelegate{p_parent} {
    const auto _palette{qGuiApp->palette()};

    auto _color{_palette.color(QPalette::Highlight)};
    _color.setAlpha(128);

    this->m_selected_brush = _color;
  }

  auto paint(QPainter* const p_painter, const QStyleOptionViewItem& p_option, const QModelIndex& p_index) const -> void final {
    auto _opt{p_option};
    this->initStyleOption(&_opt, p_index);

    const auto _pair{p_index.data(Qt::UserRole).value<std::pair<char, quint64>>()};

    QTextDocument _doc;
    _doc.setHtml(QStringLiteral("%1 <font color=\"#9192a7\">%2</font>").arg(Karton::Post::ratingName(_pair.first)).arg(_pair.second));
    _doc.setTextWidth(_opt.rect.width());

    p_painter->save();
    p_painter->translate(_opt.rect.topLeft());
    const QRect _clip{0, 0, _opt.rect.width(), _opt.rect.height()};
    _doc.drawContents(p_painter, _clip);
    p_painter->restore();

    if (_opt.state.testFlag(QStyle::State_Selected))
      p_painter->fillRect(_opt.rect, this->m_selected_brush);
  }

  auto sizeHint(const QStyleOptionViewItem& p_option, const QModelIndex& p_index) const -> QSize final {
    auto _opt{p_option};
    this->initStyleOption(&_opt, p_index);

    const auto _pair{p_index.data(Qt::UserRole).value<std::pair<char, quint64>>()};

    QTextDocument _doc;
    _doc.setPlainText(QStringLiteral("%1 %2").arg(Karton::Post::ratingName(_pair.first)).arg(_pair.second));
    _doc.setTextWidth(_opt.rect.width());

    return {static_cast<int>(_doc.idealWidth()), static_cast<int>(_doc.size().height())};
  };
};

class RatingModel final : public QAbstractListModel {
  Q_OBJECT

 private:
  quint64 m_g{};
  quint64 m_s{};
  quint64 m_q{};
  quint64 m_e{};

 public:
  Q_DISABLE_COPY_MOVE(RatingModel)
  ~RatingModel() final = default;

  explicit RatingModel(QObject* const p_parent = {})
      : QAbstractListModel{p_parent} {}

  auto clear() -> void {
    this->beginResetModel();
    this->m_g = {};
    this->m_s = {};
    this->m_q = {};
    this->m_e = {};
    this->endResetModel();
  }

  auto data(const QModelIndex& index, int role = Qt::DisplayRole) const -> QVariant final {
    if (role != Qt::UserRole)
      return {};

    switch (index.row()) {
      case 0:
        return QVariant::fromValue(std::make_pair('g', this->m_g));
      case 1:
        return QVariant::fromValue(std::make_pair('s', this->m_s));
      case 2:
        return QVariant::fromValue(std::make_pair('q', this->m_q));
      case 3:
        return QVariant::fromValue(std::make_pair('e', this->m_e));
      default:;
    }

    Q_UNREACHABLE_RETURN({});
  };

  auto rowCount(const QModelIndex& p_parent = {}) const -> int final {
    (void)p_parent;
    return 4;
  }

  auto setPosts(const QList<Karton::Post>& p_posts) -> void {
    this->beginResetModel();
    this->m_g = {};
    this->m_s = {};
    this->m_q = {};
    this->m_e = {};

    for (const auto& _p : p_posts) {
      switch (_p.rating()) {
        case Karton::Post::Rating::General:
          this->m_g += 1;
          break;
        case Karton::Post::Rating::Sensitive:
          this->m_s += 1;
          break;
        case Karton::Post::Rating::Questionable:
          this->m_q += 1;
          break;
        case Karton::Post::Rating::Explicit:
          this->m_e += 1;
          break;
      }
    }

    this->endResetModel();
  }
};

class RatingView final : public QListView {
  Q_OBJECT

 private:
  RatingModel m_model;
  RatingDelegate m_delegate;

 public:
  Q_DISABLE_COPY_MOVE(RatingView)
  ~RatingView() final = default;

  explicit RatingView(QWidget* const p_parent)
      : QListView{p_parent} {
    this->setViewMode(ListMode);
    this->setFlow(TopToBottom);
    this->setMovement(Static);
    this->setSelectionRectVisible(false);
    this->setAlternatingRowColors(true);
    this->setSelectionMode(QAbstractItemView::ExtendedSelection);
    this->setResizeMode(ResizeMode::Adjust);
    this->setWordWrap(true);

    this->setModel(&m_model);
    this->setItemDelegate(&m_delegate);

    this->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
  }

  auto clear() -> void {
    this->m_model.clear();
  }

  auto setPosts(const QList<Karton::Post>& p_posts) -> void {
    this->m_model.setPosts(p_posts);
  }

 private:
  auto sizeHint() const -> QSize final {
    return this->contentsSize();
  }
};

#include "posts_search.moc"
}  // namespace

Karton::PostsSearch::PostsSearch(QWidget* const p_parent)
    : QSplitter{p_parent},
      m_json_to_posts_thread{new JsonToPostsThread{this}},
      m_ratings_view{new RatingView{this}} {
  auto* const _left_widget{new QWidget};
  auto* const _left_widget_layout{new QVBoxLayout{_left_widget}};
  auto* const _scroll_area{new QScrollArea};
  auto* const _search_group_box{new QGroupBox{"Search"}};
  auto* const _rating_group_box{new QGroupBox{"Rating"}};

  _scroll_area->setWidgetResizable(true);
  _scroll_area->setWidget(_left_widget);

  _left_widget_layout->addWidget(_search_group_box);
  _left_widget_layout->addWidget(_rating_group_box);
  _left_widget_layout->addStretch(1);

  auto* _layout{new QVBoxLayout{_search_group_box}};
  _layout->addWidget(&this->m_tags_search);
  _layout->addWidget(this->m_tag_search);

  auto* const _ratings_view{static_cast<RatingView*>(this->m_ratings_view)};
  _layout = new QVBoxLayout{_rating_group_box};
  _layout->addWidget(_ratings_view);

  this->addWidget(_scroll_area);
  this->addWidget(this->m_posts_view);
  this->setCollapsible(0, true);
  this->setCollapsible(1, false);

  QObject::connect(this->m_tag_search, &QPushButton::clicked, this, &Karton::PostsSearch::_onTagSearchClicked);
  QObject::connect(this->m_tag_search, &QPushButton::clicked, this->m_posts_view, &Karton::PostsView::clear);
  QObject::connect(this->m_tag_search, &QPushButton::clicked, _ratings_view, &RatingView::clear);
  QObject::connect(this->m_network, &QNetworkAccessManager::finished, this, &Karton::PostsSearch::_onNetworkFinished);
  QObject::connect(static_cast<JsonToPostsThread*>(this->m_json_to_posts_thread), &JsonToPostsThread::foundPosts, this->m_posts_view, &Karton::PostsView::setPosts);
  QObject::connect(static_cast<JsonToPostsThread*>(this->m_json_to_posts_thread), &JsonToPostsThread::foundPosts, _ratings_view, &RatingView::setPosts);
  QObject::connect(&this->m_tag_edit_focus_shortcut, &QShortcut::activated, &this->m_tags_search, &Karton::TagsSearch::focusTagEdit);

  QTimer::singleShot(0, this, &Karton::PostsSearch::_onSingleShot);
}

auto Karton::PostsSearch::_onNetworkFinished(QNetworkReply* const p_reply) -> void {
  this->m_tag_search->setDisabled(false);

  if (p_reply->error() != 0) {
    qDebug() << p_reply->errorString();
    p_reply->deleteLater();
    return;
  }

  const auto _bytes{p_reply->readAll()};
  p_reply->deleteLater();

  auto* const _t{static_cast<JsonToPostsThread*>(this->m_json_to_posts_thread)};
  _t->fetchPosts(_bytes);
}

auto Karton::PostsSearch::_onSingleShot() -> void {
  auto width{this->width()};
  auto left_width{width / 4};
  width -= left_width;
  this->setSizes({left_width, width});
}

auto Karton::PostsSearch::_onTagSearchClicked() -> void {
  this->m_tag_search->setDisabled(true);
  QNetworkRequest _req{QUrl{QString::fromRawData(host.data(), host.size())}};
  _req.setHeader(QNetworkRequest::KnownHeaders::UserAgentHeader, QStringLiteral("curl/7.54.1"));
  _req.setTransferTimeout(10'000);

  this->m_network->get(_req);
}
