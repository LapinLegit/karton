#ifndef KARTON_POST_H
#define KARTON_POST_H

#include <QJsonObject>
#include <QPixmap>
#include <QtTypes>

namespace Karton {

class Post final {
 public:
  Post() = default;
  Post(const QJsonObject& json_object);

  enum class Rating : char {
    General = 'g',
    Sensitive = 's',
    Questionable = 'q',
    Explicit = 'e',
  };

  // class Media final {
  //  public:
  //   Media() = default;
  //   Media(const QUrl& url) : m_url{url} {}

  //   auto pixmap() const -> QPixmap { return this->m_pixmap; }
  //   auto url() const -> QUrl { return this->m_url; }

  //  private:
  //   QUrl m_url;
  //   QPixmap m_pixmap;
  // };

  auto id() const -> quint64 { return this->m_id; }
  auto rating() const -> Rating { return this->m_rating; }
  auto ratingName() const -> QString;
  auto thumbnailUrl() const -> QUrl { return this->m_thumbnail_url; }
  auto thumbnailSize() const -> QSize { return this->m_thumbnail_size; }
  auto largeFileUrl() const -> QUrl { return this->m_large_file_url; }

  auto isValid() const -> bool;
  auto isInvalid() const -> bool { return not this->isValid(); }

 private:
  quint64 m_id{};
  Rating m_rating{'g'};
  QUrl m_thumbnail_url;
  QSize m_thumbnail_size;
  QUrl m_large_file_url;

  auto _handleVariants(const QJsonObject& o) -> void;

 public:
  auto operator==(const Post& p) const -> bool {
    return this->m_id == p.m_id;
  }

  static auto ratingName(Rating rating) -> QString;
  static auto ratingName(char c) -> QString;
};

}  // namespace Karton

#endif
