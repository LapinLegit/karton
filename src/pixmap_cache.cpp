#include "pixmap_cache.h"

Karton::PixmapCache::PixmapCache() {
  if (self != nullptr)
    return;

  self = this;
}

Karton::PixmapCache::~PixmapCache() {
  if (self != this)
    return;

  Karton::PixmapCache::deinit();
  self = nullptr;
}

auto Karton::PixmapCache::deinit() -> void {
  if (self == nullptr)
    return;

  {
    const QMutexLocker _l{&self->m_post_mutex};
    self->m_thumbnails_map.clear();
    self->m_thumbnails_queue.clear();
    self->m_thumbnails_queue.squeeze();
    self->m_large_files_map.clear();
    self->m_large_files_queue.clear();
    self->m_large_files_queue.squeeze();
    self->m_large_files_size.clear();
    self->m_large_files_size.squeeze();
  }

  self = nullptr;
}

auto Karton::PixmapCache::getLargeFile(const Key p_key) -> QPixmap {
  if (self == nullptr) return {};

  const QMutexLocker _l{&self->m_post_mutex};
  return self->m_large_files_map.value(p_key);
}

auto Karton::PixmapCache::insertLargeFile(const Key p_key, const QPixmap& p_pixmap, const qsizetype p_size) -> void {
  if (self == nullptr)
    return;

  const QMutexLocker _l{&self->m_post_mutex};

  self->m_large_files_total += p_size;

  while (self->m_large_files_total > max_large_files_size) {
    const auto _key{self->m_large_files_queue.dequeue()};
    const auto _size{self->m_large_files_size.dequeue()};
    self->m_large_files_map.remove(_key);
    self->m_large_files_total -= _size;
  }

  self->m_large_files_map[p_key] = p_pixmap;
  self->m_large_files_queue.enqueue(p_key);
  self->m_large_files_size.enqueue(p_size);
}

auto Karton::PixmapCache::getThumbnail(Key key) -> QPixmap {
  if (self == nullptr)
    return {};

  const QMutexLocker _l{&self->m_post_mutex};
  return self->m_thumbnails_map.value(key);
}

auto Karton::PixmapCache::insertThumbnail(const Key p_key, const QPixmap& p_pixmap) -> void {
  if (self == nullptr)
    return;

  const QMutexLocker _l{&self->m_post_mutex};

  if (self->m_thumbnails_map.size() >= 2'000) {
    const auto _key{self->m_thumbnails_queue.dequeue()};
    self->m_thumbnails_map.remove(_key);
  }

  self->m_thumbnails_map[p_key] = p_pixmap;
  self->m_thumbnails_queue.enqueue(p_key);
}
