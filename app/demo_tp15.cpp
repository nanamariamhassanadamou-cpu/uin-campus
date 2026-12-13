#include <algorithm>
#include <cstddef>
#include <expected>
#include <format>
#include <iostream>
#include <memory>
#include <optional>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

struct SaisieNote {
  std::string matricule;
  std::string codeUE;
  double note{};
};

std::optional<double> versReelTP15(std::string_view texte) {
  std::string copie{texte};
  std::ranges::replace(copie, ',', '.');
  std::istringstream flux{copie};
  double valeur{};
  char reste{};
  if (!(flux >> valeur) || (flux >> reste)) {
    return std::nullopt;
  }
  return valeur;
}

std::expected<SaisieNote, std::string> analyserLigne(std::string_view ligne) {
  const auto p1 = ligne.find(';');
  const auto p2 = (p1 == std::string_view::npos) ? std::string_view::npos
                                                 : ligne.find(';', p1 + 1);
  if (p2 == std::string_view::npos) {
    return std::unexpected("format attendu : matricule; codeUE; note");
  }

  SaisieNote s{
      std::string{ligne.substr(0, p1)},
      std::string{ligne.substr(p1 + 1, p2 - p1 - 1)},
      0.0,
  };
  if (s.matricule.empty() || s.codeUE.empty()) {
    return std::unexpected("matricule ou code d'UE manquant");
  }

  const std::string_view texteNote = ligne.substr(p2 + 1);
  const auto note = versReelTP15(texteNote);
  if (!note) {
    return std::unexpected(std::format("note illisible : « {} »", texteNote));
  }
  if (*note < 0.0 || *note > 20.0) {
    return std::unexpected(std::format("note hors barème : {}", *note));
  }
  s.note = *note;
  return s;
}

class ImportInvalide : public std::runtime_error {
public:
  explicit ImportInvalide(std::vector<std::string> erreurs)
      : std::runtime_error{std::format(
            "import refusé : {} ligne(s) invalide(s)", erreurs.size())},
        erreurs_{std::make_shared<const std::vector<std::string>>(
            std::move(erreurs))} {}

  [[nodiscard]] const std::vector<std::string> &erreurs() const noexcept {
    return *erreurs_;
  }

private:
  std::shared_ptr<const std::vector<std::string>> erreurs_;
};

class Carnet {
public:
  /// Importe toutes les lignes, ou aucune.
  /// Garantie : forte.
  /// @throws ImportInvalide si au moins une ligne est invalide (le carnet n'est
  /// pas modifié)
  void importer(std::span<const std::string> lignes) {
    std::vector<SaisieNote> nouvelles;
    std::vector<std::string> erreurs;
    for (std::size_t i{0}; i < lignes.size(); ++i) {
      if (auto saisie = analyserLigne(lignes[i])) {
        nouvelles.push_back(std::move(*saisie));
      } else {
        erreurs.push_back(std::format("ligne {} : {}", i + 1, saisie.error()));
      }
    }
    if (!erreurs.empty()) {
      throw ImportInvalide{std::move(erreurs)};
    }

    std::vector<SaisieNote> resultat = saisies_;
    resultat.reserve(resultat.size() + nouvelles.size());
    for (SaisieNote &s : nouvelles) {
      resultat.push_back(std::move(s));
    }
    saisies_.swap(resultat);
  }

  [[nodiscard]] std::size_t taille() const noexcept { return saisies_.size(); }

private:
  std::vector<SaisieNote> saisies_;
};

} // namespace

int main() {
  Carnet carnet;
  const std::vector<std::string> fichier1{
      "UIN-2026-001;INF201;14,5",
      "UIN-2026-002;INF201;abc",
      "UIN-2026-003;INF201;25",
      "UIN-2026-004;INF201",
  };
  const std::vector<std::string> fichier2{
      "UIN-2026-001;INF201;14,5",
      "UIN-2026-002;INF201;11",
      "UIN-2026-003;INF203;16.25",
  };

  for (const auto *fichier : {&fichier1, &fichier2}) {
    try {
      carnet.importer(*fichier);
      std::cout << std::format("Import réussi : {} note(s) dans le carnet\n",
                               carnet.taille());
    } catch (const ImportInvalide &e) {
      std::cout << std::format("{}\n", e.what());
      for (const auto &erreur : e.erreurs()) {
        std::cout << std::format("  {}\n", erreur);
      }
    }
    std::cout << std::format("Le carnet contient actuellement {} note(s)\n",
                             carnet.taille());
  }
  return 0;
}
