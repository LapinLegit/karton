#ifndef KARTON_PIXMAP_CACHE_H
#define KARTON_PIXMAP_CACHE_H

#include <QMap>
#include <QMutex>
#include <QPixmap>
#include <QQueue>

namespace Karton {

class PixmapCache final {
 public:
  explicit PixmapCache();
  ~PixmapCache();
  PixmapCache(const PixmapCache&) = delete;
  PixmapCache(PixmapCache&&) = delete;
  auto operator=(const PixmapCache&) -> PixmapCache& = delete;
  auto operator=(PixmapCache&&) -> PixmapCache& = delete;

  using Key = quint64;

  [[nodiscard]] static auto getLargeFile(Key key) -> QPixmap;
  static auto insertLargeFile(Key key, const QPixmap& pixmap, qsizetype size) -> void;

  [[nodiscard]] static auto getThumbnail(Key key) -> QPixmap;
  static auto insertThumbnail(Key key, const QPixmap& pixmap) -> void;

  static auto deinit() -> void;

 private:
  QMap<Key, QPixmap> m_thumbnails_map;
  QQueue<Key> m_thumbnails_queue;

  QMap<Key, QPixmap> m_large_files_map;
  QQueue<Key> m_large_files_queue;
  QQueue<qsizetype> m_large_files_size;
  qsizetype m_large_files_total{};

  QMutex m_post_mutex;

  static inline PixmapCache* self{};

  static constexpr qsizetype max_large_files_size{67'108'864};  // 64 MiB
};

}  // namespace Karton

#endif
