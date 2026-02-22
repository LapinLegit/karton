#include "main_window.h"

#include <QCoreApplication>
#include <QMenuBar>

#include "posts_search.h"

Karton::MainWindow::MainWindow(QWidget* const p_parent)
    : QMainWindow{p_parent} {
  this->_initMenuBar();
  this->setCentralWidget(this->m_tab_widget);
  this->resize({1600, 900});

  this->m_tab_widget->setTabsClosable(true);

  QObject::connect(this->m_tab_widget, &QTabWidget::tabCloseRequested, this, &Karton::MainWindow::_onTabCloseRequested);
  QObject::connect(this->m_tab_widget, &QTabWidget::currentChanged, this, &Karton::MainWindow::_onCurrentTabChanged);
  QObject::connect(&this->m_close_tab_shortcut, &QShortcut::activated, this, &Karton::MainWindow::_ctrlWActivated);
}

auto Karton::MainWindow::_ctrlWActivated() -> void {
  const auto _index{this->m_tab_widget->currentIndex()};
  this->_onTabCloseRequested(_index);
}

auto Karton::MainWindow::_initMenuBar() -> void {
  auto* const _menu_bar{this->menuBar()};
  auto* _menu{_menu_bar->addMenu("&File")};

  _menu->addAction("&Quit", QKeySequence{Qt::CTRL | Qt::Key_Q}, QCoreApplication::instance(), &QCoreApplication::quit, Qt::QueuedConnection);

  _menu = _menu_bar->addMenu(QStringLiteral("&Posts"));

  _menu->addAction("&Listing", QKeySequence{Qt::CTRL | Qt::Key_T}, this, &Karton::MainWindow::_onListingClicked);

  _menu = _menu_bar->addMenu("&Help");
  _menu->addAction("About...");
}

auto Karton::MainWindow::_onCurrentTabChanged(const int p_index) -> void {
  auto _tab_title{this->m_tab_widget->tabText(p_index)};
  _tab_title.truncate(64);
  this->setWindowTitle(_tab_title);
}

auto Karton::MainWindow::_onListingClicked() -> void {
  auto* const posts_search{new PostsSearch};
  posts_search->setAttribute(Qt::WA_DeleteOnClose);
  const auto _index{this->m_tab_widget->addTab(posts_search, "Search")};
  this->m_tab_widget->setCurrentIndex(_index);
}

auto Karton::MainWindow::_onTabCloseRequested(const int p_index) -> void {
  if (auto* const _w{this->m_tab_widget->widget(p_index)})
    _w->deleteLater();
}
