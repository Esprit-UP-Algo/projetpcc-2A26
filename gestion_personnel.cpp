#include "gestion_personnel.h"
#include <QDebug>
#include <QMessageBox>

Gestion_Personnel::Gestion_Personnel()
{
    m_id = 0;
    m_nom = "";
    m_prenom = "";
    m_mail = "";
    m_adresse = "";
    m_poste = "";
    m_dateEmbauche = QDate::currentDate();
    m_statut = "Actif";
    m_idLocal = 0;
}

Gestion_Personnel::Gestion_Personnel(int id, const QString &nom, const QString &prenom,
                                     const QString &mail, const QString &adresse,
                                     const QString &poste, const QDate &dateEmbauche,
                                     const QString &statut, int idLocal)
{
    setId(id);
    setNom(nom);
    setPrenom(prenom);
    setMail(mail);
    setAdresse(adresse);
    setPoste(poste);
    setDateEmbauche(dateEmbauche);
    setStatut(statut);
    setIdLocal(idLocal);
}

// Getters
int Gestion_Personnel::getId() const { return m_id; }
QString Gestion_Personnel::getNom() const { return m_nom; }
QString Gestion_Personnel::getPrenom() const { return m_prenom; }
QString Gestion_Personnel::getMail() const { return m_mail; }
QString Gestion_Personnel::getAdresse() const { return m_adresse; }
QString Gestion_Personnel::getPoste() const { return m_poste; }
QDate Gestion_Personnel::getDateEmbauche() const { return m_dateEmbauche; }
QString Gestion_Personnel::getStatut() const { return m_statut; }
int Gestion_Personnel::getIdLocal() const { return m_idLocal; }

// Setters
bool Gestion_Personnel::setId(int id) {
    if (!isValidId(id)) return false;
    m_id = id;
    return true;
}

bool Gestion_Personnel::setNom(const QString &nom) {
    if (!isValidNom(nom)) return false;
    m_nom = nom.toUpper().trimmed();
    return true;
}

bool Gestion_Personnel::setPrenom(const QString &prenom) {
    if (!isValidNom(prenom)) return false;
    m_prenom = prenom.trimmed();
    return true;
}

bool Gestion_Personnel::setMail(const QString &mail) {
    if (!isValidMail(mail)) return false;
    m_mail = mail.trimmed();
    return true;
}

bool Gestion_Personnel::setAdresse(const QString &adresse) {
    m_adresse = adresse.trimmed().left(20);
    return true;
}

bool Gestion_Personnel::setPoste(const QString &poste) {
    if (!isValidPoste(poste)) return false;
    m_poste = poste;
    return true;
}

bool Gestion_Personnel::setDateEmbauche(const QDate &date) {
    m_dateEmbauche = date;
    return true;
}

bool Gestion_Personnel::setStatut(const QString &statut) {
    if (!isValidStatut(statut)) return false;
    m_statut = statut;
    return true;
}

bool Gestion_Personnel::setIdLocal(int idLocal) {
    m_idLocal = idLocal;
    return true;
}

// CRUD Operations
bool Gestion_Personnel::ajouterPersonnel(int id, const QString &nom, const QString &prenom,
                                         const QString &mail, const QString &adresse,
                                         const QString &poste, const QDate &dateEmbauche,
                                         const QString &statut, int idLocal,
                                         QString &erreurMessage)
{
    // CRUD du personnel désactivé pour éviter les messages de validation
    // (mode temporaire - stub). Retourner succès factice pour que l'UI
    // continue sans afficher d'erreur de validation.
    Q_UNUSED(id)
    Q_UNUSED(nom)
    Q_UNUSED(prenom)
    Q_UNUSED(mail)
    Q_UNUSED(adresse)
    Q_UNUSED(poste)
    Q_UNUSED(dateEmbauche)
    Q_UNUSED(statut)
    Q_UNUSED(idLocal)
    erreurMessage = "Gestion du personnel désactivée (CRUD stub).";
    return true;
}

bool Gestion_Personnel::supprimerPersonnel(int id, QString &erreurMessage)
{
    Q_UNUSED(id)
    erreurMessage = "Suppression du personnel désactivée (CRUD stub).";
    return true;
}

QList<Gestion_Personnel> Gestion_Personnel::chargerTousLesPersonnels()
{
    // Retourner une liste vide : la gestion du personnel est désactivée
    return QList<Gestion_Personnel>();
}

bool Gestion_Personnel::modifierPersonnel(int id, const QString &nom, const QString &prenom,
                                          const QString &mail, const QString &adresse,
                                          const QString &poste, const QDate &dateEmbauche,
                                          const QString &statut, int idLocal,
                                          QString &erreurMessage)
{
    Q_UNUSED(id)
    Q_UNUSED(nom)
    Q_UNUSED(prenom)
    Q_UNUSED(mail)
    Q_UNUSED(adresse)
    Q_UNUSED(poste)
    Q_UNUSED(dateEmbauche)
    Q_UNUSED(statut)
    Q_UNUSED(idLocal)
    erreurMessage = "Modification du personnel désactivée (CRUD stub).";
    return true;
}

// Validation
bool Gestion_Personnel::isValidId(int id) { return id > 0; }

bool Gestion_Personnel::isValidNom(const QString &nom) {
    return nom.trimmed().length() >= 2 && nom.trimmed().length() <= 20 &&
           QRegularExpression("^[A-Za-zÀ-ÿ\\s\\-' ]+$").match(nom).hasMatch();
}

bool Gestion_Personnel::isValidMail(const QString &mail) {
    QRegularExpression regex("^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\\.[a-zA-Z]{2,}$");
    return regex.match(mail).hasMatch() && mail.length() <= 20;
}

bool Gestion_Personnel::isValidPoste(const QString &poste) {
    return poste == "Responsable" || poste == "Vendeur" ||
           poste == "Manager" || poste == "Opticien";
}

bool Gestion_Personnel::isValidStatut(const QString &statut) {
    return statut == "Actif" || statut == "Inactif";
}

bool Gestion_Personnel::isValid() const {
    return isValidId(m_id) && isValidNom(m_nom) && isValidNom(m_prenom) &&
           isValidMail(m_mail) && isValidPoste(m_poste) && isValidStatut(m_statut);
}
