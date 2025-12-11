#ifndef MAPWIDGET_H
#define MAPWIDGET_H

#include <QWidget>
#include <QPixmap>
#include <QMap>
#include <QPoint>
#include <QString>
#include <QStringList>

class MapWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MapWidget(QWidget *parent = nullptr);

    // Ajouter cette fonction manquante
    void addAdresses(const QStringList &adresses);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPixmap mapImage;
    QMap<QString, QPoint> adressePoints;
    QStringList adressesAAfficher;

    void initAdresses();
};

#endif // MAPWIDGET_H
