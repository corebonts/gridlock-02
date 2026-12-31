// The bluff's ordinary blocks and streets. Landmark lots are furnished by
// VZ_JERSEY vignettes after the common paving has been built.
inline static vec4 tBluff[6];
void paintBluff();

// Set the tar roof inside the pale cornice on the district's flat roofs.
void bluffFacade(float x0, float x1, float z0, float z1, float y0, float y1, unsigned col, Mat mat, int style, unsigned trim, int seed, bool nr,
                 float baseH = 4.2f) {
  extFacadeBox(x0, x1, z0, z1, y0, y1, col, mat, style, trim, seed, nr, baseH, true);
}

void bluffGarage(vec3 c, int floors, bool fine);

void bluffInfill(const Rect &t, CasinoCity::Lot b, int id, bool fine);

void casinoStreets(const Rect &t, bool fine, std::vector<Rect> &ground);
