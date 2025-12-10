#ifndef GESTION_LOCAUX_H
#define GESTION_LOCAUX_H

#include <QObject>
#include <QString>
#include <QList>
#include <QRegularExpression>
#include <QSqlQuery>
#include <QTableWidget>

class Connection;

class Gestion_Locaux
{
public:
    // Constructeurs
    Gestion_Locaux();
    Gestion_Locaux(int id, const QString &nom, int telephone,
                   const QString &adresse, const QString &superficie,
                   const QString &chiffreAffaires, const QString &etat);

    // Getters
    int getId() const;
    QString getNom() const;
    int getTelephone() const;
    QString getAdresse() const;
    QString getSuperficie() const;
    QString getChiffreAffaires() const;
    QString getEtat() const;

    // Setters
    bool setId(int id);
    bool setNom(const QString &nom);
    bool setTelephone(int telephone);
    bool setAdresse(const QString &adresse);
    bool setSuperficie(const QString &superficie);
    bool setChiffreAffaires(const QString &chiffreAffaires);
    bool setEtat(const QString &etat);

    // CRUD Operations
    bool ajouterLocal(int id, const QString &nom, int telephone,
                      const QString &adresse, const QString &superficie,
                      const QString &chiffreAffaires, const QString &etat,
                      QString &erreurMessage);

    bool supprimerLocal(int id, QString &erreurMessage);

    bool modifierLocal(int id, const QString &nom, int telephone,
                       const QString &adresse, const QString &superficie,
                       const QString &chiffreAffaires, const QString &etat,
                       QString &erreurMessage);

    // Fonctions de tri (statiques car elles ne dépendent pas des données membres)
    static QList<Gestion_Locaux> trierParId();
    static QList<Gestion_Locaux> trierParNom();
    static QList<Gestion_Locaux> trierParSuperficie();
    static QList<Gestion_Locaux> trierParEtat();
    static QList<Gestion_Locaux> trierParEtatSpecifique();

    // Fonctions utilitaires
    static QList<Gestion_Locaux> chargerTousLesLocaux();
    static Gestion_Locaux chargerLocalParId(int id);

    // Fonctions d'affichage (statiques)
    static void afficherDansTableau(QTableWidget *tableWidget, const QList<Gestion_Locaux> &locaux);

    // Fonctions d'export
    static bool exporterPDF(const QList<Gestion_Locaux> &locaux, const QString &fileName);

    // Fonctions de statistiques (statiques)
    static void afficherStatistiquesEtatAuto(QTableWidget *tableWidget);
    static void afficherStatistiquesSuperficie(QTableWidget *tableWidget);

    // Validation
    static bool isValidId(int id);
    static bool isValidNom(const QString &nom);
    static bool isValidTelephone(int telephone);
    static bool isValidEtat(const QString &etat);
    static bool isValidSuperficie(const QString &superficie);
    static bool isValidChiffreAffaires(const QString &ca);
    bool isValid() const;


private:
    // Données membres
    int m_id;
    QString m_nom;
    int m_telephone;
    QString m_adresse;
    QString m_superficie;
    QString m_chiffreAffaires;
    QString m_etat;
};

#endif // GESTION_LOCAUX_H
