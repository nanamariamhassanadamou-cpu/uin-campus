#pragma once

#include "uincampus/note.hpp"
#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace uin {

/// Nature d'un mode d'évaluation.
enum class TypeEvaluation {
  ExamenSeul,
  ControleContinuEtExamen,
  MoyenneDesDevoirs,
};

/// Description complète d'un mode d'évaluation (pour le reconstruire, le
/// sauvegarder...).
struct ParametresEvaluation {
  TypeEvaluation type{TypeEvaluation::ExamenSeul};
  double poidsControleContinu{0.4};
  int nombreDevoirs{2};
};

/// Mode de calcul de la note finale d'une UE à partir des notes d'épreuves.
class ModeEvaluation {
public:
  virtual ~ModeEvaluation() = default;

  [[nodiscard]] virtual std::string description() const = 0;
  [[nodiscard]] virtual std::size_t nombreEpreuves() const = 0;
  [[nodiscard]] virtual std::string_view
  libelleEpreuve(std::size_t index) const = 0;
  [[nodiscard]] virtual ParametresEvaluation parametres() const = 0;

  /// Calcule la note finale à partir des notes d'épreuves.
  /// @throws std::invalid_argument si le nombre ou les valeurs des notes sont
  /// invalides
  [[nodiscard]] Note noteFinale(std::span<const Note> epreuves) const {
    return calculerNoteFinale(epreuves);
  }

protected:
  ModeEvaluation() = default;
  ModeEvaluation(const ModeEvaluation &) = default;
  ModeEvaluation &operator=(const ModeEvaluation &) = default;
  ModeEvaluation(ModeEvaluation &&) = default;
  ModeEvaluation &operator=(ModeEvaluation &&) = default;

  [[nodiscard]] virtual Note
  calculerNoteFinale(std::span<const Note> epreuves) const = 0;
};

/// Fabrique reconstruit un mode d'évaluation à partir de ses paramètres.
/// @throws std::invalid_argument si les paramètres sont invalides
[[nodiscard]] std::unique_ptr<ModeEvaluation>
creerModeEvaluation(const ParametresEvaluation &p);

/// Évaluation par une épreuve unique (examen).
class ExamenSeul final : public ModeEvaluation {
public:
  [[nodiscard]] std::string description() const override;
  [[nodiscard]] std::size_t nombreEpreuves() const override { return 1; }
  [[nodiscard]] std::string_view
  libelleEpreuve(std::size_t index) const override;
  [[nodiscard]] ParametresEvaluation parametres() const override {
    return {.type = TypeEvaluation::ExamenSeul};
  }

private:
  [[nodiscard]] Note
  calculerNoteFinale(std::span<const Note> epreuves) const override;
};

/// Évaluation combinant un contrôle continu et un examen final.
class ControleContinuEtExamen final : public ModeEvaluation {
public:
  /// @throws std::invalid_argument si poids hors de [0.0 ; 1.0]
  explicit ControleContinuEtExamen(double poidsControleContinu);

  [[nodiscard]] double poidsControleContinu() const {
    return poidsControleContinu_;
  }
  [[nodiscard]] std::string description() const override;
  [[nodiscard]] std::size_t nombreEpreuves() const override { return 2; }
  [[nodiscard]] std::string_view
  libelleEpreuve(std::size_t index) const override;
  [[nodiscard]] ParametresEvaluation parametres() const override {
    return {
        .type = TypeEvaluation::ControleContinuEtExamen,
        .poidsControleContinu = poidsControleContinu_,
    };
  }

private:
  [[nodiscard]] Note
  calculerNoteFinale(std::span<const Note> epreuves) const override;

  double poidsControleContinu_{};
};

/// Évaluation par moyenne arithmétique de plusieurs devoirs.
class MoyenneDesDevoirs final : public ModeEvaluation {
public:
  /// @throws std::invalid_argument si nombreDevoirs < 2
  explicit MoyenneDesDevoirs(std::size_t nombreDevoirs);

  [[nodiscard]] std::size_t nombreDevoirs() const { return nombreDevoirs_; }
  [[nodiscard]] std::string description() const override;
  [[nodiscard]] std::size_t nombreEpreuves() const override {
    return nombreDevoirs_;
  }
  [[nodiscard]] std::string_view
  libelleEpreuve(std::size_t index) const override;
  [[nodiscard]] ParametresEvaluation parametres() const override {
    return {
        .type = TypeEvaluation::MoyenneDesDevoirs,
        .nombreDevoirs = static_cast<int>(nombreDevoirs_),
    };
  }

private:
  [[nodiscard]] Note
  calculerNoteFinale(std::span<const Note> epreuves) const override;

  std::size_t nombreDevoirs_{};
};

} // namespace uin
