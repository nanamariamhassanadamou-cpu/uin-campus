#include <algorithm>
#include <format>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

class EnseignantTP14 {
public:
  explicit EnseignantTP14(std::string nom) : nom_{std::move(nom)} {}
  ~EnseignantTP14() { std::cout << std::format("  (départ de {})\n", nom_); }

  [[nodiscard]] const std::string &nom() const { return nom_; }

private:
  std::string nom_;
};

class DepartementTP14;

class FiliereTP14 {
public:
  FiliereTP14(std::string nom, std::weak_ptr<const DepartementTP14> departement)
      : nom_{std::move(nom)}, departement_{std::move(departement)} {}

  void designerResponsable(std::weak_ptr<const EnseignantTP14> responsable) {
    responsable_ = std::move(responsable);
  }

  [[nodiscard]] std::string description() const;

private:
  std::string nom_;
  std::weak_ptr<const DepartementTP14> departement_;
  std::weak_ptr<const EnseignantTP14> responsable_;
};

class DepartementTP14 : public std::enable_shared_from_this<DepartementTP14> {
public:
  /// Seule manière de créer un département : il est toujours géré par un
  /// shared_ptr.
  [[nodiscard]] static std::shared_ptr<DepartementTP14> creer(std::string nom) {
    return std::shared_ptr<DepartementTP14>(
        new DepartementTP14(std::move(nom)));
  }

  [[nodiscard]] const std::string &nom() const { return nom_; }

  std::shared_ptr<const EnseignantTP14> recruter(std::string nom) {
    auto e = std::make_shared<const EnseignantTP14>(std::move(nom));
    enseignants_.push_back(e);
    return e;
  }

  void seSeparerDe(const std::string &nom) {
    std::erase_if(enseignants_,
                  [&nom](const auto &e) { return e->nom() == nom; });
  }

  FiliereTP14 &ouvrirFiliere(std::string nom) {
    filieres_.push_back(
        std::make_unique<FiliereTP14>(std::move(nom), weak_from_this()));
    return *filieres_.back();
  }

  void afficher() const {
    std::cout << std::format("Département {} : {} enseignant(s)\n", nom_,
                             enseignants_.size());
    for (const auto &f : filieres_) {
      std::cout << std::format("  {}\n", f->description());
    }
  }

private:
  explicit DepartementTP14(std::string nom) : nom_{std::move(nom)} {}

  std::string nom_;
  std::vector<std::shared_ptr<const EnseignantTP14>> enseignants_;
  std::vector<std::unique_ptr<FiliereTP14>> filieres_;
};

std::string FiliereTP14::description() const {
  const auto departement = departement_.lock();
  const auto responsable = responsable_.lock();
  return std::format("Filière {} ({}) — responsable : {}", nom_,
                     departement ? departement->nom() : "sans département",
                     responsable ? responsable->nom() : "poste vacant");
}

} // namespace

int main() {
  auto departement = DepartementTP14::creer("Mathématiques-Informatique");
  FiliereTP14 &info = departement->ouvrirFiliere("Informatique");
  FiliereTP14 &maths = departement->ouvrirFiliere("Mathématiques");

  {
    const auto garba = departement->recruter("Dr Garba");
    const auto issa = departement->recruter("Pr Issa");
    info.designerResponsable(garba);
    maths.designerResponsable(issa);
    std::cout << std::format("Dr Garba est partagé par {} shared_ptr\n",
                             garba.use_count());
  }

  departement->afficher();

  std::cout << "\nDr Garba quitte le département :\n";
  departement->seSeparerDe("Dr Garba");
  departement->afficher();
  return 0;
}
