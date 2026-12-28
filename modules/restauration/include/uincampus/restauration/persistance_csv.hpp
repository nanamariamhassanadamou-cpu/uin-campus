#pragma once

#include <string>

#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/service_restauration.hpp>

namespace uin::restauration {

/// Lecture et écriture des fichiers CSV (cartes.csv et operations.csv).
/// Séparateur point-virgule, montants en francs entiers.
class PersistanceCsv {
public:
    /// Remplit `service` depuis les fichiers du dossier.
    /// Garantie forte : en cas d'erreur, `service` reste inchangé.
    /// @throws ErreurRestauration avec le fichier, la ligne et la cause.
    static void charger(ServiceRestauration& service, const std::string& dossier);

    /// Écrit cartes.csv et operations.csv dans le dossier (créé si besoin).
    /// Chaque fichier est écrit à côté puis renommé : un échec ne détruit
    /// jamais le fichier précédent.
    static void sauvegarder(const ServiceRestauration& service, const std::string& dossier);

    /// Exporte l'historique d'une carte, lisible dans un tableur (BOM, ;).
    static void exporterHistorique(const ServiceRestauration& service,
                                   const std::string& idCarte, const std::string& fichier);
};

}  // namespace uin::restauration
