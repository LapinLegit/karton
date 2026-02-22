#ifndef KARTON_TAG_H
#define KARTON_TAG_H

#include <QJsonObject>

namespace Karton {

class Tag final {
 public:
  Tag() = default;
  Tag(const QJsonObject& object, bool& error_found);

  enum class Category : char {
    General = 0,
    Artist = 1,
    Copyright = 3,
    Character = 4,
    Meta = 5,
  };

  auto name() const -> QString { return this->m_name; }
  auto category() const -> Category { return this->m_category; }
  auto count() const -> quint64 { return this->m_count; }
  auto antecedent() const -> QString { return this->m_antecedent; }

  auto categoryColor() const -> QString;

 private:
  QString m_name;
  quint64 m_count{};
  Category m_category{Category::General};
  QString m_antecedent;

 public:
  auto operator==(const Tag& p_tag) const -> bool {
    return this->m_name == p_tag.m_name;
  }
};

}  // namespace Karton

#endif
