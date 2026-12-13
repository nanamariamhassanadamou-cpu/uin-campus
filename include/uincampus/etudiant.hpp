#pragma once

#include "uincampus/matricule.hpp"
#include "uincampus/note.hpp"
#include "uincampus/personne.hpp"
#include "uincampus/regles.hpp"
#include "uincampus/ue.hpp"
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace uin {

/// Identité d'un étudiant (agrégat à initialiser avec des initialiseurs
/// désignés).
struct Identite {
  Matricule matricule;
  std::string nom;
  std::string prenom;
};

/// Note obtenue par un étudiant dans une UE. L'UE est partagée (semestre,
/// autres étudiants).
struct ResultatUE {
  std::shared_ptr<const UE> ue;
  Note note;
};

/// Contrat facultatif de monitorat associé à un étudiant (composition, TP 12).
struct ContratMonitorat {
  long long indemnite{};
  std::string ueEncadree;
};

/// Étudiant inscrit à l'UIN.
/// Invariants : ceux de Personne ; matricule valide ; au plus un résultat par
/// code d'UE ; aucun résultat ne désigne une UE nulle.
class Etudiant : public Personne {
public:
  /// @throws std::invalid_argument si le nom ou le prénom est vide
  explicit Etudiant(Identite identite);

  /// Étudiant et ses premiers résultats (un résultat en double remplace le
  /// précédent).
  /// @throws std::invalid_argument si l'identité est invalide ou si une UE est
  /// nulle
  Etudiant(Identite identite, std::initializer_list<ResultatUE> resultats);

  [[nodiscard]] std::string_view statut() const override { return "Étudiant"; }
  [[nodiscard]] const Matricule &matricule() const { return matricule_; }

  /// Enregistre la note obtenue dans une UE (remplace la note si l'UE est déjà
  /// présente). L'étudiant partage l'UE (paramètre puits). Garantie : forte.
  /// @throws std::invalid_argument si ue est nul
  void enregistrerResultat(std::shared_ptr<const UE> ue, Note note);

  [[nodiscard]] const std::vector<ResultatUE> &resultats() const {
    return resultats_;
  }
  [[nodiscard]] bool aDesResultats() const { return !resultats_.empty(); }

  /// Résultat dont la note est la plus haute (le premier en cas d'égalité).
  /// @pre aDesResultats()
  [[nodiscard]] const ResultatUE &meilleurResultat() const;

  /// Moyenne pondérée par les coefficients des UE.
  /// @pre aDesResultats()
  [[nodiscard]] double moyenne() const;

  /// Somme des crédits des UE validées.
  [[nodiscard]] int creditsObtenus() const;

  /// Somme des crédits de toutes les UE présentes dans les résultats.
  [[nodiscard]] int creditsInscrits() const;

  /// @pre aDesResultats()
  [[nodiscard]] Mention mention() const;

  void signerContrat(ContratMonitorat contrat) {
    monitorat_ = std::move(contrat);
  }
  void terminerContrat() { monitorat_.reset(); }
  [[nodiscard]] bool estMoniteur() const { return monitorat_.has_value(); }
  [[nodiscard]] const std::optional<ContratMonitorat> &monitorat() const {
    return monitorat_;
  }

private:
  Matricule matricule_;
  std::vector<ResultatUE> resultats_;
  std::optional<ContratMonitorat> monitorat_;
};

} // namespace uin
