#include <iostream>
#include <limits>
#include <string>

namespace {

// Lit une ligne non vide (renvoie false si Ctrl+D)
bool lireTexteNonVide(const std::string& invite, std::string& sortie) {
    while (true) {
        std::cout << invite;
        if (!std::getline(std::cin, sortie)) {
            return false; // Fin de saisie (Ctrl+D)
        }
        if (!sortie.empty()) {
            return true;
        }
        std::cout << "Saisie vide interdite. Veuillez recommencer.\n";
    }
}

// Lit un montant entier positif en francs (renvoie false si Ctrl+D)
bool lireMontantFrancs(const std::string& invite, long long& montant) {
    std::string ligne;
    while (true) {
        std::cout << invite;
        if (!std::getline(std::cin, ligne)) {
            return false;
        }
        try {
            std::size_t pos = 0;
            long long valeur = std::stoll(ligne, &pos);
            if (pos == ligne.size() && valeur > 0) {
                montant = valeur;
                return true;
            }
        } catch (...) {
            // Saisie non numérique ou trop grande
        }
        std::cout << "Montant invalide. Entrez un entier positif (ex: 500).\n";
    }
}

void afficherMenu() {
    std::cout << "\n=== UIN-Campus : Restauration ===\n"
              << "1. Creer / associer une carte\n"
              << "2. Recharger une carte\n"
              << "3. Payer un repas\n"
              << "4. Bloquer / debloquer une carte\n"
              << "5. Consulter l'historique d'une carte\n"
              << "0. Quitter\n"
              << "Votre choix : ";
}

bool traiterChoix(const std::string& choix) {
    if (choix == "1") {
        std::string matricule;
        if (!lireTexteNonVide("Matricule de l'usager : ", matricule)) return false;
        std::cout << "[En attente de ServiceRestauration] Associer carte pour : " << matricule << "\n";
    } else if (choix == "2") {
        std::string id;
        long long montant = 0;
        if (!lireTexteNonVide("ID de la carte : ", id)) return false;
        if (!lireMontantFrancs("Montant a recharger (FCFA) : ", montant)) return false;
        std::cout << "[En attente de ServiceRestauration] Recharger " << id << " de " << montant << " FCFA\n";
    } else if (choix == "3") {
        std::string id;
        if (!lireTexteNonVide("ID de la carte : ", id)) return false;
        std::cout << "[En attente de ServiceRestauration] Payer un repas avec " << id << "\n";
    } else if (choix == "4") {
        std::string id;
        if (!lireTexteNonVide("ID de la carte : ", id)) return false;
        std::cout << "[En attente de ServiceRestauration] Bloquer / debloquer " << id << "\n";
    } else if (choix == "5") {
        std::string id;
        if (!lireTexteNonVide("ID de la carte : ", id)) return false;
        std::cout << "[En attente de ServiceRestauration] Historique de " << id << "\n";
    } else {
        std::cout << "Choix invalide. Entrez un chiffre entre 0 et 5.\n";
    }
    return true;
}

} // namespace

int main() {
    std::string ligne;
    while (true) {
        afficherMenu();
        if (!std::getline(std::cin, ligne)) {
            std::cout << "\nFin de saisie (Ctrl+D). Fermeture.\n";
            return 2;
        }
        if (ligne == "0") {
            std::cout << "Au revoir.\n";
            return 0;
        }
        if (!traiterChoix(ligne)) {
            std::cout << "\nFin de saisie (Ctrl+D). Fermeture.\n";
            return 2;
        }
    }
}