#ifndef KARTON_SINGLE_POST_VIEW_H
#define KARTON_SINGLE_POST_VIEW_H

#include <QGraphicsPixmapItem>
#include <QGraphicsView>
#include <QShortcut>

#include "post.h"

namespace Karton {

class SinglePostView final : public QGraphicsView {
  Q_OBJECT

 public:
  SinglePostView(const QList<Karton::Post>& posts, int starting_row, QWidget* parent = {});
  ~SinglePostView() final = default;
  Q_DISABLE_COPY_MOVE(SinglePostView)

 private:
  QGraphicsScene m_scene;
  QShortcut m_escape_key_shortcut{QKeySequence::StandardKey::Cancel, this};
  QList<Karton::Post> m_posts;
  int m_current_row;
  void* m_load_pixmap_thread;
  QGraphicsPixmapItem* m_pixmap_item;
  quint64 m_current_post_id{};

  auto _loadCurrentPost(int row) -> void;
  auto _loadPixmapFromThread(quint64 post_id) -> void;

  auto keyPressEvent(QKeyEvent* event) -> void final;
  auto resizeEvent(QResizeEvent* event) -> void final;
};

}  // namespace Karton

#endif
