#ifndef PARALLELMANDELBROTWIDGET_H
#define PARALLELMANDELBROTWIDGET_H

#include <QElapsedTimer>
#include <QFuture>
#include <QFutureWatcher>
#include <QImage>
#include <QMouseEvent>
#include <QWidget>

class ParallelMandelbrotWidget : public QWidget
{
    Q_OBJECT

  public:
    explicit ParallelMandelbrotWidget(QWidget *parent = nullptr);
    ~ParallelMandelbrotWidget() override;

    void setMaxIterations(int iterations);
    void resetView();

  signals:
    void renderingTimeChanged(qint64 milliseconds);

  protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

  private:
    struct Complex {
        double real;
        double imag;
    };

    struct ViewPort {
        double centerX;
        double centerY;
        double scale;
    };

    struct RenderLine {
        int y;
        QRgb *lineData;
    };

    void startRender();
    static QRgb calculatePixel(double x0, double y0, int maxIterations);
    static RenderLine renderLine(int y, int width, int height, const ViewPort &viewport, int maxIterations);
    void screenToComplex(int x, int y, double &real, double &imag) const;

    QImage m_image;
    ViewPort m_viewport;
    int m_maxIterations = 0;

    QFuture<RenderLine> m_renderFuture;
    QFutureWatcher<RenderLine> m_renderWatcher;
    QElapsedTimer m_renderTimer;

    bool m_dragging = false;
    QPoint m_lastMousePos;
};

#endif // PARALLELMANDELBROTWIDGET_H
