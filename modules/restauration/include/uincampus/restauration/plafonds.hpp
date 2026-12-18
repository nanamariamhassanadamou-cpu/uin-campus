#pragma once

#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/montant.hpp>

namespace uin::restauration {

/// Limites de solde et de repas par jour.
/// Invariant : solde maximal et nombre de repas par jour strictement positifs.
class Plafonds {
public:
    Plafonds(Montant soldeMax, int repasParJour) : soldeMax_{soldeMax}, repasParJour_{repasParJour} {
        if (soldeMax_ <= Montant{0} || repasParJour_ <= 0) {
            throw ErreurRestauration{"plafonds invalides : valeurs strictement positives attendues"};
        }
    }

    [[nodiscard]] Montant soldeMax() const noexcept { return soldeMax_; }
    [[nodiscard]] int repasParJour() const noexcept { return repasParJour_; }

private:
    Montant soldeMax_;
    int repasParJour_;
};

}  // namespace uin::restauration
