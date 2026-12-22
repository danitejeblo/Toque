// ChampinAudio Fusta 2 — presets: punts de partida pensats per a situacions reals de gravació
#pragma once
#include "FustaStrings.h"

namespace fusta
{
struct Preset
{
    Tr name;
    float correccio, greus, calidesa, brillantor, control, amplada, mescla;
    int font;        // 0 micròfon, 1 mòbil, 2 piezo
    float lowcut;    // < 20 = Auto
};

//                                                                                              corr greus calid brill ctl ampl mescla font lowcut
inline const Preset kPresets[] = {
    { { "Inici",                   "Inicio",                    "Default" }, 70, 30, 0, 50, 20, 0, 100, 0, 0 },
    { { "Cantautor íntim",         "Cantautor íntimo",          "Intimate songwriter" }, 90, 55, 45, 48, 45, 15, 100, 0, 0 },
    { { "Rasgueig que brilla",     "Rasgueo que brilla",        "Shimmering strum" }, 90, 65, 15, 68, 55, 70, 100, 0, 0 },
    { { "Fingerstyle de vidre",    "Fingerstyle de cristal",    "Glass fingerstyle" }, 85, 45, 20, 60, 30, 40, 100, 0, 0 },
    { { "Niló de vellut",          "Nailon de terciopelo",      "Velvet nylon" }, 85, 45, 55, 40, 35, 30, 100, 0, 0 },
    { { "Guitarra dins d'una mescla densa", "Guitarra en una mezcla densa", "Acoustic in a dense mix" }, 100, 80, 10, 62, 65, 55, 100, 0, 120 },
    { { "Solista al davant",       "Solista delante",           "Front and centre" }, 95, 60, 30, 60, 50, 0, 100, 0, 0 },
    { { "Rumba i palmes",          "Rumba y palmas",            "Rumba groove" }, 90, 60, 30, 58, 70, 45, 100, 0, 0 },
    { { "Salvar el mòbil",         "Salvar el móvil",           "Phone rescue" }, 100, 40, 50, 66, 50, 40, 100, 1, 0 },
    { { "Piezo que sona a fusta",  "Piezo que suena a madera",  "Piezo to wood" }, 100, 55, 45, 52, 45, 35, 100, 2, 0 },
    { { "Lo-fi d'habitació",       "Lo-fi de habitación",       "Bedroom lo-fi" }, 40, 30, 80, 25, 60, 10, 100, 0, 90 },
    { { "Només un toc",            "Solo un toque",             "Just a touch" }, 50, 40, 20, 52, 25, 15, 100, 0, 0 },
    // afegits (a la fi, perquè els projectes antics conservin els números)
    { { "Taula de cuina",          "Mesa de cocina",            "Kitchen table" }, 95, 45, 35, 55, 40, 10, 100, 0, 0 },
    { { "Sala petita amb eco",     "Sala pequeña con eco",      "Small echoey room" }, 100, 40, 30, 50, 50, 5, 100, 0, 70 },
};
inline constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
}
