#pragma once

#include "uincampus/etudiant.hpp"
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace uin {

/// Promotion d'étudiants (ex. « B2 Informatique 2026-2027 »).
/// Invariants : nom non vide ; matricules uniques ; effectif <= effectifMax.
class Promotion {
public:
  static constexpr std::size_t effectifMax{200};

  /// @throws std::invalid_argument si le nom est vide
  explicit Promotion(std::string nom);

  [[nodiscard]] const std::string &nom() const { return nom_; }
  [[nodiscard]] std::size_t effectif() const { return etudiants_.size(); }
  [[nodiscard]] bool estVide() const { return etudiants_.empty(); }
  [[nodiscard]] const std::vector<Etudiant> &etudiants() const {
    return etudiants_;
  }

  /// Inscrit un étudiant (paramètre puits).
  /// Garantie : forte.
  /// @throws CapaciteAtteinte si l'effectif maximal est atteint
  /// @throws ConflitDonnees si le matricule est déjà inscrit
  void inscrire(Etudiant etudiant);

  /// Retire l'étudiant de matricule donné.
  /// Garantie : forte.
  /// @throws std::out_of_range si aucun étudiant ne porte ce matricule
  void retirer(std::string_view matricule);

  [[nodiscard]] const Etudiant *chercher(std::string_view matricule) const;
  [[nodiscard]] Etudiant *chercher(std::string_view matricule);

  [[nodiscard]] std::optional<double> moyenneGenerale() const;

  /// Classement (rang 1..n, pointeur vers l'étudiant) trié par moyenne
  /// décroissante.
  [[nodiscard]] std::vector<std::pair<int, const Etudiant *>>
  classement() const;

private:
  [[nodiscard]] bool estInscrit(std::string_view matricule) const;

  std::string nom_;
  std::vector<Etudiant> etudiants_;
};

} // namespace uin
