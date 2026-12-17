#include <iostream>
#include <string>

namespace {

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

void traiterChoix(const std::string& choix) {
    if (choix == "1") {
        std::cout << "[TODO] Creation / association d'une carte.\n";
    } else if (choix == "2") {
        std::cout << "[TODO] Rechargement d'une carte.\n";
    } else if (choix == "3") {
        std::cout << "[TODO] Paiement d'un repas.\n";
    } else if (choix == "4") {
        std::cout << "[TODO] Blocage / deblocage d'une carte.\n";
    } else if (choix == "5") {
        std::cout << "[TODO] Historique des operations.\n";
    } else {
        std::cout << "Choix invalide. Entrez un chiffre entre 0 et 5.\n";
    }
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

        traiterChoix(ligne);
    }
}