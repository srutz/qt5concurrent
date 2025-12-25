#include "parallelmandelbrotwidget.h"
#include <QPainter>
#include <QResizeEvent>
#include <QThreadPool>
#include <QtConcurrent>
#include <cmath>
#include <numbers>

ParallelMandelbrotWidget::ParallelMandelbrotWidget(QWidget *parent) : QWidget(parent), m_maxIterations(256)
{
    // Initialize viewport to standard Mandelbrot view
    m_viewport.centerX = -0.5;
    m_viewport.centerY = 0.0;
    m_viewport.scale = 3.0;

    setMinimumSize(400, 300);

    connect(&m_renderWatcher, &QFutureWatcher<RenderLine>::finished, this, [this]() {
        qint64 elapsed = m_renderTimer.elapsed();
        qDebug() << "Rendering took:" << elapsed << "ms";
        emit renderingTimeChanged(elapsed);

        auto results = m_renderFuture.results();
        for (const RenderLine &line : results) {
            if (line.lineData && line.y >= 0 && line.y < m_image.height()) {
                memcpy(m_image.scanLine(line.y), line.lineData, m_image.width() * sizeof(QRgb));
                delete[] line.lineData;
            }
        }
        update();
    });
}

ParallelMandelbrotWidget::~ParallelMandelbrotWidget() = default;

void ParallelMandelbrotWidget::setMaxIterations(int iterations)
{
    m_maxIterations = iterations;
    startRender();
}

void ParallelMandelbrotWidget::resetView()
{
    m_viewport.centerX = -0.5;
    m_viewport.centerY = 0.0;
    m_viewport.scale = 3.0;
    startRender();
}

void ParallelMandelbrotWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.drawImage(0, 0, m_image);
}

void ParallelMandelbrotWidget::resizeEvent(QResizeEvent *event)
{
    m_image = QImage(event->size(), QImage::Format_RGB32);
    m_image.fill(Qt::black);
    startRender();
}

void ParallelMandelbrotWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        m_lastMousePos = event->pos();
    }
}

void ParallelMandelbrotWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging) {
        QPoint delta = event->pos() - m_lastMousePos;

        double aspectRatio = static_cast<double>(width()) / height();
        double pixelSize = m_viewport.scale / height();

        m_viewport.centerX -= delta.x() * pixelSize * aspectRatio;
        m_viewport.centerY -= delta.y() * pixelSize;

        m_lastMousePos = event->pos();
        startRender();
    }
}

void ParallelMandelbrotWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
    }
}

void ParallelMandelbrotWidget::wheelEvent(QWheelEvent *event)
{
    double zoomFactor = event->angleDelta().y() > 0 ? 0.8 : 1.25;

    // Get mouse position in complex plane before zoom
    double mouseReal;
    double mouseImag;
    screenToComplex(floor(event->position().x()), floor(event->position().y()), mouseReal, mouseImag);

    // Apply zoom
    m_viewport.scale *= zoomFactor;

    // Get mouse position in complex plane after zoom
    double newMouseReal;
    double newMouseImag;
    screenToComplex(floor(event->position().x()), floor(event->position().y()), newMouseReal, newMouseImag);

    // Adjust center to keep mouse position fixed
    m_viewport.centerX += mouseReal - newMouseReal;
    m_viewport.centerY += mouseImag - newMouseImag;

    startRender();
}

void ParallelMandelbrotWidget::startRender()
{
    if (m_image.isNull()) {
        return;
    }

    // Cancel previous render if still running
    if (m_renderWatcher.isRunning()) {
        m_renderFuture.cancel();
        m_renderWatcher.waitForFinished();
    }

    // Start timing
    m_renderTimer.start();

    // render parallel
    struct RenderFunctor {
        int width;
        int height;
        ViewPort viewport;
        int maxIterations;

        typedef RenderLine result_type;

        RenderLine operator()(int y) const { return renderLine(y, width, height, viewport, maxIterations); }
    };

    QVector<int> lines;
    for (int y = 0; y < m_image.height(); ++y) {
        lines.append(y);
    }

    // set thread count based on available cores
    auto threadCount = QThread::idealThreadCount();
    // threadCount = 4;
    QThreadPool::globalInstance()->setMaxThreadCount(threadCount);
    qDebug() << "Using" << threadCount << "threads for rendering.";

    RenderFunctor functor{m_image.width(), m_image.height(), m_viewport, m_maxIterations};
    m_renderFuture = QtConcurrent::mapped(lines, functor);
    m_renderWatcher.setFuture(m_renderFuture);
}

QRgb ParallelMandelbrotWidget::calculatePixel(double x0, double y0, int maxIterations)
{
    double x = 0.0;
    double y = 0.0;
    int iteration = 0;

    while ((x * x) + (y * y) <= 4.0 && iteration < maxIterations) {
        double xtemp = (x * x) - (y * y) + x0;
        y = (2.0 * x * y) + y0;
        x = xtemp;
        iteration++;
    }

    if (iteration == maxIterations) {
        return qRgb(0, 0, 0);
    }

    // Smooth coloring
    double log_zn = std::log((x * x) + (y * y)) / 2.0;
    double nu = std::log(log_zn / std::numbers::ln2) / std::numbers::ln2;
    double smoothIter = iteration + 1 - nu;

    // Color mapping
    double t = smoothIter / maxIterations;
    int r = static_cast<int>(9 * (1 - t) * t * t * t * 255);
    int g = static_cast<int>(15 * (1 - t) * (1 - t) * t * t * 255);
    int b = static_cast<int>(8.5 * (1 - t) * (1 - t) * (1 - t) * t * 255);

    return qRgb(r, g, b);
}

ParallelMandelbrotWidget::RenderLine
ParallelMandelbrotWidget::renderLine(int y, int width, int height, const ViewPort &viewport, int maxIterations)
{
    RenderLine result;
    result.y = y;
    result.lineData = new QRgb[width];

    double aspectRatio = static_cast<double>(width) / static_cast<double>(height);

    for (int x = 0; x < width; ++x) {
        double real = viewport.centerX + (x - width / 2.0) * viewport.scale / height * aspectRatio;
        double imag = viewport.centerY + (y - height / 2.0) * viewport.scale / height;

        result.lineData[x] = calculatePixel(real, imag, maxIterations);
    }

    return result;
}

void ParallelMandelbrotWidget::screenToComplex(int x, int y, double &real, double &imag) const
{
    double aspectRatio = static_cast<double>(width()) / height();
    real = m_viewport.centerX + (x - width() / 2.0) * m_viewport.scale / height() * aspectRatio;
    imag = m_viewport.centerY + (y - height() / 2.0) * m_viewport.scale / height();
}
