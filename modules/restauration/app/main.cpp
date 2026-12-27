#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "uincampus/restauration/erreurs.hpp"
#include "uincampus/restauration/montant.hpp"
#include "uincampus/restauration/moyen_paiement.hpp"
#include "uincampus/restauration/persistance_csv.hpp"
#include "uincampus/restauration/service_restauration.hpp"
#include "uincampus/restauration/types.hpp"

namespace {

std::string dateDuJour() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
    localtime_r(&t, &tm_buf);
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%d");
    return oss.str();
}

}  // namespace

int main() {
    using namespace uin::restauration;

    const std::string fichierDonnees = "modules/restauration/donnees/restauration.csv";

  Tarif tarif{Montant{500}, Montant{1000}, Montant{1500}};
  Plafonds plafonds{Montant{100000}, 3};
ServiceRestauration service(tarif, plafonds);

if (std::filesystem::exists(fichierDonnees)) {
    try {
        service = PersistanceCsv::charger(fichierDonnees);
        std::cout << "Donnees chargees depuis " << fichierDonnees << "\n";
    } catch (const ErreurRestauration& e) {
        std::cerr << "Erreur au chargement : " << e.what() << "\n";
    }
}

    int choix = -1;
    while (true) {
        std::cout << "\n=== UIN-Campus : Restauration ===\n"
                  << "1. Creer / associer une carte\n"
                  << "2. Recharger une carte\n"
                  << "3. Payer un repas\n"
                  << "4. Bloquer / debloquer une carte\n"
                  << "5. Consulter l'historique d'une carte\n"
                  << "6. Exporter l'historique d'une carte (CSV)\n"
                  << "0. Quitter\n"
                  << "Votre choix : ";

        if (!(std::cin >> choix)) {
            std::cout << "\nFin de saisie (Ctrl+D). Fermeture.\n";
            break;
        }
        if (choix == 0) {
            break;
        }

        try {
            switch (choix) {
                case 1: {
                    std::string matricule;
                    std::cout << "Matricule de l'usager : ";
                    std::cin >> matricule;
                    const auto carte = service.associer(matricule);
                    std::cout << "Carte associee (ID : " << carte.id() << ")\n";
                    break;
                }
                case 2: {
                    std::string idCarte;
                    long long francs = 0;
                    int moyenChoix = 1;
                    std::cout << "ID de la carte : ";
                    std::cin >> idCarte;
                    std::cout << "Montant a recharger (FCFA) : ";
                    std::cin >> francs;
                    std::cout << "Moyen (1=Especes, 2=MobileMoney) : ";
                    std::cin >> moyenChoix;
                    if (moyenChoix == 2) {
                        std::string numero;
                        std::cout << "Numero Mobile Money : ";
                        std::cin >> numero;
                        MobileMoney moyen(Operateur::AirtelMoney, numero);
                        service.recharger(idCarte, Montant{francs}, moyen,dateDuJour());
                    } else {
                        Especes moyen;
                        service.recharger(idCarte, Montant{francs}, moyen,dateDuJour());
                    }
                    std::cout << "Recharge effectuee.\n";
                    break;
                }
                case 3: {
                    std::string idCarte;
                    int usagerChoix = 1;
                    std::string date;
                    std::cout << "ID de la carte : ";
                    std::cin >> idCarte;
                    std::cout << "Usager (1=Etudiant, 2=Personnel) : ";
                    std::cin >> usagerChoix;
                    std::cout << "Date (YYYY-MM-DD ou '-' pour aujourd'hui) : ";
                    std::cin >> date;
                    if (date == "-") {
                        date = dateDuJour();
                    }
                    const auto usager = (usagerChoix == 2) ? TypeUsager::Personnel
                                                           : TypeUsager::Etudiant;
                    service.payer(idCarte, usager, date);
                    std::cout << "Repas paye.\n";
                    break;
                }
                case 4: {
                    std::string idCarte;
                    int action = 0;
                    std::cout << "ID de la carte : ";
                    std::cin >> idCarte;
                    std::cout << "1. Bloquer  2. Debloquer : ";
                    std::cin >> action;
                    if (action == 1) {
                        service.bloquer(idCarte);
                        std::cout << "Carte bloquee.\n";
                    } else if (action == 2) {
                        service.debloquer(idCarte);
                        std::cout << "Carte debloquee.\n";
                    }
                    break;
                }
                case 5: {
                    std::string idCarte;
                    std::cout << "ID de la carte : ";
                    std::cin >> idCarte;
                    const auto ops = service.historiqueDe(idCarte);
                    for (const auto& op : ops) {
                        std::cout << op.date() << " | " << op.type() << " | "
                                  << op.montant() << " | " << op.moyen() << "\n";
                    }
                    break;
                }
                case 6: {
                    std::string idCarte;
                    std::cout << "ID de la carte : ";
                    std::cin >> idCarte;
                    const std::string sortie =
                        "modules/restauration/donnees/historique_" + idCarte + ".csv";
                    PersistanceCsv::exporterHistorique(service, idCarte, sortie);
                    std::cout << "Historique exporte vers " << sortie << "\n";
                    break;
                }
                default:
                    std::cout << "Choix invalide.\n";
                    break;
            }
        } catch (const ErreurRestauration& e) {
            std::cerr << "Erreur : " << e.what() << "\n";
        }
    }

    try {
        std::filesystem::create_directories("modules/restauration/donnees");
        PersistanceCsv::sauvegarder(service, fichierDonnees);
        std::cout << "Donnees sauvegardees dans " << fichierDonnees << "\n";
    } catch (const ErreurRestauration& e) {
        std::cerr << "Erreur a la sauvegarde : " << e.what() << "\n";
    }

    std::cout << "Au revoir.\n";
    return 0;
}