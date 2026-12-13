#pragma once

#include <compare>
#include <format>
#include <string>
#include <string_view>

namespace uin {

/// Identifiant unique d'un étudiant au format UIN-AAAA-NNN (ex. UIN-2026-001).
/// Invariant : chaîne non vide et conforme au format UIN-AAAA-NNN.
class Matricule {
public:
  static constexpr std::string_view prefixe{"UIN"};
  static constexpr int numeroMin{1};
  static constexpr int numeroMax{999};

  /// @throws std::invalid_argument si la chaîne ne respecte pas le format
  explicit Matricule(std::string texte);

  [[nodiscard]] static bool estValide(std::string_view texte);

  [[nodiscard]] const std::string &texte() const { return texte_; }
  [[nodiscard]] int annee() const {
    return (texte_.size() == 12) ? std::stoi(texte_.substr(4, 4)) : 0;
  }
  [[nodiscard]] int numero() const {
    return (texte_.size() == 12) ? std::stoi(texte_.substr(9, 3)) : 0;
  }
  [[nodiscard]] auto operator<=>(const Matricule &) const = default;

  /// Générateur séquentiel de matricules pour une année donnée.
  class Generateur {
  public:
    /// @throws std::invalid_argument si l'année est hors de [2000 ; 2100]
    explicit Generateur(int annee, int prochainNumero = numeroMin);

    [[nodiscard]] int annee() const { return annee_; }
    [[nodiscard]] int dernierNumero() const { return dernierNumero_; }

    /// Génère le prochain matricule disponible.
    /// Garantie : forte.
    /// @throws CapaciteAtteinte si plus aucun numéro n'est disponible
    Matricule suivant();

  private:
    int annee_{};
    int dernierNumero_{};
  };

private:
  std::string texte_;
};

} // namespace uin

template <>
struct std::formatter<uin::Matricule> : std::formatter<std::string_view> {
  auto format(const uin::Matricule &m, std::format_context &ctx) const {
    return std::formatter<std::string_view>::format(m.texte(), ctx);
  }
};
