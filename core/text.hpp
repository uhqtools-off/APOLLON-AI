// Utilitaires de texte : formatage, decoupe, expurgation, UTF-8, dates, alea.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace apollon {

std::string strprintf(const char* fmt, ...);

std::string trim(const std::string& s);
std::string collapse_spaces(const std::string& s);

// Reduit les espaces puis tronque avec "..." si necessaire.
std::string shorten(const std::string& text, std::size_t max_len);

// Decoupe en lignes de largeur maximale (mots casses si trop longs).
std::vector<std::string> wrap_text(const std::string& text, std::size_t width, int max_lines);

// Remplace toutes les occurrences de secret par "***", reduit les espaces,
// limite a 300 caracteres.
std::string redact(const std::string& text, const std::string& secret);

// Remplace les occurrences de secret par "***" sans toucher aux espaces ni aux fins de ligne
// (reponses de l'IA), puis limite a max_len caracteres ("..." si tronque).
std::string redact_lines(const std::string& text, const std::string& secret, std::size_t max_len = 6000);

// "0000BEEF" (8 chiffres hexadecimaux majuscules).
std::string hex_u32(uint32_t value);

// Convertit l'UTF-8 en ASCII affichable (accents et ponctuation replies,
// caractere inconnu -> '?', fins de ligne -> espace).
std::string fold_to_ascii(const std::string& utf8);

// Convertit un point de code Unicode en ASCII imprimable (accents, ponctuation).
// Retourne 0 si le point de code n'est pas pris en charge (a ignorer).
char fold_codepoint_ascii(unsigned int cp);

// Secondes depuis l'epoch Unix (0 si l'horloge n'est pas disponible).
uint64_t unix_now();

// "YYYY-MM-DDTHH:MM:SSZ" a partir de secondes Unix.
std::string utc_now_iso(uint64_t epoch_seconds);

// Identifiant aleatoire (splitmix64) de 2*bytes caracteres hexadecimaux.
std::string random_hex(uint64_t seed, int bytes);

// Efface le contenu d'une chaine sensible (best effort).
void wipe_string(std::string& secret);

}  // namespace apollon
