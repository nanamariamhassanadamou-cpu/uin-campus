#pragma once

#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/montant.hpp>
#include <uincampus/restauration/types.hpp>

namespace uin::restauration {

/// Prix d'un repas selon le type d'usager.
/// Invariant : les trois prix sont strictement positifs.
class Tarif {
public:
    Tarif(Montant etudiant, Montant personnel, Montant visiteur)
        : etudiant_{etudiant}, personnel_{personnel}, visiteur_{visiteur} {
        if (etudiant_ <= Montant{0} || personnel_ <= Montant{0} || visiteur_ <= Montant{0}) {
            throw ErreurRestauration{"tarif invalide : prix strictement positifs attendus"};
        }
    }

    [[nodiscard]] Montant prix(TypeUsager usager) const noexcept {
        switch (usager) {
            case TypeUsager::Etudiant: return etudiant_;
            case TypeUsager::Personnel: return personnel_;
            case TypeUsager::Visiteur: return visiteur_;
        }
        return visiteur_;
    }

private:
    Montant etudiant_;
    Montant personnel_;
    Montant visiteur_;
};

}  // namespace uin::restauration
