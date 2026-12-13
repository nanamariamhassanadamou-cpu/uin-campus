#include "uincampus/evaluation.hpp"

#include <array>
#include <cmath>
#include <format>
#include <stdexcept>

namespace uin {

namespace {

constexpr std::array<std::string_view, 2> libellesCcExamen{
    "Contrôle continu",
    "Examen",
};

constexpr std::array<std::string_view, 10> libellesDevoirs{
    "Devoir 1", "Devoir 2", "Devoir 3", "Devoir 4", "Devoir 5",
    "Devoir 6", "Devoir 7", "Devoir 8", "Devoir 9", "Devoir 10",
};

void verifierNombreEpreuves(std::span<const Note> epreuves, std::size_t attendu,
                            std::string_view contexte) {
  if (epreuves.size() != attendu) {
    throw std::invalid_argument(
        std::format("{} : {} note(s) attendue(s), {} reçue(s)", contexte,
                    attendu, epreuves.size()));
  }
}

Note bornerNote(double valeur) {
  if (valeur < noteMin) {
    return Note{noteMin};
  }
  if (valeur > noteMax) {
    return Note{noteMax};
  }
  return Note{valeur};
}

} // namespace

std::unique_ptr<ModeEvaluation>
creerModeEvaluation(const ParametresEvaluation &p) {
  switch (p.type) {
  case TypeEvaluation::ExamenSeul:
    return std::make_unique<ExamenSeul>();
  case TypeEvaluation::ControleContinuEtExamen:
    return std::make_unique<ControleContinuEtExamen>(p.poidsControleContinu);
  case TypeEvaluation::MoyenneDesDevoirs:
    if (p.nombreDevoirs < 2) {
      throw std::invalid_argument(
          "Le nombre de devoirs doit être au moins égal à 2");
    }
    return std::make_unique<MoyenneDesDevoirs>(
        static_cast<std::size_t>(p.nombreDevoirs));
  }
  throw std::invalid_argument("Type d'évaluation inconnu");
}

std::string ExamenSeul::description() const { return "Examen seul"; }

std::string_view ExamenSeul::libelleEpreuve(std::size_t index) const {
  if (index != 0) {
    throw std::out_of_range("ExamenSeul : indice d'épreuve hors limites");
  }
  return "Examen";
}

Note ExamenSeul::calculerNoteFinale(std::span<const Note> epreuves) const {
  verifierNombreEpreuves(epreuves, 1, "ExamenSeul");
  return epreuves.front();
}

ControleContinuEtExamen::ControleContinuEtExamen(double poidsControleContinu)
    : poidsControleContinu_{poidsControleContinu} {
  if (std::isnan(poidsControleContinu_) || poidsControleContinu_ < 0.0 ||
      poidsControleContinu_ > 1.0) {
    throw std::invalid_argument(std::format(
        "Poids de contrôle continu invalide : {}", poidsControleContinu_));
  }
}

std::string ControleContinuEtExamen::description() const {
  const int ccPct =
      static_cast<int>(std::llround(poidsControleContinu_ * 100.0));
  const int exPct = 100 - ccPct;
  return std::format("Contrôle continu {} % + examen {} %", ccPct, exPct);
}

std::string_view
ControleContinuEtExamen::libelleEpreuve(std::size_t index) const {
  if (index >= libellesCcExamen.size()) {
    throw std::out_of_range(
        "ControleContinuEtExamen : indice d'épreuve hors limites");
  }
  return libellesCcExamen[index];
}

Note ControleContinuEtExamen::calculerNoteFinale(
    std::span<const Note> epreuves) const {
  verifierNombreEpreuves(epreuves, 2, "ControleContinuEtExamen");
  const double valeur = poidsControleContinu_ * epreuves[0].valeur() +
                        (1.0 - poidsControleContinu_) * epreuves[1].valeur();
  return bornerNote(valeur);
}

MoyenneDesDevoirs::MoyenneDesDevoirs(std::size_t nombreDevoirs)
    : nombreDevoirs_{nombreDevoirs} {
  if (nombreDevoirs_ < 2) {
    throw std::invalid_argument(
        "MoyenneDesDevoirs : il faut au moins 2 devoirs");
  }
}

std::string MoyenneDesDevoirs::description() const {
  return std::format("Moyenne de {} devoirs", nombreDevoirs_);
}

std::string_view MoyenneDesDevoirs::libelleEpreuve(std::size_t index) const {
  if (index >= nombreDevoirs_) {
    throw std::out_of_range(
        "MoyenneDesDevoirs : indice d'épreuve hors limites");
  }
  if (index < libellesDevoirs.size()) {
    return libellesDevoirs[index];
  }
  return "Devoir";
}

Note MoyenneDesDevoirs::calculerNoteFinale(
    std::span<const Note> epreuves) const {
  verifierNombreEpreuves(epreuves, nombreDevoirs_, "MoyenneDesDevoirs");
  double somme{0.0};
  for (const Note &n : epreuves) {
    somme += n.valeur();
  }
  return bornerNote(somme / static_cast<double>(nombreDevoirs_));
}

} // namespace uin
