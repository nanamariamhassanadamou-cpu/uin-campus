#include "uincampus/uincampus.hpp"

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <format>
#include <iostream>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

enum class Suite { Continuer, Terminer, Erreur };

void afficherAide() {
    std::cout << "Usage : uin-campus [--version] [--aide]\n";
    std::cout << "  --version   Affiche la version du programme\n";
    std::cout << "  --aide      Affiche cette aide\n";
}

Suite traiterOptions(std::span<char*> args) {
    for (std::size_t i{1}; i < args.size(); ++i) {
        const std::string_view option{args[i]};
        if (option == "--version") {
            std::cout << std::format("{}\n", uin::informationsConstruction());
            return Suite::Terminer;
        }
        if (option == "--aide") {
            afficherAide();
            return Suite::Terminer;
        }
        std::cerr << std::format("Option inconnue : {}\n", option);
        afficherAide();
        return Suite::Erreur;
    }
    return Suite::Continuer;
}

void afficherReleve(const uin::Etudiant& etudiant) {
    std::cout << std::format("\n{:=<72}\n", "");
    std::cout << std::format(
        "Relevé de notes {} ({})\n",
        etudiant.nomComplet(),
        etudiant.matricule()
    );
    std::cout << std::format("{:=<72}\n", "");
    std::cout << std::format(
        "{:<8} {:<30} {:>5} {:>8} {:>6} {}\n",
        "Code", "Intitulé", "Coef", "Crédits", "Note", "Statut"
    );
    std::cout << std::format("{:-<72}\n", "");

    for (const auto& [ue, note] : etudiant.resultats()) {
        std::cout << std::format(
            "{:<8} {:<30} {:>5} {:>8} {:>6.2f} {}\n",
            ue.code(),
            ue.intitule(),
            ue.coefficient(),
            ue.credits(),
            note,
            note.estValidante() ? "Validée" : "Non validée"
        );
    }

    std::cout << std::format("{:-<72}\n", "");
    if (etudiant.aDesResultats()) {
        const auto& meilleur = etudiant.meilleurResultat();
        std::cout << std::format(
            "Moyenne : {:.2f} | Crédits : {} / {} | Mention : {}\n",
            uin::arrondir(etudiant.moyenne()),
            etudiant.creditsObtenus(),
            etudiant.creditsInscrits(),
            etudiant.mention()
        );
        std::cout << std::format(
            "Meilleur résultat : {} ({:.2f})\n",
            meilleur.ue.code(),
            meilleur.note
        );
    }
}

void afficherClassement(const uin::Promotion& promotion) {
    std::cout << std::format("\n{:=<64}\n", "");
    std::cout << std::format(
        "Classement {} ({} étudiant(s))\n",
        promotion.nom(),
        promotion.effectif()
    );
    std::cout << std::format("{:=<64}\n", "");
    for (const auto& [rang, etudiant] : promotion.classement()) {
        std::cout << std::format(
            "{:>3}. {:<32} {:>6.2f} {}\n",
            rang,
            etudiant->nomComplet(),
            uin::arrondir(etudiant->moyenne()),
            etudiant->mention()
        );
    }
}

[[nodiscard]] uin::UE saisirUE(int numero) {
    std::cout << std::format("\nUE {}\n", numero);
    std::string code = uin::lireTexteNonVide("  Code : ");
    std::string intitule = uin::lireTexteNonVide("  Intitulé : ");
    const int credits = uin::lireEntier("  Crédits (1 à 30) : ", 1, 30);
    const int coefficient =
        uin::lireEntier("  Coefficient (1 à 10, 0 égal aux crédits) : ", 0, 10);
    if (coefficient == 0) {
        return uin::UE{std::move(code), std::move(intitule), credits};
    }
    return uin::UE{
        std::move(code),
        std::move(intitule),
        credits,
        static_cast<double>(coefficient),
    };
}

[[nodiscard]] uin::Matricule saisirMatricule(uin::Matricule::Generateur& generateur) {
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
            uin::Matricule::prefixe,
            uin::Matricule::prefixe
        );
    }
}

} // namespace

int main(int argc, char* argv[]) {
    switch (traiterOptions(std::span{argv, static_cast<std::size_t>(argc)})) {
        case Suite::Terminer:
            return EXIT_SUCCESS;
        case Suite::Erreur:
            return EXIT_FAILURE;
        case Suite::Continuer:
            break;
    }

    try {
        std::cout << std::format("UIN-Campus {} — Saisie d'une promotion\n\n", uin::version());
        uin::Promotion promotion{uin::lireTexteNonVide("Nom de la promotion : ")};

        // 1. Les UE du semestre, saisies une seule fois
        const int nbUE = uin::lireEntier("Nombre d'UE du semestre (1 à 30) : ", 1, 30);
        std::vector<uin::UE> ues;
        ues.reserve(static_cast<std::size_t>(nbUE));
        for (int i{1}; i <= nbUE; ++i) {
            ues.push_back(saisirUE(i));
        }

        // 2. Les étudiants et leurs notes
        const int annee = uin::lireEntier("\nAnnée d'inscription (2000 à 2100) : ", 2000, 2100);
        uin::Matricule::Generateur generateur{annee};

        const int nbEtudiants = uin::lireEntier("\nNombre d'étudiants (1 à 100) : ", 1, 100);
        for (int i{1}; i <= nbEtudiants; ++i) {
            std::cout << std::format("\nÉtudiant {}\n", i);
            uin::Etudiant etudiant{{
                .matricule = saisirMatricule(generateur),
                .nom = uin::lireTexteNonVide("  Nom : "),
                .prenom = uin::lireTexteNonVide("  Prénom : "),
            }};

            for (const uin::UE& ue : ues) {
                const double note =
                    uin::lireNote(std::format("  Note en {} : ", ue.code()));
                etudiant.enregistrerResultat(ue, uin::Note{note});
            }

            try {
                promotion.inscrire(std::move(etudiant));
            } catch (const std::exception& e) {
                std::cerr << std::format("{} — étudiant ignoré\n", e.what());
            }
        }

        // 3. Relevés individuels et classement
        for (const uin::Etudiant& e : promotion.etudiants()) {
            afficherReleve(e);
        }
        afficherClassement(promotion);
    } catch (const std::exception& e) {
        std::cerr << std::format("Erreur : {}\n", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
