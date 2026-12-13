#include "uincampus/matricule.hpp"

#include "uincampus/erreurs.hpp"
#include <cctype>
#include <format>
#include <stdexcept>
#include <utility>

namespace uin {

namespace {

bool estChiffreAscii(char c) { return c >= '0' && c <= '9'; }

int valeurChiffre(char c) { return c - '0'; }

} // namespace

bool Matricule::estValide(std::string_view texte) {
  // Format attendu : UIN-AAAA-NNN -> 3 + 1 + 4 + 1 + 3 = 12 caractères
  if (texte.size() != 12) {
    return false;
  }
  if (texte.substr(0, 3) != prefixe || texte[3] != '-' || texte[8] != '-') {
    return false;
  }
  for (std::size_t i{4}; i <= 7; ++i) {
    if (!estChiffreAscii(texte[i])) {
      return false;
    }
  }
  int numero{0};
  for (std::size_t i{9}; i <= 11; ++i) {
    if (!estChiffreAscii(texte[i])) {
      return false;
    }
    numero = numero * 10 + valeurChiffre(texte[i]);
  }
  return numero >= numeroMin && numero <= numeroMax;
}

Matricule::Matricule(std::string texte) : texte_{std::move(texte)} {
  if (!estValide(texte_)) {
    throw std::invalid_argument(std::format(
        "Matricule invalide : « {} » (attendu : UIN-AAAA-NNN)", texte_));
  }
}

Matricule::Generateur::Generateur(int annee, int prochainNumero)
    : annee_{annee}, dernierNumero_{prochainNumero - 1} {
  if (annee_ < 2000 || annee_ > 2100) {
    throw std::invalid_argument(
        std::format("Année hors limites pour le générateur : {}", annee_));
  }
  if (prochainNumero < numeroMin || prochainNumero > numeroMax + 1) {
    throw std::invalid_argument(
        std::format("Numéro initial hors limites : {}", prochainNumero));
  }
}

Matricule Matricule::Generateur::suivant() {
  if (dernierNumero_ >= numeroMax) {
    throw CapaciteAtteinte{std::format(
        "Plus aucun numéro de matricule disponible pour {}", annee_)};
  }
  Matricule m{
      std::format("{}-{:04}-{:03}", prefixe, annee_, dernierNumero_ + 1)};
  ++dernierNumero_;
  return m;
}

} // namespace uin
