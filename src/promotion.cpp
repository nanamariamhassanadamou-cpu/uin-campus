#include "uincampus/promotion.hpp"

#include "uincampus/calculs.hpp"
#include "uincampus/erreurs.hpp"
#include <algorithm>
#include <format>
#include <stdexcept>
#include <utility>

namespace uin {

Promotion::Promotion(std::string nom) : nom_{std::move(nom)} {
  if (nom_.empty()) {
    throw std::invalid_argument("Le nom de la promotion est obligatoire");
  }
}

bool Promotion::estInscrit(std::string_view matricule) const {
  return chercher(matricule) != nullptr;
}

void Promotion::inscrire(Etudiant etudiant) {
  if (etudiants_.size() >= effectifMax) {
    throw CapaciteAtteinte{std::format(
        "{}: effectif maximal atteint ({} étudiants)", nom_, effectifMax)};
  }
  if (estInscrit(etudiant.matricule().texte())) {
    throw ConflitDonnees{std::format("Le matricule {} est déjà inscrit en {}",
                                     etudiant.matricule(), nom_)};
  }
  etudiants_.push_back(std::move(etudiant));
}

void Promotion::retirer(std::string_view matricule) {
  const auto it =
      std::ranges::find_if(etudiants_, [matricule](const Etudiant &e) {
        return e.matricule().texte() == matricule;
      });
  if (it == etudiants_.end()) {
    throw std::out_of_range(
        std::format("Étudiant introuvable pour le matricule {}", matricule));
  }
  etudiants_.erase(it);
}

const Etudiant *Promotion::chercher(std::string_view matricule) const {
  const auto it =
      std::ranges::find_if(etudiants_, [matricule](const Etudiant &e) {
        return e.matricule().texte() == matricule;
      });
  return it == etudiants_.end() ? nullptr : &(*it);
}

Etudiant *Promotion::chercher(std::string_view matricule) {
  const auto it = std::ranges::find_if(etudiants_, [matricule](Etudiant &e) {
    return e.matricule().texte() == matricule;
  });
  return it == etudiants_.end() ? nullptr : &(*it);
}

std::optional<double> Promotion::moyenneGenerale() const {
  double somme{0.0};
  std::size_t count{0};
  for (const Etudiant &e : etudiants_) {
    if (e.aDesResultats()) {
      somme += uin::arrondir(e.moyenne());
      ++count;
    }
  }
  if (count == 0) {
    return std::nullopt;
  }
  return somme / static_cast<double>(count);
}

std::vector<std::pair<int, const Etudiant *>> Promotion::classement() const {
  std::vector<const Etudiant *> tries;
  tries.reserve(etudiants_.size());
  for (const Etudiant &e : etudiants_) {
    if (e.aDesResultats()) {
      tries.push_back(&e);
    }
  }
  std::ranges::stable_sort(tries, [](const Etudiant *a, const Etudiant *b) {
    return uin::arrondir(a->moyenne()) > uin::arrondir(b->moyenne());
  });

  std::vector<std::pair<int, const Etudiant *>> resultat;
  resultat.reserve(tries.size());
  for (std::size_t i{0}; i < tries.size(); ++i) {
    resultat.emplace_back(static_cast<int>(i + 1), tries[i]);
  }
  return resultat;
}

} // namespace uin
