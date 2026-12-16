#pragma once

#include <QImage>
#include <QWidget>

// Shows an image scaled to fit the widget. In crop mode a crop rectangle with
// draggable handles at the corners and at the middle of the sides is shown;
// dragging inside the rectangle moves it.
class ImageCropWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ImageCropWidget(QWidget *parent = nullptr);

    void setImage(const QImage &image);
    QImage image() const { return m_image; }

    bool cropMode() const { return m_cropMode; }
    void setCropMode(bool enabled);

    // crop rectangle in image pixels
    QRect cropRect() const;
    QImage croppedImage() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    enum Handle {
        NoHandle,
        TopLeft,
        Top,
        TopRight,
        Right,
        BottomRight,
        Bottom,
        BottomLeft,
        Left,
        Move
    };

    QRectF imageRect() const;              // where the image is drawn, widget coordinates
    qreal scale() const;                   // widget pixels per image pixel
    QPointF toWidget(const QPointF &imagePoint) const;
    QPointF toImage(const QPointF &widgetPoint) const;
    QRectF cropRectInWidget() const;
    QList<QPair<Handle, QPointF>> handlePositions() const;
    Handle handleAt(const QPointF &widgetPos) const;
    void updateCursor(Handle handle);

    QImage m_image;
    bool m_cropMode = false;
    QRectF m_cropRect;                     // image coordinates
    Handle m_dragHandle = NoHandle;
    QPointF m_dragStartImagePos;
    QRectF m_dragStartRect;
};
