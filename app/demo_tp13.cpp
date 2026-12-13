#include "uincampus/uincampus.hpp"

#include <exception>
#include <format>
#include <iostream>
#include <memory>
#include <string_view>
#include <vector>

int main() {
    std::vector<std::unique_ptr<uin::Notificateur>> canaux;
    canaux.push_back(std::make_unique<uin::NotificateurSMS>());
    canaux.push_back(std::make_unique<uin::NotificateurCourriel>());

    constexpr std::string_view message{
        "UIN : les résultats du semestre 1 sont disponibles sur votre espace."
    };

    const auto tenter = [&](uin::Notificateur& n, std::string_view destinataire) {
        try {
            n.envoyer(destinataire, message);
        } catch (const std::exception& e) {
            std::cerr << std::format("Échec : {}\n", e.what());
        }
    };

    tenter(*canaux[0], "+22790123456");
    tenter(*canaux[0], "90123456");
    tenter(*canaux[1], "a.moussa@etudiant.uin.ne");
    tenter(*canaux[1], "adresse-invalide");

    std::cout << "\nStatistiques :\n";
    for (const auto& n : canaux) {
        std::cout << std::format("  {:<9} {} envoi(s)\n", n->canal(), n->nombreEnvois());
    }

    std::cout << "\nAccusés de réception :\n";
    for (const auto& n : canaux) {
        if (const auto* suivi = dynamic_cast<const uin::AvecAccuseReception*>(n.get())) {
            std::cout << std::format(
                "  {} : reçu = {}\n",
                n->canal(),
                suivi->accuseRecu("a.moussa@etudiant.uin.ne") ? "true" : "false"
            );
        } else {
            std::cout << std::format("  {} : non pris en charge\n", n->canal());
        }
    }

    return 0;
}
