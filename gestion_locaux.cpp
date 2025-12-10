#include "gestion_locaux.h"
#include "connection.h"
#include <QDebug>
#include <QMessageBox>
#include <QPrinter>
#include <QPageSize>
#include <QPageLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QBrush>
#include <QColor>
#include <QFont>
#include <QTextDocument>
#include <QTextCursor>
#include <QTextTable>
#include <QTextTableFormat>
#include <QTextCharFormat>
#include <QTextLength>
#include <QSqlQuery>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>
#include <QFileDialog>
#include <QDir>

// Vérifiez d'abord si vous avez QtCharts dans votre projet
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts>

// Constructeurs
Gestion_Locaux::Gestion_Locaux()
{
    m_id = 0;
    m_nom = "";
    m_telephone = 0;
    m_adresse = "";
    m_superficie = "";
    m_chiffreAffaires = "";
    m_etat = "Disponible";
}

Gestion_Locaux::Gestion_Locaux(int id, const QString &nom, int telephone,
                               const QString &adresse, const QString &superficie,
                               const QString &chiffreAffaires, const QString &etat)
{
    setId(id);
    setNom(nom);
    setTelephone(telephone);
    setAdresse(adresse);
    setSuperficie(superficie);
    setChiffreAffaires(chiffreAffaires);
    setEtat(etat);
}

// Getters
int Gestion_Locaux::getId() const { return m_id; }
QString Gestion_Locaux::getNom() const { return m_nom; }
int Gestion_Locaux::getTelephone() const { return m_telephone; }
QString Gestion_Locaux::getAdresse() const { return m_adresse; }
QString Gestion_Locaux::getSuperficie() const { return m_superficie; }
QString Gestion_Locaux::getChiffreAffaires() const { return m_chiffreAffaires; }
QString Gestion_Locaux::getEtat() const { return m_etat; }

// Setters
bool Gestion_Locaux::setId(int id) {
    if (!isValidId(id)) return false;
    m_id = id;
    return true;
}

bool Gestion_Locaux::setNom(const QString &nom) {
    if (!isValidNom(nom)) return false;
    m_nom = nom.trimmed();
    return true;
}

bool Gestion_Locaux::setTelephone(int telephone) {
    if (!isValidTelephone(telephone)) return false;
    m_telephone = telephone;
    return true;
}

bool Gestion_Locaux::setAdresse(const QString &adresse) {
    m_adresse = adresse.trimmed().left(20);
    return true;
}

bool Gestion_Locaux::setSuperficie(const QString &superficie) {
    if (!isValidSuperficie(superficie)) return false;
    m_superficie = superficie.trimmed().left(20);
    return true;
}

bool Gestion_Locaux::setChiffreAffaires(const QString &chiffreAffaires) {
    if (!isValidChiffreAffaires(chiffreAffaires)) return false;
    m_chiffreAffaires = chiffreAffaires.trimmed().left(20);
    return true;
}

bool Gestion_Locaux::setEtat(const QString &etat) {
    if (!isValidEtat(etat)) return false;
    m_etat = etat;
    return true;
}

// ============================================
// CRUD Operations - MODIFIÉES POUR ÊTRE NON-STATIQUES
// ============================================

// CRUD Operations
bool Gestion_Locaux::ajouterLocal(int id, const QString &nom, int telephone,
                                  const QString &adresse, const QString &superficie,
                                  const QString &chiffreAffaires, const QString &etat,
                                  QString &erreurMessage)
{
    // Validation
    if (!isValidId(id)) { erreurMessage = "ID invalide !"; return false; }
    if (!isValidNom(nom)) { erreurMessage = "Nom invalide !"; return false; }
    if (!isValidTelephone(telephone)) { erreurMessage = "Téléphone invalide !"; return false; }
    if (!isValidEtat(etat)) { erreurMessage = "État invalide !"; return false; }

    // Connexion
    Connection c;
    if (!c.createconnect()) {
        erreurMessage = "Connexion échouée !";
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();

    // Vérifier ID existant
    QSqlQuery check(db);
    check.prepare("SELECT 1 FROM LOCAUX WHERE ID_LOCAL = :id");
    check.bindValue(":id", id);
    if (check.exec() && check.next()) {
        erreurMessage = "Cet ID existe déjà !";
        return false;
    }
    if (!isValidSuperficie(superficie)) {
        erreurMessage = "Superficie invalide (uniquement des chiffres) !";
        return false;
    }

    if (!isValidChiffreAffaires(chiffreAffaires)) {
        erreurMessage = "Chiffre d'affaires invalide (uniquement des chiffres) !";
        return false;
    }

    // Insertion
    QSqlQuery query(db);
    query.prepare(
        "INSERT INTO LOCAUX (ID_LOCAL, NOM, TELEPHONE, ADRESSE, SUPERFICIE, "
        "CHIFFRE_DAFFAIRE, ETAT_DE_LOCAL) "
        "VALUES (:id, :nom, :tel, :adresse, :superficie, :ca, :etat)"
        );

    query.bindValue(":id", id);
    query.bindValue(":nom", nom);
    query.bindValue(":tel", telephone);
    query.bindValue(":adresse", adresse.left(20));
    query.bindValue(":superficie", superficie.left(20));
    query.bindValue(":ca", chiffreAffaires.left(20));
    query.bindValue(":etat", etat);

    if (query.exec()) {

        erreurMessage = "Local ajouté avec succès !";
        return true;
    } else {
        erreurMessage = "Erreur Oracle : " + query.lastError().text();
        return false;
    }
}

bool Gestion_Locaux::supprimerLocal(int id, QString &erreurMessage)
{
    if (!isValidId(id)) {
        erreurMessage = "ID invalide !";
        return false;
    }

    Connection c;
    if (!c.createconnect()) {
        erreurMessage = "Connexion échouée !";
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);
    query.prepare("DELETE FROM LOCAUX WHERE ID_LOCAL = :id");
    query.bindValue(":id", id);

    if (query.exec()) {
        if (query.numRowsAffected() > 0) {
            erreurMessage = "Local supprimé avec succès !";
            return true;
        } else {
            erreurMessage = "Aucun local trouvé avec cet ID !";
            return false;
        }
    } else {
        erreurMessage = "Erreur Oracle : " + query.lastError().text();
        return false;
    }
}

QList<Gestion_Locaux> Gestion_Locaux::chargerTousLesLocaux()
{
    QList<Gestion_Locaux> locaux;
    Connection c;
    if (!c.createconnect()) return locaux;

    QSqlQuery query;
    query.prepare(
        "SELECT ID_LOCAL, NOM, TELEPHONE, ADRESSE, SUPERFICIE, "
        "CHIFFRE_DAFFAIRE, ETAT_DE_LOCAL FROM LOCAUX ORDER BY NOM"
        );

    if (query.exec()) {
        while (query.next()) {
            Gestion_Locaux local;
            local.setId(query.value(0).toInt());
            local.setNom(query.value(1).toString());
            local.setTelephone(query.value(2).toInt());
            local.setAdresse(query.value(3).toString());
            local.setSuperficie(query.value(4).toString());
            local.setChiffreAffaires(query.value(5).toString());
            local.setEtat(query.value(6).toString());
            locaux.append(local);
        }
    }
    return locaux;
}

bool Gestion_Locaux::modifierLocal(int id, const QString &nom, int telephone,
                                   const QString &adresse, const QString &superficie,
                                   const QString &chiffreAffaires, const QString &etat,
                                   QString &erreurMessage)
{
    // Validation
    if (!isValidId(id)) { erreurMessage = "ID invalide !"; return false; }
    if (!isValidNom(nom)) { erreurMessage = "Nom invalide !"; return false; }
    if (!isValidTelephone(telephone)) { erreurMessage = "Téléphone invalide !"; return false; }
    if (!isValidSuperficie(superficie)) {erreurMessage = "Superficie invalide !";return false;
    }

    if (!isValidChiffreAffaires(chiffreAffaires)) {
        erreurMessage = "Chiffre d'affaires invalide (uniquement des chiffres) !";
        return false;
    }

    if (!isValidEtat(etat)) { erreurMessage = "État invalide !"; return false; }

    Connection c;
    if (!c.createconnect()) {
        erreurMessage = "Connexion échouée !";
        return false;
    }

    QSqlDatabase db = QSqlDatabase::database();
    QSqlQuery query(db);
    query.prepare(
        "UPDATE LOCAUX SET NOM = :nom, TELEPHONE = :tel, ADRESSE = :adresse, "
        "SUPERFICIE = :superficie, CHIFFRE_DAFFAIRE = :ca, ETAT_DE_LOCAL = :etat "
        "WHERE ID_LOCAL = :id"
        );

    query.bindValue(":id", id);
    query.bindValue(":nom", nom);
    query.bindValue(":tel", telephone);
    query.bindValue(":adresse", adresse.left(20));
    query.bindValue(":superficie", superficie.left(20));
    query.bindValue(":ca", chiffreAffaires.left(20));
    query.bindValue(":etat", etat);

    if (query.exec()) {
        if (query.numRowsAffected() > 0) {

            erreurMessage = "Local modifié avec succès !";
            return true;
        } else {
            erreurMessage = "Aucun local trouvé avec cet ID !";
            return false;
        }
    } else {
        erreurMessage = "Erreur Oracle : " + query.lastError().text();
        return false;
    }
}
// ============================================
// Fonctions de tri - RESTENT STATIQUES
// ============================================

QList<Gestion_Locaux> Gestion_Locaux::trierParId()
{
    QList<Gestion_Locaux> locaux;
    Connection c;
    if (!c.createconnect()) return locaux;

    QSqlQuery query;
    query.prepare("SELECT ID_LOCAL, NOM, TELEPHONE, ADRESSE, SUPERFICIE, CHIFFRE_DAFFAIRE, ETAT_DE_LOCAL "
                  "FROM LOCAUX ORDER BY ID_LOCAL ASC");

    if (query.exec()) {
        while (query.next()) {
            Gestion_Locaux local;
            local.setId(query.value(0).toInt());
            local.setNom(query.value(1).toString());
            local.setTelephone(query.value(2).toInt());
            local.setAdresse(query.value(3).toString());
            local.setSuperficie(query.value(4).toString());
            local.setChiffreAffaires(query.value(5).toString());
            local.setEtat(query.value(6).toString());
            locaux.append(local);
        }
    }
    return locaux;
}

QList<Gestion_Locaux> Gestion_Locaux::trierParNom()
{
    QList<Gestion_Locaux> locaux;
    Connection c;
    if (!c.createconnect()) return locaux;

    QSqlQuery query;
    query.prepare("SELECT ID_LOCAL, NOM, TELEPHONE, ADRESSE, SUPERFICIE, CHIFFRE_DAFFAIRE, ETAT_DE_LOCAL "
                  "FROM LOCAUX ORDER BY NOM ASC");

    if (query.exec()) {
        while (query.next()) {
            Gestion_Locaux local;
            local.setId(query.value(0).toInt());
            local.setNom(query.value(1).toString());
            local.setTelephone(query.value(2).toInt());
            local.setAdresse(query.value(3).toString());
            local.setSuperficie(query.value(4).toString());
            local.setChiffreAffaires(query.value(5).toString());
            local.setEtat(query.value(6).toString());
            locaux.append(local);
        }
    }
    return locaux;
}

QList<Gestion_Locaux> Gestion_Locaux::trierParSuperficie()
{
    QList<Gestion_Locaux> locaux;
    Connection c;
    if (!c.createconnect()) return locaux;

    QSqlQuery query;
    query.prepare("SELECT ID_LOCAL, NOM, TELEPHONE, ADRESSE, SUPERFICIE, CHIFFRE_DAFFAIRE, ETAT_DE_LOCAL "
                  "FROM LOCAUX ORDER BY CAST(SUPERFICIE AS DECIMAL(10,2)) ASC");

    if (query.exec()) {
        while (query.next()) {
            Gestion_Locaux local;
            local.setId(query.value(0).toInt());
            local.setNom(query.value(1).toString());
            local.setTelephone(query.value(2).toInt());
            local.setAdresse(query.value(3).toString());
            local.setSuperficie(query.value(4).toString());
            local.setChiffreAffaires(query.value(5).toString());
            local.setEtat(query.value(6).toString());
            locaux.append(local);
        }
    }
    return locaux;
}

QList<Gestion_Locaux> Gestion_Locaux::trierParEtat()
{
    QList<Gestion_Locaux> locaux;
    Connection c;
    if (!c.createconnect()) return locaux;

    QSqlQuery query;
    query.prepare("SELECT ID_LOCAL, NOM, TELEPHONE, ADRESSE, SUPERFICIE, CHIFFRE_DAFFAIRE, ETAT_DE_LOCAL "
                  "FROM LOCAUX ORDER BY ETAT_DE_LOCAL ASC");

    if (query.exec()) {
        while (query.next()) {
            Gestion_Locaux local;
            local.setId(query.value(0).toInt());
            local.setNom(query.value(1).toString());
            local.setTelephone(query.value(2).toInt());
            local.setAdresse(query.value(3).toString());
            local.setSuperficie(query.value(4).toString());
            local.setChiffreAffaires(query.value(5).toString());
            local.setEtat(query.value(6).toString());
            locaux.append(local);
        }
    }
    return locaux;
}

QList<Gestion_Locaux> Gestion_Locaux::trierParEtatSpecifique()
{
    QList<Gestion_Locaux> locaux;
    Connection c;
    if (!c.createconnect()) return locaux;

    QSqlQuery query;
    query.prepare("SELECT ID_LOCAL, NOM, TELEPHONE, ADRESSE, SUPERFICIE, CHIFFRE_DAFFAIRE, ETAT_DE_LOCAL "
                  "FROM LOCAUX ORDER BY "
                  "CASE "
                  "    WHEN ETAT_DE_LOCAL = 'Ouvert' THEN 1 "
                  "    WHEN ETAT_DE_LOCAL = 'Disponible' THEN 2 "
                  "    WHEN ETAT_DE_LOCAL = 'Fermé' THEN 3 "
                  "    ELSE 4 "
                  "END, ETAT_DE_LOCAL ASC");

    if (query.exec()) {
        while (query.next()) {
            Gestion_Locaux local;
            local.setId(query.value(0).toInt());
            local.setNom(query.value(1).toString());
            local.setTelephone(query.value(2).toInt());
            local.setAdresse(query.value(3).toString());
            local.setSuperficie(query.value(4).toString());
            local.setChiffreAffaires(query.value(5).toString());
            local.setEtat(query.value(6).toString());
            locaux.append(local);
        }
    }
    return locaux;
}

// ============================================
// Fonctions utilitaires - RESTENT STATIQUES
// ============================================



Gestion_Locaux Gestion_Locaux::chargerLocalParId(int id)
{
    Gestion_Locaux local;

    if (!isValidId(id)) {
        qDebug() << "❌ ID invalide:" << id;
        return local;
    }

    Connection c;
    if (!c.createconnect()) {
        qDebug() << "❌ Erreur de connexion pour charger le local ID:" << id;
        return local;
    }

    QSqlQuery query;
    query.prepare(
        "SELECT ID_LOCAL, NOM, TELEPHONE, ADRESSE, SUPERFICIE, "
        "CHIFFRE_DAFFAIRE, ETAT_DE_LOCAL FROM LOCAUX WHERE ID_LOCAL = ?"
        );
    query.addBindValue(id);

    if (query.exec() && query.next()) {
        local.setId(query.value(0).toInt());
        local.setNom(query.value(1).toString());
        local.setTelephone(query.value(2).toInt());
        local.setAdresse(query.value(3).toString());
        local.setSuperficie(query.value(4).toString());
        local.setChiffreAffaires(query.value(5).toString());
        local.setEtat(query.value(6).toString());
        qDebug() << "✅ Local chargé - ID:" << local.getId() << "Nom:" << local.getNom();
    } else {
        qDebug() << "❌ Local non trouvé - ID:" << id;
    }

    return local;
}

// Fonction pour afficher dans le tableau
void Gestion_Locaux::afficherDansTableau(QTableWidget* tableWidget,
                                         const QList<Gestion_Locaux>& locaux)
{
    tableWidget->setRowCount(0);
    tableWidget->setColumnCount(8); // 8 colonnes avec Actions
    tableWidget->setHorizontalHeaderLabels({
        "ID", "Nom", "Téléphone", "Adresse",
        "Superficie", "Chiffre d'affaires", "État", "Actions"
    });

    for (int row = 0; row < locaux.size(); ++row) {
        const Gestion_Locaux& local = locaux.at(row);
        tableWidget->insertRow(row);

        // ID
        QTableWidgetItem *itemId = new QTableWidgetItem(QString::number(local.getId()));
        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
        tableWidget->setItem(row, 0, itemId);

        // Nom
        tableWidget->setItem(row, 1, new QTableWidgetItem(local.getNom()));

        // Téléphone
        tableWidget->setItem(row, 2, new QTableWidgetItem(QString::number(local.getTelephone())));

        // Adresse
        tableWidget->setItem(row, 3, new QTableWidgetItem(local.getAdresse()));

        // Superficie
        tableWidget->setItem(row, 4, new QTableWidgetItem(local.getSuperficie()));

        // Chiffre d'affaires
        tableWidget->setItem(row, 5, new QTableWidgetItem(local.getChiffreAffaires()));

        // État
        tableWidget->setItem(row, 6, new QTableWidgetItem(local.getEtat()));

        // Bouton Supprimer (sans connexion)
        QPushButton *btnSupp = new QPushButton("Supprimer");
        btnSupp->setStyleSheet("background:#e74c3c; color:white;");
        btnSupp->setFixedWidth(80);

        // NOTE: La connexion sera faite dans MainWindow après
        tableWidget->setCellWidget(row, 7, btnSupp);
    }

    tableWidget->resizeColumnsToContents();
}

// Fonction d'export PDF
bool Gestion_Locaux::exporterPDF(const QList<Gestion_Locaux> &locaux, const QString &fileName)
{
    if (locaux.isEmpty()) return false;

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageSize(QPageSize::A4);
    printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);

    QTextDocument doc;
    QTextCursor cursor(&doc);

    cursor.insertHtml("<h1 style='text-align:center;'>Liste des Locaux</h1><br>");

    QTextTableFormat tableFormat;
    tableFormat.setBorder(1);
    tableFormat.setCellPadding(5);
    tableFormat.setAlignment(Qt::AlignCenter);
    tableFormat.setWidth(QTextLength(QTextLength::PercentageLength, 100));

    QTextTable *table = cursor.insertTable(locaux.size() + 1, 7, tableFormat);

    // En-têtes
    QStringList headers = {"ID", "Nom", "Téléphone", "Adresse", "Superficie", "Chiffre d'affaires", "État"};
    QTextCharFormat headerFmt;
    headerFmt.setFontWeight(QFont::Bold);
    headerFmt.setBackground(Qt::lightGray);

    for (int col = 0; col < 7; ++col) {
        table->cellAt(0, col).firstCursorPosition().insertText(headers[col], headerFmt);
    }

    // Remplir les données
    for (int row = 0; row < locaux.size(); ++row) {
        const Gestion_Locaux &l = locaux[row];
        table->cellAt(row + 1, 0).firstCursorPosition().insertText(QString::number(l.getId()));
        table->cellAt(row + 1, 1).firstCursorPosition().insertText(l.getNom());
        table->cellAt(row + 1, 2).firstCursorPosition().insertText(QString::number(l.getTelephone()));
        table->cellAt(row + 1, 3).firstCursorPosition().insertText(l.getAdresse());
        table->cellAt(row + 1, 4).firstCursorPosition().insertText(l.getSuperficie());
        table->cellAt(row + 1, 5).firstCursorPosition().insertText(l.getChiffreAffaires());
        table->cellAt(row + 1, 6).firstCursorPosition().insertText(l.getEtat());
    }

    doc.print(&printer);
    return true;
}

// ============================================
// Fonctions de statistiques
// ============================================

// 1. CAMEMBERT (tableWidget_2)
void Gestion_Locaux::afficherStatistiquesEtatAuto(QTableWidget *tableWidget)
{
    if (!tableWidget) return;

    tableWidget->clear();
    tableWidget->setRowCount(1);
    tableWidget->setColumnCount(1);
    tableWidget->horizontalHeader()->setVisible(false);
    tableWidget->verticalHeader()->setVisible(false);
    tableWidget->setShowGrid(false);
    tableWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    tableWidget->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    Connection c;
    if (!c.createconnect()) {
        tableWidget->setCellWidget(0, 0, new QLabel("Erreur BD"));
        return;
    }

    QSqlQuery q;
    q.exec("SELECT ETAT_DE_LOCAL, COUNT(*) FROM LOCAUX GROUP BY ETAT_DE_LOCAL");

    int ouvert = 0, ferme = 0, disponible = 0;
    while (q.next()) {
        QString etat = q.value(0).toString().trimmed();
        int cnt = q.value(1).toInt();
        if (etat == "Ouvert") ouvert = cnt;
        else if (etat == "Fermé") ferme = cnt;
        else if (etat == "Disponible") disponible = cnt;
    }

    int total = ouvert + ferme + disponible;
    if (total == 0) {
        tableWidget->setCellWidget(0, 0, new QLabel("Aucun local"));
        return;
    }

    QPieSeries *series = new QPieSeries();
    series->setHoleSize(0.38);

    if (ouvert > 0)      series->append("Ouvert", ouvert)->setBrush(QColor("#27ae60"));
    if (ferme > 0)       series->append("Fermé", ferme)->setBrush(QColor("#e74c3c"));
    if (disponible > 0)  series->append("Disponible", disponible)->setBrush(QColor("#f39c12"));

    for (QPieSlice *slice : series->slices()) {
        slice->setLabelVisible(true);
        slice->setLabel(QString("%1\n%2%").arg(slice->label()).arg(slice->percentage()*100, 0, 'f', 1));
        slice->setLabelColor(Qt::white);
        slice->setLabelFont(QFont("Segoe UI", 11, QFont::Bold));
    }

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("<h3 style='color:#6A1B9A;'>Répartition des Locaux</h3>");
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignRight);
    chart->setAnimationOptions(QChart::AllAnimations);
    chart->setBackgroundVisible(false);

    QChartView *chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);
    chartView->setFixedSize(380, 360);

    QWidget *container = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->addWidget(chartView);
    layout->setAlignment(Qt::AlignCenter);
    layout->setContentsMargins(0,0,0,0);
    container->setLayout(layout);

    tableWidget->setCellWidget(0, 0, container);
    tableWidget->setRowHeight(0, tableWidget->height());
    tableWidget->setColumnWidth(0, tableWidget->width());
}

// 2. HISTOGRAMME SUPERFICIE (tableWidget_3)
void Gestion_Locaux::afficherStatistiquesSuperficie(QTableWidget *tableWidget)
{
    if (!tableWidget) return;

    tableWidget->clear();
    tableWidget->setRowCount(1);
    tableWidget->setColumnCount(1);
    tableWidget->horizontalHeader()->setVisible(false);
    tableWidget->verticalHeader()->setVisible(false);
    tableWidget->setShowGrid(false);
    tableWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    tableWidget->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    Connection c;
    if (!c.createconnect()) {
        tableWidget->setCellWidget(0, 0, new QLabel("Erreur de connexion"));
        return;
    }

    // ✅ NOUVELLES CATÉGORIES
    int moins1000 = 0;
    int entre1000_3000 = 0;
    int plus3000 = 0;

    double totalSup = 0.0;
    int count = 0;

    QSqlQuery q;
    q.exec("SELECT SUPERFICIE FROM LOCAUX");

    while (q.next()) {
        double s = q.value(0).toDouble();
        totalSup += s;
        count++;

        if (s < 1000)
            moins1000++;
        else if (s <= 3000)
            entre1000_3000++;
        else
            plus3000++;
    }

    double moyenne = count > 0 ? totalSup / count : 0;

    // ✅ BARSETS
    QBarSet *set1 = new QBarSet("");  *set1 << moins1000 << 0 << 0;
    QBarSet *set2 = new QBarSet("");  *set2 << 0 << entre1000_3000 << 0;
    QBarSet *set3 = new QBarSet("");  *set3 << 0 << 0 << plus3000;

    // ✅ COULEURS SELON TA DEMANDE
    set1->setBrush(Qt::red);                        // < 1000
    set2->setBrush(QColor(255, 165, 0));            // 1000 - 3000 (orange)
    set3->setBrush(Qt::green);                      // > 3000

    set1->setLabel(QString::number(moins1000));
    set2->setLabel(QString::number(entre1000_3000));
    set3->setLabel(QString::number(plus3000));

    QBarSeries *series = new QBarSeries();
    series->append({set1, set2, set3});

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(
        QString("<h3 style='color:#6A1B9A;'>Répartition par Superficie</h3>"
                "<div style='font-size:13px; color:#2c3e50;'>"
                "<b>Total :</b> %1 m² | <b>Moyenne :</b> %2 m²</div>")
            .arg(totalSup, 0, 'f', 1)
            .arg(moyenne, 0, 'f', 1)
        );

    chart->setAnimationOptions(QChart::AllAnimations);
    chart->legend()->setVisible(false);
    chart->setBackgroundVisible(false);

    // ✅ NOUVELLES ÉTIQUETTES AXE X
    QStringList categories = {"< 1000 m²", "1000 - 3000 m²", "> 3000 m²"};
    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append(categories);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    int maxVal = qMax(moins1000, qMax(entre1000_3000, plus3000));
    QValueAxis *axisY = new QValueAxis();
    axisY->setRange(0, maxVal + 3);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    QChartView *chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);
    chartView->setStyleSheet("background: transparent;");
    chartView->setFixedSize(360, 300);

    QWidget *container = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->addWidget(chartView, 0, Qt::AlignCenter);
    layout->setContentsMargins(0, 0, 0, 0);

    container->setLayout(layout);
    tableWidget->setCellWidget(0, 0, container);
    tableWidget->setRowHeight(0, tableWidget->height());
    tableWidget->setColumnWidth(0, tableWidget->width());
}

// ============================================
// Fonctions de validation
// ============================================

bool Gestion_Locaux::isValidId(int id) { return id > 0; }

bool Gestion_Locaux::isValidNom(const QString &nom) {
    QString n = nom.trimmed();
    if (n.length() < 2 || n.length() > 20) return false;
    QRegularExpression regex("^[A-Za-zÀ-ÿ ]+$");
    return regex.match(n).hasMatch();
}

bool Gestion_Locaux::isValidTelephone(int telephone) {
    return telephone >= 10000000 && telephone <= 9999999999;
}

bool Gestion_Locaux::isValidEtat(const QString &etat) {
    return etat == "Disponible" || etat == "Ouvert" || etat == "Fermé";
}

bool Gestion_Locaux::isValidSuperficie(const QString &superficie)
{
    QRegularExpression regex("^[1-9][0-9]*(\\.[0-9]+)?$");
    return regex.match(superficie.trimmed()).hasMatch();
}

bool Gestion_Locaux::isValidChiffreAffaires(const QString &ca)
{
    QString s = ca.trimmed();
    if (s.isEmpty()) return false;
    QRegularExpression regex("^\\d+(\\.\\d{1,2})?$");
    if (!regex.match(s).hasMatch()) return false;
    bool ok;
    double valeur = s.toDouble(&ok);
    if (!ok) return false;
    return valeur >= 0;
}

bool Gestion_Locaux::isValid() const {
    return isValidId(m_id) && isValidNom(m_nom) &&
           isValidTelephone(m_telephone) && isValidEtat(m_etat) &&
           isValidSuperficie(m_superficie) && isValidChiffreAffaires(m_chiffreAffaires);
}

// Fonction utilitaire pour charger un local par ID
/*Gestion_Locaux Gestion_Locaux::chargerLocalParId(int id)
{
    Gestion_Locaux local;

    if (!isValidId(id)) {
        qDebug() << "❌ ID invalide:" << id;
        return local;
    }

    Connection c;
    if (!c.createconnect()) {
        qDebug() << "❌ Erreur de connexion pour charger le local ID:" << id;
        return local;
    }

    QSqlQuery query;
    query.prepare(
        "SELECT ID_LOCAL, NOM, TELEPHONE, ADRESSE, SUPERFICIE, "
        "CHIFFRE_DAFFAIRE, ETAT_DE_LOCAL FROM LOCAUX WHERE ID_LOCAL = ?"
        );
    query.addBindValue(id);

    if (query.exec() && query.next()) {
        local.setId(query.value(0).toInt());
        local.setNom(query.value(1).toString());
        local.setTelephone(query.value(2).toInt());
        local.setAdresse(query.value(3).toString());
        local.setSuperficie(query.value(4).toString());
        local.setChiffreAffaires(query.value(5).toString());
        local.setEtat(query.value(6).toString());
        qDebug() << "✅ Local chargé - ID:" << local.getId() << "Nom:" << local.getNom();
    } else {
        qDebug() << "❌ Local non trouvé - ID:" << id;
    }

    return local;
}*/
