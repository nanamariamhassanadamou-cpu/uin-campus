#pragma once

#include <algorithm>
#include <charconv>
#include <iterator>
#include <map>
#include <optional>
#include <system_error>
#include <string>
#include <utility>
#include <vector>

#include <uincampus/restauration/carte_campus.hpp>
#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/moyen_paiement.hpp>
#include <uincampus/restauration/operation.hpp>
#include <uincampus/restauration/plafonds.hpp>
#include <uincampus/restauration/tarif.hpp>
#include <uincampus/restauration/types.hpp>

namespace uin::restauration {

/// Opérations sur les cartes : associer, recharger, payer, historique.
/// Invariant : chaque carte a un identifiant unique et un matricule unique.
/// Garantie forte : une opération refusée laisse le service inchangé
/// (on travaille sur une copie de la carte, remplacée seulement à la fin).
class ServiceRestauration {
public:
    ServiceRestauration(Tarif tarif, Plafonds plafonds)
        : tarif_{tarif}, plafonds_{plafonds} {}

    CarteCampus associer(const std::string& matricule) {
        const auto existe = std::any_of(cartes_.begin(), cartes_.end(), [&](const auto& p) {
            return p.second.matricule() == matricule;
        });
        if (existe) {
            throw ErreurRestauration{"une carte existe deja pour ce matricule"};
        }
        const std::string numero = std::to_string(prochain_);
        std::string id = "C" + std::string(numero.size() < 3 ? 3 - numero.size() : 0, '0') + numero;
        CarteCampus carte{id, matricule};
        cartes_.emplace(id, carte);
        ++prochain_;
        return carte;
    }

    [[nodiscard]] std::optional<CarteCampus> trouver(const std::string& id) const {
        const auto it = cartes_.find(id);
        if (it == cartes_.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    void bloquer(const std::string& id) { chercher(id).bloquer(); }
    void debloquer(const std::string& id) { chercher(id).debloquer(); }

    void recharger(const std::string& id, Montant montant, const MoyenPaiement& moyen,
                   const std::string& date) {
        CarteCampus copie = chercher(id);
        copie.crediter(montant, plafonds_.soldeMax());
        Operation operation{id, "recharge", montant, date, moyen.libelle()};
        chercher(id) = std::move(copie);
        historique_.push_back(std::move(operation));
    }

    void payer(const std::string& id, TypeUsager usager, const std::string& date) {
        CarteCampus copie = chercher(id);
        const Montant prix = tarif_.prix(usager);
        if (copie.estBloquee()) {
            throw CarteBloquee{};
        }
        if (copie.repasAujourdhui() >= plafonds_.repasParJour()) {
            throw PlafondDepasse{};
        }
        copie.debiter(prix);
        copie.enregistrerRepas();
        Operation operation{id, "paiement", prix, date, "Carte"};
        chercher(id) = std::move(copie);
        historique_.push_back(std::move(operation));
    }

    /// Toutes les cartes, pour la sauvegarde.
    [[nodiscard]] std::vector<CarteCampus> cartes() const {
        std::vector<CarteCampus> resultat;
        resultat.reserve(cartes_.size());
        for (const auto& paire : cartes_) {
            resultat.push_back(paire.second);
        }
        return resultat;
    }

    /// Tout l'historique, pour la sauvegarde.
    [[nodiscard]] const std::vector<Operation>& historique() const noexcept { return historique_; }

    /// Recharge le service depuis des données lues. Garantie forte : en cas
    /// d'erreur, le service reste tel qu'il était.
    void restaurer(std::vector<CarteCampus> cartes, std::vector<Operation> operations) {
        std::map<std::string, CarteCampus> nouvelles;
        for (auto& carte : cartes) {
            const std::string id = carte.id();
            if (carte.solde() > plafonds_.soldeMax()) {
                throw PlafondDepasse{};
            }
            if (!nouvelles.emplace(id, std::move(carte)).second) {
                throw ErreurRestauration{"identifiant de carte en double : " + id};
            }
        }
        for (const auto& operation : operations) {
            if (nouvelles.find(operation.carteId()) == nouvelles.end()) {
                throw ErreurRestauration{"operation sur une carte inconnue : " + operation.carteId()};
            }
        }
        int plusGrand = 0;
        for (const auto& paire : nouvelles) {
            const std::string& id = paire.first;
            if (id.size() > 1 && id[0] == 'C') {
                int n = 0;
                const auto resultat = std::from_chars(id.data() + 1, id.data() + id.size(), n);
                if (resultat.ec == std::errc{} && resultat.ptr == id.data() + id.size() && n > plusGrand) {
                    plusGrand = n;
                }
            }
        }
        cartes_ = std::move(nouvelles);
        historique_ = std::move(operations);
        prochain_ = plusGrand + 1;
    }

    [[nodiscard]] std::vector<Operation> historiqueDe(const std::string& id) const {
        std::vector<Operation> resultat;
        std::copy_if(historique_.begin(), historique_.end(), std::back_inserter(resultat),
                     [&](const Operation& o) { return o.carteId() == id; });
        return resultat;
    }

    /// À appeler au début de chaque journée : remet les compteurs de repas à zéro.
    void nouvelleJournee() noexcept {
        for (auto& paire : cartes_) {
            paire.second.reinitialiserRepas();
        }
    }

private:
    CarteCampus& chercher(const std::string& id) {
        const auto it = cartes_.find(id);
        if (it == cartes_.end()) {
            throw ErreurRestauration{"carte inconnue : " + id};
        }
        return it->second;
    }

    Tarif tarif_;
    Plafonds plafonds_;
    std::map<std::string, CarteCampus> cartes_;
    std::vector<Operation> historique_;
    int prochain_{1};
};

}  // namespace uin::restauration
