#include "tag.h"

Karton::Tag::Tag(const QJsonObject& p_object, bool& p_error_found) {
  const auto& _o{p_object};
  auto& _e{p_error_found};
  _e = true;

  if (not _o.contains(QStringLiteral("type"))) return;

  auto _json{_o.value(QStringLiteral("type"))};
  if (not _json.isString()) return;

  auto _str_view{_json.toStringView()};
  if (_str_view.isEmpty()) return;

  // if (_str_view != QStringLiteral("tag") and
  //     _str_view != QStringLiteral("tag-word")) {
  //   return;
  // }

  if (not _o.contains(QStringLiteral("value"))) return;

  _json = _o.value(QStringLiteral("value"));
  if (not _json.isString()) return;

  _str_view = _json.toStringView();
  if (_str_view.isEmpty()) return;

  this->m_name = _str_view.toString();

  if (not _o.contains(QStringLiteral("post_count"))) return;

  _json = _o.value(QStringLiteral("post_count"));
  if (not _json.isDouble()) return;

  auto _int64{_json.toInteger()};
  if (0 > _int64) return;

  this->m_count = static_cast<quint64>(_int64);

  if (not _o.contains(QStringLiteral("category"))) return;
  _json = _o.value(QStringLiteral("category"));
  if (not _json.isDouble()) return;

  _int64 = _json.toInt();

  switch (_int64) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
      this->m_category = static_cast<Category>(_int64);
      break;
    default:
      return;
  }

  _e = false;

  if (_o.contains(QStringLiteral("antecedent"))) {
    _json = _o.value(QStringLiteral("antecedent"));

    if (_json.isString()) {
      _str_view = _json.toStringView();

      if (not _str_view.isEmpty()) {
        this->m_antecedent = _str_view.toString();
      }
    }
  }
}

auto Karton::Tag::categoryColor() const -> QString {
  switch (this->m_category) {
    case Category::General:
      return QStringLiteral("#009be6");
    case Category::Artist:
      return QStringLiteral("#ff8a8b");
    case Category::Copyright:
      return QStringLiteral("#c797ff");
    case Category::Character:
      return QStringLiteral("#35c64a");
    case Category::Meta:
      return QStringLiteral("#ead084");
  }

  Q_UNREACHABLE_RETURN({});
}
