#pragma once

#include "uincampus/regles.hpp"
#include <expected>
#include <format>
#include <string>

namespace uin {

/// Note d'évaluation sur l'échelle réglementaire [noteMin ; noteMax].
/// Invariant : noteMin <= valeur() <= noteMax.
class Note {
public:
  /// @throws std::invalid_argument si la valeur est hors de [noteMin ; noteMax]
  explicit Note(double valeur);

  /// Version sans exception du constructeur : la note, ou le message d'erreur.
  [[nodiscard]] static std::expected<Note, std::string> essayer(double valeur);

  [[nodiscard]] double valeur() const { return valeur_; }
  [[nodiscard]] bool estValidante() const { return valeur_ >= seuilValidation; }
  [[nodiscard]] auto operator<=>(const Note &) const = default;

private:
  double valeur_;
};

inline namespace litteraux {

/// Littéral de note, ex. 14.5_note ou 16_note.
/// @throws std::invalid_argument si la valeur est hors barème
[[nodiscard]] inline Note operator""_note(long double v) {
  return Note{static_cast<double>(v)};
}

[[nodiscard]] inline Note operator""_note(unsigned long long v) {
  return Note{static_cast<double>(v)};
}

} // namespace litteraux

} // namespace uin

template <> struct std::formatter<uin::Note> : std::formatter<double> {
  auto format(const uin::Note &note, std::format_context &ctx) const {
    return std::formatter<double>::format(note.valeur(), ctx);
  }
};
