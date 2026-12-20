#pragma once

#include <string>
#include <utility>

#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/montant.hpp>

namespace uin::restauration {

/// Carte campus rechargeable d'un usager.
/// Invariant : identifiant et matricule jamais vides ; 0 <= solde <= solde
/// maximal ; une carte bloquée ne peut pas être débitée ; une opération
/// refusée laisse la carte inchangée (toute vérification précède la modification).
class CarteCampus {
public:
    CarteCampus(std::string id, std::string matricule)
        : id_{std::move(id)}, matricule_{std::move(matricule)} {
        if (id_.empty() || matricule_.empty()) {
            throw ErreurRestauration{"identifiant ou matricule vide"};
        }
    }

    /// Recrée une carte à partir de données lues (fichier). Vérifie l'invariant.
    [[nodiscard]] static CarteCampus restaurer(std::string id, std::string matricule,
                                               Montant solde, bool bloquee, int repas) {
        if (solde < Montant{0} || repas < 0) {
            throw ErreurRestauration{"donnees de carte invalides"};
        }
        CarteCampus carte{std::move(id), std::move(matricule)};
        carte.solde_ = solde;
        carte.bloquee_ = bloquee;
        carte.repas_ = repas;
        return carte;
    }

    [[nodiscard]] const std::string& id() const noexcept { return id_; }
    [[nodiscard]] const std::string& matricule() const noexcept { return matricule_; }
    [[nodiscard]] Montant solde() const noexcept { return solde_; }
    [[nodiscard]] bool estBloquee() const noexcept { return bloquee_; }
    [[nodiscard]] int repasAujourdhui() const noexcept { return repas_; }

    void bloquer() noexcept { bloquee_ = true; }
    void debloquer() noexcept { bloquee_ = false; }

    void crediter(Montant m, Montant soldeMax) {
        if (m <= Montant{0}) {
            throw ErreurRestauration{"montant à créditer invalide"};
        }
        if (solde_ + m > soldeMax) {
            throw PlafondDepasse{};
        }
        solde_ = solde_ + m;
    }

    void debiter(Montant m) {
        if (m <= Montant{0}) {
            throw ErreurRestauration{"montant à débiter invalide"};
        }
        if (bloquee_) {
            throw CarteBloquee{};
        }
        if (m > solde_) {
            throw SoldeInsuffisant{};
        }
        solde_ = solde_ - m;
    }

    void enregistrerRepas() noexcept { ++repas_; }
    void reinitialiserRepas() noexcept { repas_ = 0; }

private:
    std::string id_;
    std::string matricule_;
    Montant solde_{0};
    bool bloquee_{false};
    int repas_{0};
};

}  // namespace uin::restauration
