#include "MapLocalisationDialog.h"
#include <QPainter>
#include <QMessageBox>
#include <QDebug>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QGesture>
#include <QPinchGesture>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScreen>
#include <QApplication>

MapLocalisationDialog::MapLocalisationDialog(const QList<LocalInfo> &locaux, QWidget *parent)
    : QDialog(parent), locauxList(locaux), scaleFactor(1.0), isDragging(false)
{
    setWindowTitle("Carte des Locaux - Zoom: Molette | Déplacement: Clic-glisser");

    // Charger l'image originale de la carte
    originalMapImage.load(":/icons/map.png");

    if (originalMapImage.isNull()) {
        QMessageBox::critical(this, "Erreur", "Impossible de charger l'image map.png !");
        resize(800, 600);
    } else {
        // ⭐ TAILLE À 70% DE L'ÉCRAN + CENTRAGE AUTOMATIQUE
        QScreen *screen = QApplication::primaryScreen();
        QRect screenGeometry = screen->availableGeometry();

        // Calculer 70% de la taille de l'écran
        int windowWidth = screenGeometry.width() * 0.7;
        int windowHeight = screenGeometry.height() * 0.7;

        // Resize avec la taille calculée
        resize(windowWidth, windowHeight);

        // ⭐ CENTRER LA FENÊTRE SUR L'ÉCRAN
        int x = (screenGeometry.width() - windowWidth) / 2;
        int y = (screenGeometry.height() - windowHeight) / 2;
        move(x, y);

        qDebug() << "🖥️ Écran:" << screenGeometry.width() << "x" << screenGeometry.height();
        qDebug() << "🪟 Fenêtre 70%:" << windowWidth << "x" << windowHeight;
        qDebug() << "🎯 Position:" << x << "," << y;
    }

    // Centrer la carte dans la fenêtre
    mapOffset = QPointF(
        (width() - originalMapImage.width() * scaleFactor) / 2,
        (height() - originalMapImage.height() * scaleFactor) / 2
        );

    // Activer les gestes pour le pinch-to-zoom (touchpad)
    grabGesture(Qt::PinchGesture);

    // Activer le focus pour les touches clavier
    setFocusPolicy(Qt::StrongFocus);

    initAddressPoints();

    qDebug() << "📍 Locaux à afficher:" << locauxList.size();
}

void MapLocalisationDialog::initAddressPoints()
{
    // ==================================================
    // COORDONNÉES EXACTES POUR IMAGE 1809×816 PIXELS
    // ==================================================

    // Tunis Centre
    addressPoints["tunis"] = QPoint(1037, 297);

    // Banlieues Nord
    addressPoints["ariana"] = QPoint(1024, 39);
    addressPoints["el aouina"] = QPoint(1327, 71);
    addressPoints["la goulette"] = QPoint(1470, 585);
    addressPoints["lac"] = QPoint(1383, 118);
    addressPoints["el menzah"] = QPoint(1026, 112);

    // Banlieues Ouest
    addressPoints["manouba"] = QPoint(763, 285);
    addressPoints["den den"] = QPoint(854, 280);
    addressPoints["jdaida"] = QPoint(265, 110);
    addressPoints["oued el lil"] = QPoint(602, 122);
    addressPoints["borj el amri"] = QPoint(84, 665);
    addressPoints["el habibia"] = QPoint(288, 236);
    addressPoints["mornaguia"] = QPoint(503, 493);
    addressPoints["cite radio"] = QPoint(234, 120);
    addressPoints["borj el hafsia"] = QPoint(194, 571);

    // Banlieues Sud
    addressPoints["el mourouj"] = QPoint(1180, 612);
    addressPoints["ez zahra"] = QPoint(1506, 531);
    addressPoints["megrine"] = QPoint(1247, 406);
    addressPoints["rades"] = QPoint(1398, 422);
    addressPoints["ben arous"] = QPoint(1244, 535);
    addressPoints["fouchana"] = QPoint(1022, 726);
    addressPoints["sidi hssin"] = QPoint(849, 478);
    addressPoints["bou mhel"] = QPoint(1474, 614);

    // Cite
    addressPoints["cite el tadhamen"] = QPoint(813, 160);
}

QPointF MapLocalisationDialog::toMapCoordinates(const QPointF &widgetPos) const
{
    return QPointF(
        (widgetPos.x() - mapOffset.x()) / scaleFactor,
        (widgetPos.y() - mapOffset.y()) / scaleFactor
        );
}

QPointF MapLocalisationDialog::toWidgetCoordinates(const QPointF &mapPos) const
{
    return QPointF(
        mapPos.x() * scaleFactor + mapOffset.x(),
        mapPos.y() * scaleFactor + mapOffset.y()
        );
}

QRectF MapLocalisationDialog::getVisibleMapRect() const
{
    QPointF topLeft = toMapCoordinates(QPointF(0, 0));
    QPointF bottomRight = toMapCoordinates(QPointF(width(), height()));
    return QRectF(topLeft, bottomRight);
}

void MapLocalisationDialog::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);

    // Fond gris pour les zones hors carte
    painter.fillRect(rect(), QColor(240, 240, 240));

    if (!originalMapImage.isNull()) {
        // Calculer le rectangle de destination pour la carte
        QRectF targetRect(
            mapOffset.x(),
            mapOffset.y(),
            originalMapImage.width() * scaleFactor,
            originalMapImage.height() * scaleFactor
            );

        // Dessiner la carte avec le zoom et décalage
        painter.drawPixmap(targetRect, originalMapImage, originalMapImage.rect());

        // Dessiner les pins
        drawPins(painter);

        // Légende et contrôles
        drawLegend(painter);
        drawZoomControls(painter);

    } else {
        painter.fillRect(rect(), Qt::white);
        painter.setPen(Qt::red);
        painter.setFont(QFont("Arial", 12, QFont::Bold));
        painter.drawText(rect(), Qt::AlignCenter, "ERREUR : Image map.png non trouvée !");
    }
}

void MapLocalisationDialog::drawPins(QPainter &painter)
{
    for (const LocalInfo &local : locauxList) {
        QString adresseLower = local.adresse.toLower().trimmed();

        if (addressPoints.contains(adresseLower)) {
            QPointF mapPos = addressPoints[adresseLower];
            QPointF widgetPos = toWidgetCoordinates(mapPos);
            QColor pinColor = getPinColorForState(local.etat);
            QString displayText = local.nom;

            // Ne dessiner le pin que s'il est dans la zone visible
            QRectF visibleRect = getVisibleMapRect();
            if (visibleRect.contains(mapPos)) {
                drawBeautifulPin(painter, widgetPos.toPoint(), pinColor, displayText);
            }
        }
    }
}

QColor MapLocalisationDialog::getPinColorForState(const QString &etat)
{
    QString etatLower = etat.toLower().trimmed();

    if (etatLower == "ouvert" || etatLower == "open" || etatLower == "actif") {
        return QColor(34, 139, 34); // VERT
    }
    else if (etatLower == "disponible" || etatLower == "available" || etatLower == "libre") {
        return QColor(255, 140, 0); // ORANGE
    }
    else if (etatLower == "fermé" || etatLower == "closed" || etatLower == "inactif") {
        return QColor(220, 20, 60); // ROUGE
    }
    else {
        return QColor(128, 0, 128); // VIOLET
    }
}

void MapLocalisationDialog::drawBeautifulPin(QPainter &painter, const QPoint &pos, const QColor &color, const QString &text)
{
    // Ajuster la taille du pin selon le zoom
    int baseSize = 15;
    int pinSize = qMax(baseSize, int(baseSize * scaleFactor));
    pinSize = qMin(pinSize, 30); // Taille maximale

    // Ombre portée
    painter.setBrush(QColor(0, 0, 0, 60));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(pos.x() + 1, pos.y() + 1, pinSize, pinSize);

    // Cercle principal avec dégradé
    QRadialGradient gradient(pos.x() + pinSize/2, pos.y() + pinSize/2, pinSize/2);
    gradient.setColorAt(0, color.lighter(150));
    gradient.setColorAt(0.7, color);
    gradient.setColorAt(1, color.darker(150));

    painter.setBrush(gradient);
    painter.setPen(QPen(color.darker(200), 2));
    painter.drawEllipse(pos.x(), pos.y(), pinSize, pinSize);

    // Point central blanc
    painter.setBrush(Qt::white);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(pos.x() + pinSize/2 - 2, pos.y() + pinSize/2 - 2, 4, 4);

    // Texte seulement si zoom suffisant
    if (scaleFactor > 0.3) {
        painter.setPen(Qt::black);
        painter.setFont(QFont("Arial", 8, QFont::Bold));

        QFontMetrics metrics(painter.font());
        int textWidth = metrics.horizontalAdvance(text) + 8;

        // Fond du texte
        painter.setBrush(QColor(255, 255, 255, 220));
        painter.setPen(QPen(Qt::gray, 1));
        painter.drawRoundedRect(pos.x() + pinSize + 2, pos.y() - 8, textWidth, 16, 5, 5);

        // Texte
        painter.setPen(Qt::black);
        painter.drawText(pos.x() + pinSize + 6, pos.y() + 4, text);
    }
}

void MapLocalisationDialog::drawLegend(QPainter &painter)
{
    QRect legendRect(20, 20, 180, 120);

    // Fond de la légende
    painter.setBrush(QColor(255, 255, 255, 230));
    painter.setPen(QPen(Qt::gray, 1));
    painter.drawRoundedRect(legendRect, 10, 10);

    // Titre
    painter.setPen(Qt::black);
    painter.setFont(QFont("Arial", 10, QFont::Bold));
    painter.drawText(legendRect.x() + 10, legendRect.y() + 20, "LÉGENDE DES ÉTATS");

    // Éléments de légende
    QStringList etats = {"Ouvert", "Disponible", "Fermé"};
    QList<QColor> colors = {
        QColor(34, 139, 34),   // Vert
        QColor(255, 140, 0),   // Orange
        QColor(220, 20, 60)    // Rouge
    };

    for (int i = 0; i < etats.size(); ++i) {
        int y = legendRect.y() + 40 + i * 25;

        // Cercle de couleur
        painter.setBrush(colors[i]);
        painter.setPen(QPen(colors[i].darker(150), 1));
        painter.drawEllipse(legendRect.x() + 15, y - 6, 12, 12);

        // Texte
        painter.setPen(Qt::black);
        painter.setFont(QFont("Arial", 9));
        painter.drawText(legendRect.x() + 35, y + 4, etats[i]);
    }
}

void MapLocalisationDialog::drawZoomControls(QPainter &painter)
{
    // Contrôles de zoom en bas à droite
    QRect zoomRect(width() - 80, height() - 120, 60, 100);

    // Fond des contrôles
    painter.setBrush(QColor(255, 255, 255, 230));
    painter.setPen(QPen(Qt::gray, 1));
    painter.drawRoundedRect(zoomRect, 8, 8);

    // Bouton Zoom +
    QRect plusBtn(zoomRect.x() + 10, zoomRect.y() + 15, 40, 30);
    painter.setBrush(QColor(240, 240, 240));
    painter.drawRect(plusBtn);
    painter.setPen(Qt::black);
    painter.setFont(QFont("Arial", 14, QFont::Bold));
    painter.drawText(plusBtn, Qt::AlignCenter, "+");

    // Affichage du zoom
    painter.setFont(QFont("Arial", 9, QFont::Bold));
    painter.drawText(zoomRect.x() + 5, zoomRect.y() + 55,
                     QString("Zoom: %1%").arg(int(scaleFactor * 100)));

    // Bouton Zoom -
    QRect minusBtn(zoomRect.x() + 10, zoomRect.y() + 65, 40, 30);
    painter.setBrush(QColor(240, 240, 240));
    painter.drawRect(minusBtn);
    painter.setPen(Qt::black);
    painter.setFont(QFont("Arial", 14, QFont::Bold));
    painter.drawText(minusBtn, Qt::AlignCenter, "-");

    // Indicateur de navigation
    painter.setPen(Qt::darkGray);
    painter.setFont(QFont("Arial", 8));
    painter.drawText(20, height() - 10,
                     "🖱️ Molette: Zoom | Clic-glisser: Déplacer | R: Réinitialiser");
}

// ==================== GESTION DES ÉVÉNEMENTS ====================

void MapLocalisationDialog::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        // Vérifier si on clique sur un bouton de zoom
        QRect plusBtn(width() - 70, height() - 105, 40, 30);
        QRect minusBtn(width() - 70, height() - 55, 40, 30);

        if (plusBtn.contains(event->pos())) {
            zoomIn();
            return;
        } else if (minusBtn.contains(event->pos())) {
            zoomOut();
            return;
        }

        // Sinon, commencer le déplacement
        isDragging = true;
        lastMousePos = event->pos();
        setCursor(Qt::ClosedHandCursor);
    }

    QDialog::mousePressEvent(event);
}

void MapLocalisationDialog::mouseMoveEvent(QMouseEvent *event)
{
    if (isDragging) {
        QPoint delta = event->pos() - lastMousePos;
        mapOffset += delta;
        lastMousePos = event->pos();
        update();
    } else {
        // Curseur main ouverte quand on peut déplacer
        setCursor(Qt::OpenHandCursor);
    }

    QDialog::mousePressEvent(event);
}

void MapLocalisationDialog::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && isDragging) {
        isDragging = false;
        setCursor(Qt::OpenHandCursor);
    }

    QDialog::mouseReleaseEvent(event);
}

void MapLocalisationDialog::wheelEvent(QWheelEvent *event)
{
    double zoomFactor = 1.15;
    QPointF mousePos = event->position();
    QPointF mapPosBeforeZoom = toMapCoordinates(mousePos);

    if (event->angleDelta().y() > 0) {
        // Zoom in
        scaleFactor *= zoomFactor;
        if (scaleFactor > 3.0) scaleFactor = 3.0; // Zoom max 300%
    } else {
        // Zoom out
        scaleFactor /= zoomFactor;
        if (scaleFactor < 0.1) scaleFactor = 0.1; // Zoom min 10%
    }

    // Recentrer sur la position de la souris
    QPointF mapPosAfterZoom = toMapCoordinates(mousePos);
    mapOffset += (mapPosAfterZoom - mapPosBeforeZoom) * scaleFactor;

    update();
    event->accept();
}

void MapLocalisationDialog::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Plus:
    case Qt::Key_Equal:
        zoomIn();
        break;
    case Qt::Key_Minus:
        zoomOut();
        break;
    case Qt::Key_R:
        resetZoom();
        break;
    case Qt::Key_Escape:
        close();
        break;
    default:
        QDialog::keyPressEvent(event);
    }
}

bool MapLocalisationDialog::event(QEvent *event)
{
    if (event->type() == QEvent::Gesture) {
        return gestureEvent(static_cast<QGestureEvent*>(event));
    }
    return QDialog::event(event);
}

bool MapLocalisationDialog::gestureEvent(QGestureEvent *event)
{
    if (QGesture *pinch = event->gesture(Qt::PinchGesture)) {
        return pinchTriggered(static_cast<QPinchGesture*>(pinch));
    }
    return false;
}

bool MapLocalisationDialog::pinchTriggered(QPinchGesture *gesture)
{
    QPinchGesture::ChangeFlags changeFlags = gesture->changeFlags();

    if (changeFlags & QPinchGesture::ScaleFactorChanged) {
        double newScale = gesture->totalScaleFactor();

        // Limites de zoom
        if (scaleFactor * newScale > 0.1 && scaleFactor * newScale < 3.0) {
            scaleFactor *= newScale;
        }
    }

    if (changeFlags & QPinchGesture::CenterPointChanged) {
        QPointF center = gesture->centerPoint();
        // Ajuster le décalage selon le centre du pinch
    }

    update();
    return true;
}

// ==================== FONCTIONS DE ZOOM ====================

void MapLocalisationDialog::zoomIn()
{
    scaleFactor *= 1.2;
    if (scaleFactor > 3.0) scaleFactor = 3.0;
    update();
}

void MapLocalisationDialog::zoomOut()
{
    scaleFactor /= 1.2;
    if (scaleFactor < 0.1) scaleFactor = 0.1;
    update();
}

void MapLocalisationDialog::resetZoom()
{
    scaleFactor = 1.0;
    // Recentrer la carte dans la fenêtre
    mapOffset = QPointF(
        (width() - originalMapImage.width() * scaleFactor) / 2,
        (height() - originalMapImage.height() * scaleFactor) / 2
        );
    update();
}
