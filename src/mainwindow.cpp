#include "mainwindow.h"
#include "parallelmandelbrotwidget.h"
#include <QStatusBar>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    auto centralWidget = new QWidget(this);
    centralWidget->setObjectName("centralWidget");
    setCentralWidget(centralWidget);

    auto *mandelbrotWidget = new ParallelMandelbrotWidget(this);
    auto *layout = new QVBoxLayout(this->centralWidget());
    this->centralWidget()->setLayout(layout);
    layout->addWidget(mandelbrotWidget);

    // Create status bar to display rendering time
    statusBar()->showMessage("Ready");

    connect(mandelbrotWidget, &ParallelMandelbrotWidget::renderingTimeChanged, this, [this](qint64 ms) {
        statusBar()->showMessage(QString("Rendering time: %1 ms").arg(ms));
    });
}

void MainWindow::resizeEvent(QResizeEvent *event) { QMainWindow::resizeEvent(event); }
