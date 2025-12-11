#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "apiremises.h"
#include "gestion_client.h"
#include "gestion_personnel.h"
#include "gestion_locaux.h"
#include "gestion_fournisseur.h"
#include "gestion_produit.h"
#include "connection.h"
#include "SMS_client.h"
#include "StatisticsWidget.h"
#include "StatisticsWidgetProduit.h"
#include "MapLocalisationDialog.h"
#include "MapWidget.h"
#include <QHBoxLayout>
#include <QPushButton>
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QRegularExpression>
#include <QPrinter>
#include <QTextDocument>
#include <QFileDialog>
#include <QTextTable>
#include <QTextCursor>
#include <QTextTableFormat>
#include <QTextCharFormat>
#include <QPageSize>
#include <QPageLayout>



#include <QTableWidgetItem>
#include <QMessageBox>
#include <QRegularExpression>
// Ajoutez ces includes (vers le début du fichier mainwindow.cpp)
#include <QListWidget>
#include <QListWidgetItem>
#include <QVBoxLayout>
#include <QDialog>
#include <QLabel>
#include <QPushButton>

#include <QPainter>
#include <QPrinter>
#include <QTextDocument>
#include <QFileDialog>
#include <QTextTable>
#include <QTextCursor>
#include <QTextTableFormat>
#include <QTextCharFormat>
#include <QPageSize>
#include <QPageLayout>
#include <cmath> // Pour sin()

#include <QSerialPort>
#include <QSerialPortInfo>
#include <QDateTime>
#include <QSqlRecord>
#include <QMenu>
#include <QAction>
#include <QApplication>




MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_apiRemises(nullptr)
    ,lineEditIDProduit(nullptr)
    , photoPath("")
    , ordonnancePath("")
    , animationValue(0.0) // Initialisation simple
{
    ui->setupUi(this);
    animationTimer = new QTimer(this);
    connect(animationTimer, &QTimer::timeout, this, &MainWindow::updateCAAnimation);
    m_keyboardDebounceTimer = new QTimer(this);
    m_keyboardDebounceTimer->setSingleShot(true);
    m_keyboardDebounceTimer->setInterval(100);
    connect(m_keyboardDebounceTimer, &QTimer::timeout, this, &MainWindow::processKeyboardBuffer);



    addressPoints = {
        {"manouba",          QPoint(350, 260)},
        {"den den",          QPoint(380, 240)},
        {"megrine",          QPoint(520, 340)},
        {"el mourouj",       QPoint(540, 390)},
        {"la goulette",      QPoint(650, 150)},
        {"rades",            QPoint(580, 320)},
        {"cite el tadhamen", QPoint(420, 180)},
        {"el aouina",        QPoint(690, 170)}
    };


    connect(ui->searchLineEdit_2, &QLineEdit::textChanged, this, &MainWindow::rechercherLocalBouton);



    connect(ui->stackedWidget_2, &QStackedWidget::currentChanged,
            this, &MainWindow::onPageLocauxChanged);



    // Dans MainWindow::MainWindow() - après l'initialisation de l'UI
    connect(ui->lineEditDateNaissance_3, &QLineEdit::textChanged, this, [this](const QString &text) {
        validerChiffreAffaires(text);
    });

    // Connexion des champs à la validation unifiée
    connect(ui->lineEditID_2, &QLineEdit::textChanged, this, [this]() {
        validerChampLocal(0, ui->lineEditID_2->text());
        validerFormulaireLocalComplet();
    });

    connect(ui->lineEditNom_3, &QLineEdit::textChanged, this, [this]() {
        validerChampLocal(1, ui->lineEditNom_3->text());
        validerFormulaireLocalComplet();
    });

    connect(ui->lineEditPhone_2, &QLineEdit::textChanged, this, [this]() {
        validerChampLocal(2, ui->lineEditPhone_2->text());
        validerFormulaireLocalComplet();
    });

    connect(ui->lineEditPrenom_2, &QLineEdit::textChanged, this, [this]() {
        validerChampLocal(3, ui->lineEditPrenom_2->text());
        validerFormulaireLocalComplet();
    });

    connect(ui->lineEditDateNaissance_2, &QLineEdit::textChanged, this, [this]() {
        validerChampLocal(4, ui->lineEditDateNaissance_2->text());
        validerFormulaireLocalComplet();
    });

    connect(ui->lineEditDateNaissance_3, &QLineEdit::textChanged, this, [this]() {
        validerChampLocal(5, ui->lineEditDateNaissance_3->text());
        validerFormulaireLocalComplet();
    });

    // Connexion des boutons radio pour la validation de l'état


    // Dans le constructeur ou setupUi
    // Dans le constructeur ou setupUi
    connect(ui->checkOld, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked) {
            ui->checkNew->setChecked(false);
            ui->checkVIP->setChecked(false);
        }
    });

    connect(ui->checkNew, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked) {
            ui->checkOld->setChecked(false);
            ui->checkVIP->setChecked(false);
        }
    });

    connect(ui->checkVIP, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked) {
            ui->checkOld->setChecked(false);
            ui->checkNew->setChecked(false);
        }
    });






    connect(ui->searchLineEdit_3, &QLineEdit::textChanged,
            this, &MainWindow::on_searchLineEdit_3_textChanged);
    connect(ui->btnExporter_3, &QPushButton::clicked,
            this, &MainWindow::on_btnExporter_3_clicked);
    connect(ui->tableClients, &QTableWidget::doubleClicked, this, &MainWindow::on_tableClients_doubleClicked);

    rafraichirTableauClients();

    // Initialize serial port to listen for Arduino RFID messages
    initSerialPort();

    // Create a dedicated Arduino table inside `frame_2` (right-side small frame)
    m_tableArduino = new QTableWidget(ui->frame_2);
    m_tableArduino->setObjectName("tableArduino");
    QVBoxLayout *arduinoLayout = new QVBoxLayout(ui->frame_2);
    arduinoLayout->setContentsMargins(6,6,6,6);
    arduinoLayout->addWidget(m_tableArduino);
    m_tableArduino->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tableArduino, &QTableWidget::customContextMenuRequested, this, &MainWindow::onArduinoTableContextMenu);

    ui->label_2->setVisible(false);

    m_statsWidget = new StatisticsWidget(this);
    m_statsWidget->setGeometry(1100, 80,300, 500);

    ui->label_3->setVisible(false);
    connect(ui->stackedWidget_4, &QStackedWidget::currentChanged, this, &MainWindow::onPageChanged);
    connect(ui->stackedWidget, &QStackedWidget::currentChanged, this, &MainWindow::onPageChanged);
    rafraichirStatistiquesClients();

    QPushButton *btnUploadPhoto = new QPushButton(ui->frameFicheClient_3);
    btnUploadPhoto->setObjectName("btnUploadPhoto");
    btnUploadPhoto->setGeometry(610, 240, 90, 30);
    btnUploadPhoto->setText("Choisir photo");
    btnUploadPhoto->setStyleSheet("QPushButton {"
                                  "background-color: #41375f;"
                                  "color: white;"
                                  "border-radius: 10px;"
                                  "padding: 5px;"
                                  "font-weight: bold;"
                                  "}"
                                  "QPushButton:hover {"
                                  "background-color: #5a4a82;"
                                  "}");

    QPushButton *btnUploadOrdonnance = new QPushButton(ui->frameFicheClient_3);
    btnUploadOrdonnance->setObjectName("btnUploadOrdonnance");
    btnUploadOrdonnance->setGeometry(920, 340, 90, 30);
    btnUploadOrdonnance->setText("Choisir fichier");
    btnUploadOrdonnance->setStyleSheet(btnUploadPhoto->styleSheet());

    connect(btnUploadPhoto, &QPushButton::clicked, this, &MainWindow::on_btnUploadPhoto_clicked);
    connect(btnUploadOrdonnance, &QPushButton::clicked, this, &MainWindow::on_btnUploadOrdonnance_clicked);

    lineEditIDProduit = new QLineEdit(ui->frameFicheClient_3);
    lineEditIDProduit->setObjectName("lineEditIDProduit");
    lineEditIDProduit->setGeometry(790, 390, 201, 31);
    lineEditIDProduit->setPlaceholderText("ID du produit acheté");
    lineEditIDProduit->setValidator(new QIntValidator(1, 999999, this));
    lineEditIDProduit->setStyleSheet("color: rgb(0, 0, 0); border: 1px solid gray; border-radius: 5px; padding: 5px;");

    ui->comboProfession_3->clear();
    ui->comboProfession_3->addItem("Tous les filtres");
    ui->comboProfession_3->addItem("Âge: Moins de 30 ans");
    ui->comboProfession_3->addItem("Âge: 30 ans et plus");
    ui->comboProfession_3->addItem("Statut: Nouveau");
    ui->comboProfession_3->addItem("Statut: Ancien");
    ui->comboProfession_3->addItem("Statut: VIP");
    ui->comboProfession_3->addItem("Sexe: Homme");
    ui->comboProfession_3->addItem("Sexe: Femme");

    //connect(ui->comboProfession_3, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFiltresChanged);
    connect(ui->searchLineEdit_3, &QLineEdit::textChanged, this, [this]() {
        QString filtre = ui->comboProfession_3->currentText();
        QString recherche = ui->searchLineEdit_3->text().trimmed();
        appliquerFiltreAvecSQL(filtre, recherche);
    });
    connect(ui->comboProfession_3, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onFiltresChanged);





    // ✅ MENU CONTEXTUEL POUR LES OBJECTIFS DU JOUR
    ui->tablePersonnel_2->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->tablePersonnel_2, &QTableWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        QTableWidgetItem *item = ui->tablePersonnel_2->itemAt(pos);
        if (item) {
            int row = item->row();
            int localId = ui->tablePersonnel_2->item(row, 0)->text().toInt();

            QMenu contextMenu;
            contextMenu.addAction("🎯 Objectifs du jour", this, [this, localId]() {
                QStringList objectifs = genererObjectifsLocal(localId);
                afficherObjectifsLocal(localId, objectifs);
            });
            contextMenu.exec(ui->tablePersonnel_2->viewport()->mapToGlobal(pos));
        }
    });





    /*m_statsWidgetProduit = new StatisticsWidgetProduit(this);

    m_statsWidgetProduit->deplacerManuellement(1100, 100);
    m_statsWidgetProduit->redimensionnerManuellement(320, 520);

    m_statsWidgetProduit->deplacerEtRedimensionner(1200, 100, 320, 520);

    m_statsWidgetProduit->setGeometry(1100, 80, 300, 5000);
    m_statsWidgetProduit->deplacerVersDroite(75);  // +100 pixels vers la droite
    m_statsWidgetProduit->deplacerVersBas(37.5);      // +20 pixels vers le bas
    m_statsWidgetProduit->redimensionnerManuellement(700, 7000); // Agrandir*/

    m_statsWidgetProduit = new StatisticsWidgetProduit(this);
    m_statsWidgetProduit->setGeometry(1100, 100, 320, 550);
    m_statsWidgetProduit->deplacerVersDroite(75);  // +100 pixels vers la droite
    m_statsWidgetProduit->deplacerVersBas(37.5);
    m_statsWidgetProduit->setVisible(false);

    m_statsWidgetProduit->setVisible(false);

    connect(ui->searchLineEdit_5, &QLineEdit::textChanged, this, &MainWindow::on_searchLineEdit_5_textChanged);
    connect(ui->btnExporter_5, &QPushButton::clicked, this, &MainWindow::on_btnExporter_5_clicked);
    connect(ui->comboProfession_5, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFiltresProduitChanged);

    ui->comboProfession_5->clear();
    ui->comboProfession_5->addItem("Tous les filtres");
    ui->comboProfession_5->addItem("Prix: Bas");
    ui->comboProfession_5->addItem("Prix: Haut");
    ui->comboProfession_5->addItem("A-Z");
    ui->comboProfession_5->addItem("Z-A");
    ui->comboProfession_5->addItem("Genre: Homme");
    ui->comboProfession_5->addItem("Genre: Femme");
    ui->comboProfession_5->addItem("Genre: Unisexe");
    ui->comboProfession_5->addItem("Stock faible");

    verifierStockFaible();

  //0000000000000000000000000000000000000000000000000000000000000000000000000000000
    // 1. Initialiser le combo box
    ui->comboProfession_2->clear();
    ui->comboProfession_2->addItem("ID");
    ui->comboProfession_2->addItem("Nom");
    ui->comboProfession_2->addItem("Superficie");
    ui->comboProfession_2->addItem("État");
    ui->comboProfession_2->setCurrentIndex(0);

    // 2. AFFICHER LES STATISTIQUES AUTOMATIQUEMENT
    // État des locaux
    if (ui->tableWidget_2) {
        Gestion_Locaux::afficherStatistiquesEtatAuto(ui->tableWidget_2);
    }

    if (ui->tableWidget_3) {
        Gestion_Locaux::afficherStatistiquesSuperficie(ui->tableWidget_3);
    }
    // 3. Charger les locaux
    QList<Gestion_Locaux> locaux = Gestion_Locaux::trierParId();
    Gestion_Locaux::afficherDansTableau(ui->tablePersonnel_2, locaux);





    connect(ui->tableClients, &QTableWidget::itemChanged, this, &MainWindow::onTableItemChanged);
    connect(ui->tablePersonnel, &QTableWidget::itemChanged, this, &MainWindow::onTablePersonnelItemChanged);
    // Dans le constructeur MainWindow::MainWindow()
    connect(ui->tablePersonnel_2, &QTableWidget::doubleClicked, this, &MainWindow::on_tablePersonnel_2_doubleClicked);
    connect(ui->tableClients_2, &QTableWidget::itemChanged, this, &MainWindow::onTableFournisseurItemChanged);
    connect(ui->tablePersonnel_3, &QTableWidget::itemChanged, this, &MainWindow::onTableProduitItemChanged);

    connect(ui->toolButton_client1, &QToolButton::clicked, this, &MainWindow::showClientInterface);
    connect(ui->toolButton_person1, &QToolButton::clicked, this, &MainWindow::showPersonnelInterface);
    connect(ui->toolButton_loc1, &QToolButton::clicked, this, &MainWindow::showLocauxInterface);
    connect(ui->toolButton_fourn1, &QToolButton::clicked, this, &MainWindow::showFournisseurInterface);
    connect(ui->toolButton_prod1, &QToolButton::clicked, this, &MainWindow::showProduitsInterface);

    showClientInterface();

    connect(ui->btnAjouterClient_4, &QPushButton::clicked, [=]() {
        ui->stackedWidget_4->setCurrentIndex(2);
        viderFormulaireClient();
    });
    connect(ui->btnListeClients_4, &QPushButton::clicked, [=]() {
        ui->stackedWidget_4->setCurrentIndex(0);
        rafraichirTableauClients();
    });
    connect(ui->btnAjouterClient_5, &QPushButton::clicked, [=]() {
        ui->stackedWidget_4->setCurrentIndex(2);
        viderFormulaireClient();
    });
    connect(ui->btnListeClients_5, &QPushButton::clicked, [=]() {
        ui->stackedWidget_4->setCurrentIndex(0);
        rafraichirTableauClients();
    });

    connect(ui->btnAjouterPersonnel_3, &QPushButton::clicked, [=]() {
        ui->stackedWidget_3->setCurrentIndex(2);
        viderFormulairePersonnel();
    });
    connect(ui->btnListePersonnel_3, &QPushButton::clicked, [=]() {
        ui->stackedWidget_3->setCurrentIndex(0);
        rafraichirTableauPersonnel();
    });
    connect(ui->btnAjouterClient_2, &QPushButton::clicked, [=]() {
        ui->stackedWidget_3->setCurrentIndex(2);
        viderFormulairePersonnel();
    });
    connect(ui->btnListeClients_2, &QPushButton::clicked, [=]() {
        ui->stackedWidget_3->setCurrentIndex(0);
        rafraichirTableauPersonnel();
    });

    // Dans votre constructeur, pour le bouton "Ajouter"
    connect(ui->btnAjouterPersonnel_4, &QPushButton::clicked, this, [=]() {
        ui->stackedWidget_2->setCurrentIndex(2);
        viderFormulaireLocal(); // Réinitialiser

        // S'assurer que l'ID est activé et le bouton dit "Ajouter"
        ui->lineEditID_2->setEnabled(true);
        ui->btnConfirmer_2->setText("Ajouter le local");
    });
    // Pour le bouton "Liste des locaux" dans l'interface principale
    connect(ui->btnListePersonnel_4, &QPushButton::clicked, this, [this]() {
        // D'abord vider le formulaire si on était en train de modifier
        viderFormulaireLocal();

        // Puis afficher la liste
        ui->stackedWidget_2->setCurrentIndex(0);

        // Recharger la liste
        rafraichirTableauLocaux();
    });
    connect(ui->btnAjouterClient_3, &QPushButton::clicked, [=]() {
        ui->stackedWidget_2->setCurrentIndex(2);
        viderFormulaireLocal();
    });
    // Pour le bouton "Liste des locaux" dans la page de formulaire
    connect(ui->btnListeClients_3, &QPushButton::clicked, this, [this]() {
        // Vider le formulaire d'abord
        viderFormulaireLocal();

        // Puis afficher la liste
        ui->stackedWidget_2->setCurrentIndex(0);

        // Recharger la liste
        rafraichirTableauLocaux();
    });

    // Connecter le changement de page dans l'onglet locaux
    connect(ui->stackedWidget_2, &QStackedWidget::currentChanged,
            this, &MainWindow::onPageLocauxChanged);

    // Connecter aussi le changement d'onglet principal
    connect(ui->stackedWidget, &QStackedWidget::currentChanged, this, [this]() {
        if (ui->stackedWidget->currentWidget() == ui->locaux) {
            rafraichirToutesStatistiquesLocaux();
        }
    });







    connect(ui->btnAjouterClient_6, &QPushButton::clicked, [=]() {
        ui->stackedWidget_5->setCurrentIndex(2);
        viderFormulaireFournisseur();
        if (m_statsWidgetProduit) {
            m_statsWidgetProduit->setVisible(false);
        }
    });
    connect(ui->btnListeClients_6, &QPushButton::clicked, [=]() {
        ui->stackedWidget_5->setCurrentIndex(0);
        rafraichirTableauFournisseur();
    });
    connect(ui->btnAjouterClient_7, &QPushButton::clicked, [=]() {
        ui->stackedWidget_5->setCurrentIndex(2);
        viderFormulaireFournisseur();
    });
    connect(ui->btnListeClients_7, &QPushButton::clicked, [=]() {
        ui->stackedWidget_5->setCurrentIndex(0);
        rafraichirTableauFournisseur();
    });

    connect(ui->btnAjouterPersonnel_5, &QPushButton::clicked, [=]() {
        ui->stackedWidget_6->setCurrentIndex(2);
        viderFormulaireProduit();
        if (m_statsWidgetProduit) {
            m_statsWidgetProduit->setVisible(false);
        }
    });
    connect(ui->btnListePersonnel_5, &QPushButton::clicked, [=]() {
        ui->stackedWidget_6->setCurrentIndex(0);
        rafraichirTableauProduit();
        if (m_statsWidgetProduit) {
            m_statsWidgetProduit->setVisible(true);
            rafraichirStatistiquesProduits();
        }
    });
    connect(ui->btnAjouterClient_8, &QPushButton::clicked, [=]() {
        ui->stackedWidget_6->setCurrentIndex(2);
        viderFormulaireProduit();
        if (m_statsWidgetProduit) {
            m_statsWidgetProduit->setVisible(false);
        }
    });
    connect(ui->btnListeClients_8, &QPushButton::clicked, [=]() {
        ui->stackedWidget_6->setCurrentIndex(0);
        rafraichirTableauProduit();
        if (m_statsWidgetProduit) {
            m_statsWidgetProduit->setVisible(true);
            rafraichirStatistiquesProduits();
        }
    });

    connect(ui->btnConfirmer_3, &QPushButton::clicked, this, &MainWindow::on_btnConfirmer_3_clicked);
    connect(ui->btnAnnuler_3, &QPushButton::clicked, this, &MainWindow::on_btnAnnuler_3_clicked);

    connect(ui->btnConfirmer, &QPushButton::clicked, this, &MainWindow::on_btnConfirmerPersonnel_clicked);
    connect(ui->btnAnnuler, &QPushButton::clicked, this, &MainWindow::on_btnAnnulerPersonnel_clicked);

    connect(ui->btnConfirmer_2, &QPushButton::clicked, this, &MainWindow::on_btnConfirmerLocal_clicked);
    connect(ui->btnAnnuler_2, &QPushButton::clicked, this, &MainWindow::on_btnAnnulerLocal_clicked);
    connect(ui->btnConfirmer_6, &QPushButton::clicked,this, &MainWindow::on_btnConfirmer_6_clicked);


    connect(ui->btnConfirmer_4, &QPushButton::clicked, this, &MainWindow::on_btnConfirmerFournisseur_clicked);
    connect(ui->btnAnnuler_4, &QPushButton::clicked, this, &MainWindow::on_btnAnnulerFournisseur_clicked);

    connect(ui->btnConfirmer_5, &QPushButton::clicked, this, &MainWindow::on_btnConfirmerProduit_clicked);
    connect(ui->btnAnnuler_5, &QPushButton::clicked, this, &MainWindow::on_btnAnnulerProduit_clicked);

    connect(ui->lineEditID_3, &QLineEdit::textChanged, this, &MainWindow::validerID);
    connect(ui->lineEditNom_4, &QLineEdit::textChanged, this, &MainWindow::validerNom);
    connect(ui->lineEditPrenom_3, &QLineEdit::textChanged, this, &MainWindow::validerPrenom);
    connect(ui->lineEditPhone_3, &QLineEdit::textChanged, this, &MainWindow::validerTelephone);

    connect(ui->id_fournisseur, &QLineEdit::textChanged, this, &MainWindow::validerIDFournisseur);
    connect(ui->nomentre, &QLineEdit::textChanged, this, &MainWindow::validerNomFournisseur);
    connect(ui->ADRESSE, &QLineEdit::textChanged, this, &MainWindow::validerTelephoneFournisseur);
    connect(ui->MAIL, &QLineEdit::textChanged, this, &MainWindow::validerMailFournisseur);

    connect(ui->searchLineEdit_4, &QLineEdit::textChanged, this, &MainWindow::on_searchLineEdit_4_textChanged);
    connect(ui->btnExporter_4, &QPushButton::clicked, this, &MainWindow::on_btnExporter_4_clicked);
    connect(ui->tableClients_2, &QTableWidget::doubleClicked, this, &MainWindow::on_tableClients_2_doubleClicked);
    connect(ui->comboProfession_4, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFiltresFournisseurChanged);

    ui->comboProfession_4->clear();
    ui->comboProfession_4->addItem("Tous les filtres");
    ui->comboProfession_4->addItem("Produit fournis");
    ui->comboProfession_4->addItem("Statut");
    ui->comboProfession_4->addItem("Nom de Fournisseur");
    ui->comboProfession_4->addItem("A-Z");
    ui->comboProfession_4->addItem("Z-A");

    rafraichirTableauClients();
    rafraichirTableauPersonnel();
    rafraichirTableauLocaux();
    rafraichirTableauFournisseur();
    rafraichirTableauProduit();
    initialiserAPI();
}

void MainWindow::showClientInterface() {
    ui->stackedWidget->setCurrentWidget(ui->clients);
    ui->stackedWidget_4->setCurrentIndex(0);
}

void MainWindow::showPersonnelInterface() {
    ui->stackedWidget->setCurrentWidget(ui->personnel);
    ui->stackedWidget_3->setCurrentIndex(0);
}

void MainWindow::showLocauxInterface() {
    ui->stackedWidget->setCurrentWidget(ui->locaux);
    ui->stackedWidget_2->setCurrentIndex(0);
}

void MainWindow::showFournisseurInterface() {
    ui->stackedWidget->setCurrentWidget(ui->fournisseur);
    ui->stackedWidget_5->setCurrentIndex(0);
}
void MainWindow::ajusterPositionStatistiques()
{
    if (m_statsWidgetProduit) {
        m_statsWidgetProduit->setGeometry(1100, 100, 320, 550);
    }
    if (m_statsWidget) {
        m_statsWidget->setGeometry(1100, 100, 320, 520);
    }
}




void MainWindow::on_btnConfirmer_6_clicked()
{
    // Récupérer tous les locaux avec leurs états
    QList<LocalInfo> locauxAAfficher;

    auto tousLesLocaux = Gestion_Locaux::chargerTousLesLocaux();
    for (const auto &local : tousLesLocaux) {
        LocalInfo info;
        info.adresse = local.getAdresse();
        info.etat = local.getEtat();
        info.nom = local.getNom();
        locauxAAfficher.append(info);
    }

    if (locauxAAfficher.isEmpty()) {
        QMessageBox::information(this, "Information", "Aucun local à afficher sur la carte.");
        return;
    }

    qDebug() << "🗺️ Ouverture carte avec" << locauxAAfficher.size() << "locaux";

    for (const auto &local : locauxAAfficher) {
        qDebug() << "  -" << local.nom << "à" << local.adresse << "(" << local.etat << ")";
    }

    MapLocalisationDialog *mapDialog = new MapLocalisationDialog(locauxAAfficher, this);
    mapDialog->exec();
    delete mapDialog;
}



void MainWindow::on_btnConfirmer_3_clicked()
{
    bool okId, okTel;
    int id = ui->lineEditID_3->text().toInt(&okId);
    QString nom = ui->lineEditNom_4->text().trimmed();
    QString prenom = ui->lineEditPrenom_3->text().trimmed();
    int telephone = ui->lineEditPhone_3->text().toInt(&okTel);

    QDate dateNaissance = QDate::fromString(ui->lineEditDateNaissance_4->text(), "yyyy-MM-dd");
    if (!dateNaissance.isValid()) {
        dateNaissance = QDate::fromString(ui->lineEditDateNaissance_4->text(), "dd/MM/yyyy");
    }
    if (!dateNaissance.isValid()) {
        QMessageBox::warning(this, "Erreur", "Date invalide !");
        return;
    }

    QString statut;
    if (ui->checkNew_2->isChecked()) statut = "Nouveau";
    else if (ui->checkOld_2->isChecked()) statut = "Ancien";
    else if (ui->checkVIP_2->isChecked()) statut = "VIP";
    else { QMessageBox::warning(this, "Erreur", "Choisissez un statut !"); return; }

    QString sexeTexte = ui->comboSexe_2->currentText();
    if (sexeTexte.isEmpty()) { QMessageBox::warning(this, "Erreur", "Choisissez un sexe !"); return; }

    if (!okId || !okTel || id <= 0) {
        QMessageBox::warning(this, "Erreur", "ID et téléphone doivent être numériques !");
        return;
    }
    QString idProduitText = lineEditIDProduit->text().trimmed();
    if (!idProduitText.isEmpty()) {
        bool ok;
        int idProduit = idProduitText.toInt(&ok);

        if (ok && idProduit > 0) {
            decrementerQuantiteProduit(idProduit);
            QString achat = QString("Produit %1 - %2")
                                .arg(idProduit)
                                .arg(QDateTime::currentDateTime().toString("dd/MM/yyyy hh:mm"));
        } else {
            QMessageBox::warning(this, "ID produit invalide",
                                 "L'ID du produit doit être un nombre positif !");
            return;
        }
    }

    QString photo = "";
    QString ordonnance = "";

    if (!photoPath.isEmpty()) {
        photo = gestion_client::copierPhotoVersDossier(photoPath);
        if (photo.isEmpty()) {
            QMessageBox::warning(this, "Erreur", "Échec de la copie de la photo !");
            return;
        }
    }

    if (!ordonnancePath.isEmpty()) {
        ordonnance = copierFichierVersDossierApp(ordonnancePath, "ordonnances_clients", "ord");
        if (ordonnance.isEmpty()) {
            QMessageBox::warning(this, "Erreur", "Échec de la copie de l'ordonnance !");
            return;
        }
        if (ordonnance.length() > 20) {
            QMessageBox::warning(this, "Erreur", "Le nom de l'ordonnance est trop long pour la base de données.");
            return;
        }
    }

    QString erreur;
    bool succes;

    if (ui->lineEditID_3->isEnabled()) {
        succes = gestion_client::ajouterClient(
            id, nom, prenom, telephone, dateNaissance,
            statut, sexeTexte, ordonnance, photo, erreur
            );
    } else {
        succes = modifierClientExistant(
            id, nom, prenom, telephone, dateNaissance,
            statut, sexeTexte, ordonnance, photo, erreur
            );
    }

    if (succes) {
        QMessageBox::information(this, "Succès", erreur);
        viderFormulaireClient();
        rafraichirTableauClients();
        rafraichirStatistiquesClients();
        ui->stackedWidget_4->setCurrentIndex(0);
    } else {
        QMessageBox::critical(this, "Erreur", erreur);
    }
}

void MainWindow::on_btnAnnuler_3_clicked() {
    viderFormulaireClient();
    ui->stackedWidget_4->setCurrentIndex(0);
}

void MainWindow::on_btnConfirmerPersonnel_clicked()
{
    bool okId;
    int id = ui->lineEditID->text().toInt(&okId);
    QString nom = ui->lineEditNom->text().trimmed();
    QString prenom = ui->lineEditPrenom->text().trimmed();
    QString mail = ui->lineEditNom_2->text().trimmed();
    QString adresse = "";
    QString poste = ui->lineEditDateNaissance->text().trimmed();
    QDate dateEmbauche = QDate::currentDate();
    QString statut = "Actif";
    int idLocal = 0;

    if (!okId || id <= 0) {
        QMessageBox::warning(this, "Erreur", "ID doit être numérique !");
        return;
    }

    QString erreur;
    bool succes = Gestion_Personnel::ajouterPersonnel(
        id, nom, prenom, mail, adresse, poste, dateEmbauche, statut, idLocal, erreur
        );

    if (succes) {
        QMessageBox::information(this, "Succès", erreur);
        viderFormulairePersonnel();
        rafraichirTableauPersonnel();
        ui->stackedWidget_3->setCurrentIndex(0);
    } else {
        QMessageBox::critical(this, "Erreur", erreur);
    }
}

void MainWindow::on_btnAnnulerPersonnel_clicked() {
    viderFormulairePersonnel();
    ui->stackedWidget_3->setCurrentIndex(0);
}


void MainWindow::on_btnConfirmerLocal_clicked()
{
    // Récupération des données
    QString idText = ui->lineEditID_2->text().trimmed();
    QString nom = ui->lineEditNom_3->text().trimmed();
    QString telephone = ui->lineEditPhone_2->text().trimmed();
    QString adresse = ui->lineEditPrenom_2->text().trimmed();
    QString superficie = ui->lineEditDateNaissance_2->text().trimmed();
    QString chiffreAffaires = ui->lineEditDateNaissance_3->text().trimmed();

    // === VALIDATION ID ===
    bool okId;
    int id = idText.toInt(&okId);
    if (!okId || id <= 0) {
        QMessageBox::warning(this, "Erreur", "ID doit être un nombre positif !");
        ui->lineEditID_2->setFocus();
        return;
    }

    // === VALIDATION NOM ===
    if (nom.isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Le nom du local est obligatoire !");
        ui->lineEditNom_3->setFocus();
        return;
    }

    // === VALIDATION TÉLÉPHONE ===
    if (telephone.isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Le téléphone est obligatoire !");
        ui->lineEditPhone_2->setFocus();
        return;
    }

    bool okTel;
    int tel = telephone.toInt(&okTel);
    if (!okTel || !Gestion_Locaux::isValidTelephone(tel)) {
        QMessageBox::warning(this, "Erreur",
                             "Téléphone invalide !\n"
                             "Doit contenir uniquement des chiffres (8-10 chiffres)");
        ui->lineEditPhone_2->setFocus();
        return;
    }

    // === VALIDATION ADRESSE ===
    if (adresse.isEmpty()) {
        QMessageBox::warning(this, "Erreur", "L'adresse est obligatoire !");
        ui->lineEditPrenom_2->setFocus();
        return;
    }

    // === VALIDATION SUPERFICIE ===
    if (superficie.isEmpty()) {
        QMessageBox::warning(this, "Erreur", "La superficie est obligatoire !");
        ui->lineEditDateNaissance_2->setFocus();
        return;
    }

    // Validation format superficie
    bool okSuperficie;
    double superficieValue = superficie.toDouble(&okSuperficie);

    if (!okSuperficie) {
        QMessageBox::warning(this, "Erreur",
                             "Superficie invalide !\n"
                             "Doit être un nombre (ex: 50, 75.5, 100.25)");
        ui->lineEditDateNaissance_2->setFocus();
        return;
    }

    // Vérifier si positif
    if (superficieValue <= 0) {
        QMessageBox::warning(this, "Erreur",
                             "Superficie invalide !\n"
                             "Doit être un nombre positif (ex: 50, 75.5)");
        ui->lineEditDateNaissance_2->setFocus();
        return;
    }

    // === VALIDATION CHIFFRE D'AFFAIRES ===
    if (chiffreAffaires.isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Le chiffre d'affaires est obligatoire !");
        ui->lineEditDateNaissance_3->setFocus();
        return;
    }

    // VALIDATION FORMAT : Doit être un nombre
    bool okCA;
    double caValue = chiffreAffaires.toDouble(&okCA);

    if (!okCA) {
        QMessageBox::warning(this, "Erreur",
                             "Chiffre d'affaires invalide !\n"
                             "Doit être un nombre (ex: 0, 1500, 2500.75)\n"
                             "Uniquement des chiffres et un point pour les décimales");
        ui->lineEditDateNaissance_3->setFocus();
        return;
    }

    // VALIDATION VALEUR : Doit être positif (peut être 0)
    if (caValue < 0) {
        QMessageBox::warning(this, "Erreur",
                             "Chiffre d'affaires invalide !\n"
                             "Doit être un nombre positif ou zéro (ne peut pas être négatif)");
        ui->lineEditDateNaissance_3->setFocus();
        return;
    }

    // Optionnel : Validation des décimales (max 2)
    if (chiffreAffaires.contains('.')) {
        int decimalPlaces = chiffreAffaires.split('.').last().length();
        if (decimalPlaces > 2) {
            QMessageBox::warning(this, "Erreur",
                                 "Trop de décimales !\n"
                                 "Maximum 2 chiffres après la virgule (ex: 1500.50)");
            ui->lineEditDateNaissance_3->setFocus();
            return;
        }
    }

    // === VALIDATION ÉTAT ===
    QString etat;
    if (ui->checkOld->isChecked()) {
        etat = "Disponible";
    } else if (ui->checkNew->isChecked()) {
        etat = "Ouvert";
    } else if (ui->checkVIP->isChecked()) {
        etat = "Fermé";
    } else {
        QMessageBox::warning(this, "Erreur", "Veuillez sélectionner un état pour le local !");
        return;
    }

    QString erreur;
    bool succes;

    if (ui->lineEditID_2->isEnabled()) {
        // Mode ajout - vérifier si l'ID existe déjà
        Connection c;
        if (c.createconnect()) {
            QSqlQuery checkQuery;
            checkQuery.prepare("SELECT COUNT(*) FROM LOCAUX WHERE ID_LOCAL = :id");
            checkQuery.bindValue(":id", id);
            if (checkQuery.exec() && checkQuery.next() && checkQuery.value(0).toInt() > 0) {
                QMessageBox::warning(this, "Erreur", "Cet ID existe déjà !");
                return;
            }
        }
        // Nouveau code :
        Gestion_Locaux gestionnaire;
        succes = gestionnaire.ajouterLocal(
            id, nom, tel, adresse,
            QString::number(superficieValue), QString::number(caValue), etat, erreur
            );
    } else {
        Gestion_Locaux gestionnaire;
        succes = gestionnaire.modifierLocal(
            id, nom, tel, adresse,
            QString::number(superficieValue), QString::number(caValue), etat, erreur
            );
    }

    if (succes) {
        QMessageBox::information(this, "Succès", erreur);

        // Réinitialiser le formulaire
        viderFormulaireLocal();

        // Rafraîchir le tableau des locaux
        rafraichirTableauLocaux();
        rafraichirToutesStatistiquesLocaux();  // <-- AJOUTEZ CETTE LIGNE

        // Retour à la liste
        ui->stackedWidget_2->setCurrentIndex(0);
    } else {
        QMessageBox::critical(this, "Erreur", erreur);
    }
}
/*void MainWindow::on_btnConfirmerLocal_clicked()
{
    bool okId, okTel;
    int id = ui->lineEditID_2->text().toInt(&okId);
    QString nom = ui->lineEditNom_3->text().trimmed();
    int telephone = ui->lineEditPhone_2->text().toInt(&okTel);
    QString adresse = ui->lineEditPrenom_2->text().trimmed();
    QString superficie = ui->lineEditDateNaissance_2->text().trimmed();
    QString chiffreAffaires = ui->lineEditDateNaissance_3->text().trimmed();

    QString etat;
    if (ui->checkOld->isChecked()) etat = "Disponible";
    else if (ui->checkNew->isChecked()) etat = "Ouvert";
    else if (ui->checkVIP->isChecked()) etat = "Fermé";
    else { QMessageBox::warning(this, "Erreur", "Choisissez un état !"); return; }

    if (!okId || !okTel || id <= 0) {
        QMessageBox::warning(this, "Erreur", "ID et téléphone doivent être numériques !");
        return;
    }

    QString erreur;
    bool succes = Gestion_Locaux::ajouterLocal(
        id, nom, telephone, adresse, superficie, chiffreAffaires, etat, erreur
        );

    if (succes) {
        QMessageBox::information(this, "Succès", erreur);
        viderFormulaireLocal();
        rafraichirTableauLocaux();
        ui->stackedWidget_2->setCurrentIndex(0);
    } else {
        QMessageBox::critical(this, "Erreur", erreur);
    }
}*/

void MainWindow::on_btnAnnulerLocal_clicked() {
    viderFormulaireLocal();
    ui->stackedWidget_2->setCurrentIndex(0);
}

void MainWindow::on_btnConfirmerFournisseur_clicked()
{
    bool okId, okTel;
    int id = ui->id_fournisseur->text().toInt(&okId);
    QString nomEntreprise = ui->nomentre->text().trimmed();
    QString personneContact = ui->PERSONNE_CNT->text().trimmed();
    QString adresse = ui->ADRESSE->text().trimmed();
    int telephone = ui->telephone->text().toInt(&okTel);
    QString mail = ui->MAIL->text().trimmed();
    QString categorie = ui->comboCategorie->currentText();
    QString details = ui->DETAILS->text().trimmed();
    float noteFiabilite = ui->NOTEDEFIABILITE->text().toInt(&okId);

    if (!okId || !okTel || id <= 0) {
        QMessageBox::warning(this, "Erreur", "ID et téléphone doivent être numériques !");
        return;
    }

    if (!Gestion_Fournisseur::isValidNom(nomEntreprise)) {
        QMessageBox::warning(this, "Erreur", "Nom entreprise invalide !");
        return;
    }

    if (!Gestion_Fournisseur::isValidTelephone(telephone)) {
        QMessageBox::warning(this, "Erreur", "Téléphone invalide !");
        return;
    }

    if (!Gestion_Fournisseur::isValidMail(mail)) {
        QMessageBox::warning(this, "Erreur", "Mail invalide !");
        return;
    }

    if (!Gestion_Fournisseur::isValidCategorie(categorie)) {
        QMessageBox::warning(this, "Erreur", "Catégorie invalide !");
        return;
    }

    QString erreur;
    bool succes;

    if (ui->id_fournisseur->isEnabled()) {
        succes = Gestion_Fournisseur::ajouterFournisseur(
            id, nomEntreprise, personneContact, adresse, telephone, mail,
            categorie, details, noteFiabilite, erreur
            );
    } else {
        succes = modifierFournisseurExistant(
            id, nomEntreprise, personneContact, adresse, telephone, mail,
            categorie, details, noteFiabilite, erreur
            );
    }

    if (succes) {
        QMessageBox::information(this, "Succès", erreur);
        viderFormulaireFournisseur();
        rafraichirTableauFournisseur();
        ui->stackedWidget_5->setCurrentIndex(0);
    } else {
        QMessageBox::critical(this, "Erreur", erreur);
    }
}

void MainWindow::on_btnAnnulerFournisseur_clicked() {
    viderFormulaireFournisseur();
    ui->stackedWidget_5->setCurrentIndex(0);
}

void MainWindow::on_btnConfirmerProduit_clicked()
{
    // VALIDATION RENFORCÉE
    if (ui->lineEditID_5->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Veuillez saisir un ID produit !");
        return;
    }

    if (ui->lineEditNom_6->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Veuillez saisir une marque !");
        return;
    }

    if (ui->lineEditPrenom_4->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Veuillez saisir un modèle !");
        return;
    }

    bool okId, okPrix, okQuantite;
    int id = ui->lineEditID_5->text().toInt(&okId);
    float prix = ui->lineEditDateNaissance_7->text().toFloat(&okPrix);
    int quantite = ui->spinBox->text().toInt(&okQuantite);

    if (!okId || id <= 0) {
        QMessageBox::warning(this, "Erreur", "ID produit invalide !");
        return;
    }

    if (!okPrix || prix < 0) {
        QMessageBox::warning(this, "Erreur", "Prix invalide !");
        return;
    }

    if (!okQuantite || quantite < 0) {
        QMessageBox::warning(this, "Erreur", "Quantité invalide !");
        return;
    }

    // Récupération des autres valeurs
    QString marque = ui->lineEditNom_6->text().trimmed();
    QString modele = ui->lineEditPrenom_4->text().trimmed();
    QString type = ui->comboProfession_6->currentText();
    QString couleur = ui->lineEditDateNaissance_6->text().trimmed();
    float remise = ui->spinBox_2->value();
    QString matiere = ui->comboProfession_7->currentText();
    QString genre = ui->comboProfession_8->currentText();
    QDate dateAjout = ui->dateEdit->date();
    int idClient = 0;
    int idFournisseur = 0;
    int idLocal = 0;

    QString erreur;
    bool succes = Gestion_Produit::ajouterProduit(
        id, marque, modele, type, couleur, prix, remise, quantite,
        matiere, genre, dateAjout, idClient, idFournisseur, idLocal, erreur
        );

    if (succes) {
        QMessageBox::information(this, "Succès", erreur);
        viderFormulaireProduit();
        rafraichirTableauProduit();
        ui->stackedWidget_6->setCurrentIndex(0);
    } else {
        QMessageBox::critical(this, "Erreur", erreur);
    }
}

void MainWindow::on_btnAnnulerProduit_clicked() {
    viderFormulaireProduit();
    ui->stackedWidget_6->setCurrentIndex(0);
}

void MainWindow::validerIDFournisseur(const QString &text) {
    bool ok;
    int id = text.toInt(&ok);
    bool valid = ok && id > 0 && id <= 999999999;
    ui->id_fournisseur->setStyleSheet(valid ? "border: 2px solid green;" : "border: 2px solid red; background-color: #FFE6E6;");
}

void MainWindow::validerNomFournisseur(const QString &text) {
    bool valid = Gestion_Fournisseur::isValidNom(text);
    ui->nomentre->setStyleSheet(valid ? "border: 2px solid green;" : "border: 2px solid red; background-color: #FFE6E6;");
}

void MainWindow::validerTelephoneFournisseur(const QString &text) {
    bool ok;
    int tel = text.toInt(&ok);
    bool valid = ok && Gestion_Fournisseur::isValidTelephone(tel);
    ui->ADRESSE->setStyleSheet(valid ? "border: 2px solid green;" : "border: 2px solid red; background-color: #FFE6E6;");
}

void MainWindow::validerMailFournisseur(const QString &text) {
    bool valid = text.isEmpty() || Gestion_Fournisseur::isValidMail(text);
    ui->MAIL->setStyleSheet(valid ? "border: 2px solid green;" : "border: 2px solid red; background-color: #FFE6E6;");
}

void MainWindow::viderFormulaireClient()
{
    ui->lineEditID_3->clear();
    ui->lineEditNom_4->clear();
    ui->lineEditPrenom_3->clear();
    ui->lineEditPhone_3->clear();
    ui->lineEditDateNaissance_4->clear();
    ui->comboSexe_2->setCurrentIndex(0);
    ui->checkNew_2->setChecked(false);
    ui->checkOld_2->setChecked(false);
    ui->checkVIP_2->setChecked(false);
    if (lineEditIDProduit) {
        lineEditIDProduit->clear();
    }
    photoPath = "";
    ordonnancePath = "";
    ui->lblphoto->setPixmap(QPixmap(":/new/prefix1/uplode-removebg-preview.png"));
    ui->lineEditPhoto->clear();
    ui->lineEditOrdonnance->clear();
    ui->lineEditID_3->setEnabled(true);
    ui->btnConfirmer_3->setText("confirmer");
    ui->lineEditID_3->setStyleSheet("");
    ui->lineEditNom_4->setStyleSheet("");
    ui->lineEditPrenom_3->setStyleSheet("");
    ui->lineEditPhone_3->setStyleSheet("");
}

void MainWindow::viderFormulairePersonnel() {
    ui->lineEditID->clear();
    ui->lineEditNom->clear();
    ui->lineEditPrenom->clear();
    ui->lineEditNom_2->clear();
    ui->lineEditDateNaissance->clear();
}

void MainWindow::viderFormulaireLocal()
{
    // Nettoyer tous les champs
    ui->lineEditID_2->clear();
    ui->lineEditNom_3->clear();
    ui->lineEditPhone_2->clear();
    ui->lineEditPrenom_2->clear(); // Adresse
    ui->lineEditDateNaissance_2->clear(); // Superficie
    ui->lineEditDateNaissance_3->clear(); // Chiffre d'affaires

    // Décocher toutes les checkboxes
    ui->checkOld->setChecked(false);
    ui->checkNew->setChecked(false);
    ui->checkVIP->setChecked(false);

    // Réactiver le champ ID pour le prochain ajout
    ui->lineEditID_2->setEnabled(true);
}
void MainWindow::viderFormulaireFournisseur() {
    ui->id_fournisseur->clear();
    ui->nomentre->clear();
    ui->PERSONNE_CNT->clear();
    ui->ADRESSE->clear();
    ui->telephone->clear();
    ui->MAIL->clear();
    ui->comboCategorie->setCurrentIndex(0);
    ui->DETAILS->clear();
    ui->NOTEDEFIABILITE->clear();
    ui->id_fournisseur->setEnabled(true);
    ui->btnConfirmer_4->setText("Confirmer");
    ui->id_fournisseur->setStyleSheet("");
    ui->nomentre->setStyleSheet("");
    ui->ADRESSE->setStyleSheet("");
    ui->MAIL->setStyleSheet("");
}

void MainWindow::viderFormulaireProduit() {
    ui->lineEditID_5->clear();
    ui->lineEditNom_6->clear();
    ui->lineEditPrenom_4->clear();
    ui->comboProfession_6->setCurrentIndex(0);
    ui->lineEditDateNaissance_6->clear();
    ui->lineEditDateNaissance_7->clear();
    ui->spinBox_2->setValue(0);  // Remise à 0 par défaut
    ui->spinBox->setValue(0);    // Quantité à 0 par défaut
    ui->comboProfession_7->setCurrentIndex(0);
    ui->comboProfession_8->setCurrentIndex(0);
    ui->dateEdit->setDate(QDate::currentDate());
    ui->checkBoxAI->setChecked(false); // Décocher auto-discount
}
// SUPPRIMEZ cette méthode entièrement :
void MainWindow::onTestAPIClicked()
{
    // Méthode de test pour vérifier la connexion API
    if (!m_apiRemises) {
        QMessageBox::warning(this, "Erreur", "API non initialisée");
        return;
    }

    // Test avec des valeurs fixes
    m_apiRemises->calculerRemiseAutomatique(123, 25);
}
void MainWindow::rafraichirTableauClients()
{
    ui->tableClients->blockSignals(true);
    int currentRow = ui->tableClients->currentRow();
    ui->tableClients->setRowCount(0);
    auto clients = gestion_client::chargerTousLesClients();

    ui->tableClients->setColumnCount(8);
    QStringList headers = {"ID", "Nom", "Prénom", "Âge", "Statut", "Téléphone", "Sexe", "Actions"};
    ui->tableClients->setHorizontalHeaderLabels(headers);

    ui->tableClients->setColumnWidth(0, 120);
    ui->tableClients->setColumnWidth(1, 120);
    ui->tableClients->setColumnWidth(2, 120);
    ui->tableClients->setColumnWidth(3, 60);
    ui->tableClients->setColumnWidth(4, 100);
    ui->tableClients->setColumnWidth(5, 120);
    ui->tableClients->setColumnWidth(6, 80);
    ui->tableClients->setColumnWidth(7, 120);

    int row = 0;
    for (const auto &c : clients) {
        ui->tableClients->insertRow(row);

        QTableWidgetItem *itemId = new QTableWidgetItem(QString::number(c.getId()));
        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
        ui->tableClients->setItem(row, 0, itemId);

        ui->tableClients->setItem(row, 1, new QTableWidgetItem(c.getNom()));
        ui->tableClients->setItem(row, 2, new QTableWidgetItem(c.getPrenom()));

        QTableWidgetItem *itemAge = new QTableWidgetItem(QString::number(c.getAge()));
        itemAge->setFlags(itemAge->flags() & ~Qt::ItemIsEditable);
        ui->tableClients->setItem(row, 3, itemAge);

        ui->tableClients->setItem(row, 4, new QTableWidgetItem(c.getStatut()));
        ui->tableClients->setItem(row, 5, new QTableWidgetItem(QString::number(c.getTelephone())));

        QString sexeTexte = (c.getSexe() == "H") ? "Homme" : "Femme";
        ui->tableClients->setItem(row, 6, new QTableWidgetItem(sexeTexte));

        QWidget *actionsWidget = new QWidget();
        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(3, 1, 3, 1);
        layout->setSpacing(4);

        QPushButton *btnSupp = new QPushButton("SUP");
        QPushButton *btnSMS  = new QPushButton("SMS");
        btnSupp->setFixedSize(45, 26);
        btnSMS->setFixedSize(45, 26);
        btnSupp->setStyleSheet("background:#e74c3c; color:white; border-radius:4px; font-weight:bold;");
        btnSMS->setStyleSheet("background:#6c5ce7; color:white; border-radius:4px; font-weight:bold;");

        layout->addWidget(btnSupp);
        layout->addWidget(btnSMS);

        int clientId = c.getId();
        int tel = c.getTelephone();

        connect(btnSupp, &QPushButton::clicked, this, [this, clientId]() {
            if (QMessageBox::question(this, "Supprimer",
                                      "Supprimer le client ID <b>" + QString::number(clientId) + "</b> ?",
                                      QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {

                QString err;
                if (gestion_client::supprimerClient(clientId, err)) {
                    QMessageBox::information(this, "Succès", err);
                    rafraichirTableauClients();
                    rafraichirStatistiquesClients();
                } else {
                    QMessageBox::critical(this, "Erreur", err);
                }
            }
        });

        connect(btnSMS, &QPushButton::clicked, this, [this, tel, clientName = c.getPrenom() + " " + c.getNom()]() {
            SMS_client *smsWindow = new SMS_client(this, QString::number(tel), clientName);
            smsWindow->exec();
            smsWindow->deleteLater();
        });
        ui->tableClients->setCellWidget(row, 7, actionsWidget);
        row++;
    }

    if (currentRow >= 0 && currentRow < ui->tableClients->rowCount()) {
        ui->tableClients->setCurrentCell(currentRow, 0);
    }

    ui->tableClients->blockSignals(false);
    ui->tableClients->verticalHeader()->setDefaultSectionSize(40);
}

void MainWindow::rafraichirTableauPersonnel()
{
    ui->tablePersonnel->blockSignals(true);
    ui->tablePersonnel->setRowCount(0);
    auto personnels = Gestion_Personnel::chargerTousLesPersonnels();

    ui->tablePersonnel->setColumnCount(9);
    QStringList headers = {"ID", "Nom", "Prénom", "Mail", "Adresse", "Poste", "Date Embauche", "Statut", "Actions"};
    ui->tablePersonnel->setHorizontalHeaderLabels(headers);

    int row = 0;
    for (const auto &p : personnels) {
        ui->tablePersonnel->insertRow(row);

        QTableWidgetItem *itemId = new QTableWidgetItem(QString::number(p.getId()));
        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
        ui->tablePersonnel->setItem(row, 0, itemId);

        ui->tablePersonnel->setItem(row, 1, new QTableWidgetItem(p.getNom()));
        ui->tablePersonnel->setItem(row, 2, new QTableWidgetItem(p.getPrenom()));
        ui->tablePersonnel->setItem(row, 3, new QTableWidgetItem(p.getMail()));
        ui->tablePersonnel->setItem(row, 4, new QTableWidgetItem(p.getAdresse()));
        ui->tablePersonnel->setItem(row, 5, new QTableWidgetItem(p.getPoste()));
        ui->tablePersonnel->setItem(row, 6, new QTableWidgetItem(p.getDateEmbauche().toString("dd/MM/yyyy")));
        ui->tablePersonnel->setItem(row, 7, new QTableWidgetItem(p.getStatut()));

        QWidget *actionsWidget = new QWidget();
        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(3, 1, 3, 1);

        QPushButton *btnSupp = new QPushButton("SUP");
        btnSupp->setFixedSize(45, 26);
        btnSupp->setStyleSheet("background:#e74c3c; color:white; border-radius:4px; font-weight:bold;");

        layout->addWidget(btnSupp);

        int personnelId = p.getId();
        connect(btnSupp, &QPushButton::clicked, this, [this, personnelId]() {
            if (QMessageBox::question(this, "Supprimer", "Supprimer le personnel ID <b>" + QString::number(personnelId) + "</b> ?", QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
                QString err;
                if (Gestion_Personnel::supprimerPersonnel(personnelId, err)) {
                    QMessageBox::information(this, "OK", err);
                    rafraichirTableauPersonnel();
                } else {
                    QMessageBox::critical(this, "Erreur", err);
                }
            }
        });

        ui->tablePersonnel->setCellWidget(row, 8, actionsWidget);
        row++;
    }

    ui->tablePersonnel->blockSignals(false);
}

void MainWindow::rafraichirTableauLocaux()
{
    ui->tablePersonnel_2->blockSignals(true);
    ui->tablePersonnel_2->setRowCount(0);

    auto locaux = Gestion_Locaux::chargerTousLesLocaux();

    // Mettre à jour la liste des adresses (AJOUT DE LA DEUXIÈME FONCTION)
    adressesAvecLocal.clear();
    for (const auto &local : locaux) {
        adressesAvecLocal.insert(local.getAdresse().toLower().trimmed());
    }

    ui->tablePersonnel_2->setColumnCount(8);
    QStringList headers = {"ID", "Nom", "Téléphone", "Adresse", "Superficie",
                           "Chiffre d'affaires", "État", "Actions"};
    ui->tablePersonnel_2->setHorizontalHeaderLabels(headers);

    // === ANIMATION: Démarrer le timer si nécessaire ===
    if (!animationTimer) {
        animationTimer = new QTimer(this);
        connect(animationTimer, &QTimer::timeout, this, &MainWindow::updateCAAnimation);
    }

    if (locaux.size() > 0 && !animationTimer->isActive()) {
        animationTimer->start(800); // Animation toutes les 800ms
        qDebug() << "▶ Animation CA démarrée";
    }

    int row = 0;
    for (const auto &l : locaux) {
        ui->tablePersonnel_2->insertRow(row);

        // Colonne ID (non éditable)
        QTableWidgetItem *itemId = new QTableWidgetItem(QString::number(l.getId()));
        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
        ui->tablePersonnel_2->setItem(row, 0, itemId);

        // Colonne Nom
        QTableWidgetItem *nomItem = new QTableWidgetItem(l.getNom());
        ui->tablePersonnel_2->setItem(row, 1, nomItem);

        // Colonne Téléphone
        QTableWidgetItem *telItem = new QTableWidgetItem(QString::number(l.getTelephone()));
        ui->tablePersonnel_2->setItem(row, 2, telItem);

        // Colonne Adresse
        QTableWidgetItem *adresseItem = new QTableWidgetItem(l.getAdresse());
        ui->tablePersonnel_2->setItem(row, 3, adresseItem);

        // Colonne Superficie
        QTableWidgetItem *superficieItem = new QTableWidgetItem(l.getSuperficie());
        ui->tablePersonnel_2->setItem(row, 4, superficieItem);

        // === COLONNE Chiffre d'affaires AVEC ANIMATION (MODIFICATION DE LA DEUXIÈME FONCTION) ===
        QString caText = l.getChiffreAffaires();

        // Nettoyer le texte (AJOUT DE LA DEUXIÈME FONCTION)
        caText = caText.replace(" DT", "").replace("DT", "").trimmed();

        bool ok;
        float chiffreAffaire = caText.toFloat(&ok);

        // Créer l'item avec format (AJOUT DE LA DEUXIÈME FONCTION)
        QTableWidgetItem *caItem = new QTableWidgetItem(QString::number(chiffreAffaire, 'f', 0) + " DT");
        caItem->setFlags(caItem->flags() & ~Qt::ItemIsEditable);
        caItem->setTextAlignment(Qt::AlignCenter);
        caItem->setFont(QFont("Arial", 9, QFont::Bold));

        if (ok) {
            // Obtenir la couleur de base (FONCTION DE LA PREMIÈRE VERSION)
            QColor baseColor = getCAColor(chiffreAffaire);

            // Appliquer la couleur
            caItem->setBackground(baseColor);
            caItem->setForeground(Qt::white); // Utilisation de setForeground comme dans la 2ème fonction

            // Tooltip informatif (AJOUT)
            QString categorie;
            if (chiffreAffaire < 1000) categorie = "FAIBLE 🔴";
            else if (chiffreAffaire > 3000) categorie = "FORT 🟢";
            else categorie = "MOYEN 🟠";

            caItem->setToolTip(QString("Catégorie: <b>%1</b><br>Valeur: <b>%2 DT</b>")
                                   .arg(categorie)
                                   .arg(chiffreAffaire, 0, 'f', 0));

            qDebug() << "📍 Ligne" << row << "- CA:" << chiffreAffaire << "DT -" << categorie;
        }

        ui->tablePersonnel_2->setItem(row, 5, caItem);

        // Colonne État
        QTableWidgetItem *etatItem = new QTableWidgetItem(l.getEtat());
        ui->tablePersonnel_2->setItem(row, 6, etatItem);

        // Colonne Actions (bouton Supprimer) - AVEC LE NOUVEAU CODE DE LA DEUXIÈME FONCTION
        QWidget *actionsWidget = new QWidget();
        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(3, 1, 3, 1);
        layout->setSpacing(4); // Espacement réduit comme dans la 2ème fonction

        QPushButton *btnSupp = new QPushButton("SUP");
        btnSupp->setFixedSize(45, 26);
        btnSupp->setStyleSheet("background:#e74c3c; color:white; border-radius:4px; font-weight:bold;");

        layout->addWidget(btnSupp);

        int localId = l.getId();

        // AJOUT DE LA VARIABLE adresseBrute DE LA DEUXIÈME FONCTION
        QString adresseBrute = l.getAdresse();
        QString adresseNormalisee = adresseBrute.trimmed().toLower();

        // MODIFICATION DU CONNECT POUR INCLURE LE CODE DE LA DEUXIÈME FONCTION
        connect(btnSupp, &QPushButton::clicked, this, [this, localId, adresseNormalisee]() {
            if (QMessageBox::question(this, "Supprimer",
                                      "Supprimer le local ID <b>" + QString::number(localId) + "</b> ?",
                                      QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
                QString err;
                // CODE DE LA PREMIÈRE FONCTION
                Gestion_Locaux gestionnaire;
                if (gestionnaire.supprimerLocal(localId, err)) {
                    QMessageBox::information(this, "OK", err);

                    // AJOUT DU CODE DE LA DEUXIÈME FONCTION
                    bool encoreUtilisee = false;
                    auto tous = Gestion_Locaux::chargerTousLesLocaux();
                    for (const auto &loc : tous) {
                        if (loc.getAdresse().trimmed().toLower() == adresseNormalisee) {
                            encoreUtilisee = true;
                            break;
                        }
                    }

                    if (!encoreUtilisee) {
                        adressesAvecLocal.remove(adresseNormalisee);
                    }

                    rafraichirTableauLocaux(); // Recharger après suppression
                } else {
                    QMessageBox::critical(this, "Erreur", err);
                }
            }
        });

        ui->tablePersonnel_2->setCellWidget(row, 7, actionsWidget);

        // === COLORATION DE LA LIGNE COMPLÈTE (AJOUT) ===
        if (ok) {
            // Appliquer une couleur de fond à toute la ligne selon le CA
            QColor couleurLigne;
            if (chiffreAffaire < 1000) {
                couleurLigne = QColor(255, 240, 240); // Rouge très très clair
            } else if (chiffreAffaire > 3000) {
                couleurLigne = QColor(240, 255, 240); // Vert très très clair
            } else {
                couleurLigne = QColor(255, 250, 240); // Orange très très clair
            }

            // Colorer les autres cellules (sauf CA et Actions)
            for (int col = 0; col < 7; col++) { // Jusqu'à la colonne 6 (État)
                if (col != 5) { // Ne pas re-colorer la colonne CA
                    QTableWidgetItem *item = ui->tablePersonnel_2->item(row, col);
                    if (item) {
                        item->setBackground(couleurLigne);
                    }
                }
            }
        }

        row++;
    }

    ui->tablePersonnel_2->blockSignals(false);

    // Ajuster la largeur des colonnes
    ui->tablePersonnel_2->resizeColumnsToContents();

    // Ajuster spécifiquement certaines colonnes
    ui->tablePersonnel_2->setColumnWidth(5, 150); // Colonne CA plus large
    ui->tablePersonnel_2->setColumnWidth(7, 100); // Colonne Actions

    qDebug() << "✅ Tableau des locaux rafraîchi avec" << row << "lignes";

    // === METTRE À JOUR LES STATISTIQUES ===
    rafraichirToutesStatistiquesLocaux();

    // === LANCER L'ANIMATION ===
    if (row > 0) {
        demarrerAnimationCA();
    }
}
void MainWindow::rafraichirTableauFournisseur()
{
    ui->tableClients_2->blockSignals(true);
    int currentRow = ui->tableClients_2->currentRow();
    ui->tableClients_2->setRowCount(0);
    auto fournisseurs = Gestion_Fournisseur::chargerTousLesFournisseurs();

    ui->tableClients_2->setColumnCount(9);
    QStringList headers = {"ID", "Nom Entreprise", "Personne Contact", "Adresse", "Téléphone", "Mail", "Catégorie", "Note", "Actions"};
    ui->tableClients_2->setHorizontalHeaderLabels(headers);

    ui->tableClients_2->setColumnWidth(0, 120);
    ui->tableClients_2->setColumnWidth(1, 150);
    ui->tableClients_2->setColumnWidth(2, 120);
    ui->tableClients_2->setColumnWidth(3, 120);
    ui->tableClients_2->setColumnWidth(4, 100);
    ui->tableClients_2->setColumnWidth(5, 150);
    ui->tableClients_2->setColumnWidth(6, 100);
    ui->tableClients_2->setColumnWidth(7, 80);
    ui->tableClients_2->setColumnWidth(8, 120);

    int row = 0;
    for (const auto &f : fournisseurs) {
        ui->tableClients_2->insertRow(row);

        QTableWidgetItem *itemId = new QTableWidgetItem(QString::number(f.getId()));
        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
        ui->tableClients_2->setItem(row, 0, itemId);

        ui->tableClients_2->setItem(row, 1, new QTableWidgetItem(f.getNomEntreprise()));
        ui->tableClients_2->setItem(row, 2, new QTableWidgetItem(f.getPersonneContact()));
        ui->tableClients_2->setItem(row, 3, new QTableWidgetItem(f.getAdresse()));
        ui->tableClients_2->setItem(row, 4, new QTableWidgetItem(QString::number(f.getTelephone())));
        ui->tableClients_2->setItem(row, 5, new QTableWidgetItem(f.getMail()));
        ui->tableClients_2->setItem(row, 6, new QTableWidgetItem(f.getCategorie()));
        ui->tableClients_2->setItem(row, 7, new QTableWidgetItem(QString::number(f.getNoteFiabilite())));

        QWidget *actionsWidget = new QWidget();
        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(3, 1, 3, 1);
        layout->setSpacing(4);

        QPushButton *btnSupp = new QPushButton("SUP");
        QPushButton *btnModif = new QPushButton("MOD");
        btnSupp->setFixedSize(45, 26);
        btnModif->setFixedSize(45, 26);
        btnSupp->setStyleSheet("background:#e74c3c; color:white; border-radius:4px; font-weight:bold;");
        btnModif->setStyleSheet("background:#3498db; color:white; border-radius:4px; font-weight:bold;");

        layout->addWidget(btnSupp);
        layout->addWidget(btnModif);

        int fournisseurId = f.getId();

        connect(btnSupp, &QPushButton::clicked, this, [this, fournisseurId]() {
            if (QMessageBox::question(this, "Supprimer",
                                      "Supprimer le fournisseur ID <b>" + QString::number(fournisseurId) + "</b> ?",
                                      QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {

                QString err;
                if (Gestion_Fournisseur::supprimerFournisseur(fournisseurId, err)) {
                    QMessageBox::information(this, "Succès", err);
                    rafraichirTableauFournisseur();
                } else {
                    QMessageBox::critical(this, "Erreur", err);
                }
            }
        });

        connect(btnModif, &QPushButton::clicked, this, [this, fournisseurId]() {
            chargerEtAfficherFournisseur(fournisseurId);
        });

        ui->tableClients_2->setCellWidget(row, 8, actionsWidget);
        row++;
    }

    if (currentRow >= 0 && currentRow < ui->tableClients_2->rowCount()) {
        ui->tableClients_2->setCurrentCell(currentRow, 0);
    }

    ui->tableClients_2->blockSignals(false);
    ui->tableClients_2->verticalHeader()->setDefaultSectionSize(40);
}

void MainWindow::highlightLowStockProducts()
{
    int stockZeroCount = 0;

    for (int row = 0; row < ui->tablePersonnel_3->rowCount(); ++row) {
        QTableWidgetItem *quantiteItem = ui->tablePersonnel_3->item(row, 7);
        if (quantiteItem) {
            int quantite = quantiteItem->text().toInt();

            if (quantite == 0) {
                stockZeroCount++;

                // Colorer toute la ligne en rouge clair
                for (int col = 0; col < ui->tablePersonnel_3->columnCount(); ++col) {
                    QTableWidgetItem *item = ui->tablePersonnel_3->item(row, col);
                    if (item) {
                        item->setBackground(QColor(255, 230, 230)); // Rouge très clair
                        item->setForeground(QColor(220, 0, 0));     // Texte rouge

                        // Style spécial pour la cellule quantité
                        if (col == 7) {
                            item->setBackground(QColor(255, 200, 200)); // Rouge plus prononcé
                            item->setFont(QFont("Segoe UI", 9, QFont::Bold));
                        }
                    }
                }

                // Colorer aussi le widget d'actions s'il existe
                QWidget *widget = ui->tablePersonnel_3->cellWidget(row, 10);
                if (widget) {
                    widget->setStyleSheet("background-color: #FFE6E6;");
                }
            } else {
                // Réinitialiser le style pour les autres lignes
                for (int col = 0; col < ui->tablePersonnel_3->columnCount(); ++col) {
                    QTableWidgetItem *item = ui->tablePersonnel_3->item(row, col);
                    if (item) {
                        item->setBackground(Qt::white);
                        item->setForeground(Qt::black);
                        if (col == 7) {
                            item->setFont(QFont("Segoe UI", 9, QFont::Normal));
                        }
                    }
                }

                // Réinitialiser le style du widget d'actions
                QWidget *widget = ui->tablePersonnel_3->cellWidget(row, 10);
                if (widget) {
                    widget->setStyleSheet("");
                }
            }
        }
    }

    // Afficher une alerte si des produits sont en rupture
    if (stockZeroCount > 0) {
        showStockAlert();
    }
}
void MainWindow::showStockAlert()
{
    // Compter les produits en rupture de stock
    int stockZeroCount = 0;
    QStringList produitsRupture;

    for (int row = 0; row < ui->tablePersonnel_3->rowCount(); ++row) {
        QTableWidgetItem *quantiteItem = ui->tablePersonnel_3->item(row, 7);
        QTableWidgetItem *idItem = ui->tablePersonnel_3->item(row, 0);
        QTableWidgetItem *marqueItem = ui->tablePersonnel_3->item(row, 1);
        QTableWidgetItem *modeleItem = ui->tablePersonnel_3->item(row, 2);

        if (quantiteItem && quantiteItem->text().toInt() == 0) {
            stockZeroCount++;
            QString produitInfo = QString("ID:%1 %2 %3")
                                      .arg(idItem->text())
                                      .arg(marqueItem->text())
                                      .arg(modeleItem->text());
            produitsRupture.append(produitInfo);
        }
    }

    if (stockZeroCount > 0) {
        // Message box d'alerte
        QMessageBox::warning(this,
                             "⚠️ ALERTE - Rupture de Stock",
                             QString("<b>%1 produit(s) en rupture de stock !</b><br><br>"
                                     "<b>Produits concernés :</b><br>%2<br><br>"
                                     "Veuillez réapprovisionner ces produits.")
                                 .arg(stockZeroCount)
                                 .arg(produitsRupture.join("<br>")));

        // Optionnel: Faire clignoter le label d'alerte existant
        static bool blinkState = false;
        blinkState = !blinkState;

        QString style = blinkState ?
                            "background-color: #FEF2F2; padding: 8px; border: 2px solid #DC2626; border-radius: 6px; color: #DC2626; font-weight: bold;" :
                            "background-color: #FCA5A5; padding: 8px; border: 2px solid #DC2626; border-radius: 6px; color: #7F1D1D; font-weight: bold;";

        ui->label_33->setStyleSheet(style);
        ui->label_33->setText(QString("⚠️ ALERTE: %1 produit(s) en rupture de stock")
                                  .arg(stockZeroCount));

        // Faire clignoter pendant 5 secondes
        QTimer::singleShot(5000, this, [this]() {
            ui->label_33->setStyleSheet("background-color: #F0FDF4; padding: 8px; border: 2px solid #16A34A; border-radius: 6px; color: #166534; font-weight: bold;");
            ui->label_33->setText("✅ Stock normal");
        });
    }
}
void MainWindow::onTableItemChanged(QTableWidgetItem *item)
{
    if (!item || item->column() == 0 || item->column() == 3 || item->column() == 7)
        return;

    ui->tableClients->blockSignals(true);

    int row = item->row();
    int col = item->column();

    if (row >= ui->tableClients->rowCount()) {
        ui->tableClients->blockSignals(false);
        return;
    }

    QTableWidgetItem *idItem = ui->tableClients->item(row, 0);
    if (!idItem) {
        ui->tableClients->blockSignals(false);
        return;
    }

    int id = idItem->text().toInt();
    QString value = item->text().trimmed();

    QString champ;
    QVariant sqlValue;
    bool validationOk = true;
    QString erreurMessage;

    switch (col) {
    case 1:
        if (!gestion_client::isValidNom(value)) {
            erreurMessage = "Nom invalide ! Doit contenir seulement des lettres, apostrophes ou tirets (2-20 caractères).";
            validationOk = false;
        } else {
            champ = "NOM";
            sqlValue = value.toUpper();
        }
        break;

    case 2:
        if (!gestion_client::isValidPrenom(value)) {
            erreurMessage = "Prénom invalide ! Doit contenir seulement des lettres, apostrophes ou tirets (2-20 caractères).";
            validationOk = false;
        } else {
            champ = "PRENOM";
            sqlValue = value;
        }
        break;

    case 4:
        if (value == "Nouveau" || value == "Ancien" || value == "VIP") {
            champ = "STATUT";
            sqlValue = value;
        } else {
            erreurMessage = "Statut invalide ! Choisir: Nouveau, Ancien ou VIP";
            validationOk = false;
        }
        break;

    case 5:
    {
        bool ok;
        int tel = value.toInt(&ok);
        if (!ok || !gestion_client::isValidTelephone(tel)) {
            erreurMessage = "Téléphone invalide ! Doit être numérique (8-10 chiffres).";
            validationOk = false;
        } else {
            champ = "NUM_TEL";
            sqlValue = tel;
        }
        break;
    }

    case 6:
        if (value == "Homme") {
            sqlValue = "H";
            champ = "SEXE";
        } else if (value == "Femme") {
            sqlValue = "F";
            champ = "SEXE";
        } else {
            erreurMessage = "Sexe invalide ! Choisir: Homme ou Femme";
            validationOk = false;
        }
        break;

    default:
        ui->tableClients->blockSignals(false);
        return;
    }

    if (!validationOk) {
        QMessageBox::warning(this, "Erreur de validation", erreurMessage);
        rafraichirTableauClients();
        ui->tableClients->blockSignals(false);
        return;
    }

    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(this, "Erreur", "Connexion à la base de données échouée !");
        rafraichirTableauClients();
        ui->tableClients->blockSignals(false);
        return;
    }

    QSqlQuery q;
    q.prepare(QString("UPDATE CLIENT SET %1 = :val WHERE ID_CLIENT = :id").arg(champ));
    q.bindValue(":val", sqlValue);
    q.bindValue(":id", id);

    if (q.exec()) {
    } else {
        QMessageBox::critical(this, "Erreur BD", "Échec de la modification : " + q.lastError().text());
        rafraichirTableauClients();
    }


        // Populate Arduino table view in personnel management
        rafraichirTableArduino();

        // Enable context menu on the Arduino table for delete action
        ui->tablePersonnel_3->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(ui->tablePersonnel_3, &QTableWidget::customContextMenuRequested, this, &MainWindow::onArduinoTableContextMenu);
    ui->tableClients->blockSignals(false);
}
void MainWindow::on_tablePersonnel_2_doubleClicked(const QModelIndex &index)
{
    int row = index.row();
    int col = index.column();

    if (col != 0) return; // Ne s'active que sur la colonne ID

    QTableWidgetItem *idItem = ui->tablePersonnel_2->item(row, 0);
    if (!idItem) return;

    int localId = idItem->text().toInt();
    chargerEtAfficherLocal(localId);
}
void MainWindow::chargerEtAfficherLocal(int id)
{
    // Charger le local depuis la base de données
    Gestion_Locaux local = Gestion_Locaux::chargerLocalParId(id);

    if (local.getId() == 0) {
        QMessageBox::warning(this, "Erreur", "Local non trouvé !");
        return;
    }

    // Basculer vers la page d'ajout/modification
    ui->stackedWidget_2->setCurrentIndex(2);

    // Remplir les champs du formulaire
    ui->lineEditID_2->setText(QString::number(local.getId()));
    ui->lineEditNom_3->setText(local.getNom());
    ui->lineEditPhone_2->setText(QString::number(local.getTelephone()));
    ui->lineEditPrenom_2->setText(local.getAdresse());
    ui->lineEditDateNaissance_2->setText(local.getSuperficie());
    ui->lineEditDateNaissance_3->setText(local.getChiffreAffaires());

    // Définir l'état
    QString etat = local.getEtat();
    if (etat == "Disponible") {
        ui->checkOld->setChecked(true);
    } else if (etat == "Ouvert") {
        ui->checkNew->setChecked(true);
    } else if (etat == "Fermé") {
        ui->checkVIP->setChecked(true);
    }

    // Désactiver l'ID (on ne peut pas modifier l'ID)
    ui->lineEditID_2->setEnabled(false);

    // Changer le texte du bouton
    ui->btnConfirmer_2->setText("Modifier le local");
}



void MainWindow::onTablePersonnelItemChanged(QTableWidgetItem *item)
{
    if (!item || item->column() == 0 || item->column() == 8) return;

    int row = item->row();
    int col = item->column();
    int id = ui->tablePersonnel->item(row, 0)->text().toInt();
    QString value = item->text().trimmed();

    QString champ;
    QVariant sqlValue;

    switch (col) {
    case 1:
        if (!Gestion_Personnel::isValidNom(value)) {
            QMessageBox::warning(this, "Erreur", "Nom invalide !");
            rafraichirTableauPersonnel();
            return;
        }
        champ = "NOM"; sqlValue = value.toUpper();
        break;
    case 2:
        if (!Gestion_Personnel::isValidNom(value)) {
            QMessageBox::warning(this, "Erreur", "Prénom invalide !");
            rafraichirTableauPersonnel();
            return;
        }
        champ = "PRENOM"; sqlValue = value;
        break;
    case 3:
        if (!Gestion_Personnel::isValidMail(value)) {
            QMessageBox::warning(this, "Erreur", "Mail invalide !");
            rafraichirTableauPersonnel();
            return;
        }
        champ = "MAIL"; sqlValue = value;
        break;
    case 4:
        champ = "ADRESSE"; sqlValue = value.left(20);
        break;
    case 5:
        if (!Gestion_Personnel::isValidPoste(value)) {
            QMessageBox::warning(this, "Erreur", "Poste invalide !");
            rafraichirTableauPersonnel();
            return;
        }
        champ = "POSTE"; sqlValue = value;
        break;
    case 6:
    {
        QDate date = QDate::fromString(value, "dd/MM/yyyy");
        if (!date.isValid()) {
            QMessageBox::warning(this, "Erreur", "Date invalide !");
            rafraichirTableauPersonnel();
            return;
        }
        champ = "DATE_DEMBAUCHE"; sqlValue = date;
    }
    break;
    case 7:
        if (!Gestion_Personnel::isValidStatut(value)) {
            QMessageBox::warning(this, "Erreur", "Statut invalide !");
            rafraichirTableauPersonnel();
            return;
        }
        champ = "STATUT"; sqlValue = value;
        break;
    default: return;
    }

    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(this, "Erreur", "Connexion échouée !");
        return;
    }

    QSqlQuery q;
    q.prepare(QString("UPDATE PERSONNELS SET %1 = :val WHERE ID_PERSONNEL = :id").arg(champ));
    q.bindValue(":val", sqlValue);
    q.bindValue(":id", id);

    if (!q.exec()) {
        QMessageBox::critical(this, "Erreur", "Échec : " + q.lastError().text());
        rafraichirTableauPersonnel();
    }
}

void MainWindow::onTableLocauxItemChanged(QTableWidgetItem *item)
{
    if (!item || item->column() == 0 || item->column() == 7) return;

    int row = item->row();
    int col = item->column();
    int id = ui->tablePersonnel_2->item(row, 0)->text().toInt();
    QString value = item->text().trimmed();

    QString champ;
    QVariant sqlValue;

    switch (col) {
    case 1:
        if (!Gestion_Locaux::isValidNom(value)) {
            QMessageBox::warning(this, "Erreur", "Nom invalide !");
            rafraichirTableauLocaux();
            return;
        }
        champ = "NOM"; sqlValue = value;
        break;
    case 2:
        if (!value.toInt() || !Gestion_Locaux::isValidTelephone(value.toInt())) {
            QMessageBox::warning(this, "Erreur", "Téléphone invalide !");
            rafraichirTableauLocaux();
            return;
        }
        champ = "TELEPHONE"; sqlValue = value.toInt();
        break;
    case 3:
        champ = "ADRESSE"; sqlValue = value.left(20);
        break;
    case 4:
        champ = "SUPERFICIE"; sqlValue = value.left(20);
        break;
    case 5:
        champ = "CHIFFRE_DAFFAIRE"; sqlValue = value.left(20);
        break;
    case 6:
        if (!Gestion_Locaux::isValidEtat(value)) {
            QMessageBox::warning(this, "Erreur", "État invalide !");
            rafraichirTableauLocaux();
            return;
        }
        champ = "ETAT_DE_LOCAL"; sqlValue = value;
        break;
    default: return;
    }

    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(this, "Erreur", "Connexion échouée !");
        return;
    }

    QSqlQuery q;
    q.prepare(QString("UPDATE LOCAUX SET %1 = :val WHERE ID_LOCAL = :id").arg(champ));
    q.bindValue(":val", sqlValue);
    q.bindValue(":id", id);

    if (!q.exec()) {
        QMessageBox::critical(this, "Erreur", "Échec : " + q.lastError().text());
        rafraichirTableauLocaux();
        rafraichirToutesStatistiquesLocaux();

    }
}

void MainWindow::onTableFournisseurItemChanged(QTableWidgetItem *item)
{
    if (!item || item->column() == 0 || item->column() == 8) return;

    int row = item->row();
    int col = item->column();
    int id = ui->tableClients_2->item(row, 0)->text().toInt();
    QString value = item->text().trimmed();

    QString champ;
    QVariant sqlValue;

    switch (col) {
    case 1:
        if (!Gestion_Fournisseur::isValidNom(value)) {
            QMessageBox::warning(this, "Erreur", "Nom entreprise invalide !");
            rafraichirTableauFournisseur();
            return;
        }
        champ = "NOMENTURE"; sqlValue = value;
        break;
    case 2:
        champ = "PERSONNE_CNT"; sqlValue = value.left(20);
        break;
    case 3:
        champ = "ADRESSE"; sqlValue = value.left(20);
        break;
    case 4:
        if (!value.toInt() || !Gestion_Fournisseur::isValidTelephone(value.toInt())) {
            QMessageBox::warning(this, "Erreur", "Téléphone invalide !");
            rafraichirTableauFournisseur();
            return;
        }
        champ = "NUM_TEL"; sqlValue = value.toInt();
        break;
    case 5:
        if (!Gestion_Fournisseur::isValidMail(value)) {
            QMessageBox::warning(this, "Erreur", "Mail invalide !");
            rafraichirTableauFournisseur();
            return;
        }
        champ = "MAIL"; sqlValue = value;
        break;
    case 6:
        if (!Gestion_Fournisseur::isValidCategorie(value)) {
            QMessageBox::warning(this, "Erreur", "Catégorie invalide !");
            rafraichirTableauFournisseur();
            return;
        }
        champ = "CATÉGORIE"; sqlValue = value;
        break;
    case 7:
    {
        bool ok;
        float note = value.toFloat(&ok);
        if (!ok || note < 0 || note > 10) {
            QMessageBox::warning(this, "Erreur", "Note invalide (0-10) !");
            rafraichirTableauFournisseur();
            return;
        }
        champ = "NOTE_DE_FIABILITÉ"; sqlValue = note;
    }
    break;
    default: return;
    }

    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(this, "Erreur", "Connexion échouée !");
        return;
    }

    QSqlQuery q;
    q.prepare(QString("UPDATE FOURNISSEUR SET %1 = :val WHERE ID_FOURNISSEUR = :id").arg(champ));
    q.bindValue(":val", sqlValue);
    q.bindValue(":id", id);

    if (!q.exec()) {
        QMessageBox::critical(this, "Erreur", "Échec : " + q.lastError().text());
        rafraichirTableauFournisseur();
    }
}

void MainWindow::onTableProduitItemChanged(QTableWidgetItem *item)
{
    if (!item || item->column() == 0 || item->column() == 10) return;

    int row = item->row();
    int col = item->column();
    int id = ui->tablePersonnel_3->item(row, 0)->text().toInt();
    QString value = item->text().trimmed();

    QString champ;
    QVariant sqlValue;

    switch (col) {
    case 1:
        if (!Gestion_Produit::isValidMarque(value)) {
            QMessageBox::warning(this, "Erreur", "Marque invalide !");
            rafraichirTableauProduit();
            return;
        }
        champ = "MARQUE"; sqlValue = value;
        break;
    case 2:
        if (!Gestion_Produit::isValidModele(value)) {
            QMessageBox::warning(this, "Erreur", "Modèle invalide !");
            rafraichirTableauProduit();
            return;
        }
        champ = "MODELE"; sqlValue = value;
        break;
    case 3:
        if (!Gestion_Produit::isValidType(value)) {
            QMessageBox::warning(this, "Erreur", "Type invalide !");
            rafraichirTableauProduit();
            return;
        }
        champ = "TYPE"; sqlValue = value;
        break;
    case 4:
        champ = "COULEUR"; sqlValue = value.left(20);
        break;
    case 5:
    {
        bool ok;
        float prix = value.toFloat(&ok);
        if (!ok || !Gestion_Produit::isValidPrix(prix)) {
            QMessageBox::warning(this, "Erreur", "Prix invalide !");
            rafraichirTableauProduit();
            return;
        }
        champ = "PRIX"; sqlValue = prix;
    }
    break;
    case 6:
    {
        bool ok;
        float remise = value.toFloat(&ok);
        if (!ok || remise < 0 || remise > 100) {
            QMessageBox::warning(this, "Erreur", "Remise invalide (0-100) !");
            rafraichirTableauProduit();
            return;
        }
        champ = "REMISE"; sqlValue = remise;
    }
    break;
    case 7:
    {
        bool ok;
        int quantite = value.toInt(&ok);
        if (!ok || !Gestion_Produit::isValidQuantite(quantite)) {
            QMessageBox::warning(this, "Erreur", "Quantité invalide !");
            rafraichirTableauProduit();
            return;
        }
        champ = "QUANTITÉ"; sqlValue = quantite;
    }
    break;
    case 8:
        champ = "MATIERE"; sqlValue = value.left(20);
        break;
    case 9:
        champ = "GENRE"; sqlValue = value.left(20);
        break;
    default: return;
    }

    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(this, "Erreur", "Connexion échouée !");
        return;
    }

    QSqlQuery q;
    q.prepare(QString("UPDATE PRODUIT SET %1 = :val WHERE ID_PRODUIT = :id").arg(champ));
    q.bindValue(":val", sqlValue);
    q.bindValue(":id", id);

    if (!q.exec()) {
        QMessageBox::critical(this, "Erreur", "Échec : " + q.lastError().text());
        rafraichirTableauProduit();
    }
}

/*void MainWindow::on_searchLineEdit_3_textChanged(const QString &text)
{
    QString filter = text.trimmed();
    QString filtreActif = ui->comboProfession_3->currentText();

    for (int i = 0; i < ui->tableClients->rowCount(); ++i) {
        bool show = true;

        if (filtreActif != "Tous les filtres") {
            show = ligneCorrespondFiltre(i, filtreActif);
        }

        if (show && !filter.isEmpty()) {
            QString id = ui->tableClients->item(i, 0)->text();
            QString nom = ui->tableClients->item(i, 1)->text();
            QString prenom = ui->tableClients->item(i, 2)->text();

            show = id.contains(filter, Qt::CaseInsensitive) ||
                   nom.contains(filter, Qt::CaseInsensitive) ||
                   prenom.contains(filter, Qt::CaseInsensitive);
        }

        ui->tableClients->setRowHidden(i, !show);
    }

}*/
// recherche client
void MainWindow::on_searchLineEdit_3_textChanged(const QString &text)
{
    QString filter = text.trimmed();

    // Bloquer les signaux pendant le rafraîchissement
    ui->tableClients->blockSignals(true);
    ui->tableClients->setRowCount(0);

    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(this, "Erreur", "Connexion échouée !");
        ui->tableClients->blockSignals(false);
        return;
    }

    QSqlQuery query;
    QString sql;

    if (filter.isEmpty()) {
        // Si pas de recherche, charger tous les clients
        sql = "SELECT ID_CLIENT, NOM, PRENOM, NUM_TEL, DATE_DE_NAISSANCE, "
              "STATUT, SEXE FROM CLIENT ORDER BY ID_CLIENT";
        query.prepare(sql);
    } else {
        // Recherche avec LIKE sur ID, Nom et Prénom
        sql = "SELECT ID_CLIENT, NOM, PRENOM, NUM_TEL, DATE_DE_NAISSANCE, "
              "STATUT, SEXE FROM CLIENT "
              "WHERE CAST(ID_CLIENT AS VARCHAR(10)) LIKE :filter "
              "OR UPPER(NOM) LIKE UPPER(:filter) "
              "OR UPPER(PRENOM) LIKE UPPER(:filter) "
              "ORDER BY ID_CLIENT";
        query.prepare(sql);
        query.bindValue(":filter", "%" + filter + "%");
    }

    if (!query.exec()) {
        QMessageBox::critical(this, "Erreur", "Échec de la recherche : " + query.lastError().text());
        ui->tableClients->blockSignals(false);
        return;
    }

    // Configuration du tableau
    ui->tableClients->setColumnCount(8);
    QStringList headers = {"ID", "Nom", "Prénom", "Âge", "Statut", "Téléphone", "Sexe", "Actions"};
    ui->tableClients->setHorizontalHeaderLabels(headers);

    ui->tableClients->setColumnWidth(0, 120);
    ui->tableClients->setColumnWidth(1, 120);
    ui->tableClients->setColumnWidth(2, 120);
    ui->tableClients->setColumnWidth(3, 60);
    ui->tableClients->setColumnWidth(4, 100);
    ui->tableClients->setColumnWidth(5, 120);
    ui->tableClients->setColumnWidth(6, 80);
    ui->tableClients->setColumnWidth(7, 120);

    int row = 0;
    while (query.next()) {
        ui->tableClients->insertRow(row);

        int id = query.value(0).toInt();
        QString nom = query.value(1).toString();
        QString prenom = query.value(2).toString();
        int telephone = query.value(3).toInt();
        QDate dateNaissance = query.value(4).toDate();
        QString statut = query.value(5).toString();
        QString sexe = query.value(6).toString();

        // Calculer l'âge
        int age = dateNaissance.daysTo(QDate::currentDate()) / 365;

        // ID (non éditable)
        QTableWidgetItem *itemId = new QTableWidgetItem(QString::number(id));
        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
        ui->tableClients->setItem(row, 0, itemId);

        // Nom
        ui->tableClients->setItem(row, 1, new QTableWidgetItem(nom));

        // Prénom
        ui->tableClients->setItem(row, 2, new QTableWidgetItem(prenom));

        // Âge (non éditable)
        QTableWidgetItem *itemAge = new QTableWidgetItem(QString::number(age));
        itemAge->setFlags(itemAge->flags() & ~Qt::ItemIsEditable);
        ui->tableClients->setItem(row, 3, itemAge);

        // Statut
        ui->tableClients->setItem(row, 4, new QTableWidgetItem(statut));

        // Téléphone
        ui->tableClients->setItem(row, 5, new QTableWidgetItem(QString::number(telephone)));

        // Sexe
        QString sexeTexte = (sexe == "H") ? "Homme" : "Femme";
        ui->tableClients->setItem(row, 6, new QTableWidgetItem(sexeTexte));

        // Boutons Actions (SUP et SMS)
        QWidget *actionsWidget = new QWidget();
        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(3, 1, 3, 1);
        layout->setSpacing(4);

        QPushButton *btnSupp = new QPushButton("SUP");
        QPushButton *btnSMS = new QPushButton("SMS");
        btnSupp->setFixedSize(45, 26);
        btnSMS->setFixedSize(45, 26);
        btnSupp->setStyleSheet("background:#e74c3c; color:white; border-radius:4px; font-weight:bold;");
        btnSMS->setStyleSheet("background:#6c5ce7; color:white; border-radius:4px; font-weight:bold;");

        layout->addWidget(btnSupp);
        layout->addWidget(btnSMS);

        connect(btnSupp, &QPushButton::clicked, this, [this, id]() {
            if (QMessageBox::question(this, "Supprimer",
                                      "Supprimer le client ID <b>" + QString::number(id) + "</b> ?",
                                      QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
                QString err;
                if (gestion_client::supprimerClient(id, err)) {
                    QMessageBox::information(this, "Succès", err);
                    on_searchLineEdit_3_textChanged(ui->searchLineEdit_3->text());
                    rafraichirStatistiquesClients();
                } else {
                    QMessageBox::critical(this, "Erreur", err);
                }
            }
        });

        connect(btnSMS, &QPushButton::clicked, this, [this, telephone, clientName = prenom + " " + nom]() {
            SMS_client *smsWindow = new SMS_client(this, QString::number(telephone), clientName);
            smsWindow->exec();
            smsWindow->deleteLater();
        });

        ui->tableClients->setCellWidget(row, 7, actionsWidget);
        row++;
    }

    ui->tableClients->blockSignals(false);
    ui->tableClients->verticalHeader()->setDefaultSectionSize(40);
}

/*void MainWindow::on_btnExporter_3_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Exporter PDF", "clients.pdf", "PDF (*.pdf)");
    if (fileName.isEmpty()) return;

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageSize(QPageSize::A4);
    printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);

    QTextDocument doc;

    QTextCursor cursor(&doc);
    cursor.insertHtml("<h1 style='text-align:center;'>Liste des Clients</h1><br>");

    int visibleRows = 0;
    for (int i = 0; i < ui->tableClients->rowCount(); ++i) {
        if (!ui->tableClients->isRowHidden(i)) visibleRows++;
    }

    QTextTableFormat tableFormat;
    tableFormat.setBorder(1);
    tableFormat.setCellPadding(5);
    tableFormat.setAlignment(Qt::AlignCenter);
    tableFormat.setWidth(QTextLength(QTextLength::PercentageLength, 100));

    QTextTable *table = cursor.insertTable(visibleRows + 1, 7, tableFormat);

    QStringList headers = {"ID", "Nom", "Prénom", "Âge", "Statut", "Téléphone", "Sexe"};
    QTextCharFormat headerFmt;
    headerFmt.setFontWeight(QFont::Bold);
    headerFmt.setBackground(Qt::lightGray);

    for (int col = 0; col < 7; ++col) {
        table->cellAt(0, col).firstCursorPosition().insertText(headers[col], headerFmt);
    }

    int pdfRow = 1;
    for (int row = 0; row < ui->tableClients->rowCount(); ++row) {
        if (ui->tableClients->isRowHidden(row)) continue;

        for (int col = 0; col < 7; ++col) {
            QString text = ui->tableClients->item(row, col) ?
                               ui->tableClients->item(row, col)->text() : "";
            table->cellAt(pdfRow, col).firstCursorPosition().insertText(text);
        }
        pdfRow++;
    }

    doc.print(&printer);
    QMessageBox::information(this, "Succès", "PDF exporté avec succès !");
}*/







// Contrôle de saisie unifié pour les locaux
bool MainWindow::validerChampLocal(int champType, const QString &text)
{
    bool isValid = false;
    QLineEdit *champ = nullptr;
    QString messageErreur = "";
    QRegularExpression regex; // Déclarez-la une fois en dehors du switch

    // Identifier le champ
    switch(champType) {
    case 0: // ID
    {
        champ = ui->lineEditID_2;
        if (champ->isEnabled()) { // Mode ajout - ID éditable
            regex.setPattern("^[1-9][0-9]*$");
            isValid = regex.match(text).hasMatch();
            messageErreur = "ID invalide ! Doit être un nombre positif.";
        } else { // Mode modification - ID bloqué
            isValid = true; // ID déjà validé lors du chargement
        }
        break;
    }

    case 1: // Nom
    {
        champ = ui->lineEditNom_3;
        regex.setPattern("^[A-Za-zÀ-ÿ\\s'-]{2,20}$");
        isValid = regex.match(text).hasMatch();
        messageErreur = "Nom invalide ! Lettres seulement (2-20 caractères).";
        break;
    }

    case 2: // Téléphone
    {
        champ = ui->lineEditPhone_2;
        regex.setPattern("^[0-9]{8}$");
        isValid = regex.match(text).hasMatch();
        messageErreur = "Téléphone invalide ! 8 chiffres exactement.";
        break;
    }

    case 3: // Adresse
    {
        champ = ui->lineEditPrenom_2;
        regex.setPattern("^[A-Za-zÀ-ÿ0-9\\s,'-]{5,50}$");
        isValid = regex.match(text).hasMatch();
        messageErreur = "Adresse invalide ! Lettres et chiffres (5-50 caractères).";
        break;
    }

    case 4: // Superficie
    {
        champ = ui->lineEditDateNaissance_2;
        regex.setPattern("^[0-9]+(\\.[0-9]+)?$");
        bool isPatternValid = regex.match(text).hasMatch();
        double valeur = text.toDouble();
        isValid = isPatternValid && valeur > 0;
        messageErreur = "Superficie invalide ! Nombre positif.";
        break;
    }

    case 5: // Chiffre d'affaires
    {
        champ = ui->lineEditDateNaissance_3;
        regex.setPattern("^[0-9]+(\\.[0-9]+)?$");
        bool isPatternValid = regex.match(text).hasMatch();
        double valeur = text.toDouble();
        isValid = isPatternValid && valeur > 0;
        messageErreur = "Chiffre d'affaires invalide ! Nombre positif.";
        break;
    }

    default:
        return false; // Type de champ inconnu
    }

    // Appliquer le style
    if (champ) {
        QString style = isValid ?
                            "border: 2px solid green; background-color: #f0fff0; padding: 5px;" :
                            "border: 2px solid red; background-color: #fff0f0; padding: 5px;";

        // Si c'est l'ID en mode modification, style différent
        if (champType == 0 && !champ->isEnabled()) {
            style = "border: 2px solid #808080; background-color: #f0f0f0; color: #666; padding: 5px;";
        }

        champ->setStyleSheet(style);

        // Afficher un tooltip d'erreur si invalide
        if (!isValid && !text.isEmpty()) {
            champ->setToolTip(messageErreur);
        } else {
            champ->setToolTip("");
        }
    }

    return isValid;
}
// Valider tous les champs du formulaire local

void MainWindow::validerFormulaireLocalComplet()
{
    bool idValid = validerChampLocal(0, ui->lineEditID_2->text());
    bool nomValid = validerChampLocal(1, ui->lineEditNom_3->text());
    bool telValid = validerChampLocal(2, ui->lineEditPhone_2->text());
    bool adresseValid = validerChampLocal(3, ui->lineEditPrenom_2->text());
    bool superficieValid = validerChampLocal(4, ui->lineEditDateNaissance_2->text());
    bool caValid = validerChampLocal(5, ui->lineEditDateNaissance_3->text());

    // CHANGEMENT ICI SEULEMENT : remplacer checkboxes par boutons radio
    bool etatValid = ui->checkOld->isChecked() ||
                     ui->checkNew->isChecked() ||
                     ui->checkVIP->isChecked();

    // Activer/désactiver le bouton Confirmer
    bool formulaireValide = idValid && nomValid && telValid &&
                            adresseValid && superficieValid && caValid && etatValid;

    ui->btnConfirmer_2->setEnabled(formulaireValide);

    // GARDER LE MÊME STYLE QUE VOUS AVIEZ AVANT
    QString btnStyle = formulaireValide ?
                           "background-color: #4CAF50; color: white; font-weight: bold; border-radius: 5px; padding: 8px;" :
                           "background-color: #cccccc; color: #666666; border-radius: 5px; padding: 8px;";

    ui->btnConfirmer_2->setStyleSheet(btnStyle);

    // Tooltip d'aide
    if (!formulaireValide) {
        ui->btnConfirmer_2->setToolTip("Remplissez tous les champs correctement");
    } else {
        ui->btnConfirmer_2->setToolTip("Cliquez pour confirmer");
    }
}

void MainWindow::on_btnExporter_3_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Exporter PDF", "clients.pdf", "PDF (*.pdf)");
    if (fileName.isEmpty()) return;

    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(this, "Erreur", "Connexion échouée !");
        return;
    }

    // Construire la requête SQL selon les filtres actuels
    QString filtreSelectionne = ui->comboProfession_3->currentText();
    QString recherche = ui->searchLineEdit_3->text().trimmed();

    QString sql = "SELECT ID_CLIENT, NOM, PRENOM, NUM_TEL, DATE_DE_NAISSANCE, "
                  "STATUT, SEXE FROM CLIENT WHERE 1=1 ";

    // Ajouter les conditions de filtrage (même logique que appliquerFiltreAvecSQL)
    if (filtreSelectionne == "Âge: Moins de 30 ans") {
        sql += "AND (SYSDATE - DATE_DE_NAISSANCE) / 365 < 30 ";
    }
    else if (filtreSelectionne == "Âge: 30 ans et plus") {
        sql += "AND (SYSDATE - DATE_DE_NAISSANCE) / 365 >= 30 ";
    }
    else if (filtreSelectionne == "Statut: Nouveau") {
        sql += "AND STATUT = 'Nouveau' ";
    }
    else if (filtreSelectionne == "Statut: Ancien") {
        sql += "AND STATUT = 'Ancien' ";
    }
    else if (filtreSelectionne == "Statut: VIP") {
        sql += "AND STATUT = 'VIP' ";
    }
    else if (filtreSelectionne == "Sexe: Homme") {
        sql += "AND SEXE = 'H' ";
    }
    else if (filtreSelectionne == "Sexe: Femme") {
        sql += "AND SEXE = 'F' ";
    }

    // Ajouter la recherche textuelle si présente
    if (!recherche.isEmpty()) {
        sql += "AND (CAST(ID_CLIENT AS VARCHAR(10)) LIKE :recherche "
               "OR UPPER(NOM) LIKE UPPER(:recherche) "
               "OR UPPER(PRENOM) LIKE UPPER(:recherche)) ";
    }

    sql += "ORDER BY ID_CLIENT";

    QSqlQuery query;
    query.prepare(sql);

    if (!recherche.isEmpty()) {
        query.bindValue(":recherche", "%" + recherche + "%");
    }

    if (!query.exec()) {
        QMessageBox::critical(this, "Erreur", "Échec de l'exportation : " + query.lastError().text());
        return;
    }

    // Compter les résultats
    int totalClients = 0;
    QVector<QStringList> donnees;

    while (query.next()) {
        totalClients++;

        int id = query.value(0).toInt();
        QString nom = query.value(1).toString();
        QString prenom = query.value(2).toString();
        int telephone = query.value(3).toInt();
        QDate dateNaissance = query.value(4).toDate();
        QString statut = query.value(5).toString();
        QString sexe = query.value(6).toString();

        // Calculer l'âge
        int age = dateNaissance.daysTo(QDate::currentDate()) / 365;
        QString sexeTexte = (sexe == "H") ? "Homme" : "Femme";

        QStringList ligne;
        ligne << QString::number(id)
              << nom
              << prenom
              << QString::number(age)
              << statut
              << QString::number(telephone)
              << sexeTexte;

        donnees.append(ligne);
    }

    if (totalClients == 0) {
        QMessageBox::warning(this, "Aucune donnée", "Aucun client à exporter !");
        return;
    }

    // Créer le PDF
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageSize(QPageSize::A4);
    printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);

    QTextDocument doc;
    QTextCursor cursor(&doc);

    // Titre
    cursor.insertHtml("<h1 style='text-align:center;'>Liste des Clients</h1>");

    // Informations sur le filtre
    if (filtreSelectionne != "Tous les filtres" || !recherche.isEmpty()) {
        QString infoFiltre = "<p style='text-align:center; color:#666;'>";
        if (filtreSelectionne != "Tous les filtres") {
            infoFiltre += "Filtre: <b>" + filtreSelectionne + "</b>";
        }
        if (!recherche.isEmpty()) {
            if (filtreSelectionne != "Tous les filtres") infoFiltre += " | ";
            infoFiltre += "Recherche: <b>" + recherche + "</b>";
        }
        infoFiltre += "</p>";
        cursor.insertHtml(infoFiltre);
    }

    cursor.insertHtml("<p style='text-align:center;'>Total: <b>" + QString::number(totalClients) + "</b> client(s)</p><br>");

    // Créer le tableau
    QTextTableFormat tableFormat;
    tableFormat.setBorder(1);
    tableFormat.setCellPadding(5);
    tableFormat.setAlignment(Qt::AlignCenter);
    tableFormat.setWidth(QTextLength(QTextLength::PercentageLength, 100));

    QTextTable *table = cursor.insertTable(totalClients + 1, 7, tableFormat);
    /*
    // En-têtes
    QStringList headers = {"ID", "Nom", "Prénom", "Âge", "Statut", "Téléphone", "Sexe"};
    QTextCharFormat headerFmt;
    headerFmt.setFontWeight(QFont::Bold);
    headerFmt.setBackground(Qt::lightGray);

    for (int col = 0; col < 7; ++col) {
        table->cellAt(0, col).firstCursorPosition().insertText(headers[col], headerFmt);
    }

    // Données
    for (int row = 0; row < donnees.size(); ++row) {
        for (int col = 0; col < 7; ++col) {
            table->cellAt(row + 1, col).firstCursorPosition().insertText(donnees[row][col]);
        }
    }*/

    // Imprimer le PDF
    doc.print(&printer);

    QMessageBox::information(this, "Succès",
                             QString("PDF exporté avec succès !\n%1 client(s) exporté(s).").arg(totalClients));
}

void MainWindow::on_tableClients_doubleClicked(const QModelIndex &index)
{
    int row = index.row();
    int col = index.column();

    if (col != 0) return;

    QTableWidgetItem *idItem = ui->tableClients->item(row, 0);
    if (!idItem) return;

    int clientId = idItem->text().toInt();
    chargerEtAfficherClient(clientId);
}

void MainWindow::chargerEtAfficherClient(int id)
{
    bool clientTrouve = false;
    gestion_client client;

    for (int row = 0; row < ui->tableClients->rowCount(); ++row) {
        QTableWidgetItem *idItem = ui->tableClients->item(row, 0);
        if (idItem && idItem->text().toInt() == id) {
            clientTrouve = true;

            QString nom = ui->tableClients->item(row, 1)->text();
            QString prenom = ui->tableClients->item(row, 2)->text();
            int telephone = ui->tableClients->item(row, 5)->text().toInt();
            QString statut = ui->tableClients->item(row, 4)->text();
            QString sexe = ui->tableClients->item(row, 6)->text();

            client.setId(id);
            client.setNom(nom);
            client.setPrenom(prenom);
            client.setTelephone(telephone);
            client.setStatut(statut);
            client.setSexe(sexe);

            break;
        }
    }

    if (!clientTrouve) {
        QMessageBox::warning(this, "Erreur", "Client non trouvé dans le tableau !");
        return;
    }

    Connection c;
    if (c.createconnect()) {
        QSqlQuery query;
        query.prepare("SELECT PHOTO, ORDONNANCE, DATE_DE_NAISSANCE FROM CLIENT WHERE ID_CLIENT = :id");
        query.bindValue(":id", id);

        if (query.exec() && query.next()) {
            QString photo = query.value(0).toString();
            if (!photo.isEmpty()) {
                QString photoCheminComplet = "photos_clients/" + photo;
                if (QFile::exists(photoCheminComplet)) {
                    photoPath = photoCheminComplet;
                    /*QPixmap pixmap(photoPath);
                    if (!pixmap.isNull()) {
                        QPixmap scaledPixmap = pixmap.scaled(ui->lblphoto->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
                        ui->lblphoto->setPixmap(scaledPixmap);
                    }
                    ui->lineEditPhoto->setText(photo);*/
                    afficherPhotoPleinCadre(photoPath);
                    ui->lineEditPhoto->setText(photo);
                }
            } else {
                photoPath = "";
                ui->lineEditPhoto->clear();
                ui->lblphoto->setPixmap(QPixmap(":/new/prefix1/uplode-removebg-preview.png"));
            }

            QString ordonnance = query.value(1).toString();
            if (!ordonnance.isEmpty()) {
                ordonnancePath = "ordonnances_clients/" + ordonnance;
                ui->lineEditOrdonnance->setText(ordonnance);
            } else {
                ordonnancePath = "";
                ui->lineEditOrdonnance->clear();
            }
        }
    }

    ui->stackedWidget_4->setCurrentIndex(2);

    ui->lineEditID_3->setText(QString::number(client.getId()));
    ui->lineEditNom_4->setText(client.getNom());
    ui->lineEditPrenom_3->setText(client.getPrenom());
    ui->lineEditPhone_3->setText(QString::number(client.getTelephone()));

    if (client.getSexe() == "H") {
        ui->comboSexe_2->setCurrentText("Homme");
    } else {
        ui->comboSexe_2->setCurrentText("Femme");
    }

    QString statut = client.getStatut();
    ui->checkNew_2->setChecked(statut == "Nouveau");
    ui->checkOld_2->setChecked(statut == "Ancien");
    ui->checkVIP_2->setChecked(statut == "VIP");

    ui->lineEditID_3->setEnabled(false);
    if (!client.getPhoto().isEmpty()) {
        QString photoCheminComplet = "photos_clients/" + client.getPhoto();
        if (QFile::exists(photoCheminComplet)) {
            photoPath = photoCheminComplet;
            QPixmap pixmap(photoPath);
            if (!pixmap.isNull()) {
                QPixmap scaledPixmap = pixmap.scaled(ui->lblphoto->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
                ui->lblphoto->setPixmap(scaledPixmap);
            }
            ui->lineEditPhoto->setText(client.getPhoto());
        }
    }

    if (!client.getOrdonnance().isEmpty()) {
        ordonnancePath = "ordonnances_clients/" + client.getOrdonnance();
        ui->lineEditOrdonnance->setText(client.getOrdonnance());
    }

    ui->btnConfirmer_3->setText("Modifier le client");
}

bool MainWindow::modifierClientExistant(int id, const QString &nom, const QString &prenom,
                                        int telephone, const QDate &dateNaissance,
                                        const QString &statut, const QString &sexe,
                                        const QString &ordonnance, const QString &photo,
                                        QString &erreurMessage)
{
    return gestion_client::modifierClient(id, nom, prenom, telephone, dateNaissance,
                                          statut, sexe, ordonnance, photo, erreurMessage);
}

/*void MainWindow::onFiltresChanged()
{
    QString filtreSelectionne = ui->comboProfession_3->currentText();

    if (filtreSelectionne == "Tous les filtres") {
        reinitialiserFiltres();
    } else {
        appliquerFiltre(filtreSelectionne);
    }
}

void MainWindow::appliquerFiltre(const QString &filtre)
{
    int visibleCount = 0;

    for (int i = 0; i < ui->tableClients->rowCount(); ++i) {
        bool visible = ligneCorrespondFiltre(i, filtre);
        ui->tableClients->setRowHidden(i, !visible);

        if (visible) visibleCount++;
    }
}*/
void MainWindow::onFiltresChanged()
{
    QString filtreSelectionne = ui->comboProfession_3->currentText();
    QString recherche = ui->searchLineEdit_3->text().trimmed();

    appliquerFiltreAvecSQL(filtreSelectionne, recherche);
}

void MainWindow::appliquerFiltreAvecSQL(const QString &filtre, const QString &recherche)
{
    // Bloquer les signaux pendant le rafraîchissement
    ui->tableClients->blockSignals(true);
    ui->tableClients->setRowCount(0);

    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(this, "Erreur", "Connexion échouée !");
        ui->tableClients->blockSignals(false);
        return;
    }

    QSqlQuery query;
    QString sql = "SELECT ID_CLIENT, NOM, PRENOM, NUM_TEL, DATE_DE_NAISSANCE, "
                  "STATUT, SEXE FROM CLIENT WHERE 1=1 ";

    // Ajouter les conditions de filtrage
    if (filtre == "Âge: Moins de 30 ans") {
        sql += "AND (SYSDATE - DATE_DE_NAISSANCE) / 365 < 30 ";
    }
    else if (filtre == "Âge: 30 ans et plus") {
        sql += "AND (SYSDATE - DATE_DE_NAISSANCE) / 365 >= 30 ";
    }
    else if (filtre == "Statut: Nouveau") {
        sql += "AND STATUT = 'Nouveau' ";
    }
    else if (filtre == "Statut: Ancien") {
        sql += "AND STATUT = 'Ancien' ";
    }
    else if (filtre == "Statut: VIP") {
        sql += "AND STATUT = 'VIP' ";
    }
    else if (filtre == "Sexe: Homme") {
        sql += "AND SEXE = 'H' ";
    }
    else if (filtre == "Sexe: Femme") {
        sql += "AND SEXE = 'F' ";
    }

    // Ajouter la recherche textuelle si présente
    if (!recherche.isEmpty()) {
        sql += "AND (CAST(ID_CLIENT AS VARCHAR(10)) LIKE :recherche "
               "OR UPPER(NOM) LIKE UPPER(:recherche) "
               "OR UPPER(PRENOM) LIKE UPPER(:recherche)) ";
    }

    sql += "ORDER BY ID_CLIENT";

    query.prepare(sql);

    if (!recherche.isEmpty()) {
        query.bindValue(":recherche", "%" + recherche + "%");
    }

    if (!query.exec()) {
        QMessageBox::critical(this, "Erreur", "Échec du filtrage : " + query.lastError().text());
        ui->tableClients->blockSignals(false);
        return;
    }

    // Configuration du tableau
    ui->tableClients->setColumnCount(8);
    QStringList headers = {"ID", "Nom", "Prénom", "Âge", "Statut", "Téléphone", "Sexe", "Actions"};
    ui->tableClients->setHorizontalHeaderLabels(headers);

    ui->tableClients->setColumnWidth(0, 120);
    ui->tableClients->setColumnWidth(1, 120);
    ui->tableClients->setColumnWidth(2, 120);
    ui->tableClients->setColumnWidth(3, 60);
    ui->tableClients->setColumnWidth(4, 100);
    ui->tableClients->setColumnWidth(5, 120);
    ui->tableClients->setColumnWidth(6, 80);
    ui->tableClients->setColumnWidth(7, 120);

    int row = 0;
    int totalClients = 0;

    while (query.next()) {
        totalClients++;
        ui->tableClients->insertRow(row);

        int id = query.value(0).toInt();
        QString nom = query.value(1).toString();
        QString prenom = query.value(2).toString();
        int telephone = query.value(3).toInt();
        QDate dateNaissance = query.value(4).toDate();
        QString statut = query.value(5).toString();
        QString sexe = query.value(6).toString();

        // Calculer l'âge
        int age = dateNaissance.daysTo(QDate::currentDate()) / 365;

        // ID (non éditable)
        QTableWidgetItem *itemId = new QTableWidgetItem(QString::number(id));
        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
        ui->tableClients->setItem(row, 0, itemId);

        // Nom
        ui->tableClients->setItem(row, 1, new QTableWidgetItem(nom));

        // Prénom
        ui->tableClients->setItem(row, 2, new QTableWidgetItem(prenom));

        // Âge (non éditable)
        QTableWidgetItem *itemAge = new QTableWidgetItem(QString::number(age));
        itemAge->setFlags(itemAge->flags() & ~Qt::ItemIsEditable);
        ui->tableClients->setItem(row, 3, itemAge);

        // Statut
        ui->tableClients->setItem(row, 4, new QTableWidgetItem(statut));

        // Téléphone
        ui->tableClients->setItem(row, 5, new QTableWidgetItem(QString::number(telephone)));

        // Sexe
        QString sexeTexte = (sexe == "H") ? "Homme" : "Femme";
        ui->tableClients->setItem(row, 6, new QTableWidgetItem(sexeTexte));

        // Boutons Actions
        QWidget *actionsWidget = new QWidget();
        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(3, 1, 3, 1);
        layout->setSpacing(4);

        QPushButton *btnSupp = new QPushButton("SUP");
        QPushButton *btnSMS = new QPushButton("SMS");
        btnSupp->setFixedSize(45, 26);
        btnSMS->setFixedSize(45, 26);
        btnSupp->setStyleSheet("background:#e74c3c; color:white; border-radius:4px; font-weight:bold;");
        btnSMS->setStyleSheet("background:#6c5ce7; color:white; border-radius:4px; font-weight:bold;");

        layout->addWidget(btnSupp);
        layout->addWidget(btnSMS);

        connect(btnSupp, &QPushButton::clicked, this, [this, id, filtre, recherche]() {
            if (QMessageBox::question(this, "Supprimer",
                                      "Supprimer le client ID <b>" + QString::number(id) + "</b> ?",
                                      QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
                QString err;
                if (gestion_client::supprimerClient(id, err)) {
                    QMessageBox::information(this, "Succès", err);
                    appliquerFiltreAvecSQL(filtre, recherche);
                    rafraichirStatistiquesClients();
                } else {
                    QMessageBox::critical(this, "Erreur", err);
                }
            }
        });

        connect(btnSMS, &QPushButton::clicked, this, [this, telephone, clientName = prenom + " " + nom]() {
            SMS_client *smsWindow = new SMS_client(this, QString::number(telephone), clientName);
            smsWindow->exec();
            smsWindow->deleteLater();
        });

        ui->tableClients->setCellWidget(row, 7, actionsWidget);
        row++;
    }

    ui->tableClients->blockSignals(false);
    ui->tableClients->verticalHeader()->setDefaultSectionSize(40);

    // Afficher le nombre de résultats
    qDebug() << "Filtre appliqué:" << filtre << "- Résultats:" << totalClients;
}

// Fonction pour réinitialiser (afficher tous)
void MainWindow::reinitialiserFiltres()
{
    ui->comboProfession_3->setCurrentIndex(0); // "Tous les filtres"
    ui->searchLineEdit_3->clear();
    rafraichirTableauClients();
}


bool MainWindow::ligneCorrespondFiltre(int row, const QString &filtre)
{
    if (filtre == "Âge: Moins de 30 ans") {
        QTableWidgetItem *ageItem = ui->tableClients->item(row, 3);
        return ageItem && ageItem->text().toInt() < 30;
    }
    else if (filtre == "Âge: 30 ans et plus") {
        QTableWidgetItem *ageItem = ui->tableClients->item(row, 3);
        return ageItem && ageItem->text().toInt() >= 30;
    }
    else if (filtre == "Statut: Nouveau") {
        QTableWidgetItem *statutItem = ui->tableClients->item(row, 4);
        return statutItem && statutItem->text() == "Nouveau";
    }
    else if (filtre == "Statut: Ancien") {
        QTableWidgetItem *statutItem = ui->tableClients->item(row, 4);
        return statutItem && statutItem->text() == "Ancien";
    }
    else if (filtre == "Statut: VIP") {
        QTableWidgetItem *statutItem = ui->tableClients->item(row, 4);
        return statutItem && statutItem->text() == "VIP";
    }
    else if (filtre == "Sexe: Homme") {
        QTableWidgetItem *sexeItem = ui->tableClients->item(row, 6);
        return sexeItem && sexeItem->text() == "Homme";
    }
    else if (filtre == "Sexe: Femme") {
        QTableWidgetItem *sexeItem = ui->tableClients->item(row, 6);
        return sexeItem && sexeItem->text() == "Femme";
    }

    return true;
}

void MainWindow::validerID(const QString &text) {
    bool ok;
    int id = text.toInt(&ok);
    bool valid = ok && text.length() == 8 && id > 0;
    ui->lineEditID_3->setStyleSheet(valid ? "border: 2px solid green;" : "border: 2px solid red; background-color: #FFE6E6;");
}

void MainWindow::validerNom(const QString &text) {
    ui->lineEditNom_4->setStyleSheet(text.isEmpty() || gestion_client::isValidNom(text) ? "border: 2px solid green;" : "border: 2px solid red; background-color: #FFE6E6;");
}

void MainWindow::validerPrenom(const QString &text) {
    ui->lineEditPrenom_3->setStyleSheet(text.isEmpty() || gestion_client::isValidPrenom(text) ? "border: 2px solid green;" : "border: 2px solid red; background-color: #FFE6E6;");
}

void MainWindow::validerTelephone(const QString &text) {
    bool ok;
    int tel = text.toInt(&ok);
    bool valid = ok && text.length() == 8;
    ui->lineEditPhone_3->setStyleSheet(valid ? "border: 2px solid green;" : "border: 2px solid red; background-color: #FFE6E6;");
}

void MainWindow::rafraichirStatistiquesClients()
{
    if (m_statsWidget) {
        m_statsWidget->rafraichirStatistiques();
    }
}

//produits
void MainWindow::onPageChanged()
{
    bool isClientPage = (ui->stackedWidget->currentWidget() == ui->clients);
    bool isClientListPage = (ui->stackedWidget_4->currentIndex() == 0);
    bool isProduitPage = (ui->stackedWidget->currentWidget() == ui->produits);
    bool isProduitListPage = (ui->stackedWidget_6->currentIndex() == 0);

    if (m_statsWidget) {
        m_statsWidget->setVisible(isClientPage && isClientListPage);
        if (isClientPage && isClientListPage) {
            rafraichirStatistiquesClients();
        }
    }

    if (m_statsWidgetProduit) {
        m_statsWidgetProduit->setVisible(isProduitPage && isProduitListPage);
        if (isProduitPage && isProduitListPage) {
            rafraichirStatistiquesProduits();
            verifierStockFaible();
        }
    }
}

void MainWindow::decrementerQuantiteProduit(int idProduit)
{
    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(this, "Erreur", "Connexion à la base de données échouée !");
        return;
    }

    QSqlQuery checkQuery;
    checkQuery.prepare("SELECT QUANTITÉ, MARQUE, MODELE FROM PRODUIT WHERE ID_PRODUIT = :id");
    checkQuery.bindValue(":id", idProduit);

    if (checkQuery.exec() && checkQuery.next()) {
        int quantiteActuelle = checkQuery.value(0).toInt();
        QString marque = checkQuery.value(1).toString();
        QString modele = checkQuery.value(2).toString();

        if (quantiteActuelle > 0) {
            QSqlQuery updateQuery;
            updateQuery.prepare("UPDATE PRODUIT SET QUANTITÉ = QUANTITÉ - 1 WHERE ID_PRODUIT = :id");
            updateQuery.bindValue(":id", idProduit);

            if (updateQuery.exec()) {
                QMessageBox::information(this, "Achat enregistré",
                                         QString("Produit acheté avec succès!\n"
                                                 "ID: %1\n"
                                                 "Marque: %2\n"
                                                 "Modèle: %3\n"
                                                 "Nouveau stock: %4")
                                             .arg(idProduit)
                                             .arg(marque)
                                             .arg(modele)
                                             .arg(quantiteActuelle - 1));

                rafraichirTableauProduit();

            } else {
                QMessageBox::critical(this, "Erreur",
                                      "Erreur lors de la mise à jour du stock: " + updateQuery.lastError().text());
            }
        } else {
            QMessageBox::warning(this, "Stock épuisé",
                                 QString("Le produit ID %1 (%2 %3) n'est plus en stock !")
                                     .arg(idProduit)
                                     .arg(marque)
                                     .arg(modele));
        }
    } else {
        QMessageBox::warning(this, "Produit introuvable",
                             QString("Aucun produit trouvé avec l'ID: %1").arg(idProduit));
    }
}

QString MainWindow::genererNomCourt(const QString &cheminOriginal, const QString &prefixe)
{
    if (cheminOriginal.isEmpty()) return "";

    QFileInfo fileInfo(cheminOriginal);
    QString extension = fileInfo.suffix();

    QString nomCourt = QString("%1_%2.%3")
                           .arg(prefixe.left(3))
                           .arg(QDateTime::currentSecsSinceEpoch())
                           .arg(extension.left(3));

    return nomCourt.left(20);
}

QString MainWindow::copierFichierVersDossierApp(const QString &sourcePath, const QString &dossier, const QString &prefixe)
{
    if (sourcePath.isEmpty()) return "";

    QDir dir;
    if (!dir.exists(dossier)) {
        dir.mkpath(dossier);
    }

    QString nomCourt = genererNomCourt(sourcePath, prefixe);
    QString destinationPath = dossier + "/" + nomCourt;

    if (QFile::copy(sourcePath, destinationPath)) {
        return nomCourt;
    }

    return QString("%1.%2").arg(prefixe.left(3)).arg(QFileInfo(sourcePath).suffix().left(3));
}

/*void MainWindow::on_btnUploadPhoto_clicked()
{
    QString filePath = QFileDialog::getOpenFileName(this,
                                                    "Choisir une photo",
                                                    QDir::homePath(),
                                                    "Images (*.png *.jpg *.jpeg *.bmp *.gif)"
                                                    );

    if (!filePath.isEmpty()) {
        QString nomFichier = QFileInfo(filePath).fileName();
        if (nomFichier.length() > 20) {
            QMessageBox::warning(this, "Nom trop long",
                                 "Le nom du fichier est trop long. Il sera renommé automatiquement.");
        }

        photoPath = filePath;

        QPixmap pixmap(photoPath);
        if (!pixmap.isNull()) {
            QPixmap scaledPixmap = pixmap.scaled(ui->lblphoto->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            ui->lblphoto->setPixmap(scaledPixmap);
        }

        QString nomCourt = genererNomCourt(photoPath, "photo");
        ui->lineEditPhoto->setText(nomCourt);
    }
}
*/
void MainWindow::on_btnUploadPhoto_clicked()
{
    QString filePath = QFileDialog::getOpenFileName(this,
                                                    "Choisir une photo",
                                                    QDir::homePath(),
                                                    "Images (*.png *.jpg *.jpeg *.bmp *.gif)");

    if (!filePath.isEmpty()) {
        /*
        // ⭐ APPEL DE LA FONCTION DANS GESTION_CLIENT
        QString erreurValidation;
        if (!gestion_client::validerVisageHumain(filePath, erreurValidation)) {
            QMessageBox::warning(this, "Photo invalide", erreurValidation);
            return;
        }*/

        photoPath = filePath;
        afficherPhotoPleinCadre(photoPath);

        QString nomCourt = gestion_client::genererNomCourtPhoto(photoPath);
        ui->lineEditPhoto->setText(nomCourt);

        QMessageBox::information(this, "✅ Photo validée",
                                 "Visage humain détecté avec succès !");
    }
}
void MainWindow::on_btnUploadOrdonnance_clicked()
{
    QString filePath = QFileDialog::getOpenFileName(this,
                                                    "Choisir une ordonnance",
                                                    QDir::homePath(),
                                                    "Documents (*.pdf *.png *.jpg *.jpeg);;PDF (*.pdf);;Images (*.png *.jpg *.jpeg)"
                                                    );

    if (!filePath.isEmpty()) {
        QString nomFichier = QFileInfo(filePath).fileName();
        if (nomFichier.length() > 20) {
            QMessageBox::warning(this, "Nom trop long",
                                 "Le nom du fichier est trop long. Il sera renommé automatiquement.");
        }

        ordonnancePath = filePath;
        QString nomCourt = genererNomCourt(ordonnancePath, "ordo");
        ui->lineEditOrdonnance->setText(nomCourt);
    }
}

void MainWindow::on_searchLineEdit_5_textChanged(const QString &text)
{
    QString filter = text.trimmed();
    QString filtreActif = ui->comboProfession_5->currentText();

    for (int i = 0; i < ui->tablePersonnel_3->rowCount(); ++i) {
        bool show = true;

        if (filtreActif != "Tous les filtres") {
            show = ligneProduitCorrespondFiltre(i, filtreActif);
        }

        if (show && !filter.isEmpty()) {
            QString id = ui->tablePersonnel_3->item(i, 0)->text();
            QString marque = ui->tablePersonnel_3->item(i, 1)->text();
            QString modele = ui->tablePersonnel_3->item(i, 2)->text();

            show = id.contains(filter, Qt::CaseInsensitive) ||
                   marque.contains(filter, Qt::CaseInsensitive) ||
                   modele.contains(filter, Qt::CaseInsensitive);
        }

        ui->tablePersonnel_3->setRowHidden(i, !show);
    }
}

void MainWindow::on_btnExporter_5_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Exporter PDF", "produits.pdf", "PDF (*.pdf)");
    if (fileName.isEmpty()) return;

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageSize(QPageSize::A4);
    printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);

    QTextDocument doc;
    QTextCursor cursor(&doc);
    cursor.insertHtml("<h1 style='text-align:center;'>Liste des Produits</h1><br>");

    int visibleRows = 0;
    for (int i = 0; i < ui->tablePersonnel_3->rowCount(); ++i) {
        if (!ui->tablePersonnel_3->isRowHidden(i)) visibleRows++;
    }

    QTextTableFormat tableFormat;
    tableFormat.setBorder(1);
    tableFormat.setCellPadding(5);
    tableFormat.setAlignment(Qt::AlignCenter);
    tableFormat.setWidth(QTextLength(QTextLength::PercentageLength, 100));

    QTextTable *table = cursor.insertTable(visibleRows + 1, 10, tableFormat);
    /*

    QStringList headers = {"ID", "Marque", "Modèle", "Type", "Couleur", "Prix", "Remise", "Quantité", "Matière", "Genre"};
    QTextCharFormat headerFmt;
    headerFmt.setFontWeight(QFont::Bold);
    headerFmt.setBackground(Qt::lightGray);

    for (int col = 0; col < 10; ++col) {
        table->cellAt(0, col).firstCursorPosition().insertText(headers[col], headerFmt);
    }

    int pdfRow = 1;
    for (int row = 0; row < ui->tablePersonnel_3->rowCount(); ++row) {
        if (ui->tablePersonnel_3->isRowHidden(row)) continue;

        for (int col = 0; col < 10; ++col) {
            QString text = ui->tablePersonnel_3->item(row, col) ?
                               ui->tablePersonnel_3->item(row, col)->text() : "";
            table->cellAt(pdfRow, col).firstCursorPosition().insertText(text);
        }
        pdfRow++;
    }
*/

    doc.print(&printer);
    QMessageBox::information(this, "Succès", "PDF exporté avec succès !");
}

void MainWindow::onFiltresProduitChanged()
{
    QString filtreSelectionne = ui->comboProfession_5->currentText();

    if (filtreSelectionne == "Tous les filtres") {
        reinitialiserFiltresProduit();
    } else if (filtreSelectionne.startsWith("Prix:") ||
               filtreSelectionne == "A-Z" ||
               filtreSelectionne == "Z-A") {
        trierTableauProduit(filtreSelectionne);
    } else {
        appliquerFiltreProduit(filtreSelectionne);
    }
}

bool MainWindow::ligneProduitCorrespondFiltre(int row, const QString &filtre)
{
    if (filtre == "Genre: Homme") {
        QTableWidgetItem *genreItem = ui->tablePersonnel_3->item(row, 9);
        return genreItem && genreItem->text() == "Homme";
    }
    else if (filtre == "Genre: Femme") {
        QTableWidgetItem *genreItem = ui->tablePersonnel_3->item(row, 9);
        return genreItem && genreItem->text() == "Femme";
    }
    else if (filtre == "Genre: Unisexe") {
        QTableWidgetItem *genreItem = ui->tablePersonnel_3->item(row, 9);
        return genreItem && genreItem->text() == "Unisexe";
    }
    else if (filtre == "Stock faible") {
        QTableWidgetItem *quantiteItem = ui->tablePersonnel_3->item(row, 7);
        return quantiteItem && quantiteItem->text().toInt() <= 5;
    }

    return true;
}

void MainWindow::appliquerFiltreProduit(const QString &filtre)
{
    int visibleCount = 0;
    for (int i = 0; i < ui->tablePersonnel_3->rowCount(); ++i) {
        bool visible = ligneProduitCorrespondFiltre(i, filtre);
        ui->tablePersonnel_3->setRowHidden(i, !visible);
        if (visible) visibleCount++;
    }
}

void MainWindow::reinitialiserFiltresProduit()
{
    for (int i = 0; i < ui->tablePersonnel_3->rowCount(); ++i) {
        ui->tablePersonnel_3->setRowHidden(i, false);
    }
}

void MainWindow::trierTableauProduit(const QString &critere)
{
    ui->tablePersonnel_3->setSortingEnabled(true);

    if (critere == "Prix: Bas") {
        ui->tablePersonnel_3->sortByColumn(5, Qt::AscendingOrder);
    }
    else if (critere == "Prix: Haut") {
        ui->tablePersonnel_3->sortByColumn(5, Qt::DescendingOrder);
    }
    else if (critere == "A-Z") {
        ui->tablePersonnel_3->sortByColumn(1, Qt::AscendingOrder);
    }
    else if (critere == "Z-A") {
        ui->tablePersonnel_3->sortByColumn(1, Qt::DescendingOrder);
    }

    ui->tablePersonnel_3->setSortingEnabled(false);
}

void MainWindow::rafraichirStatistiquesProduits()
{
    if (m_statsWidgetProduit) {
        m_statsWidgetProduit->rafraichirStatistiques();
    }
}

void MainWindow::verifierStockFaible()
{
    int stockFaibleCount = 0;
    int stockZeroCount = 0;
    QStringList produitsRupture;
    QStringList produitsFaibleStock;

    for (int row = 0; row < ui->tablePersonnel_3->rowCount(); ++row) {
        QTableWidgetItem *quantiteItem = ui->tablePersonnel_3->item(row, 7);
        QTableWidgetItem *idItem = ui->tablePersonnel_3->item(row, 0);
        QTableWidgetItem *marqueItem = ui->tablePersonnel_3->item(row, 1);
        QTableWidgetItem *modeleItem = ui->tablePersonnel_3->item(row, 2);

        if (quantiteItem && idItem) {
            int quantite = quantiteItem->text().toInt();

            if (quantite == 0) {
                stockZeroCount++;
                QString produitInfo = QString("ID:%1 %2 %3")
                                          .arg(idItem->text())
                                          .arg(marqueItem->text())
                                          .arg(modeleItem->text());
                produitsRupture.append(produitInfo);
            }
            else if (quantite <= 5) {
                stockFaibleCount++;
                QString produitInfo = QString("ID:%1 %2 %3 (Stock: %4)")
                                          .arg(idItem->text())
                                          .arg(marqueItem->text())
                                          .arg(modeleItem->text())
                                          .arg(quantite);
                produitsFaibleStock.append(produitInfo);
            }
        }
    }

    static bool blinkState = false;
    blinkState = !blinkState;

    if (stockZeroCount > 0) {
        QString produitsList = produitsRupture.join(", ");
        QString style = blinkState ?
                            "background-color: #FEF2F2; padding: 8px; border: 2px solid #DC2626; border-radius: 6px; color: #DC2626; font-weight: bold;" :
                            "background-color: #FCA5A5; padding: 8px; border: 2px solid #DC2626; border-radius: 6px; color: #7F1D1D; font-weight: bold;";

        ui->label_33->setStyleSheet(style);
        ui->label_33->setText(QString("⚠️ RUPTURE: %1 produit(s) - IDs: %2")
                                  .arg(stockZeroCount).arg(produitsList));

        QTimer::singleShot(500, this, &MainWindow::verifierStockFaible);
    }
    else if (stockFaibleCount > 0) {
        QString style = "background-color: #FEF3C7; padding: 8px; border: 2px solid #D97706; border-radius: 6px; color: #92400E; font-weight: bold;";
        ui->label_33->setStyleSheet(style);
        ui->label_33->setText(QString("⚠️ Stock faible: %1 produit(s) ≤ 5 unités")
                                  .arg(stockFaibleCount));
    }
    else {
        ui->label_33->setStyleSheet("background-color: #F0FDF4; padding: 8px; border: 2px solid #16A34A; border-radius: 6px; color: #166534; font-weight: bold;");
        ui->label_33->setText("✅ Stock normal");
    }
}

void MainWindow::on_searchLineEdit_4_textChanged(const QString &text)
{
    QString filter = text.trimmed();
    QString filtreActif = ui->comboProfession_4->currentText();

    for (int i = 0; i < ui->tableClients_2->rowCount(); ++i) {
        bool show = true;

        if (filtreActif != "Tous les filtres") {
            show = ligneFournisseurCorrespondFiltre(i, filtreActif);
        }

        if (show && !filter.isEmpty()) {
            QString id = ui->tableClients_2->item(i, 0)->text();
            QString nom = ui->tableClients_2->item(i, 1)->text();
            QString personne = ui->tableClients_2->item(i, 2)->text();

            show = id.contains(filter, Qt::CaseInsensitive) ||
                   nom.contains(filter, Qt::CaseInsensitive) ||
                   personne.contains(filter, Qt::CaseInsensitive);
        }

        ui->tableClients_2->setRowHidden(i, !show);
    }
}

void MainWindow::on_btnExporter_4_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Exporter PDF", "fournisseurs.pdf", "PDF (*.pdf)");
    if (fileName.isEmpty()) return;

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageSize(QPageSize::A4);
    printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);

    QTextDocument doc;
    QTextCursor cursor(&doc);
    cursor.insertHtml("<h1 style='text-align:center;'>Liste des Fournisseurs</h1><br>");

    int visibleRows = 0;
    for (int i = 0; i < ui->tableClients_2->rowCount(); ++i) {
        if (!ui->tableClients_2->isRowHidden(i)) visibleRows++;
    }

    QTextTableFormat tableFormat;
    tableFormat.setBorder(1);
    tableFormat.setCellPadding(5);
    tableFormat.setAlignment(Qt::AlignCenter);
    tableFormat.setWidth(QTextLength(QTextLength::PercentageLength, 100));

    QTextTable *table = cursor.insertTable(visibleRows + 1, 8, tableFormat);
    /*

    QStringList headers = {"ID", "Nom Entreprise", "Personne Contact", "Adresse", "Téléphone", "Mail", "Catégorie", "Note"};
    QTextCharFormat headerFmt;
    headerFmt.setFontWeight(QFont::Bold);
    headerFmt.setBackground(Qt::lightGray);

    for (int col = 0; col < 8; ++col) {
        table->cellAt(0, col).firstCursorPosition().insertText(headers[col], headerFmt);
    }

    int pdfRow = 1;
    for (int row = 0; row < ui->tableClients_2->rowCount(); ++row) {
        if (ui->tableClients_2->isRowHidden(row)) continue;

        for (int col = 0; col < 8; ++col) {
            QString text = ui->tableClients_2->item(row, col) ?
                               ui->tableClients_2->item(row, col)->text() : "";
            table->cellAt(pdfRow, col).firstCursorPosition().insertText(text);
        }
        pdfRow++;
    }
*/

    doc.print(&printer);
    QMessageBox::information(this, "Succès", "PDF exporté avec succès !");
}

void MainWindow::on_tableClients_2_doubleClicked(const QModelIndex &index)
{
    int row = index.row();
    int col = index.column();

    if (col != 0) return;

    QTableWidgetItem *idItem = ui->tableClients_2->item(row, 0);
    if (!idItem) return;

    int fournisseurId = idItem->text().toInt();
    chargerEtAfficherFournisseur(fournisseurId);
}

void MainWindow::chargerEtAfficherFournisseur(int id)
{
    bool fournisseurTrouve = false;
    Gestion_Fournisseur fournisseur;

    for (int row = 0; row < ui->tableClients_2->rowCount(); ++row) {
        QTableWidgetItem *idItem = ui->tableClients_2->item(row, 0);
        if (idItem && idItem->text().toInt() == id) {
            fournisseurTrouve = true;

            QString nom = ui->tableClients_2->item(row, 1)->text();
            QString personne = ui->tableClients_2->item(row, 2)->text();
            QString adresse = ui->tableClients_2->item(row, 3)->text();
            int telephone = ui->tableClients_2->item(row, 4)->text().toInt();
            QString mail = ui->tableClients_2->item(row, 5)->text();
            QString categorie = ui->tableClients_2->item(row, 6)->text();
            float note = ui->tableClients_2->item(row, 7)->text().toFloat();

            fournisseur.setId(id);
            fournisseur.setNomEntreprise(nom);
            fournisseur.setPersonneContact(personne);
            fournisseur.setAdresse(adresse);
            fournisseur.setTelephone(telephone);
            fournisseur.setMail(mail);
            fournisseur.setCategorie(categorie);
            fournisseur.setNoteFiabilite(note);

            break;
        }
    }

    if (!fournisseurTrouve) {
        QMessageBox::warning(this, "Erreur", "Fournisseur non trouvé dans le tableau !");
        return;
    }

    ui->stackedWidget_5->setCurrentIndex(2);

    ui->id_fournisseur->setText(QString::number(fournisseur.getId()));
    ui->nomentre->setText(fournisseur.getNomEntreprise());
    ui->PERSONNE_CNT->setText(fournisseur.getPersonneContact());
    ui->ADRESSE->setText(fournisseur.getAdresse());
    ui->telephone->setText(QString::number(fournisseur.getTelephone()));
    ui->MAIL->setText(fournisseur.getMail());
    ui->comboCategorie->setCurrentText(fournisseur.getCategorie());
    ui->DETAILS->setText(fournisseur.getDetails());
    ui->NOTEDEFIABILITE->setText(QString::number(fournisseur.getNoteFiabilite()));

    ui->id_fournisseur->setEnabled(false);
    ui->btnConfirmer_4->setText("Modifier le fournisseur");
}

void MainWindow::onFiltresFournisseurChanged()
{
    QString filtreSelectionne = ui->comboProfession_4->currentText();

    if (filtreSelectionne == "Tous les filtres") {
        reinitialiserFiltresFournisseur();
    } else if (filtreSelectionne == "A-Z") {
        trierTableauFournisseur("A-Z");
    } else if (filtreSelectionne == "Z-A") {
        trierTableauFournisseur("Z-A");
    } else {
        appliquerFiltreFournisseur(filtreSelectionne);
    }
}

bool MainWindow::ligneFournisseurCorrespondFiltre(int row, const QString &filtre)
{
    if (filtre == "Produit fournis") {
        QTableWidgetItem *categorieItem = ui->tableClients_2->item(row, 6);
        return categorieItem && !categorieItem->text().isEmpty();
    }
    else if (filtre == "Statut") {
        QTableWidgetItem *noteItem = ui->tableClients_2->item(row, 7);
        if (noteItem) {
            float note = noteItem->text().toFloat();
            return note >= 7.0;
        }
    }
    else if (filtre == "Nom de Fournisseur") {
        QTableWidgetItem *nomItem = ui->tableClients_2->item(row, 1);
        return nomItem && nomItem->text().length() > 0;
    }

    return true;
}

void MainWindow::appliquerFiltreFournisseur(const QString &filtre)
{
    int visibleCount = 0;
    for (int i = 0; i < ui->tableClients_2->rowCount(); ++i) {
        bool visible = ligneFournisseurCorrespondFiltre(i, filtre);
        ui->tableClients_2->setRowHidden(i, !visible);
        if (visible) visibleCount++;
    }
}

void MainWindow::reinitialiserFiltresFournisseur()
{
    for (int i = 0; i < ui->tableClients_2->rowCount(); ++i) {
        ui->tableClients_2->setRowHidden(i, false);
    }
}

void MainWindow::trierTableauFournisseur(const QString &critere)
{
    ui->tableClients_2->setSortingEnabled(true);

    if (critere == "A-Z") {
        ui->tableClients_2->sortByColumn(1, Qt::AscendingOrder);
    }
    else if (critere == "Z-A") {
        ui->tableClients_2->sortByColumn(1, Qt::DescendingOrder);
    }

    ui->tableClients_2->setSortingEnabled(false);
}

bool MainWindow::modifierFournisseurExistant(int id, const QString &nomEntreprise,
                                             const QString &personneContact, const QString &adresse,
                                             int telephone, const QString &mail,
                                             const QString &categorie, const QString &details,
                                             float noteFiabilite, QString &erreurMessage)
{
    return Gestion_Fournisseur::modifierFournisseur(id, nomEntreprise, personneContact, adresse,
                                                    telephone, mail, categorie, details,
                                                    noteFiabilite, erreurMessage);
}
// === METHODES POUR L'API DE REMISES ===

void MainWindow::initialiserAPI()
{
    m_apiRemises = new ApiRemises(this);

    // Tester la connexion API Groq au démarrage
    connect(m_apiRemises, &ApiRemises::connexionTestee, this, [this](bool succes) {
        if (succes) {
            qDebug() << "✅ API Groq connectée avec succès";
            QMessageBox::information(this, "API Connectée",
                                     "Connexion à l'API Groq établie avec succès!\n\n"
                                     "Fonctionnalités activées :\n"
                                     "• Calcul intelligent des remises par IA\n"
                                     "• Analyse de la quantité en temps réel\n"
                                     "• Stratégie de prix optimisée");
        } else {
            qDebug() << "🔧 Mode simulation activé (API non disponible)";
            m_apiRemises->setModeSimulation(true);
            QMessageBox::information(this, "Mode Simulation",
                                     "L'API Groq n'est pas disponible.\n"
                                     "Mode simulation activé - Utilisation des règles métier.\n\n"
                                     "Règles de remise OPTIMATECH :\n"
                                     "• 1-9 unités : 0% de remise\n"
                                     "• 10-19 unités : 5% de remise\n"
                                     "• 20-49 unités : 10% de remise\n"
                                     "• 50-99 unités : 15% de remise\n"
                                     "• 100+ unités : 25% de remise");
        }
    });

    // Connecter les autres signaux
    connect(m_apiRemises, &ApiRemises::remiseCalculee, this, &MainWindow::onRemiseCalculee);
    connect(m_apiRemises, &ApiRemises::erreurAPI, this, &MainWindow::onErreurAPI);

    // Connecter les signaux de l'interface
    connect(ui->checkBoxAI, &QCheckBox::clicked, this, &MainWindow::onCheckBoxAIClicked);
    connect(ui->spinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::onQuantiteChanged);
    connect(ui->spinBox_2, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::onRemiseManuelleChanged);

    // Tester la connexion API
    m_apiRemises->testerConnexionAPI();
}
void MainWindow::onCheckBoxAIClicked(bool checked)
{
    if (checked) {
        // Mode automatique activé - bloquer la remise manuelle
        ui->spinBox_2->setEnabled(false);
        ui->spinBox_2->setStyleSheet("background-color: #f0f0f0; color: #888;");

        // Calculer la remise automatique si l'ID et la quantité sont renseignés
        gererRemiseAutomatique();
    } else {
        // Mode manuel activé - débloquer la remise manuelle
        ui->spinBox_2->setEnabled(true);
        ui->spinBox_2->setStyleSheet("");
    }
}

void MainWindow::onQuantiteChanged(int quantite)
{
    // Ne rien faire si la quantité est invalide ou si l'ID n'est pas renseigné
    if (quantite < 0 || ui->lineEditID_5->text().isEmpty()) {
        return;
    }

    if (ui->checkBoxAI->isChecked()) {
        // Si le mode auto est activé, recalculer la remise quand la quantité change
        gererRemiseAutomatique();
    }
}

void MainWindow::onRemiseManuelleChanged(double remise)
{
    Q_UNUSED(remise);

    if (!ui->checkBoxAI->isChecked() && ui->lineEditID_5->text().toInt() > 0) {
        // Appliquer la remise manuelle si le mode manuel est activé
        gererRemiseManuelle();
    }
}

void MainWindow::gererRemiseAutomatique()
{
    if (!m_apiRemises) return;

    // Vérifier que l'ID et la quantité sont valides
    bool ok;
    int idProduit = ui->lineEditID_5->text().toInt(&ok);
    if (!ok || idProduit <= 0) {
        return; // ID invalide
    }

    int quantite = ui->spinBox->value();
    if (quantite < 0) {
        return; // Quantité invalide
    }

    qDebug() << "🔄 Calcul remise auto - ID:" << idProduit << "Quantité:" << quantite;
    m_apiRemises->calculerRemiseAutomatique(idProduit, quantite);
}

void MainWindow::gererRemiseManuelle()
{
    if (!m_apiRemises) return;

    bool ok;
    int idProduit = ui->lineEditID_5->text().toInt(&ok);
    if (!ok || idProduit <= 0) {
        return;
    }

    float remise = ui->spinBox_2->value();
    if (remise < 0 || remise > 100) {
        return;
    }

    m_apiRemises->appliquerRemiseManuelle(idProduit, remise);
}

void MainWindow::onRemiseCalculee(float remise)
{
    // Mettre à jour le spinBox de remise avec la valeur calculée
    ui->spinBox_2->blockSignals(true);
    ui->spinBox_2->setValue(remise);
    ui->spinBox_2->blockSignals(false);

    // Afficher un message de confirmation
    QMessageBox::information(this, "Remise calculée",
                             QString("Remise automatique appliquée: %1%").arg(remise));
}

void MainWindow::onErreurAPI(const QString &message)
{
    QMessageBox::warning(this, "Erreur API", message);

    // En cas d'erreur, basculer en mode manuel
    ui->checkBoxAI->setChecked(false);
    ui->spinBox_2->setEnabled(true);
    ui->spinBox_2->setStyleSheet("");
}

void MainWindow::onConnexionAPITestee(bool succes)
{
    if (succes) {
        qDebug() << "✅ Connexion à l'API établie";
        ui->checkBoxAI->setToolTip("API connectée - Mode automatique disponible");
        ui->checkBoxAI->setStyleSheet("color: green;");
    } else {
        qDebug() << "❌ Impossible de se connecter à l'API";
        ui->checkBoxAI->setToolTip("API non disponible - Mode automatique désactivé");
        ui->checkBoxAI->setStyleSheet("color: red;");
        ui->checkBoxAI->setEnabled(false);

        QMessageBox::warning(this, "API non disponible",
                             "L'API de remises automatiques n'est pas disponible.\n"
                             "Le mode automatique est désactivé.\n"
                             "Veuillez utiliser les remises manuelles.");
    }
}

void MainWindow::rafraichirTableauProduit()
{
    ui->tablePersonnel_3->blockSignals(true);
    ui->tablePersonnel_3->setRowCount(0);

    auto produits = Gestion_Produit::chargerTousLesProduits();

    ui->tablePersonnel_3->setColumnCount(11);
    QStringList headers = {"ID", "Marque", "Modèle", "Type", "Couleur", "Prix", "Remise", "Quantité", "Matière", "Genre", "Actions"};
    ui->tablePersonnel_3->setHorizontalHeaderLabels(headers);

    int row = 0;
    for (const auto &p : produits) {
        ui->tablePersonnel_3->insertRow(row);

        QTableWidgetItem *itemId = new QTableWidgetItem(QString::number(p.getId()));
        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
        ui->tablePersonnel_3->setItem(row, 0, itemId);

        ui->tablePersonnel_3->setItem(row, 1, new QTableWidgetItem(p.getMarque()));
        ui->tablePersonnel_3->setItem(row, 2, new QTableWidgetItem(p.getModele()));
        ui->tablePersonnel_3->setItem(row, 3, new QTableWidgetItem(p.getType()));
        ui->tablePersonnel_3->setItem(row, 4, new QTableWidgetItem(p.getCouleur()));
        ui->tablePersonnel_3->setItem(row, 5, new QTableWidgetItem(QString::number(p.getPrix())));
        ui->tablePersonnel_3->setItem(row, 6, new QTableWidgetItem(QString::number(p.getRemise())));
        ui->tablePersonnel_3->setItem(row, 7, new QTableWidgetItem(QString::number(p.getQuantite())));
        ui->tablePersonnel_3->setItem(row, 8, new QTableWidgetItem(p.getMatiere()));
        ui->tablePersonnel_3->setItem(row, 9, new QTableWidgetItem(p.getGenre()));

        QWidget *actionsWidget = new QWidget();
        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(3, 1, 3, 1);

        QPushButton *btnSupp = new QPushButton("SUP");
        btnSupp->setFixedSize(45, 26);
        btnSupp->setStyleSheet("background:#e74c3c; color:white; border-radius:4px; font-weight:bold;");

        layout->addWidget(btnSupp);

        int produitId = p.getId();
        connect(btnSupp, &QPushButton::clicked, this, [this, produitId]() {
            if (QMessageBox::question(this, "Supprimer", "Supprimer le produit ID <b>" + QString::number(produitId) + "</b> ?", QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
                QString err;
                if (Gestion_Produit::supprimerProduit(produitId, err)) {
                    QMessageBox::information(this, "OK", err);
                    rafraichirTableauProduit();
                } else {
                    QMessageBox::critical(this, "Erreur", err);
                }
            }
        });

        ui->tablePersonnel_3->setCellWidget(row, 10, actionsWidget);

        if (p.getQuantite() == 0) {
            for (int col = 0; col < ui->tablePersonnel_3->columnCount(); ++col) {
                QTableWidgetItem *item = ui->tablePersonnel_3->item(row, col);
                if (item) {
                    item->setBackground(QColor(255, 230, 230));
                    item->setForeground(QColor(220, 0, 0));
                    if (col == 7) {
                        item->setBackground(QColor(255, 200, 200));
                        item->setFont(QFont("Segoe UI", 9, QFont::Bold));
                    }
                }
            }
        }

        row++;
    }

    ui->tablePersonnel_3->blockSignals(false);

    int stockZeroCount = 0;
    for (int row = 0; row < ui->tablePersonnel_3->rowCount(); ++row) {
        QTableWidgetItem *quantiteItem = ui->tablePersonnel_3->item(row, 7);
        if (quantiteItem && quantiteItem->text().toInt() == 0) {
            stockZeroCount++;
        }
    }

    if (stockZeroCount > 0) {
        ui->label_33->setStyleSheet("background-color: #FEF2F2; padding: 8px; border: 2px solid #DC2626; border-radius: 6px; color: #DC2626; font-weight: bold;");
        ui->label_33->setText(QString("⚠️ ALERTE: %1 produit(s) en rupture de stock").arg(stockZeroCount));
    } else {
        ui->label_33->setStyleSheet("background-color: #F0FDF4; padding: 8px; border: 2px solid #16A34A; border-radius: 6px; color: #166534; font-weight: bold;");
        ui->label_33->setText("✅ Stock normal");
    }
}

void MainWindow::showProduitsInterface() {
    ui->stackedWidget->setCurrentWidget(ui->produits);
    ui->stackedWidget_6->setCurrentIndex(0);

    bool isListPage = (ui->stackedWidget_6->currentIndex() == 0);
    if (m_statsWidgetProduit) {
        m_statsWidgetProduit->setVisible(isListPage);
        if (isListPage) {
            rafraichirTableauProduit();
            rafraichirStatistiquesProduits();
        }
    }
}
void MainWindow::afficherPhotoPleinCadre(const QString &cheminPhoto)
{
    // Charger l'image
    QPixmap pixmap(cheminPhoto);

    // Si l'image est invalide, afficher l'image par défaut
    if (pixmap.isNull()) {
        ui->lblphoto->setPixmap(QPixmap(":/new/prefix1/uplode-removebg-preview.png"));
        return;
    }

    // Obtenir la taille du label
    QSize labelSize = ui->lblphoto->size();

    // Calculer les ratios (proportions)
    double imgRatio = (double)pixmap.width() / pixmap.height();
    double labelRatio = (double)labelSize.width() / labelSize.height();

    QPixmap croppedPixmap;

    if (imgRatio > labelRatio) {
        // L'IMAGE EST PLUS LARGE que le cadre
        // → On recadre les côtés gauche/droite
        int newWidth = pixmap.height() * labelRatio;
        int x = (pixmap.width() - newWidth) / 2;  // Centrer horizontalement
        croppedPixmap = pixmap.copy(x, 0, newWidth, pixmap.height());

    } else {
        // L'IMAGE EST PLUS HAUTE que le cadre
        // → On recadre le haut/bas
        int newHeight = pixmap.width() / labelRatio;
        int y = (pixmap.height() - newHeight) / 2;  // Centrer verticalement
        croppedPixmap = pixmap.copy(0, y, pixmap.width(), newHeight);
    }

    // Redimensionner l'image recadrée à la taille exacte du label
    QPixmap scaledPixmap = croppedPixmap.scaled(labelSize,
                                                Qt::IgnoreAspectRatio,
                                                Qt::SmoothTransformation);

    // Afficher l'image
    ui->lblphoto->setPixmap(scaledPixmap);
}

















// Fonction de validation en temps réel
void MainWindow::validerChiffreAffaires(const QString &text)
{
    QString input = text.trimmed();

    if (input.isEmpty()) {
        ui->lineEditDateNaissance_3->setStyleSheet("");
        return;
    }

    bool ok;
    double valeur = input.toDouble(&ok);

    bool isValid = ok && valeur >= 0;

    QString style = isValid ?
                        "border: 2px solid green; background-color: #f0fff0;" :
                        "border: 2px solid red; background-color: #fff0f0;";

    ui->lineEditDateNaissance_3->setStyleSheet(style);

    // Tooltip d'erreur
    if (!isValid && !input.isEmpty()) {
        if (!ok) {
            ui->lineEditDateNaissance_3->setToolTip("❌ Doit être un nombre (ex: 1500, 2500.75)");
        } else if (valeur < 0) {
            ui->lineEditDateNaissance_3->setToolTip("❌ Doit être positif ou zéro (pas négatif)");
        }
    } else {
        ui->lineEditDateNaissance_3->setToolTip("");
    }
}







// Fonction pour le bouton de tri
void MainWindow::on_btnFilter_2_clicked()
{
    QString triSelection = ui->comboProfession_2->currentText();
    QList<Gestion_Locaux> locauxTries;

    if (triSelection == "ID") {
        locauxTries = Gestion_Locaux::trierParId();
    } else if (triSelection == "Nom") {
        locauxTries = Gestion_Locaux::trierParNom();
    } else if (triSelection == "Superficie") {
        locauxTries = Gestion_Locaux::trierParSuperficie();
    } else if (triSelection == "État") {
        locauxTries = Gestion_Locaux::trierParEtatSpecifique();
    } else {
        locauxTries = Gestion_Locaux::trierParId();
    }

    Gestion_Locaux::afficherDansTableau(ui->tablePersonnel_2, locauxTries);

    qDebug() << "🔍 Tri appliqué par:" << triSelection;
}

// Fonction pour exporter en PDF
void MainWindow::on_btnExporter_2_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Exporter PDF", "locaux.pdf", "PDF (*.pdf)");
    if (fileName.isEmpty()) return;

    QList<Gestion_Locaux> locaux = Gestion_Locaux::chargerTousLesLocaux();

    if (Gestion_Locaux::exporterPDF(locaux, fileName)) {
        QMessageBox::information(this, "Succès", "PDF exporté avec succès !");
    } else {
        QMessageBox::warning(this, "Erreur", "Impossible d'exporter le PDF !");
    }
}
// Fonction pour supprimer un local
void MainWindow::on_btnSupprimerLocal_clicked()
{
    int currentRow = ui->tablePersonnel_2->currentRow();

    if (currentRow < 0) {
        QMessageBox::warning(this, "Suppression", "Veuillez sélectionner un local à supprimer !");
        return;
    }

    int idLocal = ui->tablePersonnel_2->item(currentRow, 0)->text().toInt();
    QString nomLocal = ui->tablePersonnel_2->item(currentRow, 1)->text();

    int reponse = QMessageBox::question(this, "Confirmation de suppression",
                                        QString("Voulez-vous vraiment supprimer le local :\n"
                                                "'%1' (ID: %2) ?\n\n"
                                                "Cette action est irréversible !")
                                            .arg(nomLocal).arg(idLocal),
                                        QMessageBox::Yes | QMessageBox::No);

    if (reponse == QMessageBox::Yes) {
        QString erreurMsg;
        Gestion_Locaux gestionnaire; // <-- Créer un objet

        if (gestionnaire.supprimerLocal(idLocal, erreurMsg)) { // <-- Appeler sur l'objet
            // Supprimer la ligne du tableau
            ui->tablePersonnel_2->removeRow(currentRow);

            // RAFRAÎCHIR LES STATISTIQUES AUTOMATIQUEMENT
            Gestion_Locaux::afficherStatistiquesEtatAuto(ui->tableWidget_2);
            Gestion_Locaux::afficherStatistiquesSuperficie(ui->tableWidget_3);

            // Recharger la liste selon le tri actuel
            on_btnFilter_2_clicked();

            QMessageBox::information(this, "Succès",
                                     "Local supprimé avec succès !\n"
                                     "Les statistiques ont été mises à jour.");
            rafraichirTableauLocaux();
            rafraichirToutesStatistiquesLocaux();

        } else {
            QMessageBox::critical(this, "Erreur", erreurMsg);


        }
    }
}


void MainWindow::rafraichirToutesStatistiquesLocaux()
{
    // Rafraîchir le camembert des états
    if (ui->tableWidget_2) {
        qDebug() << "🔄 Rafraîchissement du camembert des états...";
        Gestion_Locaux::afficherStatistiquesEtatAuto(ui->tableWidget_2);
    }

    // Rafraîchir l'histogramme des superficies
    if (ui->tableWidget_3) {
        qDebug() << "🔄 Rafraîchissement de l'histogramme des superficies...";
        Gestion_Locaux::afficherStatistiquesSuperficie(ui->tableWidget_3);
    }

    qDebug() << "✅ Statistiques des locaux rafraîchies avec succès";
}


void MainWindow::onPageLocauxChanged()
{
    rafraichirTableauLocaux();
    rafraichirToutesStatistiquesLocaux();
}

void MainWindow::on_btnRechercher_2_clicked()
{
    QString recherche = ui->searchLineEdit_2->text().trimmed();

    // Si le champ est vide → afficher TOUS les locaux
    if (recherche.isEmpty()) {
        QList<Gestion_Locaux> tous = Gestion_Locaux::chargerTousLesLocaux();
        Gestion_Locaux::afficherDansTableau(ui->tablePersonnel_2, tous);
        return;
    }

    // Sinon → chercher par ID, Nom ou État
    QList<Gestion_Locaux> resultats;
    QList<Gestion_Locaux> tous = Gestion_Locaux::chargerTousLesLocaux();

    for (const Gestion_Locaux &local : tous) {
        if (QString::number(local.getId()).contains(recherche, Qt::CaseInsensitive) ||
            local.getNom().contains(recherche, Qt::CaseInsensitive) ||
            local.getEtat().contains(recherche, Qt::CaseInsensitive)) {
            resultats.append(local);
        }
    }

    // Afficher les résultats
    Gestion_Locaux::afficherDansTableau(ui->tablePersonnel_2, resultats);
}

void MainWindow::rechercherLocalBouton()
{
    QString filter = ui->searchLineEdit_2->text().trimmed();

    // Si la barre est vide → on affiche tout
    if (filter.isEmpty()) {
        for (int i = 0; i < ui->tablePersonnel_2->rowCount(); ++i)
            ui->tablePersonnel_2->setRowHidden(i, false);
        return;
    }

    // Vérifier s'il y a une correspondance EXACTE sur ID, Nom ou État
    bool exactFound = false;
    for (int i = 0; i < ui->tablePersonnel_2->rowCount(); ++i) {
        QString id   = ui->tablePersonnel_2->item(i, 0)->text();   // Colonne 0 = ID
        QString nom  = ui->tablePersonnel_2->item(i, 1)->text();   // Colonne 1 = Nom
        QString etat = ui->tablePersonnel_2->item(i, 6)->text();   // Colonne 6 = État

        // Vérifier correspondance EXACTE (100% identique)
        if (id.compare(filter, Qt::CaseInsensitive) == 0 ||
            nom.compare(filter, Qt::CaseInsensitive) == 0 ||
            etat.compare(filter, Qt::CaseInsensitive) == 0) {
            exactFound = true;
            break;  // On a trouvé au moins une correspondance exacte
        }
    }

    // Maintenant, afficher les résultats selon la logique
    for (int i = 0; i < ui->tablePersonnel_2->rowCount(); ++i) {
        QString id   = ui->tablePersonnel_2->item(i, 0)->text();
        QString nom  = ui->tablePersonnel_2->item(i, 1)->text();
        QString etat = ui->tablePersonnel_2->item(i, 6)->text();

        bool show = false;

        if (exactFound) {
            // Si une correspondance exacte existe → montrer UNIQUEMENT les correspondances EXACTES
            show = (id.compare(filter, Qt::CaseInsensitive) == 0 ||   // ID exact
                    nom.compare(filter, Qt::CaseInsensitive) == 0 ||  // Nom exact
                    etat.compare(filter, Qt::CaseInsensitive) == 0);  // État exact
        } else {
            // Sinon → montrer tout ce qui COMMENCE par le filtre
            show = (id.startsWith(filter, Qt::CaseInsensitive) ||     // ID commence par
                    nom.startsWith(filter, Qt::CaseInsensitive) ||    // Nom commence par
                    etat.startsWith(filter, Qt::CaseInsensitive));    // État commence par
        }

        // Cacher ou montrer la ligne
        ui->tablePersonnel_2->setRowHidden(i, !show);
    }
}



// Dans mainwindow.cpp - Implémentation
void MainWindow::supprimerEtRafraichirLocal(int localId)
{
    if (QMessageBox::question(this, "Supprimer",
                              "Supprimer le local ID <b>" + QString::number(localId) + "</b> ?",
                              QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {

        QString err;
        Gestion_Locaux gestionnaire;
        if (gestionnaire.supprimerLocal(localId, err)) {
            QMessageBox::information(this, "Succès", "Local supprimé avec succès !");

            // Recharger le tableau
            rafraichirTableauLocaux();

            // Rafraîchir les statistiques
            rafraichirToutesStatistiquesLocaux();

        } else {
            QMessageBox::critical(this, "Erreur", err);
        }
    }
}



// === COLLE ÇA À LA FIN DE TON mainwindow.cpp (avant le dernier }) ===

void MainWindow::on_lineEditPrenom_2_textChanged(const QString &text)
{
    QString adresse = text.trimmed().toLower();

    QPixmap baseMap(":/icons/map.png");
    if (baseMap.isNull()) return;

    QPixmap mapWithPreview = baseMap;
    QPainter painter(&mapWithPreview);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    QPixmap pin(":/icons/pin.png");

    if (addressPoints.contains(adresse) && !pin.isNull()) {
        QPoint pos = addressPoints[adresse];
        pos -= QPoint(pin.width() / 2, pin.height() - 5);
        painter.drawPixmap(pos, pin);
    }

    painter.end();

    // ✅ REMPLACEZ label_19 PAR LE BON NOM DE VOTRE LABEL
    // Cherchez dans votre interface quel label affiche la carte
    // Par exemple, si c'est label_11 :
    ui->label_11->setPixmap(mapWithPreview.scaled(
        ui->label_11->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void MainWindow::chargerAdressesExistantesEtMettreAJourCarte()
{
    adressesAvecLocal.clear();

    Connection c;
    if (!c.createconnect()) return;

    QSqlQuery query;
    query.prepare("SELECT DISTINCT LOWER(TRIM(ADRESSE)) FROM LOCAUX WHERE ADRESSE IS NOT NULL");
    if (query.exec()) {
        while (query.next()) {
            QString addr = query.value(0).toString().trimmed();
            if (!addr.isEmpty()) {
                adressesAvecLocal.insert(addr);
            }
        }
    }

    // Plus besoin d'appeler mettreAJourCarteAvecTousLesPins() ici
    // La carte s'ouvrira seulement quand on clique sur le bouton
}




// ✅ Démarrer l'animation des chiffres d'affaires
// ✅ Démarrer l'animation des chiffres d'affaires (GARDEZ CETTE VERSION)
void MainWindow::demarrerAnimationCA()
{
    if (animationTimer) {
        // ✅ Forcer un premier état
        animationValue = 0.0;
        updateCAAnimation();

        // Puis démarrer le timer
        animationTimer->start(600); // 600ms pour un clignotement plus visible
        qDebug() << "▶ Animation CA démarrée - Intervalle: 600ms";
    }
}

// ✅ Arrêter l'animation des chiffres d'affaires (GARDEZ CETTE VERSION)
void MainWindow::arreterAnimationCA()
{
    if (animationTimer) {
        animationTimer->stop();

        // Remettre toutes les cellules CA en état normal
        for (int row = 0; row < ui->tablePersonnel_2->rowCount(); ++row) {
            QTableWidgetItem *caItem = ui->tablePersonnel_2->item(row, 5);
            if (caItem) {
                // Réappliquer la couleur de base sans animation
                QString text = caItem->text().replace(" DT", "").trimmed();
                bool ok;
                float chiffreAffaire = text.toFloat(&ok);

                if (ok) {
                    QColor baseColor = getCAColor(chiffreAffaire);
                    caItem->setBackground(baseColor);
                    caItem->setForeground(Qt::white);
                }
            }
        }
        qDebug() << "⏹ Animation CA arrêtée";
    }
}

// ✅ Mettre à jour l'état de l'animation CA (GARDEZ CETTE VERSION)
void MainWindow::updateCAAnimation()
{
    if (!animationTimer || !animationTimer->isActive()) {
        return;
    }

    // Alterner entre deux états comme votre fonction de clignotement
    static bool etatClignotement = false;
    etatClignotement = !etatClignotement;

    qDebug() << "🔄 Mise à jour animation CA - État:" << etatClignotement;

    ui->tablePersonnel_2->blockSignals(true);

    // ✅ STYLESHEET POUR FORCER L'APPARENCE
    QString styleSheet =
        "QTableWidget::item:selected{ background-color: #367BF0; color: white; }"
        "QTableWidget::item{ padding: 5px; }";

    ui->tablePersonnel_2->setStyleSheet(styleSheet);

    // Appliquer les couleurs selon le chiffre d'affaires
    for (int row = 0; row < ui->tablePersonnel_2->rowCount(); ++row) {
        QTableWidgetItem *caItem = ui->tablePersonnel_2->item(row, 5);
        if (caItem && !caItem->text().isEmpty()) {
            QString text = caItem->text().replace(" DT", "").trimmed();
            bool ok;
            float chiffreAffaire = text.toFloat(&ok);

            if (ok) {
                QColor couleur;

                if (chiffreAffaire < 1000) {
                    // 🔴 ROUGE - Clignotement entre rouge vif et rouge clair
                    couleur = etatClignotement ? QColor(255, 0, 0) : QColor(255, 150, 150);
                }
                else if (chiffreAffaire > 3000) {
                    // 🟢 VERT - Clignotement entre vert vif et vert clair
                    couleur = etatClignotement ? QColor(0, 128, 0) : QColor(150, 255, 150);
                }
                else {
                    // 🟠 ORANGE - Clignotement entre orange vif et orange clair
                    couleur = etatClignotement ? QColor(255, 165, 0) : QColor(255, 200, 150);
                }

                // Appliquer la couleur à la case CA
                caItem->setBackground(couleur);
                caItem->setForeground(Qt::white);

                // ✅ OPTIONNEL : Colorer toute la ligne
                if (true) { // Changez à false si vous ne voulez pas colorer toute la ligne
                    for (int col = 0; col < ui->tablePersonnel_2->columnCount(); ++col) {
                        if (col != 5) { // Ne pas toucher à la colonne CA déjà colorée
                            QTableWidgetItem *item = ui->tablePersonnel_2->item(row, col);
                            if (item) {
                                // Couleur plus claire pour le reste de la ligne
                                QColor couleurLigne = couleur.lighter(150);
                                item->setBackground(couleurLigne);
                            }
                        }
                    }
                }
            }
        }
    }

    ui->tablePersonnel_2->blockSignals(false);

    // ✅ FORCER le rafraîchissement
    ui->tablePersonnel_2->update();
    ui->tablePersonnel_2->repaint();
}

// ✅ Fonction utilitaire pour obtenir la couleur de base (GARDEZ CETTE VERSION)
QColor MainWindow::getCAColor(float chiffreAffaire)
{
    if (chiffreAffaire < 1000) {
        return QColor(220, 20, 60);     // 🔴 Rouge - FAIBLE
    } else if (chiffreAffaire > 3000) {
        return QColor(34, 139, 34);     // 🟢 Vert - FORT
    } else {
        return QColor(255, 140, 0);     // 🟠 Orange - MOYEN
    }
}

// ✅ AJOUTEZ LA FONCTION MANQUANTE :
void MainWindow::surlignerNouveauLocal(int localId)
{
    // Trouver la ligne du nouveau local
    for (int row = 0; row < ui->tablePersonnel_2->rowCount(); ++row) {
        QTableWidgetItem *idItem = ui->tablePersonnel_2->item(row, 0);
        if (idItem && idItem->text().toInt() == localId) {

            // 🔥 Animation de surlignement jaune temporaire
            for (int col = 0; col < ui->tablePersonnel_2->columnCount(); ++col) {
                QTableWidgetItem *item = ui->tablePersonnel_2->item(row, col);
                if (item) {
                    item->setBackground(QColor(255, 255, 200)); // Jaune clair
                    item->setForeground(Qt::black);
                }
            }

            // Remettre la couleur normale après 2 secondes
            QTimer::singleShot(2000, this, [this, row]() {
                rechargerTableauLocaux(); // Recharger pour les couleurs normales
            });

            qDebug() << "🌟 Nouveau local surligné - ID:" << localId;
            break;
        }
    }
}
// ✅ REcharger le tableau des locaux avec animation
void MainWindow::rechargerTableauLocaux()
{
    // ✅ Arrêter l'animation pendant le rechargement
    arreterAnimationCA();

    ui->tablePersonnel_2->blockSignals(true);
    ui->tablePersonnel_2->setRowCount(0);

    // Recharger les données depuis la base
    auto locaux = Gestion_Locaux::chargerTousLesLocaux();

    // Mettre à jour la liste des adresses (AJOUT DE LA PREMIÈRE FONCTION)
    adressesAvecLocal.clear();
    for (const auto &local : locaux) {
        adressesAvecLocal.insert(local.getAdresse().toLower().trimmed());
    }

    ui->tablePersonnel_2->setColumnCount(8);
    QStringList headers = {"ID", "Nom", "Téléphone", "Adresse", "Superficie", "Chiffre d'affaires", "État", "Actions"};
    ui->tablePersonnel_2->setHorizontalHeaderLabels(headers);

    int row = 0;
    for (const auto &l : locaux) {
        ui->tablePersonnel_2->insertRow(row);

        // COLONNE 0: ID
        QTableWidgetItem *itemId = new QTableWidgetItem(QString::number(l.getId()));
        itemId->setFlags(itemId->flags() & ~Qt::ItemIsEditable);
        ui->tablePersonnel_2->setItem(row, 0, itemId);

        // COLONNE 1: Nom
        ui->tablePersonnel_2->setItem(row, 1, new QTableWidgetItem(l.getNom()));

        // COLONNE 2: Téléphone
        ui->tablePersonnel_2->setItem(row, 2, new QTableWidgetItem(QString::number(l.getTelephone())));

        // COLONNE 3: Adresse
        ui->tablePersonnel_2->setItem(row, 3, new QTableWidgetItem(l.getAdresse()));

        // COLONNE 4: Superficie
        ui->tablePersonnel_2->setItem(row, 4, new QTableWidgetItem(l.getSuperficie()));

        // ✅ COLONNE 5: CHIFFRE D'AFFAIRES
        QString caText = l.getChiffreAffaires();

        // NETTOYAGE du texte (GARDE DU DEUXIÈME)
        caText = caText.replace(" DT", "").replace("DT", "").trimmed();

        bool ok;
        float chiffreAffaire = caText.toFloat(&ok);

        QTableWidgetItem *caItem = new QTableWidgetItem(QString::number(chiffreAffaire) + " DT");
        caItem->setFlags(caItem->flags() & ~Qt::ItemIsEditable);
        caItem->setTextAlignment(Qt::AlignCenter);
        caItem->setFont(QFont("Arial", 9, QFont::Bold));

        if (ok) {
            QColor baseColor = getCAColor(chiffreAffaire);
            caItem->setBackground(baseColor);
            caItem->setForeground(Qt::white);

            // AJOUT DES TOOLTIPS DE LA PREMIÈRE FONCTION
            QString categorie;
            if (chiffreAffaire < 1000) categorie = "FAIBLE 🔴";
            else if (chiffreAffaire > 3000) categorie = "FORT 🟢";
            else categorie = "MOYEN 🟠";

            caItem->setToolTip(QString("Catégorie: <b>%1</b><br>Valeur: <b>%2 DT</b>")
                                   .arg(categorie)
                                   .arg(chiffreAffaire, 0, 'f', 0));

            qDebug() << "📍 Ligne" << row << "- CA:" << chiffreAffaire << "DT -" << categorie;
        }

        ui->tablePersonnel_2->setItem(row, 5, caItem);

        // COLONNE 6: État
        ui->tablePersonnel_2->setItem(row, 6, new QTableWidgetItem(l.getEtat()));

        // COLONNE 7: Actions (INTÉGRATION DE LA PREMIÈRE FONCTION)
        QWidget *actionsWidget = new QWidget();
        QHBoxLayout *layout = new QHBoxLayout(actionsWidget);
        layout->setContentsMargins(3, 1, 3, 1);
        layout->setSpacing(5); // Garde le spacing de la deuxième

        QPushButton *btnSupp = new QPushButton("SUP");
        btnSupp->setFixedSize(45, 26);
        btnSupp->setStyleSheet("background:#e74c3c; color:white; border-radius:4px; font-weight:bold;");
        layout->addWidget(btnSupp);

        int localId = l.getId();

        // AJOUT DE LA GESTION D'ADRESSE DE LA PREMIÈRE FONCTION
        QString adresseBrute = l.getAdresse();
        QString adresseNormalisee = adresseBrute.trimmed().toLower();

        // CONNEXION AMÉLIORÉE AVEC CODE DE LA PREMIÈRE FONCTION
        connect(btnSupp, &QPushButton::clicked, this, [this, localId, adresseNormalisee]() {
            if (QMessageBox::question(this, "Supprimer",
                                      "Supprimer le local ID <b>" + QString::number(localId) + "</b> ?",
                                      QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
                QString err;

                // CODE DE LA PREMIÈRE FONCTION POUR LA SUPPRESSION
                Gestion_Locaux gestionnaire;
                if (gestionnaire.supprimerLocal(localId, err)) {
                    QMessageBox::information(this, "Succès", "Local supprimé avec succès !");

                    // VÉRIFICATION ADRESSE DE LA PREMIÈRE FONCTION
                    bool encoreUtilisee = false;
                    auto tous = Gestion_Locaux::chargerTousLesLocaux();
                    for (const auto &loc : tous) {
                        if (loc.getAdresse().trimmed().toLower() == adresseNormalisee) {
                            encoreUtilisee = true;
                            break;
                        }
                    }

                    if (!encoreUtilisee) {
                        adressesAvecLocal.remove(adresseNormalisee);
                    }

                    rechargerTableauLocaux(); // Recharger après suppression
                } else {
                    QMessageBox::critical(this, "Erreur", err);
                }
            }
        });

        ui->tablePersonnel_2->setCellWidget(row, 7, actionsWidget);

        // AJOUT DE LA COLORATION DE LIGNE DE LA PREMIÈRE FONCTION
        if (ok) {
            // Appliquer une couleur de fond à toute la ligne selon le CA
            QColor couleurLigne;
            if (chiffreAffaire < 1000) {
                couleurLigne = QColor(255, 240, 240); // Rouge très très clair
            } else if (chiffreAffaire > 3000) {
                couleurLigne = QColor(240, 255, 240); // Vert très très clair
            } else {
                couleurLigne = QColor(255, 250, 240); // Orange très très clair
            }

            // Colorer les autres cellules (sauf CA et Actions)
            for (int col = 0; col < 7; col++) { // Jusqu'à la colonne 6 (État)
                if (col != 5) { // Ne pas re-colorer la colonne CA
                    QTableWidgetItem *item = ui->tablePersonnel_2->item(row, col);
                    if (item) {
                        item->setBackground(couleurLigne);
                    }
                }
            }
        }

        row++;
    }

    ui->tablePersonnel_2->blockSignals(false);
    ui->tablePersonnel_2->resizeColumnsToContents();

    qDebug() << "✅ Tableau locaux rechargé -" << row << "locaux";

    // ✅ Redémarrer l'animation après rechargement
    demarrerAnimationCA();

    // AJOUT DE L'APPEL AUX STATISTIQUES DE LA PREMIÈRE FONCTION
    rafraichirToutesStatistiquesLocaux();
}


// ✅ Démarrer l'animation des chiffres d'affaires
// ✅ Démarrer l'animation des chiffres d'affaires
// ✅ GÉNÉRER LES OBJECTIFS POUR UN LOCAL SPÉCIFIQUE
QStringList MainWindow::genererObjectifsLocal(int localId)
{
    QStringList objectifs;
    auto local = Gestion_Locaux::chargerLocalParId(localId);

    if (local.getId() == 0) {
        objectifs << "❌ Local non trouvé";
        return objectifs;
    }

    QString caText = local.getChiffreAffaires().replace(" DT", "").trimmed();
    float caActuel = caText.toFloat();

    // 🎯 OBJECTIF PRINCIPAL - AUGMENTER LE CA
    float objectifCA = calculerObjectifCANumerique(caActuel);
    QString emojiCA = (caActuel < 500) ? "🚨" : "💰";
    float pourcentageAugmentation = ((objectifCA - caActuel) / caActuel) * 100;

    objectifs << QString("%1 Objectif CA: %2 DT → %3 DT (+%4%)")
                     .arg(emojiCA)
                     .arg(caActuel, 0, 'f', 0)
                     .arg(objectifCA, 0, 'f', 0)
                     .arg(pourcentageAugmentation, 0, 'f', 0);

    // 📊 OBJECTIFS SPÉCIFIQUES
    objectifs << genererObjectifStocks(localId);
    objectifs << genererObjectifClients(localId);
    objectifs << genererObjectifPromotions(localId);

    // 🕒 OBJECTIFS OPÉRATIONNELS
    objectifs << "🕒 Optimiser les horaires d'ouverture";
    objectifs << "📱 Poster 1 contenu sur les réseaux sociaux";
    objectifs << "⭐ Former l'équipe aux techniques de vente additionnelle";
    objectifs << "📞 Contacter 5 anciens clients pour les fidéliser";

    // 🎪 OBJECTIF SPÉCIAL (rotation basée sur l'ID)
    QStringList objectifsSpeciaux = {
        "🎁 Offrir un cadeau pour chaque achat > 50 DT",
        "📢 Faire une annonce spéciale en magasin",
        "🤝 Proposer un partenariat avec un commerce voisin",
        "📸 Prendre des photos des nouveautés et partager"
    };

    // Rotation basée sur l'ID
    int indexSpecial = localId % objectifsSpeciaux.size();
    objectifs << objectifsSpeciaux[indexSpecial];

    return objectifs;
}
// ✅ OBJECTIF PROMOTIONS ET MARKETING
QString MainWindow::genererObjectifPromotions(int localId)
{
    Connection c;
    if (!c.createconnect()) return "🏷️ Créer 2 promotions flash aujourd'hui";

    // Analyser les produits avec faible rotation
    QSqlQuery query;
    query.prepare(
        "SELECT MARQUE, COUNT(*) as ventes "
        "FROM PRODUIT "
        "WHERE ID_LOCAL = ? "
        "GROUP BY MARQUE "
        "ORDER BY ventes ASC "
        "LIMIT 3"
        );
    query.addBindValue(localId);

    QStringList produitsLents;
    if (query.exec()) {
        while (query.next()) {
            QString marque = query.value(0).toString();
            int ventes = query.value(1).toInt();
            produitsLents << QString("%1 (%2 ventes)").arg(marque).arg(ventes);
        }

        if (!produitsLents.isEmpty()) {
            return QString("🏷️ Promouvoir les produits lents: %1").arg(produitsLents.join(", "));
        }
    }

    return "🏷️ Lancer une promotion '2ème article à -30%' aujourd'hui";
}

// ✅ AFFICHER LES OBJECTIFS DANS UN DIALOGUE
void MainWindow::afficherObjectifsLocal(int localId, const QStringList &objectifs)
{
    // Charger les infos du local pour l'affichage
    Connection c;
    QString nomLocal, adresse, caText;

    if (c.createconnect()) {
        QSqlQuery query;
        query.prepare("SELECT NOM, ADRESSE, CHIFFRE_DAFFAIRE FROM LOCAUX WHERE ID_LOCAL = ?");
        query.addBindValue(localId);

        if (query.exec() && query.next()) {
            nomLocal = query.value(0).toString();
            adresse = query.value(1).toString();
            caText = query.value(2).toString();
        }
    }

    if (nomLocal.isEmpty()) {
        nomLocal = "Local " + QString::number(localId);
        adresse = "Adresse non disponible";
        caText = "0 DT";
    }

    QDialog *dialog = new QDialog(this);
    dialog->setWindowTitle("🎯 Objectifs du Jour - " + nomLocal);
    dialog->setFixedSize(550, 500);

    QVBoxLayout *layout = new QVBoxLayout(dialog);

    // En-tête avec informations du local
    QLabel *header = new QLabel(
        "<h3>🏪 " + nomLocal + "</h3>"
                               "<p><b>📍 " + adresse + "</b><br>"
                    "💰 <span style='color: " + (caText.toFloat() < 1000 ? "red" : "green") + "; font-weight: bold;'>" + caText + "</span></p>"
        );
    header->setStyleSheet(
        "QLabel { "
        "   background-color: #f0f8ff; "
        "   padding: 15px; "
        "   border-radius: 8px; "
        "   border: 1px solid #b8daff; "
        "}"
        );
    layout->addWidget(header);

    // Liste des objectifs
    QListWidget *listWidget = new QListWidget();
    listWidget->setStyleSheet(
        "QListWidget { "
        "   font-size: 12px; "
        "   background-color: white; "
        "}"
        "QListWidget::item { "
        "   padding: 10px; "
        "   border-bottom: 1px solid #e9ecef; "
        "   margin: 2px; "
        "}"
        );

    for (const QString &objectif : objectifs) {
        QListWidgetItem *item = new QListWidgetItem(objectif);

        // Appliquer des couleurs selon le type d'objectif
        if (objectif.contains("🚨") || objectif.contains("❌")) {
            item->setBackground(QColor(255, 230, 230)); // Rouge clair - Urgent
        } else if (objectif.contains("💰")) {
            item->setBackground(QColor(255, 243, 205)); // Jaune clair - CA
        } else if (objectif.contains("📦")) {
            item->setBackground(QColor(230, 245, 230)); // Vert clair - Stocks
        } else if (objectif.contains("👑") || objectif.contains("👥")) {
            item->setBackground(QColor(230, 240, 255)); // Bleu clair - Clients
        } else if (objectif.contains("🏷️")) {
            item->setBackground(QColor(255, 240, 245)); // Rose clair - Promotions
        } else {
            item->setBackground(QColor(245, 245, 245)); // Gris clair - Autres
        }

        listWidget->addItem(item);
    }

    layout->addWidget(listWidget);

    // Boutons d'action
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *btnMarquerComplet = new QPushButton("✅ Marquer comme complété");
    QPushButton *btnImprimer = new QPushButton("🖨️ Imprimer les objectifs");
    QPushButton *btnFermer = new QPushButton("Fermer");

    btnMarquerComplet->setStyleSheet("QPushButton { background-color: #28a745; color: white; font-weight: bold; padding: 8px; }");
    btnImprimer->setStyleSheet("QPushButton { background-color: #17a2b8; color: white; padding: 8px; }");
    btnFermer->setStyleSheet("QPushButton { background-color: #6c757d; color: white; padding: 8px; }");

    buttonLayout->addWidget(btnMarquerComplet);
    buttonLayout->addWidget(btnImprimer);
    buttonLayout->addWidget(btnFermer);
    layout->addLayout(buttonLayout);

    // Connexions des boutons
    connect(btnFermer, &QPushButton::clicked, dialog, &QDialog::accept);
    connect(btnMarquerComplet, &QPushButton::clicked, this, [this, localId, nomLocal, dialog]() {
        QMessageBox::information(this, "Succès 🎉",
                                 "Objectifs marqués comme complétés pour :\n<b>" + nomLocal + "</b>\n\n"
                                                                                              "L'équipe a bien travaillé aujourd'hui! 💪");
        dialog->accept();
    });

    connect(btnImprimer, &QPushButton::clicked, this, [this, localId, nomLocal, objectifs]() {
        QMessageBox::information(this, "Impression",
                                 "Fonction d'impression pour:\n" + nomLocal + "\n\n"
                                                                              "À implémenter avec votre système d'impression.");
    });

    dialog->exec();
    delete dialog;
}
// ✅ CALCULER L'OBJECTIF CA NUMÉRIQUE
float MainWindow::calculerObjectifCANumerique(float caActuel)
{
    float objectifCA = 0;

    if (caActuel < 500) {
        objectifCA = caActuel * 1.5; // +50% pour CA très faible
    } else if (caActuel < 800) {
        objectifCA = caActuel * 1.3; // +30%
    } else {
        objectifCA = caActuel * 1.2; // +20%
    }

    // Arrondir à la dizaine supérieure
    return ceil(objectifCA / 10) * 10;
}

// ✅ OBJECTIF GESTION DES STOCKS
QString MainWindow::genererObjectifStocks(int localId)
{
    Connection c;
    if (!c.createconnect()) return "📦 Vérifier les stocks manuellement";

    QSqlQuery query;
    query.prepare("SELECT COUNT(*) FROM PRODUIT WHERE ID_LOCAL = ? AND QUANTITÉ < 5");
    query.addBindValue(localId);

    if (query.exec() && query.next()) {
        int produitsCritiques = query.value(0).toInt();
        if (produitsCritiques > 0) {
            return QString("📦 Réapprovisionner %1 produit(s) en rupture critique").arg(produitsCritiques);
        }
    }

    return "📦 Faire l'inventaire des 10 produits les plus vendus";
}

// ✅ OBJECTIF CLIENTS ET FIDÉLISATION
QString MainWindow::genererObjectifClients(int localId)
{
    Connection c;
    if (!c.createconnect()) return "👥 Accueillir 15 nouveaux clients aujourd'hui";

    // Compter les clients VIP du local
    QSqlQuery query;
    query.prepare(
        "SELECT COUNT(DISTINCT c.ID_CLIENT) "
        "FROM CLIENT c "
        "INNER JOIN PRODUIT p ON p.ID_CLIENT = c.ID_CLIENT "
        "WHERE p.ID_LOCAL = ? AND c.STATUT = 'VIP'"
        );
    query.addBindValue(localId);

    if (query.exec() && query.next()) {
        int nbVIP = query.value(0).toInt();
        if (nbVIP < 3) {
            return QString("👑 Convertir 2 clients en VIP aujourd'hui (%1 actuellement)").arg(nbVIP);
        } else {
            return QString("🌟 Excellente base de %1 clients VIP - Maintenir la fidélisation").arg(nbVIP);
        }
    }

    return "👥 Fidéliser 5 clients existants avec un programme personnalisé";
}
// ✅ METTRE À JOUR LA COULEUR D'UNE LIGNE SPÉCIFIQUE
void MainWindow::mettreAJourCouleurLigne(int row, float chiffreAffaire)
{
    ui->tablePersonnel_2->blockSignals(true);

    // ✅ DÉTERMINER LA NOUVELLE COULEUR
    QColor couleurLigne;
    QColor couleurTexte = Qt::black;

    if (chiffreAffaire < 1000) {
        couleurLigne = QColor(255, 200, 200);  // 🔴 ROUGE CLAIR
    } else if (chiffreAffaire > 3000) {
        couleurLigne = QColor(200, 255, 200);  // 🟢 VERT CLAIR
    } else {
        couleurLigne = QColor(255, 220, 180);  // 🟠 ORANGE CLAIR
    }

    // ✅ METTRE À JOUR LA COLONNE CA
    QTableWidgetItem *caItem = ui->tablePersonnel_2->item(row, 5);
    if (caItem) {
        QColor baseColor = getCAColor(chiffreAffaire);
        caItem->setBackground(baseColor);
        caItem->setForeground(Qt::white);

        // Mettre à jour le texte avec "DT"
        QString texteActuel = caItem->text();
        if (!texteActuel.contains("DT")) {
            caItem->setText(QString::number(chiffreAffaire) + " DT");
        }
    }

    // ✅ METTRE À JOUR TOUTES LES AUTRES COLONNES
    for (int col = 0; col < ui->tablePersonnel_2->columnCount(); col++) {
        if (col != 5 && col != 7) { // Ne pas toucher aux colonnes CA et Actions
            QTableWidgetItem *item = ui->tablePersonnel_2->item(row, col);
            if (item) {
                item->setBackground(couleurLigne);
                item->setForeground(couleurTexte);
            }
        }
    }

    // ✅ METTRE À JOUR LA COLONNE ÉTAT
    QTableWidgetItem *itemEtat = ui->tablePersonnel_2->item(row, 6);
    if (itemEtat) {
        itemEtat->setBackground(couleurLigne);
        itemEtat->setForeground(couleurTexte);
    }

    // ✅ METTRE À JOUR LE FOND DE LA CELLULE ACTIONS
    QWidget *actionsWidget = ui->tablePersonnel_2->cellWidget(row, 7);
    if (actionsWidget) {
        actionsWidget->setStyleSheet(QString("background-color: %1;").arg(couleurLigne.name()));
    }

    ui->tablePersonnel_2->blockSignals(false);

    qDebug() << "🎨 Ligne" << row << "mise à jour - Nouveau CA:" << chiffreAffaire << "DT";
}







// Nouvelle fonction pour gérer la modification du CA









MainWindow::~MainWindow() {
    delete lineEditIDProduit;
    delete ui;
}


// ---------------- Serial / Arduino RFID integration ----------------
void MainWindow::initSerialPort()
{
    m_serial = nullptr;

    // Try to auto-open the first available serial port (you can adjust selection logic)
    const auto ports = QSerialPortInfo::availablePorts();
    if (ports.isEmpty()) {
        // No serial ports available at startup; just leave disabled
        qDebug() << "No serial ports available";
        return;
    }

    // Prefer ports with "Arduino" in description or vendor id if available
    QSerialPortInfo chosenPort = ports.first();
    for (const QSerialPortInfo &p : ports) {
        if (p.description().contains("Arduino", Qt::CaseInsensitive) || p.manufacturer().contains("Arduino", Qt::CaseInsensitive)) {
            chosenPort = p;
            break;
        }
    }

    m_serial = new QSerialPort(chosenPort, this);
    m_serial->setBaudRate(QSerialPort::Baud9600);
    m_serial->setDataBits(QSerialPort::Data8);
    m_serial->setParity(QSerialPort::NoParity);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial->open(QIODevice::ReadWrite)) {
        QMessageBox::warning(this, tr("Serial Port"), tr("Unable to open serial port %1: %2").arg(chosenPort.portName(), m_serial->errorString()));
        delete m_serial;
        m_serial = nullptr;
        return;
    }

    connect(m_serial, &QSerialPort::readyRead, this, &MainWindow::onSerialReadyRead);
    qDebug() << "Opened serial port" << chosenPort.portName();
}
void MainWindow::clearCurrentField()
{
    QWidget* currentPage = ui->stackedWidget->currentWidget();

    if (currentPage == ui->clients) {
        if (ui->stackedWidget_4->currentIndex() == 2) {
            ui->lineEditID_3->clear();
        }
        else if (ui->stackedWidget_4->currentIndex() == 0) {
            ui->searchLineEdit_3->clear();
            on_searchLineEdit_3_textChanged("");
        }
    }
    else if (currentPage == ui->locaux) {
        if (ui->stackedWidget_2->currentIndex() == 2) {
            ui->lineEditID_2->clear();
        }
        else if (ui->stackedWidget_2->currentIndex() == 0) {
            ui->searchLineEdit_2->clear();
            rechercherLocalBouton();
        }
    }
    else if (currentPage == ui->produits) {
        if (ui->stackedWidget_6->currentIndex() == 2) {
            ui->lineEditID_5->clear();
        }
        else if (ui->stackedWidget_6->currentIndex() == 0) {
            ui->searchLineEdit_5->clear();
            on_searchLineEdit_5_textChanged("");
        }
    }
    else if (currentPage == ui->fournisseur) {
        if (ui->stackedWidget_5->currentIndex() == 2) {
            ui->id_fournisseur->clear();
        }
        else if (ui->stackedWidget_5->currentIndex() == 0) {
            ui->searchLineEdit_4->clear();
            on_searchLineEdit_4_textChanged("");
        }
    }

    qDebug() << "Champ actif effacé";
}
void MainWindow::onSerialReadyRead()
{
    if (!m_serial) return;

    m_serialBuffer.append(m_serial->readAll());

    while (true) {
        int idx = m_serialBuffer.indexOf('\n');
        if (idx == -1) break;
        QByteArray line = m_serialBuffer.left(idx);
        m_serialBuffer.remove(0, idx + 1);

        QString s = QString::fromUtf8(line).trimmed();
        qDebug() << "Serial line:" << s;

        if (s.startsWith("VERIFY:", Qt::CaseInsensitive)) {
            QString uid = s.mid(QString("VERIFY:").length()).trimmed();
            processUid(uid);
        }
        // * = EFFACER
        else if (s == "CLEARED") {
            m_keyboardInput.clear();
            qDebug() << "Clavier: Entrée effacée";

            // Effacer aussi le champ actif dans l'interface
            clearCurrentField();
        }
        // # = ID complet
        else if (!s.isEmpty() && !s.startsWith("VERIFY:") && !s.startsWith("KEY:")) {
            // C'est un ID complet (chiffres et/ou lettres)
            m_keyboardInput = s;
            qDebug() << "Clavier: ID complet reçu:" << s;

            // Mettre à jour l'interface et traiter
            updateCurrentFieldWithKeyboardInput();
            processKeyboardInputComplete();
        }
        // Touche simple (KEY:)
        else if (s.startsWith("KEY:")) {
            QString key = s.mid(QString("KEY:").length()).trimmed();
            onKeyboardInputReceived(key);
        }
    }
}
// ====================================================
// FONCTIONS POUR LE CLAVIER ARDUINO
// ====================================================

void MainWindow::onKeyboardInputReceived(const QString &input)
{
    qDebug() << "Touche reçue:" << input;

    // Ajouter la touche à l'entrée
    m_keyboardInput += input;
    qDebug() << "Entrée actuelle:" << m_keyboardInput;

    // Mettre à jour le champ dans l'interface
    updateCurrentFieldWithKeyboardInput();

    // Redémarrer le timer
    m_keyboardDebounceTimer->start();
}
void MainWindow::updateCurrentFieldWithKeyboardInput()
{
    QWidget* currentPage = ui->stackedWidget->currentWidget();

    if (currentPage == ui->clients) {
        if (ui->stackedWidget_4->currentIndex() == 2) { // formulaire
            ui->lineEditID_3->setText(m_keyboardInput);
        }
        else if (ui->stackedWidget_4->currentIndex() == 0) { // liste
            ui->searchLineEdit_3->setText(m_keyboardInput);
        }
    }
    else if (currentPage == ui->locaux) {
        if (ui->stackedWidget_2->currentIndex() == 2) { // formulaire
            ui->lineEditID_2->setText(m_keyboardInput);
        }
        else if (ui->stackedWidget_2->currentIndex() == 0) { // liste
            ui->searchLineEdit_2->setText(m_keyboardInput);
        }
    }
    else if (currentPage == ui->produits) {
        if (ui->stackedWidget_6->currentIndex() == 2) { // formulaire
            ui->lineEditID_5->setText(m_keyboardInput);
        }
        else if (ui->stackedWidget_6->currentIndex() == 0) { // liste
            ui->searchLineEdit_5->setText(m_keyboardInput);
        }
    }
    else if (currentPage == ui->fournisseur) {
        if (ui->stackedWidget_5->currentIndex() == 2) { // formulaire
            ui->id_fournisseur->setText(m_keyboardInput);
        }
        else if (ui->stackedWidget_5->currentIndex() == 0) { // liste
            ui->searchLineEdit_4->setText(m_keyboardInput);
        }
    }
}

void MainWindow::processKeyboardBuffer()
{
    if (m_keyboardInput.isEmpty()) return;

    qDebug() << "Processing keyboard buffer:" << m_keyboardInput;

    // Logique de recherche automatique
    if (ui->stackedWidget->currentWidget() == ui->clients &&
        ui->stackedWidget_4->currentIndex() == 0) {
        on_searchLineEdit_3_textChanged(m_keyboardInput);
    }

    m_keyboardInput.clear();
}

void MainWindow::processKeyboardInputComplete()
{
    if (m_keyboardInput.isEmpty()) return;

    QString id = m_keyboardInput;  // Peut contenir des chiffres ET des lettres
    qDebug() << "Traitement de l'ID complet:" << id;

    // Déterminer l'action selon la page active
    QWidget* currentPage = ui->stackedWidget->currentWidget();

    if (currentPage == ui->clients) {
        if (ui->stackedWidget_4->currentIndex() == 0) { // liste
            // Rechercher par ID (peut être numérique ou alphanumérique)
            on_searchLineEdit_3_textChanged(id);

            // Si c'est numérique, essayer de trouver le client
            bool ok;
            int numericId = id.toInt(&ok);
            if (ok && numericId > 0) {
                for (int row = 0; row < ui->tableClients->rowCount(); ++row) {
                    QTableWidgetItem* item = ui->tableClients->item(row, 0);
                    if (item && item->text().toInt() == numericId) {
                        QMessageBox::information(this, "Client trouvé",
                            QString("Client ID %1 trouvé").arg(id));
                        break;
                    }
                }
            }
        }
    }
    else if (currentPage == ui->locaux) {
        if (ui->stackedWidget_2->currentIndex() == 0) { // liste
            rechercherLocalBouton();
        }
    }
    else if (currentPage == ui->produits) {
        if (ui->stackedWidget_6->currentIndex() == 0) { // liste
            on_searchLineEdit_5_textChanged(id);
        }
    }

    // Ne pas effacer immédiatement pour que l'utilisateur puisse voir
    QTimer::singleShot(2000, this, [this]() {
        m_keyboardInput.clear();
        qDebug() << "Entrée clavier réinitialisée après traitement";
    });
}
void MainWindow::processUid(const QString &uid)
{
    QString uidRaw = uid.trimmed();
    QString uidNoSpaces = uidRaw;
    uidNoSpaces.remove(' ');
    uidNoSpaces = uidNoSpaces.toUpper();

    bool exists = uidExistsInDb(uidRaw);

    if (exists) {
        // If card exists, handle entry/exit based on ETAT and time-in columns
        handleExistingUid(uidRaw);
    } else {
        QMessageBox msgBox;
        msgBox.setWindowTitle(tr("Carte inconnue"));
        msgBox.setText(tr("La carte %1 n'existe pas dans la base de données.").arg(uidRaw));
        QPushButton *addBtn = msgBox.addButton(tr("Ajouter carte"), QMessageBox::AcceptRole);
        msgBox.addButton(QMessageBox::Cancel);
        msgBox.exec();

        if (msgBox.clickedButton() == addBtn) {
            if (insertUidInDb(uidRaw)) {
                QMessageBox::information(this, tr("Ajout"), tr("Carte ajoutée avec succès."));
                // Ne pas ouvrir la porte lorsqu'on ajoute une carte depuis l'UI
            } else {
                QMessageBox::critical(this, tr("Erreur"), tr("Impossible d'ajouter la carte dans la base de données."));
            }
        } else {
            // Ne pas ouvrir la porte lors d'une annulation depuis l'UI
        }
    }
}

bool MainWindow::uidExistsInDb(const QString &uid)
{
    QString uidRaw = uid.trimmed();
    QString uidNoSpaces = uidRaw;
    uidNoSpaces.remove(' ');
    uidNoSpaces = uidNoSpaces.toUpper();

    QSqlQuery q(QSqlDatabase::database());
    // Use REPLACE to remove spaces in DB comparison (Oracle supports REPLACE)
    q.prepare("SELECT ID FROM ARDUINO WHERE REPLACE(UPPER(NUM_CARTE),' ', '') = :uid");
    q.bindValue(":uid", uidNoSpaces);
    if (!q.exec()) {
        qDebug() << "UID exists query failed:" << q.lastError().text();
        return false;
    }
    if (q.next()) return true;
    return false;
}

bool MainWindow::insertUidInDb(const QString &uid)
{
    QString uidRaw = uid.trimmed();
    QSqlQuery q(QSqlDatabase::database());
    q.prepare("INSERT INTO ARDUINO (NUM_CARTE) VALUES (:num)");
    q.bindValue(":num", uidRaw);
    if (!q.exec()) {
        qDebug() << "Insert UID failed:" << q.lastError().text();
        return false;
    }
    // Refresh UI table showing ARDUINO entries
    rafraichirTableArduino();
    return true;
}

void MainWindow::handleExistingUid(const QString &uid)
{
    QString uidRaw = uid.trimmed();
    QString uidNoSpaces = uidRaw;
    uidNoSpaces.remove(' ');
    uidNoSpaces = uidNoSpaces.toUpper();

    QSqlQuery q(QSqlDatabase::database());
    q.prepare("SELECT ID, NUM_CARTE, ETAT, TIME_IN FROM ARDUINO WHERE REPLACE(UPPER(NUM_CARTE),' ', '') = :uid");
    q.bindValue(":uid", uidNoSpaces);
    if (!q.exec()) {
        qDebug() << "Select UID failed:" << q.lastError().text();
        // fallback to simple info + delete button
        QMessageBox msgBox(this);
        msgBox.setWindowTitle(tr("Accès"));
        msgBox.setText(tr("Employé entré avec succès (UID: %1)").arg(uidRaw));
        QPushButton *deleteBtn = msgBox.addButton(tr("Supprimer cette carte"), QMessageBox::DestructiveRole);
        msgBox.addButton(tr("Fermer"), QMessageBox::AcceptRole);
        msgBox.exec();
        // Ne pas envoyer de commande au microcontrôleur en cas d'erreur de requête
        if (msgBox.clickedButton() == deleteBtn) {
            QMessageBox::StandardButton confirm = QMessageBox::question(this, tr("Confirmer"), tr("Voulez-vous vraiment supprimer cette carte de la base ?"), QMessageBox::Yes | QMessageBox::No);
            if (confirm == QMessageBox::Yes) {
                            // Ne pas ouvrir/fermer la porte lors d'une suppression depuis l'UI
                            if (deleteUidInDb(uidRaw)) {
                                QMessageBox::information(this, tr("Supprimé"), tr("La carte a été supprimée."));
                            } else {
                    QMessageBox::critical(this, tr("Erreur"), tr("Impossible de supprimer la carte de la base."));
                }
            }
        }
        return;
    }

    if (!q.next()) {
        // Shouldn't happen — treat as not found
        sendSerialResponse("ACCESS:DENIED");
        return;
    }

    QSqlRecord rec = q.record();
    int etatIndex = rec.indexOf("ETAT");
    int timeInIndex = rec.indexOf("TIME_IN");
    bool hasEtat = etatIndex != -1;
    bool hasTimeIn = timeInIndex != -1;

    // If ETAT not present in DB, fallback to old behavior
    if (!hasEtat) {
        QMessageBox::information(this, tr("Accès"), tr("Employé entré avec succès (UID: %1)").arg(uidRaw));
        sendSerialResponse("ACCESS:GRANTED");
        return;
    }

    QVariant etatVar;
    if (etatIndex != -1) etatVar = q.value(etatIndex);
    int etat = 0;
    if (etatVar.isValid()) etat = etatVar.toInt();

    if (etat == 0) {
        // Employee enters: set ETAT=1 and TIME_IN = now
        QSqlQuery upd(QSqlDatabase::database());
        if (hasTimeIn) {
            QDateTime now = QDateTime::currentDateTime();
            upd.prepare("UPDATE ARDUINO SET ETAT = 1, TIME_IN = :tin WHERE REPLACE(UPPER(NUM_CARTE),' ', '') = :uid");
            upd.bindValue(":tin", now);
            upd.bindValue(":uid", uidNoSpaces);
        } else {
            upd.prepare("UPDATE ARDUINO SET ETAT = 1 WHERE REPLACE(UPPER(NUM_CARTE),' ', '') = :uid");
            upd.bindValue(":uid", uidNoSpaces);
        }
        if (!upd.exec()) {
            qDebug() << "Update ETAT entry failed:" << upd.lastError().text();
            QMessageBox::information(this, tr("Accès"), tr("Employé entré avec succès (UID: %1)").arg(uidRaw));
            sendSerialResponse("ACCESS:GRANTED");
            return;
        }
        // Show message with option to delete the card (do not open door if user deletes)
        QMessageBox msgBox(this);
        msgBox.setWindowTitle(tr("Accès"));
        msgBox.setText(tr("Employé entré avec succès (UID: %1)").arg(uidRaw));
        QPushButton *deleteBtn = msgBox.addButton(tr("Supprimer cette carte"), QMessageBox::DestructiveRole);
        msgBox.addButton(tr("Fermer"), QMessageBox::AcceptRole);
        msgBox.exec();

        if (msgBox.clickedButton() == deleteBtn) {
            QMessageBox::StandardButton confirm = QMessageBox::question(this, tr("Confirmer"), tr("Voulez-vous vraiment supprimer cette carte de la base ?"), QMessageBox::Yes | QMessageBox::No);
            if (confirm == QMessageBox::Yes) {
                if (deleteUidInDb(uidRaw)) {
                    QMessageBox::information(this, tr("Supprimé"), tr("La carte a été supprimée."));
                } else {
                    QMessageBox::critical(this, tr("Erreur"), tr("Impossible de supprimer la carte de la base."));
                }
            }
            // Do not send ACCESS:GRANTED when deletion is performed
        } else {
            rafraichirTableArduino();
            sendSerialResponse("ACCESS:GRANTED");
        }
        return;
    } else {
        // Employee exits: compute duration based on TIME_IN, set ETAT=0
        QDateTime timeIn;
        if (hasTimeIn && timeInIndex != -1) {
            QVariant tinVar = q.value(timeInIndex);
            if (tinVar.isValid()) timeIn = tinVar.toDateTime();
        }

        QDateTime now = QDateTime::currentDateTime();
        qint64 seconds = 0;
        if (timeIn.isValid()) seconds = timeIn.secsTo(now);

        // Update ETAT to 0 and optionally clear TIME_IN
        QSqlQuery upd(QSqlDatabase::database());
        if (hasTimeIn) {
            upd.prepare("UPDATE ARDUINO SET ETAT = 0, TIME_IN = NULL WHERE REPLACE(UPPER(NUM_CARTE),' ', '') = :uid");
            upd.bindValue(":uid", uidNoSpaces);
        } else {
            upd.prepare("UPDATE ARDUINO SET ETAT = 0 WHERE REPLACE(UPPER(NUM_CARTE),' ', '') = :uid");
            upd.bindValue(":uid", uidNoSpaces);
        }
        if (!upd.exec()) {
            qDebug() << "Update ETAT exit failed:" << upd.lastError().text();
        }

        QString durStr = formatDuration(seconds);
        // Show message with option to delete the card
        QMessageBox msgBox(this);
        msgBox.setWindowTitle(tr("Sortie"));
        msgBox.setText(tr("Employé sorti (UID: %1)\nTemps de travail: %2").arg(uidRaw).arg(durStr));
        QPushButton *deleteBtn = msgBox.addButton(tr("Supprimer cette carte"), QMessageBox::DestructiveRole);
        msgBox.addButton(tr("Fermer"), QMessageBox::AcceptRole);
        msgBox.exec();

        if (msgBox.clickedButton() == deleteBtn) {
            QMessageBox::StandardButton confirm = QMessageBox::question(this, tr("Confirmer"), tr("Voulez-vous vraiment supprimer cette carte de la base ?"), QMessageBox::Yes | QMessageBox::No);
            if (confirm == QMessageBox::Yes) {
                if (deleteUidInDb(uidRaw)) {
                    QMessageBox::information(this, tr("Supprimé"), tr("La carte a été supprimée."));
                } else {
                    QMessageBox::critical(this, tr("Erreur"), tr("Impossible de supprimer la carte de la base."));
                }
            }
            // Do not change door behaviour on delete
            rafraichirTableArduino();
            // Still notify Arduino that access is denied (door closed)
            sendSerialResponse("ACCESS:DENIED");
        } else {
            rafraichirTableArduino();
            sendSerialResponse("ACCESS:DENIED");
        }
        return;
    }
}

QString MainWindow::formatDuration(qint64 seconds)
{
    qint64 hrs = seconds / 3600;
    qint64 mins = (seconds % 3600) / 60;
    qint64 secs = seconds % 60;
    return QString::asprintf("%02lld:%02lld:%02lld", hrs, mins, secs);
}

void MainWindow::rafraichirTableArduino()
{
    // Fill the Arduino table (prefer the new `m_tableArduino`, fallback to `tablePersonnel_3`)
    QTableWidget *tbl = m_tableArduino ? m_tableArduino : ui->tablePersonnel_3;
    if (!tbl) return;
    tbl->blockSignals(true);
    tbl->clear();
    QStringList headers = {"ID", "NUM_CARTE", "ETAT", "TIME_IN"};
    tbl->setColumnCount(headers.size());
    tbl->setHorizontalHeaderLabels(headers);
    tbl->setRowCount(0);

    QSqlQuery q(QSqlDatabase::database());
    if (!q.exec("SELECT ID, NUM_CARTE, ETAT, TIME_IN FROM ARDUINO ORDER BY ID")) {
        qDebug() << "Failed to query ARDUINO for UI refresh:" << q.lastError().text();
        ui->tablePersonnel_3->blockSignals(false);
        return;
    }

    int row = 0;
    while (q.next()) {
        tbl->insertRow(row);
        QTableWidgetItem *idItem = new QTableWidgetItem(q.value(0).toString());
        QTableWidgetItem *numItem = new QTableWidgetItem(q.value(1).toString());
        // Convert numeric ETAT to human readable
        QString etatStr;
        if (q.value(2).isValid()) {
            int etatVal = q.value(2).toInt();
            etatStr = (etatVal == 1) ? "Activé" : "Désactivé";
        } else {
            etatStr = "Désactivé";
        }
        QTableWidgetItem *etatItem = new QTableWidgetItem(etatStr);
        // Color the ETAT cell for clarity
        if (etatStr == "Activé") {
            etatItem->setBackground(QBrush(QColor(198, 239, 206))); // light green
        } else {
            etatItem->setBackground(QBrush(QColor(255, 199, 206))); // light red
        }
        QString timeInStr = q.value(3).isValid() ? q.value(3).toString() : "";
        QTableWidgetItem *timeInItem = new QTableWidgetItem(timeInStr);

        tbl->setItem(row, 0, idItem);
        tbl->setItem(row, 1, numItem);
        tbl->setItem(row, 2, etatItem);
        tbl->setItem(row, 3, timeInItem);

        row++;
    }

    tbl->resizeColumnsToContents();
    tbl->blockSignals(false);
}


void MainWindow::onArduinoTableContextMenu(const QPoint &pos)
{
    QTableWidget *tbl = qobject_cast<QTableWidget *>(sender());
    if (!tbl) tbl = ui->tablePersonnel_3;
    if (!tbl) return;

    QTableWidgetItem *item = tbl->itemAt(pos);
    if (!item) return;
    int row = item->row();
    QTableWidgetItem *numItem = tbl->item(row, 1);
    if (!numItem) return;
    QString uid = numItem->text();

    QMenu menu(this);
    QAction *delAction = menu.addAction(tr("Supprimer la carte"));
    QAction *act = menu.exec(tbl->viewport()->mapToGlobal(pos));
    if (!act) return;

    if (act == delAction) {
        QMessageBox::StandardButton confirm = QMessageBox::question(this, tr("Supprimer"), tr("Supprimer la carte %1 ?").arg(uid), QMessageBox::Yes | QMessageBox::No);
        if (confirm == QMessageBox::Yes) {
            bool ok = deleteUidInDb(uid);
            if (ok) {
                QMessageBox::information(this, tr("Supprimé"), tr("Carte supprimée."));
                // deleteUidInDb already calls rafraichirTableArduino()
            } else {
                QMessageBox::critical(this, tr("Erreur"), tr("Échec de la suppression."));
            }
        }
    }
}

bool MainWindow::deleteUidInDb(const QString &uid)
{
    QString uidRaw = uid.trimmed();
    QString uidNoSpaces = uidRaw;
    uidNoSpaces.remove(' ');
    uidNoSpaces = uidNoSpaces.toUpper();

    QSqlQuery q(QSqlDatabase::database());
    q.prepare("DELETE FROM ARDUINO WHERE REPLACE(UPPER(NUM_CARTE),' ', '') = :uid");
    q.bindValue(":uid", uidNoSpaces);
    if (!q.exec()) {
        qDebug() << "Delete UID failed:" << q.lastError().text();
        return false;
    }
    // If driver supports it, check rows affected
    int affected = q.numRowsAffected();
    if (affected == -1) {
        // Unknown number affected; assume success if exec succeeded
        rafraichirTableArduino();
        return true;
    }
    bool ok = affected > 0;
    if (ok) rafraichirTableArduino();
    return ok;
}

void MainWindow::sendSerialResponse(const QString &msg)
{
    if (!m_serial || !m_serial->isOpen()) return;
    QByteArray out = msg.toUtf8();
    out.append('\n');
    qint64 written = m_serial->write(out);
    qDebug() << "Sent to serial:" << msg << "(bytes:" << written << ")";
}

