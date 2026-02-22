#ifndef KARTON_POSTS_SEARCH_H
#define KARTON_POSTS_SEARCH_H

#include <QLineEdit>
#include <QPushButton>
#include <QShortcut>
#include <QSplitter>
#include <QtNetwork/QNetworkAccessManager>

#include "posts_view.h"
#include "tags_search.h"

namespace Karton {

class PostsSearch final : public QSplitter {
  Q_OBJECT

 public:
  explicit PostsSearch(QWidget* parent = {});
  ~PostsSearch() final = default;

  Q_DISABLE_COPY_MOVE(PostsSearch)

 private:
  QNetworkAccessManager* const m_network{new QNetworkAccessManager{this}};
  void* m_json_to_posts_thread{};
  TagsSearch m_tags_search;
  QPushButton* const m_tag_search{new QPushButton{"Search"}};
  void* m_ratings_view{};
  Karton::PostsView* const m_posts_view{new Karton::PostsView};
  QShortcut m_tag_edit_focus_shortcut{QKeySequence{Qt::Key_Q}, this};

  auto _onNetworkFinished(QNetworkReply* reply) -> void;
  auto _onSingleShot() -> void;
  auto _onTagSearchClicked() -> void;
};

}  // namespace Karton

#endif
