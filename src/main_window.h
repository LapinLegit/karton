#ifndef KARTON_MAIN_WINDOW_H
#define KARTON_MAIN_WINDOW_H

#include <QMainWindow>
#include <QShortcut>
#include <QTabWidget>

namespace Karton {

class MainWindow final : public QMainWindow {
  Q_OBJECT

 public:
  explicit MainWindow(QWidget* parent = {});
  ~MainWindow() final = default;

  Q_DISABLE_COPY_MOVE(MainWindow)

 private:
  QTabWidget* m_tab_widget{new QTabWidget{this}};
  QShortcut m_close_tab_shortcut{QKeySequence{Qt::CTRL | Qt::Key_W}, this};

  auto _ctrlWActivated() -> void;
  auto _initMenuBar() -> void;
  auto _onCurrentTabChanged(int index) -> void;
  auto _onListingClicked() -> void;
  auto _onTabCloseRequested(int index) -> void;
};

}  // namespace Karton

#endif
