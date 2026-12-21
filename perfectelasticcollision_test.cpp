// Tests all classes and dialogs, used to measure the code coverage
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include <QApplication>
#include <QCheckBox>
#include <QDial>
#include <QElapsedTimer>
#include <QImage>
#include <QPixmap>
#include <QPushButton>
#include <QSlider>
#include <QTimer>

#include "perfectelasticcollisionmenudialog.h"
#include "qtperfectelasticcollisionmaindialog.h"
#include "qtperfectelasticcollisionmenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void test_menu_dialog()
{
  ribi::PerfectElasticCollisionMenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"PerfectElasticCollision", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"PerfectElasticCollision"} ) == 0, "Without arguments, show the help");
  check(d.Execute( {"PerfectElasticCollision", "-x"} ) == 1, "Unknown argument");
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(200);
}

void process_events_for(const int milliseconds)
{
  QElapsedTimer t;
  t.start();
  while (t.elapsed() < milliseconds) { QApplication::processEvents(); }
}

void test_collision()
{
  using Dialog = ribi::QtPerfectElasticCollisionMainDialog;
  // A head-on collision of two equally heavy globes swaps their speeds
  const double pi = std::acos(-1.0);
  double angle1 = 0.0;
  double speed1 = 1.0;
  double angle2 = pi;
  double speed2 = 0.0;
  Dialog::DoPerfectElasticCollision(0.0, angle1, speed1, angle2, speed2);
  check(std::abs(speed1 + speed2 - 1.0) < 0.0001, "The total speed is conserved");

  const QPixmap globe = Dialog::DrawGlobe(10, 10, 255, 0, 0);
  check(globe.width() == 10, "DrawGlobe");
  QPixmap pixmap(4, 4);
  Dialog::Paint(pixmap, 1, 2, 3, 255);
  check(pixmap.toImage().pixel(0, 0) == qRgb(1, 2, 3), "Paint");
}

void test_qt_main_dialog()
{
  ribi::QtPerfectElasticCollisionMainDialog d;
  d.show();
  d.repaint();
  for (const std::string name: {"dial_angle", "dial_impulse_angle1", "dial_impulse_angle2"})
  {
    QDial * const dial = d.findChild<QDial*>(name.c_str());
    dial->setSliderPosition(dial->maximum() / 3);
    emit dial->sliderMoved(dial->sliderPosition());
  }
  for (const std::string name: {"slider_impulse_1", "slider_impulse_2"})
  {
    QSlider * const slider = d.findChild<QSlider*>(name.c_str());
    slider->setSliderPosition(slider->maximum() / 2);
    emit slider->sliderMoved(slider->sliderPosition());
  }
  d.repaint();
  QCheckBox * const demo = d.findChild<QCheckBox*>("check_demo");
  demo->setChecked(true);
  process_events_for(200);
  demo->setChecked(false);
  check(d.isVisible(), "The dialog is shown");
}

void test_qt_menu_dialog()
{
  ribi::QtPerfectElasticCollisionMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  check(d.isVisible(), "The menu is visible");
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_collision();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
