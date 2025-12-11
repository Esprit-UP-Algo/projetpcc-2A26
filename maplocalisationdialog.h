#ifndef MAPLOCALISATIONDIALOG_H
#define MAPLOCALISATIONDIALOG_H

#include <QDialog>
#include <QPixmap>
#include <QMap>
#include <QPoint>
#include <QStringList>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QGestureEvent>
#include <QPinchGesture>
#include <QScrollArea>
#include <QLabel>
#include <QHBoxLayout>

struct LocalInfo {
    QString adresse;
    QString etat;
    QString nom;

    LocalInfo() = default;
    LocalInfo(const QString &adr, const QString &et, const QString &nm)
        : adresse(adr), etat(et), nom(nm) {}
};

class MapLocalisationDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MapLocalisationDialog(const QList<LocalInfo> &locaux, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool event(QEvent *event) override;

private:
    QPixmap originalMapImage;
    QPixmap pinIcon;
    QList<LocalInfo> locauxList;
    QMap<QString, QPoint> addressPoints;

    // Variables pour le zoom et déplacement
    double scaleFactor;
    QPointF mapOffset;
    bool isDragging;
    QPoint lastMousePos;
    QPointF lastPinchCenter;
    double lastPinchScale;

    void initAddressPoints();
    void drawPins(QPainter &painter);
    QColor getPinColorForState(const QString &etat);
    void drawBeautifulPin(QPainter &painter, const QPoint &pos, const QColor &color, const QString &text);
    void drawLegend(QPainter &painter);
    void drawZoomControls(QPainter &painter);

    // Fonctions de transformation de coordonnées
    QPointF toMapCoordinates(const QPointF &widgetPos) const;
    QPointF toWidgetCoordinates(const QPointF &mapPos) const;
    QRectF getVisibleMapRect() const;

    // Gestes pour touchpad
    bool gestureEvent(QGestureEvent *event);
    bool pinchTriggered(QPinchGesture *gesture);

private slots:
    void zoomIn();
    void zoomOut();
    void resetZoom();
};

#endif // MAPLOCALISATIONDIALOG_H
