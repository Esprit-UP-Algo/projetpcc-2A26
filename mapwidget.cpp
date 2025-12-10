#include "MapWidget.h"
#include <QPainter>
#include <QMessageBox>
#include <QDebug>

MapWidget::MapWidget(QWidget *parent) : QWidget(parent)
{
    // Charger l'image
    mapImage.load(":/icons/map.png");
    if (mapImage.isNull()) {
        QMessageBox::critical(this, "Erreur", "Impossible de charger map.png !");
        return;
    }

    setMinimumSize(mapImage.size());
    initAdresses();
}

void MapWidget::initAdresses()
{
    // Coordonnées approximatives sur map.png
    adressePoints["Manouba"] = QPoint(200, 150);
    adressePoints["Den Den"] = QPoint(300, 220);
    adressePoints["Megrine"] = QPoint(400, 300);
    adressePoints["El Mourouj"] = QPoint(500, 350);
    adressePoints["La Goulette"] = QPoint(600, 120);
    adressePoints["Rades"] = QPoint(700, 250);
    adressePoints["Cite El Tadhamen"] = QPoint(800, 180);
    adressePoints["El Aouina"] = QPoint(900, 200);
}

// AJOUTEZ CETTE FONCTION MANQUANTE
void MapWidget::addAdresses(const QStringList &adresses)
{
    for(const QString &adresse : adresses) {
        if(!adressesAAfficher.contains(adresse) && adressePoints.contains(adresse)) {
            adressesAAfficher.append(adresse);
        }
    }
    update();
}

void MapWidget::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);

    if(mapImage.isNull()) return;

    // Dessiner la map
    painter.drawPixmap(0, 0, mapImage);

    // Dessiner les pins pour chaque adresse
    painter.setBrush(Qt::red);
    painter.setPen(Qt::black);

    for(const QString &adresse : adressesAAfficher) {
        if(adressePoints.contains(adresse)) {
            QPoint pos = adressePoints[adresse];
            painter.drawEllipse(pos, 10, 10);
        }
    }
}
