#include "uincampus/uincampus.hpp"

#include <iostream>
#include <string>
#include <utility>

namespace {

class PersonneLosange {
public:
    explicit PersonneLosange(std::string nom) : nom_{std::move(nom)} {
        std::cout << "  PersonneLosange(" << nom_ << ")\n";
    }
    [[nodiscard]] const std::string& nom() const { return nom_; }

private:
    std::string nom_;
};

class EtudiantLosange : public virtual PersonneLosange {
public:
    EtudiantLosange(std::string nom, std::string matricule)
        : PersonneLosange{nom},
          matricule_{std::move(matricule)} {
        std::cout << "  EtudiantLosange(" << matricule_ << ")\n";
    }

private:
    std::string matricule_;
};

class EmployeLosange : public virtual PersonneLosange {
public:
    EmployeLosange(std::string nom, long long indemnite)
        : PersonneLosange{nom},
          indemnite_{indemnite} {
        std::cout << "  EmployeLosange(" << indemnite_ << " F)\n";
    }

private:
    long long indemnite_{};
};

class MoniteurLosange : public EtudiantLosange, public EmployeLosange {
public:
    MoniteurLosange(
        const std::string& nom,
        std::string matricule,
        long long indemnite,
        std::string ue
    )
        : PersonneLosange{nom},
          EtudiantLosange{nom, std::move(matricule)},
          EmployeLosange{nom, indemnite},
          ueEncadree_{std::move(ue)} {
        std::cout << "  MoniteurLosange(" << ueEncadree_ << ")\n";
    }

private:
    std::string ueEncadree_;
};

} // namespace

int main() {
    std::cout << "=== TP 12 Partie A : Héritage virtuel (losange) ===\n";
    MoniteurLosange m{"Garba", "UIN-2026-042", 45'000, "INF201"};
    std::cout << "Nom via base virtuelle : " << m.nom() << "\n";
    std::cout << "sizeof(MoniteurLosange) : " << sizeof(MoniteurLosange) << "\n\n";

    std::cout << "=== TP 12 Partie B : Composition (ContratMonitorat) ===\n";
    uin::Etudiant etudiant{{
        .matricule = uin::Matricule{"UIN-2026-042"},
        .nom = "Garba",
        .prenom = "Oumarou",
    }};
    etudiant.signerContrat({.indemnite = 45'000, .ueEncadree = "INF201"});
    if (etudiant.estMoniteur()) {
        std::cout << etudiant.nom() << " encadre " << etudiant.monitorat()->ueEncadree
                  << " pour " << etudiant.monitorat()->indemnite << " F\n";
    }
    etudiant.terminerContrat();
    std::cout << "Est encore moniteur après fin du contrat : "
              << (etudiant.estMoniteur() ? "oui" : "non") << "\n";
    return 0;
}
