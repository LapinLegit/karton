#include "tags_search.h"

#include <QBoxLayout>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QListView>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QTextDocument>

#include "tag.h"

namespace {

auto _deleteReplyLater(QNetworkReply* const p_reply) -> void {
  p_reply->deleteLater();
}

class TagsAutocompleteDelegate final : public QStyledItemDelegate {
  Q_OBJECT

 private:
  QBrush m_selected_brush;

 public:
  Q_DISABLE_COPY_MOVE(TagsAutocompleteDelegate)
  ~TagsAutocompleteDelegate() final = default;

  TagsAutocompleteDelegate(QObject* const p_parent = {})
      : QStyledItemDelegate{p_parent} {
    const auto _palette{qGuiApp->palette()};

    auto _color{_palette.color(QPalette::Highlight)};
    _color.setAlpha(128);

    this->m_selected_brush = _color;
  }

 private:
  auto paint(QPainter* const p_painter, const QStyleOptionViewItem& p_option, const QModelIndex& p_index) const -> void final {
    auto _opt{p_option};
    this->initStyleOption(&_opt, p_index);

    const auto _tag{p_index.data(Qt::UserRole).value<Karton::Tag>()};

    QTextDocument _doc;
    QString _txt;
    const QStringView _antecedent{_tag.antecedent()};

    if (not _antecedent.isEmpty())
      _txt.append(QStringLiteral("<font color=\"") % _tag.categoryColor() % QStringLiteral("\">") % _tag.antecedent() % QStringLiteral("</font> → "));

    _txt.append(QStringLiteral("<font color=\"") % _tag.categoryColor() % QStringLiteral("\">") % _tag.name() % QStringLiteral("</font> <font color=\"#9192a7\">") % QString::number(_tag.count()) % QStringLiteral("</font>"));
    _doc.setHtml(_txt);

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

    const auto _tag{p_index.data(Qt::UserRole).value<Karton::Tag>()};

    QTextDocument _doc;
    QString _txt;
    const QStringView _antecedent{_tag.antecedent()};

    if (not _antecedent.isEmpty())
      _txt.append(_tag.antecedent() % QStringLiteral(" → "));

    _txt.append(_tag.name() % QStringLiteral(" ") % QString::number(_tag.count()));
    _doc.setPlainText(_txt);

    _doc.setTextWidth(_opt.rect.width());

    return _doc.size().toSize();
    // return {static_cast<int>(_doc.idealWidth()), static_cast<int>(_doc.size().height())};
  }
};

class TagsAutocompleteModel final : public QAbstractListModel {
  Q_OBJECT

 private:
  QList<Karton::Tag> m_tags;

 public:
  Q_DISABLE_COPY_MOVE(TagsAutocompleteModel)
  ~TagsAutocompleteModel() final = default;

  TagsAutocompleteModel(QObject* const p_parent = {})
      : QAbstractListModel{p_parent} {}

  auto clear() -> void {
    this->beginResetModel();
    this->m_tags.clear();
    this->endResetModel();
  }

  auto data(const QModelIndex& p_index, int p_role = Qt::DisplayRole) const -> QVariant final {
    if (p_role != Qt::UserRole)
      return {};

    if (not p_index.isValid())
      return {};

    const auto _r{p_index.row()};
    return QVariant::fromValue(this->m_tags.at(_r));

    // if (const auto* const _u{std::get_if<Karton::Tag>(&this->m_tags.at(_r))})
    //   return _u->name();

    // return {};
  }

  auto rowCount(const QModelIndex& p_parent = {}) const -> int final {
    (void)p_parent;
    return static_cast<int>(m_tags.size());
  }

  auto setAutocompleteTagsJson(const QByteArray& p_json) -> void {
    QJsonParseError _json_error;
    const auto _json_doc{QJsonDocument::fromJson(p_json, &_json_error)};

    if (_json_error.error != 0) {
      qDebug() << _json_error.errorString();
      return;
    }

    if (not _json_doc.isArray())
      return;

    auto _array{_json_doc.array()};
    _array = _array.at(0).toArray();

    QList<Karton::Tag> _list;

    for (const auto& _e : std::as_const(_array)) {
      if (not _e.isObject())
        continue;

      const auto _o{_e.toObject()};
      bool _error_found{};

      Karton::Tag _tag{_o, _error_found};
      if (_error_found)
        continue;

      _list.append(std::move(_tag));
    }

    this->beginResetModel();
    this->m_tags.swap(_list);
    this->endResetModel();
  }
};

class TagsAutocompleteView final : public QListView {
  Q_OBJECT

 private:
  TagsAutocompleteModel m_model;
  TagsAutocompleteDelegate m_delegate;

 public:
  TagsAutocompleteView(QWidget* const p_parent)
      : QListView{p_parent} {
    this->setViewMode(ListMode);
    this->setFlow(TopToBottom);
    this->setMovement(Static);
    this->setSelectionRectVisible(false);
    this->setAlternatingRowColors(true);
    this->setSelectionMode(QAbstractItemView::SingleSelection);
    this->setResizeMode(ResizeMode::Adjust);
    this->setWordWrap(true);
    this->setVerticalScrollMode(ScrollMode::ScrollPerPixel);
    this->setHorizontalScrollMode(ScrollMode::ScrollPerPixel);

    this->setModel(&m_model);
    this->setItemDelegate(&m_delegate);

    this->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    this->setMaximumHeight(360);
  }

  auto clear() -> void {
    this->m_model.clear();
  }

  auto keyPressed(const bool p_up) -> void {
    auto _rows{m_model.rowCount()};

    if (_rows == 0)
      return;

    const auto _indexes{this->selectedIndexes()};

    if (_indexes.isEmpty()) {
      if (_rows == 1) {
        this->setCurrentIndex(this->m_model.index(0));
        return;
      }

      if (p_up)
        this->setCurrentIndex(this->m_model.index(_rows - 1));
      else
        this->setCurrentIndex(this->m_model.index(0));

      return;
    }

    if (_rows == 1) return;
    if (_indexes.size() > 1) return;

    auto _row = _indexes.at(0).row();

    if (p_up) {
      if (_row == 0)
        _row = _rows - 1;
      else
        _row -= 1;
    } else {
      if (_row == _rows - 1)
        _row = 0;
      else
        _row += 1;
    }

    this->setCurrentIndex(this->m_model.index(_row));
  }

  auto setAutocompleteTagsJson(const QByteArray& p_json) -> void {
    this->m_model.setAutocompleteTagsJson(p_json);
  }

 private:
  auto minimumSizeHint() const -> QSize final {
    return {0, 0};
  }

  auto sizeHint() const -> QSize final {
    if (auto* const _model{this->model()}) {
      if (_model->rowCount() == 0)
        return {0, 0};
    } else
      return {0, 0};

    return this->contentsSize();
  }
};

class TagsQueriesView final : public QListView {
  Q_OBJECT

 public:
  Q_DISABLE_COPY_MOVE(TagsQueriesView)
  ~TagsQueriesView() final = default;

  TagsQueriesView(QWidget* const p_parent = {})
      : QListView{p_parent} {
    this->setViewMode(ListMode);
    this->setFlow(TopToBottom);
    this->setMovement(Static);
    this->setSelectionRectVisible(false);
    this->setAlternatingRowColors(true);
    this->setSelectionMode(QAbstractItemView::SingleSelection);
    this->setResizeMode(ResizeMode::Adjust);
    this->setWordWrap(true);
    this->setVerticalScrollMode(ScrollMode::ScrollPerPixel);
    this->setHorizontalScrollMode(ScrollMode::ScrollPerPixel);

    this->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    this->setMaximumHeight(360);

    this->setModel(&this->m_model);
    this->setItemDelegate(&this->m_delegate);
  }

 private:
  TagsAutocompleteModel m_model;
  TagsAutocompleteDelegate m_delegate;

  auto minimumSizeHint() const -> QSize final {
    return {0, 0};
  }

  auto sizeHint() const -> QSize final {
    if (auto* const _model{this->model()}) {
      if (_model->rowCount() == 0)
        return {0, 0};
    } else
      return {0, 0};

    return this->contentsSize();
  }
};

#include "tags_search.moc"

}  // namespace

Karton::TagsSearch::TagsSearch(QWidget* const p_parent)
    : QWidget{p_parent},
      m_tags_autocomplete_view{new TagsAutocompleteView{this}},
      m_tags_queries{new TagsQueriesView{this}} {
  auto* const _l{new QVBoxLayout{this}};
  _l->setContentsMargins({0, 0, 0, 0});
  _l->addWidget(&this->m_line_edit);

  auto* const _tags_autocomplete_view{static_cast<TagsAutocompleteView*>(this->m_tags_autocomplete_view)};
  _l->addWidget(_tags_autocomplete_view);

  auto* const _tags_queries_view{static_cast<TagsQueriesView*>(this->m_tags_queries)};
  _l->addWidget(_tags_queries_view);

  this->m_line_edit.setClearButtonEnabled(true);
  this->m_line_edit.setPlaceholderText("Search tags here...");
  this->m_line_edit.installEventFilter(this);
  this->m_line_edit.setToolTip("Shortcut is q");
  this->m_network_manager.setTransferTimeout(10'000);
  this->m_typing_timer.setSingleShot(true);
  this->m_typing_timer.setInterval(400);  // 0.4 second

  QObject::connect(&this->m_line_edit, &QLineEdit::textChanged, this, &Karton::TagsSearch::_onTextChanged);
  QObject::connect(&this->m_network_manager, &QNetworkAccessManager::finished, this, &Karton::TagsSearch::_onNetworkFinished);
  QObject::connect(&this->m_typing_timer, &QTimer::timeout, this, &Karton::TagsSearch::_onTimerTimeout);
  QObject::connect(this, &Karton::TagsSearch::autocompleteTagsJson, _tags_autocomplete_view, &TagsAutocompleteView::setAutocompleteTagsJson);
  QObject::connect(this, &Karton::TagsSearch::emptyJson, _tags_autocomplete_view, &TagsAutocompleteView::clear);
}

auto Karton::TagsSearch::eventFilter(QObject* const p_watched, QEvent* const p_event) -> bool {
  if (p_watched != &this->m_line_edit)
    return false;

  if (p_event->type() != QEvent::KeyPress)
    return false;

  auto* const _e{dynamic_cast<QKeyEvent*>(p_event)};
  const auto _k{_e->key()};
  switch (_k) {
    case Qt::Key_Up:
    case Qt::Key_Down:
    case Qt::Key_Escape:
    case Qt::Key_Enter:
      break;
    default:
      return false;
  }

  if (_k == Qt::Key_Escape) {
    this->m_line_edit.clear();
    return true;
  }

  auto* const _tags_autocomplete_view{static_cast<TagsAutocompleteView*>(this->m_tags_autocomplete_view)};

  if (_k == Qt::Key_Up)
    _tags_autocomplete_view->keyPressed(true);
  else if (_k == Qt::Key_Down)
    _tags_autocomplete_view->keyPressed(false);
  else if (_k == Qt::Key_Enter) {
    /* TODO:
     *
     * Implement tag queries.
     */
  }

  return true;
}

auto Karton::TagsSearch::focusTagEdit() -> void {
  this->m_line_edit.setFocus();
}

auto Karton::TagsSearch::_onNetworkFinished(QNetworkReply* const p_reply) const -> void {
  std::unique_ptr<QNetworkReply, decltype(&_deleteReplyLater)> _p{p_reply, _deleteReplyLater};

  if (p_reply->error() != 0) {
    qDebug() << p_reply->errorString();
    return;
  }

  const auto _bytes{p_reply->readAll()};

  if (not _bytes.isEmpty())
    emit this->autocompleteTagsJson(_bytes);
}

auto Karton::TagsSearch::_onTextChanged(const QString& p_text) -> void {
  if (p_text.isEmpty()) {
    this->m_typing_timer.stop();
    emit this->emptyJson();
  } else {
    this->m_typing_timer.start();
  }
}

auto Karton::TagsSearch::_onTimerTimeout() -> void {
  auto _text{this->m_line_edit.text()};
  _text = _text.simplified();

  if (_text.isEmpty()) {
    emit this->emptyJson();
    return;
  }

  _text = _text.replace(QChar{' '}, QChar{'_'}).toHtmlEscaped();

  QNetworkRequest _req{QUrl{QStringLiteral("https://safebooru.donmai.us/autocomplete.json?search[query]=%1&search[type]=tag_query&version=3&limit=20").arg(_text)}};
  _req.setHeader(QNetworkRequest::KnownHeaders::UserAgentHeader, QStringLiteral("curl/7.54.1"));

  this->m_network_manager.get(_req);
}
