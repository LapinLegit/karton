#ifndef KARTON_TAGS_SEARCH_H
#define KARTON_TAGS_SEARCH_H

#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QTimer>

namespace Karton {

class TagsSearch final : public QWidget {
  Q_OBJECT

 public:
  TagsSearch(QWidget* parent = {});
  ~TagsSearch() final = default;
  Q_DISABLE_COPY_MOVE(TagsSearch)

  auto focusTagEdit() -> void;

 signals:
  auto autocompleteTagsJson(const QByteArray& json) const -> void;
  auto emptyJson() const -> void;

 private:
  QLineEdit m_line_edit;
  void* m_tags_autocomplete_view{};
  void* m_tags_queries{};
  QNetworkAccessManager m_network_manager;
  QTimer m_typing_timer;

  auto eventFilter(QObject* watched, QEvent* event) -> bool final;

  auto _onNetworkFinished(QNetworkReply* reply) const -> void;
  auto _onTextChanged(const QString& text) -> void;
  auto _onTimerTimeout() -> void;
};

}  // namespace Karton

#endif
