#pragma once

#include <string>
#include <vector>

namespace uin::restauration {

// Forward declaration en attendant la PR ServiceRestauration de Hadiza
class ServiceRestauration;

class PersistanceCsv {
public:
    // Charge un ServiceRestauration depuis un fichier CSV
    // Lève ErreurRestauration en cas d'erreur de lecture ou de format
    static ServiceRestauration charger(const std::string& cheminFichier);

    // Sauvegarde l'état du service (cartes + opérations) dans un fichier CSV
    static void sauvegarder(const ServiceRestauration& service,
                            const std::string& cheminFichier);

    // Exporte l'historique des opérations d'une carte précise en CSV
    static void exporterHistorique(const ServiceRestauration& service,
                                   const std::string& idCarte,
                                   const std::string& cheminFichier);
};

} // namespace uin::restauration