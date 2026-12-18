#pragma once

#include <cctype>
#include <string>
#include <utility>

#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/montant.hpp>

namespace uin::restauration {

/// Trace d'une recharge ou d'un paiement.
/// Invariant : immuable après création ; montant strictement positif ;
/// date au format AAAA-MM-JJ ; identifiant de carte jamais vide.
class Operation {
public:
    Operation(std::string carteId, std::string type, Montant montant, std::string date,
              std::string moyen)
        : carteId_{std::move(carteId)},
          type_{std::move(type)},
          montant_{montant},
          date_{std::move(date)},
          moyen_{std::move(moyen)} {
        if (carteId_.empty()) {
            throw ErreurRestauration{"operation sans identifiant de carte"};
        }
        if (montant_ <= Montant{0}) {
            throw ErreurRestauration{"montant d'operation invalide"};
        }
        if (!dateValide(date_)) {
            throw ErreurRestauration{"date invalide (format AAAA-MM-JJ attendu)"};
        }
    }

    [[nodiscard]] const std::string& carteId() const noexcept { return carteId_; }
    [[nodiscard]] const std::string& type() const noexcept { return type_; }
    [[nodiscard]] Montant montant() const noexcept { return montant_; }
    [[nodiscard]] const std::string& date() const noexcept { return date_; }
    [[nodiscard]] const std::string& moyen() const noexcept { return moyen_; }

private:
    static bool dateValide(const std::string& d) {
        if (d.size() != 10 || d[4] != '-' || d[7] != '-') {
            return false;
        }
        for (std::size_t i = 0; i < d.size(); ++i) {
            if (i == 4 || i == 7) {
                continue;
            }
            if (std::isdigit(static_cast<unsigned char>(d[i])) == 0) {
                return false;
            }
        }
        return true;
    }

    std::string carteId_;
    std::string type_;
    Montant montant_;
    std::string date_;
    std::string moyen_;
};

}  // namespace uin::restauration
