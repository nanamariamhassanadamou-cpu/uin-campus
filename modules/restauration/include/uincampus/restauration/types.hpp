#pragma once

#include <string_view>

namespace uin::restauration {

/// Type d'usager, qui détermine le tarif d'un repas.
enum class TypeUsager { Etudiant, Personnel, Visiteur };

/// Opérateur de mobile money accepté pour les recharges.
enum class Operateur { AirtelMoney, OrangeMoney, MoovMoney, Nita, Amana, Wave };

[[nodiscard]] constexpr std::string_view nomOperateur(Operateur op) noexcept {
    switch (op) {
        case Operateur::AirtelMoney: return "AirtelMoney";
        case Operateur::OrangeMoney: return "OrangeMoney";
        case Operateur::MoovMoney: return "MoovMoney";
        case Operateur::Nita: return "Nita";
        case Operateur::Amana: return "Amana";
        case Operateur::Wave: return "Wave";
    }
    return "Inconnu";
}

}  // namespace uin::restauration
