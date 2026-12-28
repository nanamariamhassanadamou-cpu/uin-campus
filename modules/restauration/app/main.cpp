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
#include <algorithm>
#include <cctype>
#include <limits>
#include <optional>
#include <vector>
#include "uincampus/restauration/carte_campus.hpp"
#include "uincampus/restauration/moyen_paiement.hpp"
#include "uincampus/restauration/plafonds.hpp"
#include "uincampus/restauration/tarif.hpp"
#include "uincampus/restauration/types.hpp"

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


namespace {

struct PlatMenu {
const char* nom;
const char* origine;
long long prix_fcfa;
};

// D. Menu des repas modifiable facilement (plats nigériens + inspiration française)
constexpr PlatMenu MENU_REPAS[] = {
{"Dambou",          "Nigerien", 500},
{"Riz au gras",     "Nigerien", 750},
{"Riz-haricot",     "Nigerien", 500},
{"Tuwo avec sauce", "Nigerien", 600},
{"Massa",           "Nigerien", 300},
{"Brochettes",      "Nigerien", 1000},
{"Omelette",        "Francais", 500},
{"Poulet-frites",   "Francais", 1500},
{"Salade composee", "Francais", 800},
};
constexpr std::size_t TAILLE_MENU_REPAS = sizeof(MENU_REPAS) / sizeof(MENU_REPAS[0]);

void afficherMenuRepas() {
std::cout << "\n--- Menu des repas (FCFA) ---\n";
for (std::size_t i = 0; i < TAILLE_MENU_REPAS; ++i) {
    std::cout << "  " << (i + 1) << ". " << MENU_REPAS[i].nom
              << " (" << MENU_REPAS[i].origine << ") - "
              << MENU_REPAS[i].prix_fcfa << " FCFA\n";
}
std::cout << "  0. Annuler\n";
}

std::string trimChaine(std::string s) {
auto is_space = [](unsigned char c) { return std::isspace(c) != 0; };
while (!s.empty() && is_space(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
while (!s.empty() && is_space(static_cast<unsigned char>(s.back()))) s.pop_back();
return s;
}

bool lireEntierPositifStrict(const std::string& prompt, long long& out) {
std::cout << prompt;
std::string ligne;
if (!std::getline(std::cin, ligne)) return false;
ligne = trimChaine(ligne);
if (ligne.empty()) return false;
for (unsigned char c : ligne) {
    if (!std::isdigit(c)) return false;
}
try {
    out = std::stoll(ligne);
    return out > 0;
} catch (...) {
    return false;
}
}

std::optional<uin::restauration::CarteCampus> trouverCarte(
const uin::restauration::ServiceRestauration& service,
const std::string& id) {
for (const auto& c : service.cartes()) {
    if (c.id() == id) return c;
}
return std::nullopt;
}

// A. Contrôle de l'ID : existe, non vide, non bloqué (ou retour vide si annulé)
std::optional<std::string> demanderIdCarteValide(
const uin::restauration::ServiceRestauration& service,
bool autoriser_bloquee = false) {
while (true) {
    std::cout << "ID carte (ex. C001, ou 'q' pour annuler) : ";
    std::string id;
    if (!std::getline(std::cin, id)) return std::nullopt;
    id = trimChaine(id);
    if (id == "q" || id == "Q") return std::nullopt;
    if (id.empty()) {
        std::cout << "[Erreur] ID vide. Reessayez.\n";
        continue;
    }
    auto carte = trouverCarte(service, id);
    if (!carte.has_value()) {
        std::cout << "[Erreur] Carte introuvable : " << id << ". Reessayez.\n";
        continue;
    }
    if (!autoriser_bloquee && carte->estBloquee()) {
        std::cout << "[Refuse] Carte " << id << " bloquee. Operation annulee.\n";
        return std::nullopt;
    }
    return id;
}
}

void sauvegarderAuto(
const uin::restauration::ServiceRestauration& service,
const std::string& dossier) {
try {
    uin::restauration::PersistanceCsv::sauvegarder(service, dossier);
} catch (const std::exception& e) {
    std::cout << "[Alerte] Sauvegarde impossible : " << e.what() << "\n";
}
}

}  // namespace

int main() {
    using namespace uin::restauration;

    const std::string dossierDonnees = "modules/restauration/donnees";

  Tarif tarif{Montant{500}, Montant{1000}, Montant{1500}};
  Plafonds plafonds{Montant{100000}, 3};
ServiceRestauration service(tarif, plafonds);

if (std::filesystem::exists(dossierDonnees)) {
    try {
        PersistanceCsv::charger(service, dossierDonnees);
        std::cout << "Donnees chargees depuis " << dossierDonnees << "\n";
    } catch (const ErreurRestauration& e) {
        std::cerr << "Erreur au chargement : " << e.what() << "\n";
    }
}

    int choix = -1;
    while (true) {
        std::cout << "\n=== UIN-Campus : Restauration ===\n"
                  << "1. Creer / associer une carte\n"
                  << "2. Recharger une carte\n"
                  << "4. Bloquer / debloquer une carte\n"
                  << "5. Consulter l'historique d'une carte\n"
                  << "6. Exporter l'historique d'une carte (CSV)\n"
                  << "7. Voir le menu des repas (nigerien & francais)\n"
                  << "8. Payer un repas (avec controles A-E)\n"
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
                case 3:
                    std::cout << "Option 3 retiree : utilisez l'option 8.\n";
                    break;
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
            case 7:
            afficherMenuRepas();
            break;
        case 8: {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            auto id = demanderIdCarteValide(service, false);
            if (!id.has_value()) break;
            auto carte = trouverCarte(service, *id);
            if (!carte) break;
            std::cout << "Solde actuel : " << carte->solde().francs() << " FCFA\n";
            afficherMenuRepas();
            long long choix_plat = 0;
            if (!lireEntierPositifStrict("Numero du plat (0 pour annuler) : ", choix_plat) ||
                static_cast<std::size_t>(choix_plat) > TAILLE_MENU_REPAS) {
                std::cout << "[Erreur] Choix de plat invalide. Aucun debit.\n";
                break;
            }
            if (choix_plat == 0) break;
            const auto& plat = MENU_REPAS[static_cast<std::size_t>(choix_plat - 1)];
            if (carte->solde().francs() < plat.prix_fcfa) {
                std::cout << "[Refuse] Solde insuffisant pour " << plat.nom
                          << " (" << plat.prix_fcfa << " FCFA). Solde : "
                          << carte->solde().francs() << " FCFA. Aucun debit.\n";
                break;
            }
            try {
                service.payer(*id, TypeUsager::Etudiant, "2026-12-28");
                sauvegarderAuto(service, dossierDonnees);
                auto apres = trouverCarte(service, *id);
                std::cout << "[OK] Paiement (" << plat.nom << ") : " << plat.prix_fcfa
                          << " FCFA payes | Solde restant : "
                          << (apres ? apres->solde().francs() : 0) << " FCFA\n";
            } catch (const std::exception& e) {
                std::cout << "[Refuse] " << e.what() << " (aucun debit)\n";
            }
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
        PersistanceCsv::sauvegarder(service, dossierDonnees);
        std::cout << "Donnees sauvegardees dans " << dossierDonnees << "\n";
    } catch (const ErreurRestauration& e) {
        std::cerr << "Erreur a la sauvegarde : " << e.what() << "\n";
    }

    std::cout << "Au revoir.\n";
    return 0;
}