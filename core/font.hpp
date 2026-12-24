// Police vectorielle maison (trait lisse antialiase) : aucune ressource externe.
// Deux styles : Body (texte courant, minuscules et majuscules) et Display (titres geo, majuscules).
#pragma once

#include <cstdint>
#include <vector>

namespace apollon {

enum class FontFace : uint8_t { Body = 0, Display = 1 };

struct GlyphBitmap {
    int width = 0;
    int height = 0;
    int left = 0;     // decalage horizontal depuis l'origine du glyphe (pixels)
    int top = 0;      // decalage vertical depuis la ligne de base (pixels)
    int advance = 0;  // largeur du glyphe (pixels)
    std::vector<uint8_t> alpha;
};

// Largeur d'avance d'un caractere (deja replie en ASCII imprimable) pour une taille en pixels.
int glyph_advance(char ch, FontFace face, int px);

// Rasterise un glyphe en masque de couverture (0..255). Retourne false si le glyphe est vide.
bool rasterize_glyph(char ch, FontFace face, int px, GlyphBitmap* out);

}  // namespace apollon
