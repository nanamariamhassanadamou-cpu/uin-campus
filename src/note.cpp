#include "uincampus/note.hpp"

#include <format>
#include <stdexcept>

namespace uin {

namespace {

std::string messageNoteInvalide(double valeur) {
  return std::format("Note invalide : {} (attendu entre {} et {})", valeur,
                     noteMin, noteMax);
}

} // namespace

Note::Note(double valeur) : valeur_{valeur} {
  if (!estNoteValide(valeur_)) {
    throw std::invalid_argument(messageNoteInvalide(valeur_));
  }
}

std::expected<Note, std::string> Note::essayer(double valeur) {
  if (!estNoteValide(valeur)) {
    return std::unexpected(messageNoteInvalide(valeur));
  }
  return Note{valeur};
}

} // namespace uin
