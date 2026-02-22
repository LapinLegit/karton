#ifndef KARTON_POSTS_VIEW_H
#define KARTON_POSTS_VIEW_H

#include <QListView>

#include "post.h"

namespace Karton {

class PostsView final : public QListView {
  Q_OBJECT

 public:
  explicit PostsView(QWidget* parent = {});
  ~PostsView() final = default;

  Q_DISABLE_COPY_MOVE(PostsView)

  auto clear() -> void;
  auto setPosts(const QList<Karton::Post>& posts) -> void;

 private:
  void* m_load_pixmap_thread{};

  auto _onActivated(const QModelIndex& index) -> void;
};

}  // namespace Karton

#endif
