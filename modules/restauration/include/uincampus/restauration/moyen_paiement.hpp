#pragma once

#include <string>
#include <utility>

#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/types.hpp>

namespace uin::restauration {

/// Moyen de recharge d'une carte (classe de base abstraite).
/// Invariant : destructeur virtuel, donc un objet dérivé se détruit
/// correctement à travers un std::unique_ptr<MoyenPaiement>.
class MoyenPaiement {
public:
    virtual ~MoyenPaiement() = default;

    [[nodiscard]] virtual std::string libelle() const = 0;

protected:
    MoyenPaiement() = default;
    MoyenPaiement(const MoyenPaiement&) = default;
    MoyenPaiement& operator=(const MoyenPaiement&) = default;
};

/// Recharge en espèces. Aucune donnée supplémentaire.
class Especes final : public MoyenPaiement {
public:
    [[nodiscard]] std::string libelle() const override { return "Especes"; }
};

/// Recharge par mobile money.
/// Invariant : le numéro n'est jamais vide.
class MobileMoney final : public MoyenPaiement {
public:
    MobileMoney(Operateur op, std::string numero) : operateur_{op}, numero_{std::move(numero)} {
        if (numero_.empty()) {
            throw ErreurRestauration{"numero de mobile money vide"};
        }
    }

    [[nodiscard]] Operateur operateur() const noexcept { return operateur_; }
    [[nodiscard]] const std::string& numero() const noexcept { return numero_; }

    [[nodiscard]] std::string libelle() const override {
        return "MobileMoney:" + std::string(nomOperateur(operateur_));
    }

private:
    Operateur operateur_;
    std::string numero_;
};

/// Recharge par virement.
/// Invariant : la référence n'est jamais vide.
class Virement final : public MoyenPaiement {
public:
    explicit Virement(std::string reference) : reference_{std::move(reference)} {
        if (reference_.empty()) {
            throw ErreurRestauration{"reference de virement vide"};
        }
    }

    [[nodiscard]] const std::string& reference() const noexcept { return reference_; }

    [[nodiscard]] std::string libelle() const override { return "Virement"; }

private:
    std::string reference_;
};

}  // namespace uin::restauration
