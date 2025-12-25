#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class MainWindow : public QMainWindow
{
    Q_OBJECT

  public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

  protected:
    void resizeEvent(QResizeEvent *event) override;

  private:
};
#endif // MAINWINDOW_H
