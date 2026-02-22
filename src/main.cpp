#include <QApplication>

#include "main_window.h"
#include "pixmap_cache.h"

namespace {

auto _deinit() -> void {
  Karton::PixmapCache::deinit();
}

}  // namespace

auto main(int p_argc, char** p_argv) -> int {
  const QApplication _app{p_argc, p_argv};
  QApplication::setApplicationName(PROJECT_NAME);
  QApplication::setApplicationDisplayName(PROJECT_DISPLAY_NAME);
  QApplication::setApplicationVersion(PROJECT_VERSION);

  QObject::connect(&_app, &QApplication::aboutToQuit, &_app, &_deinit);

  const Karton::PixmapCache _pixmap_cache;

  Karton::MainWindow main_window;
  main_window.show();

  const auto _ret{QApplication::exec()};
  return _ret;
}
