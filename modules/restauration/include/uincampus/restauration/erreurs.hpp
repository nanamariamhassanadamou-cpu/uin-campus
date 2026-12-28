#pragma once

#include <uincampus/erreurs.hpp>
#include <string>

namespace uin::restauration {

/// Base de toutes les exceptions métier du module restauration.
/// Invariant : porte toujours un message d'erreur lisible.
class ErreurRestauration : public uin::ErreurUIN {
public:
    explicit ErreurRestauration(const std::string& message)
        : uin::ErreurUIN{message} {}
};

/// Lancée quand le solde ne couvre pas le montant à débiter.
class SoldeInsuffisant : public ErreurRestauration {
public:
    SoldeInsuffisant() : ErreurRestauration{"solde insuffisant"} {}
};

/// Lancée quand on utilise une carte bloquée.
class CarteBloquee : public ErreurRestauration {
public:
    CarteBloquee() : ErreurRestauration{"carte bloquée"} {}
};

/// Lancée quand un plafond (solde maximal ou repas par jour) est dépassé.
class PlafondDepasse : public ErreurRestauration {
public:
    PlafondDepasse() : ErreurRestauration{"plafond dépassé"} {}
};

}  // namespace uin::restauration
