#include "post.h"

#include <QJsonArray>

Karton::Post::Post(const QJsonObject& p_json_object) {
  const auto& o{p_json_object};

  if (o.contains(QStringLiteral("id"))) {
    const auto _id{o.value(QStringLiteral("id")).toInteger()};

    if (_id > 0)
      this->m_id = static_cast<quint64>(_id);
  }

  if (o.contains(QStringLiteral("rating"))) {
    const auto _rating{o.value(QStringLiteral("rating")).toStringView()};

    if (not _rating.isEmpty()) {
      const auto _r{*reinterpret_cast<const char*>(_rating.data())};
      switch (_r) {
        case 'g':
        case 's':
        case 'q':
        case 'e':
          this->m_rating = static_cast<Post::Rating>(_r);
          break;
        default:;
      }
    }
  }

  [&] {
    if (not o.contains(QStringLiteral("media_asset")))
      return;

    const auto _val{o.value(QStringLiteral("media_asset"))};
    if (not _val.isObject()) return;

    const auto _obj{_val.toObject()};
    if (_obj.contains(QStringLiteral("variants")))
      this->_handleVariants(_obj);
  }();

  [&] {
    if (not o.contains(QStringLiteral("large_file_url"))) return;

    const auto _val{o.value(QStringLiteral("large_file_url"))};
    if (not _val.isString()) return;
    const auto _str_view{_val.toStringView()};
    if (_str_view.isEmpty()) return;

    this->m_large_file_url = QUrl{_str_view.toString()};
  }();
}

auto Karton::Post::isValid() const -> bool {
  return this->m_id > 0;
}

auto Karton::Post::ratingName() const -> QString {
  return Karton::Post::ratingName(this->m_rating);
}

auto Karton::Post::ratingName(Karton::Post::Rating p_rating) -> QString {
  switch (p_rating) {
    case Rating::General:
      return QStringLiteral("General");
    case Rating::Sensitive:
      return QStringLiteral("Sensitive");
    case Rating::Questionable:
      return QStringLiteral("Questionable");
    case Rating::Explicit:
      return QStringLiteral("Explicit");
  }

  Q_UNREACHABLE_RETURN({});
}

auto Karton::Post::ratingName(char c) -> QString {
  return Karton::Post::ratingName(static_cast<Karton::Post::Rating>(c));
}

auto Karton::Post::_handleVariants(const QJsonObject& o) -> void {
  const auto _val{o.value(QStringLiteral("variants"))};
  if (not _val.isArray())
    return;

  auto _array{_val.toArray()};
  if (_array.isEmpty())
    return;

  _array = _array.at(0).toArray();

  for (const auto& _e : _array) {
    if (not _e.isObject())
      continue;

    const auto _o{_e.toObject()};

    if (not _o.contains(QStringLiteral("type"))) continue;
    if (not _o.contains(QStringLiteral("url"))) continue;
    if (not _o.contains(QStringLiteral("width"))) continue;
    if (not _o.contains(QStringLiteral("height"))) continue;
    // if (not _o.contains(QStringLiteral("file_ext"))) continue;

    const QUrl _url{_o.value(QStringLiteral("url")).toString()};

    const auto _width{_o.value(QStringLiteral("width")).toInteger()};
    if (_width <= 0) continue;

    const auto _height{_o.value(QStringLiteral("height")).toInteger()};
    if (_height <= 0) continue;

    const auto _type{_o.value(QStringLiteral("type")).toStringView()};

    if (_type == QStringLiteral("180x180")) {
      this->m_thumbnail_url = _url;
      this->m_thumbnail_size = {static_cast<int>(_width), static_cast<int>(_height)};
    }
  }
}
