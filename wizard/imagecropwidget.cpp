#include "imagecropwidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

namespace {
constexpr qreal HANDLE_SIZE = 10.0;      // drawn handle size, widget pixels
constexpr qreal HANDLE_HIT_RADIUS = 9.0; // grab distance, widget pixels
constexpr qreal MIN_CROP_WIDGET = 12.0;  // minimum crop size, widget pixels
constexpr qreal MARGIN = HANDLE_SIZE / 2.0 + 1.0; // keeps the edge handles fully visible
}

ImageCropWidget::ImageCropWidget(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void ImageCropWidget::setImage(const QImage &image)
{
    m_image = image;
    m_cropRect = QRectF(QPointF(0, 0), QSizeF(m_image.size()));
    m_dragHandle = NoHandle;
    if (m_image.isNull())
        m_cropMode = false;
    updateCursor(NoHandle);
    updateGeometry();
    update();
}

void ImageCropWidget::setCropMode(bool enabled)
{
    if (m_image.isNull())
        enabled = false;
    m_cropMode = enabled;
    // start from the whole image
    m_cropRect = QRectF(QPointF(0, 0), QSizeF(m_image.size()));
    m_dragHandle = NoHandle;
    updateCursor(NoHandle);
    update();
}

QRect ImageCropWidget::cropRect() const
{
    return m_cropRect.toAlignedRect().intersected(m_image.rect());
}

QImage ImageCropWidget::croppedImage() const
{
    if (m_image.isNull())
        return m_image;
    return m_image.copy(cropRect());
}

QSize ImageCropWidget::sizeHint() const
{
    if (m_image.isNull())
        return QSize(200, 200);
    return m_image.size().boundedTo(QSize(320, 320)).expandedTo(QSize(160, 160));
}

QSize ImageCropWidget::minimumSizeHint() const
{
    return QSize(120, 120);
}

qreal ImageCropWidget::scale() const
{
    if (m_image.isNull())
        return 1.0;
    const qreal sx = qMax(1.0, width() - 2 * MARGIN) / qreal(m_image.width());
    const qreal sy = qMax(1.0, height() - 2 * MARGIN) / qreal(m_image.height());
    return qMin(sx, sy);
}

QRectF ImageCropWidget::imageRect() const
{
    if (m_image.isNull())
        return QRectF();
    const QSizeF size = QSizeF(m_image.size()) * scale();
    return QRectF(QPointF((width() - size.width()) / 2.0, (height() - size.height()) / 2.0), size);
}

QPointF ImageCropWidget::toWidget(const QPointF &imagePoint) const
{
    return imageRect().topLeft() + imagePoint * scale();
}

QPointF ImageCropWidget::toImage(const QPointF &widgetPoint) const
{
    return (widgetPoint - imageRect().topLeft()) / scale();
}

QRectF ImageCropWidget::cropRectInWidget() const
{
    return QRectF(toWidget(m_cropRect.topLeft()), toWidget(m_cropRect.bottomRight()));
}

QList<QPair<ImageCropWidget::Handle, QPointF>> ImageCropWidget::handlePositions() const
{
    const QRectF r = cropRectInWidget();
    const qreal cx = r.center().x();
    const qreal cy = r.center().y();
    return {
        {TopLeft, r.topLeft()},
        {Top, QPointF(cx, r.top())},
        {TopRight, r.topRight()},
        {Right, QPointF(r.right(), cy)},
        {BottomRight, r.bottomRight()},
        {Bottom, QPointF(cx, r.bottom())},
        {BottomLeft, r.bottomLeft()},
        {Left, QPointF(r.left(), cy)},
    };
}

ImageCropWidget::Handle ImageCropWidget::handleAt(const QPointF &widgetPos) const
{
    if (!m_cropMode)
        return NoHandle;

    Handle best = NoHandle;
    qreal bestDistance = HANDLE_HIT_RADIUS;
    for (const auto &handle : handlePositions()) {
        const QPointF d = handle.second - widgetPos;
        const qreal distance = qMax(qAbs(d.x()), qAbs(d.y()));
        if (distance <= bestDistance) {
            bestDistance = distance;
            best = handle.first;
        }
    }
    if (best != NoHandle)
        return best;

    if (cropRectInWidget().contains(widgetPos))
        return Move;
    return NoHandle;
}

void ImageCropWidget::updateCursor(Handle handle)
{
    switch (handle) {
    case TopLeft:
    case BottomRight:
        setCursor(Qt::SizeFDiagCursor);
        break;
    case TopRight:
    case BottomLeft:
        setCursor(Qt::SizeBDiagCursor);
        break;
    case Top:
    case Bottom:
        setCursor(Qt::SizeVerCursor);
        break;
    case Left:
    case Right:
        setCursor(Qt::SizeHorCursor);
        break;
    case Move:
        setCursor(m_dragHandle == Move ? Qt::ClosedHandCursor : Qt::OpenHandCursor);
        break;
    case NoHandle:
        unsetCursor();
        break;
    }
}

void ImageCropWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    if (m_image.isNull()) {
        painter.setPen(palette().color(QPalette::PlaceholderText));
        painter.drawText(rect(), Qt::AlignCenter, tr("No image"));
        return;
    }

    painter.drawImage(imageRect(), m_image);

    if (!m_cropMode)
        return;

    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF crop = cropRectInWidget();

    // dim the part that will be cut off
    QPainterPath outside;
    outside.addRect(imageRect());
    QPainterPath inside;
    inside.addRect(crop);
    painter.fillPath(outside.subtracted(inside), QColor(0, 0, 0, 120));

    // crop frame: dark + light dashed line, visible on any background
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(0, 0, 0, 180), 1.0));
    painter.drawRect(crop);
    QPen dashed(Qt::white, 1.0, Qt::DashLine);
    painter.setPen(dashed);
    painter.drawRect(crop);

    // handles
    painter.setPen(QPen(QColor(40, 40, 40), 1.0));
    painter.setBrush(Qt::white);
    for (const auto &handle : handlePositions()) {
        QRectF handleRect(0, 0, HANDLE_SIZE, HANDLE_SIZE);
        handleRect.moveCenter(handle.second);
        painter.drawRect(handleRect);
    }
}

void ImageCropWidget::mousePressEvent(QMouseEvent *event)
{
    if (!m_cropMode || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    m_dragHandle = handleAt(event->position());
    m_dragStartImagePos = toImage(event->position());
    m_dragStartRect = m_cropRect;
    updateCursor(m_dragHandle);
}

void ImageCropWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_cropMode) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    if (m_dragHandle == NoHandle) {
        updateCursor(handleAt(event->position()));
        return;
    }

    const QRectF bounds(QPointF(0, 0), QSizeF(m_image.size()));
    const qreal minSize = qMin(MIN_CROP_WIDGET / scale(), qMin(bounds.width(), bounds.height()));
    const QPointF pos = toImage(event->position());
    const QPointF delta = pos - m_dragStartImagePos;
    QRectF r = m_dragStartRect;

    if (m_dragHandle == Move) {
        r.translate(delta);
        // keep the rectangle inside the image without resizing it
        if (r.left() < bounds.left())
            r.moveLeft(bounds.left());
        if (r.top() < bounds.top())
            r.moveTop(bounds.top());
        if (r.right() > bounds.right())
            r.moveRight(bounds.right());
        if (r.bottom() > bounds.bottom())
            r.moveBottom(bounds.bottom());
    } else {
        const qreal x = qBound(bounds.left(), pos.x(), bounds.right());
        const qreal y = qBound(bounds.top(), pos.y(), bounds.bottom());

        if (m_dragHandle == TopLeft || m_dragHandle == Left || m_dragHandle == BottomLeft)
            r.setLeft(qMin(x, r.right() - minSize));
        if (m_dragHandle == TopRight || m_dragHandle == Right || m_dragHandle == BottomRight)
            r.setRight(qMax(x, r.left() + minSize));
        if (m_dragHandle == TopLeft || m_dragHandle == Top || m_dragHandle == TopRight)
            r.setTop(qMin(y, r.bottom() - minSize));
        if (m_dragHandle == BottomLeft || m_dragHandle == Bottom || m_dragHandle == BottomRight)
            r.setBottom(qMax(y, r.top() + minSize));
    }

    m_cropRect = r;
    update();
}

void ImageCropWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_cropMode || event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    m_dragHandle = NoHandle;
    updateCursor(handleAt(event->position()));
}
