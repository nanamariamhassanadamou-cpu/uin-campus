#pragma once

#include <map>
#include <string>

#include <uincampus/restauration/service_restauration.hpp>

namespace uin::restauration {

/// Rapports en lecture seule, calculés à partir du service.
/// Invariant : ne modifie jamais le service.
class Rapports {
public:
    /// Totaux des recharges par moyen de paiement, et nombre de repas payés.
    [[nodiscard]] static std::string encaissementsParMoyen(const ServiceRestauration& service) {
        std::map<std::string, long long> totaux;
        long long total = 0;
        long long repas = 0;
        long long montantRepas = 0;
        for (const auto& o : service.historique()) {
            if (o.type() == "recharge") {
                totaux[o.moyen()] += o.montant().francs();
                total += o.montant().francs();
            } else if (o.type() == "paiement") {
                ++repas;
                montantRepas += o.montant().francs();
            }
        }
        std::string texte = "=== Encaissements par moyen de paiement ===\n";
        for (const auto& [moyen, somme] : totaux) {
            texte += moyen + " : " + std::to_string(somme) + " FCFA\n";
        }
        texte += "TOTAL RECHARGES : " + std::to_string(total) + " FCFA\n";
        texte += "REPAS PAYES : " + std::to_string(repas) + " pour " + std::to_string(montantRepas)
                 + " FCFA\n";
        return texte;
    }

    /// Une ligne par carte : identifiant, matricule, solde, état.
    [[nodiscard]] static std::string etatDesCartes(const ServiceRestauration& service) {
        std::string texte = "=== Etat des cartes ===\n";
        long long total = 0;
        for (const auto& c : service.cartes()) {
            texte += c.id() + " | " + c.matricule() + " | " + std::to_string(c.solde().francs())
                     + " FCFA | " + (c.estBloquee() ? "bloquee" : "active") + '\n';
            total += c.solde().francs();
        }
        texte += "SOLDE TOTAL : " + std::to_string(total) + " FCFA\n";
        return texte;
    }
};

}  // namespace uin::restauration
