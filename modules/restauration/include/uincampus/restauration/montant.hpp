#pragma once

#include <compare>
#include <ostream>

namespace uin::restauration {

/// Somme d'argent en francs CFA entiers (type fort).
/// Invariant : la valeur est toujours un nombre entier de francs,
/// jamais un nombre à virgule.
class Montant {
public:
    explicit constexpr Montant(long long francs) noexcept : francs_{francs} {}

    [[nodiscard]] constexpr long long francs() const noexcept { return francs_; }

    [[nodiscard]] friend constexpr Montant operator+(Montant a, Montant b) noexcept {
        return Montant{a.francs_ + b.francs_};
    }

    [[nodiscard]] friend constexpr Montant operator-(Montant a, Montant b) noexcept {
        return Montant{a.francs_ - b.francs_};
    }

    [[nodiscard]] friend constexpr auto operator<=>(Montant a, Montant b) noexcept = default;

    friend std::ostream& operator<<(std::ostream& os, Montant m) {
        return os << m.francs_ << " FCFA";
    }

private:
    long long francs_;
};

}  // namespace uin::restauration
