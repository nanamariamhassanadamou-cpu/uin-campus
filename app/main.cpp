#include "uincampus/uincampus.hpp"

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <format>
#include <iostream>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

enum class Suite { Continuer, Terminer, Erreur };

struct Options {
  Suite suite{Suite::Continuer};
  std::optional<std::filesystem::path> donnees;
  std::optional<std::filesystem::path> exportCsv;
};

void afficherAide() {
  std::cout << "Usage : uin-campus [--version] [--aide] [--donnees "
               "FICHIER.json] [--export-csv FICHIER.csv]\n";
  std::cout << "  --donnees FICHIER     charge les données si le fichier "
               "existe, sinon les saisit ;\n";
  std::cout << "                        dans les deux cas, les sauvegarde dans "
               "ce fichier à la fin\n";
  std::cout
      << "  --export-csv FICHIER  exporte les notes au format CSV (tableur)\n";
  std::cout << "  --version             Affiche la version du programme\n";
  std::cout << "  --aide                Affiche cette aide\n";
}

[[nodiscard]] Options traiterOptions(std::span<char *> arguments) {
  Options options;
  for (std::size_t i{1}; i < arguments.size(); ++i) {
    const std::string_view option{arguments[i]};
    if (option == "--version") {
      std::cout << std::format("{}\n", uin::informationsConstruction());
      options.suite = Suite::Terminer;
      return options;
    }
    if (option == "--aide") {
      afficherAide();
      options.suite = Suite::Terminer;
      return options;
    }
    if (option == "--donnees" || option == "--export-csv") {
      if (i + 1 >= arguments.size()) {
        std::cerr << std::format("L'option {} attend un chemin de fichier\n",
                                 option);
        options.suite = Suite::Erreur;
        return options;
      }
      std::filesystem::path chemin{arguments[++i]};
      (option == "--donnees" ? options.donnees : options.exportCsv) =
          std::move(chemin);
      continue;
    }
    std::cerr << std::format("Option inconnue : {}\n", option);
    afficherAide();
    options.suite = Suite::Erreur;
    return options;
  }
  return options;
}

[[nodiscard]] uin::EtatCivil saisirEtatCivil() {
  return {
      .nom = uin::lireTexteNonVide("  Nom : "),
      .prenom = uin::lireTexteNonVide("  Prénom : "),
  };
}

[[nodiscard]] uin::Grade saisirGrade() {
  std::cout << "  1. Assistant  2. Maître-assistant  3. Maître de conférences  "
               "4. Professeur\n";
  const int choix = uin::lireEntier("  Grade (1 à 4) : ", 1, 4);
  return static_cast<uin::Grade>(choix - 1);
}

[[nodiscard]] std::unique_ptr<uin::ModeEvaluation> saisirModeEvaluation() {
  std::cout << "  Mode d'évaluation : 1. Examen seul  2. Contrôle continu + "
               "examen  3. Moyenne de devoirs\n";
  uin::ParametresEvaluation p;
  switch (uin::lireEntier("  Choix (1 à 3) : ", 1, 3)) {
  case 1:
    p.type = uin::TypeEvaluation::ExamenSeul;
    break;
  case 2:
    p.type = uin::TypeEvaluation::ControleContinuEtExamen;
    p.poidsControleContinu =
        uin::lireEntier("  Poids du contrôle continu en % (10 à 90) : ", 10,
                        90) /
        100.0;
    break;
  default:
    p.type = uin::TypeEvaluation::MoyenneDesDevoirs;
    p.nombreDevoirs = uin::lireEntier("  Nombre de devoirs (2 à 10) : ", 2, 10);
    break;
  }
  return uin::creerModeEvaluation(p);
}

[[nodiscard]] uin::Note saisirNoteFinale(const uin::UE &ue) {
  const uin::ModeEvaluation &evaluation = ue.evaluation();
  std::vector<uin::Note> epreuves;
  epreuves.reserve(evaluation.nombreEpreuves());
  for (std::size_t k{0}; k < evaluation.nombreEpreuves(); ++k) {
    epreuves.emplace_back(uin::lireNote(
        std::format("  {} - {} : ", ue.code(), evaluation.libelleEpreuve(k))));
  }
  return ue.noteFinale(epreuves);
}

[[nodiscard]] uin::UE saisirUE(int numero) {
  std::cout << std::format("\nUE {}\n", numero);
  std::string code = uin::lireTexteNonVide("  Code : ");
  std::string intitule = uin::lireTexteNonVide("  Intitulé : ");
  const int credits = uin::lireEntier("  Crédits (1 à 30) : ", 1, 30);
  const int coefficient =
      uin::lireEntier("  Coefficient (1 à 10, 0 égal aux crédits) : ", 0, 10);
  std::unique_ptr<uin::ModeEvaluation> evaluation = saisirModeEvaluation();
  return uin::UE{
      std::move(code),
      std::move(intitule),
      credits,
      static_cast<double>(coefficient == 0 ? credits : coefficient),
      std::move(evaluation),
  };
}

[[nodiscard]] uin::Matricule
saisirMatricule(uin::Matricule::Generateur &generateur) {
  while (true) {
    const std::string saisie =
        uin::lireTexte("  Matricule (Entrée = attribution automatique) : ");
    if (saisie.empty()) {
      uin::Matricule attribue = generateur.suivant();
      std::cout << std::format("  Matricule attribué : {}\n", attribue);
      return attribue;
    }
    if (uin::Matricule::estValide(saisie)) {
      return uin::Matricule{saisie};
    }
    std::cout << std::format(
        "  Format attendu : {}-AAAA-NNN (ex. {}-2026-001)\n",
        uin::Matricule::prefixe, uin::Matricule::prefixe);
  }
}

[[nodiscard]] uin::DonneesUIN saisirDonnees() {
  uin::Promotion promotion{uin::lireTexteNonVide("Nom de la promotion : ")};

  std::cout << "\nResponsable pédagogique\n";
  uin::EtatCivil etatCivilResponsable = saisirEtatCivil();
  const uin::Grade gradeResponsable = saisirGrade();
  uin::Enseignant responsable{
      std::move(etatCivilResponsable),
      gradeResponsable,
      uin::lireTexteNonVide("  Spécialité : "),
  };

  std::cout << "\nAgent de scolarité\n";
  uin::EtatCivil etatCivilAgent = saisirEtatCivil();
  uin::Administratif agent{
      std::move(etatCivilAgent),
      "Scolarité",
      uin::lireTexteNonVide("  Fonction : "),
  };

  uin::Semestre semestre{
      uin::lireTexteNonVide("\nSemestre (ex. B2 Informatique - S3) : ")};
  const int nbUE = uin::lireEntier("Nombre d'UE (1 à 30) : ", 1, 30);
  for (int i{1}; i <= nbUE; ++i) {
    try {
      semestre.ajouterUE(saisirUE(i));
    } catch (const uin::ConflitDonnees &e) {
      std::cerr << std::format("{} — UE ignorée\n", e.what());
    }
  }

  std::cout << std::format("\nProgramme {} ({} crédits)\n", semestre.libelle(),
                           semestre.totalCredits());
  for (const auto &ue : semestre.ues()) {
    std::cout << std::format("  {:<8} {:<30} {:>2} cr. {}\n", ue->code(),
                             ue->intitule(), ue->credits(),
                             ue->evaluation().description());
  }

  const int annee =
      uin::lireEntier("\nAnnée d'inscription (2000 à 2100) : ", 2000, 2100);
  uin::Matricule::Generateur generateur{annee};

  const int nbEtudiants =
      uin::lireEntier("\nNombre d'étudiants (1 à 100) : ", 1, 100);
  for (int i{1}; i <= nbEtudiants; ++i) {
    std::cout << std::format("\nÉtudiant {}\n", i);
    const uin::Matricule matricule = saisirMatricule(generateur);
    std::string nom = uin::lireTexteNonVide("  Nom : ");
    std::string prenom = uin::lireTexteNonVide("  Prénom : ");
    uin::Etudiant etudiant{{
        .matricule = matricule,
        .nom = std::move(nom),
        .prenom = std::move(prenom),
    }};

    for (const auto &ue : semestre.ues()) {
      etudiant.enregistrerResultat(ue, saisirNoteFinale(*ue));
    }

    try {
      promotion.inscrire(std::move(etudiant));
    } catch (const uin::ConflitDonnees &e) {
      std::cerr << std::format("{} — étudiant ignoré\n", e.what());
    }
  }

  for (const auto &ue : semestre.ues()) {
    std::cout << std::format("UE {} partagée par {} propriétaire(s)\n",
                             ue->code(), ue.use_count());
  }

  return uin::DonneesUIN{
      .semestre = std::move(semestre),
      .promotion = std::move(promotion),
      .responsable = std::move(responsable),
      .agent = std::move(agent),
      .generateur = generateur,
  };
}

void afficherSignataire(std::string_view role, const uin::Personne &personne) {
  std::cout << std::format("{:<26} {} ({})\n", role, personne.nomComplet(),
                           personne.statut());
}

void afficherAnnuaire(std::span<const uin::Personne *const> personnes) {
  std::cout << std::format("\n{:=<64}\n", "");
  std::cout << std::format("Annuaire ({} personnes)\n", personnes.size());
  std::cout << std::format("{:=<64}\n", "");
  for (const uin::Personne *p : personnes) {
    std::cout << std::format("{:<26} {}\n", p->statut(), p->nomComplet());
  }
}

void afficherReleve(const uin::Etudiant &etudiant,
                    const uin::Enseignant &responsable,
                    const uin::Administratif &agent) {
  std::cout << std::format("\n{:=<72}\n", "");
  std::cout << std::format("Relevé de notes {} ({})\n", etudiant.nomComplet(),
                           etudiant.matricule());
  std::cout << std::format("{:=<72}\n", "");
  std::cout << std::format("{:<8} {:<30} {:>5} {:>8} {:>6} {}\n", "Code",
                           "Intitulé", "Coef", "Crédits", "Note", "Statut");
  std::cout << std::format("{:-<72}\n", "");

  for (const auto &[ue, note] : etudiant.resultats()) {
    std::cout << std::format("{:<8} {:<30} {:>5} {:>8} {:>6.2f} {}\n",
                             ue->code(), ue->intitule(), ue->coefficient(),
                             ue->credits(), note,
                             note.estValidante() ? "Validée" : "Non validée");
  }

  std::cout << std::format("{:-<72}\n", "");
  if (etudiant.aDesResultats()) {
    const auto &meilleur = etudiant.meilleurResultat();
    std::cout << std::format(
        "Moyenne : {:.2f} | Crédits : {} / {} | Mention : {}\n",
        uin::arrondir(etudiant.moyenne()), etudiant.creditsObtenus(),
        etudiant.creditsInscrits(), etudiant.mention());
    std::cout << std::format("Meilleur résultat : {} ({:.2f})\n",
                             meilleur.ue->code(), meilleur.note);
  }
  std::cout << std::format("{:-<72}\n", "");
  afficherSignataire("Visa du responsable :", responsable);
  afficherSignataire("Établi par :", agent);
}

void afficherClassement(const uin::Promotion &promotion,
                        const uin::Enseignant &responsable) {
  std::cout << std::format("\n{:=<64}\n", "");
  std::cout << std::format("Classement {} ({} étudiant(s))\n", promotion.nom(),
                           promotion.effectif());
  std::cout << std::format("Responsable : {} ({})\n", responsable.nomComplet(),
                           responsable.grade());
  std::cout << std::format("{:=<64}\n", "");
  for (const auto &[rang, etudiant] : promotion.classement()) {
    std::cout << std::format(
        "{:>3}. {:<32} {:>6.2f} {}\n", rang, etudiant->nomComplet(),
        uin::arrondir(etudiant->moyenne()), etudiant->mention());
  }
}

void afficherRapports(const uin::DonneesUIN &d) {
  for (const uin::Etudiant &e : d.promotion.etudiants()) {
    afficherReleve(e, d.responsable, d.agent);
  }
  afficherClassement(d.promotion, d.responsable);

  std::vector<const uin::Personne *> annuaire{&d.responsable, &d.agent};
  for (const uin::Etudiant &e : d.promotion.etudiants()) {
    annuaire.push_back(&e);
  }
  afficherAnnuaire(annuaire);
}

} // namespace

int main(int argc, char *argv[]) {
  const Options options =
      traiterOptions(std::span{argv, static_cast<std::size_t>(argc)});
  if (options.suite == Suite::Terminer) {
    return EXIT_SUCCESS;
  }
  if (options.suite == Suite::Erreur) {
    return EXIT_FAILURE;
  }

  try {
    std::cout << std::format("UIN-Campus {}\n\n", uin::version());
    const bool fichierExistant =
        options.donnees && std::filesystem::exists(*options.donnees);
    uin::DonneesUIN donnees =
        fichierExistant ? uin::charger(*options.donnees) : saisirDonnees();
    if (fichierExistant) {
      std::cout << std::format("Données chargées depuis {}\n",
                               options.donnees->string());
    }

    afficherRapports(donnees);

    if (options.donnees) {
      uin::sauvegarder(donnees, *options.donnees);
      std::cout << std::format("\nDonnées sauvegardées dans {}\n",
                               options.donnees->string());
    }
    if (options.exportCsv) {
      uin::exporterNotesCsv(donnees.promotion, *options.exportCsv);
      std::cout << std::format("Notes exportées dans {}\n",
                               options.exportCsv->string());
    }
  } catch (const uin::SaisieInterrompue &e) {
    std::cerr << std::format("\n{}\n", e.what());
    return 2;
  } catch (const uin::ErreurUIN &e) {
    std::cerr << std::format("Erreur : {}\n", e.what());
    return EXIT_FAILURE;
  } catch (const std::exception &e) {
    std::cerr << std::format("Erreur inattendue : {}\n", e.what());
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
