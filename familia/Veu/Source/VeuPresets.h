// Veu 2.0 — presets refets per al motor nou (els noms de la 1.0 i alguns de nous)
#pragma once
#include "VeuParams.h"

namespace veu
{
struct Preset { champin::Tr name; champin::Tr group; std::function<void (Params&)> make; };

inline Params basePreset()
{
    Params p; p.clOn = true; p.hpf = 80; p.gateThr = -80; p.dsOn = true; p.dsThr = -10; p.dsRange = 9;
    p.fetOn = true; p.fetThr = -12; p.fetRatio = 4; p.optoOn = true; p.optoAmt = 0.3f; p.eqOn = true; p.outLim = true; p.outCeil = -1;
    return p;
}

inline const std::vector<Preset>& presets()
{
    using P = Params;
    static const champin::Tr gBase { "Bàsics", "Básicos", "Basics" }, gPop { "Pop", "Pop", "Pop" }, gCant { "Cantautor", "Cantautor", "Singer-songwriter" },
        gRock { "Rock i urbà", "Rock y urbano", "Rock & urban" }, gMed { "Mediterrani", "Mediterráneo", "Mediterranean" }, gSoul { "Jazz i soul", "Jazz y soul", "Jazz & soul" },
        gElec { "Electrònica i ambient", "Electrónica y ambient", "Electronic & ambient" }, gCors { "Cors", "Coros", "Backing vocals" },
        gParla { "Veu parlada", "Voz hablada", "Spoken word" }, gFx { "Efectes", "Efectos", "Effects" };
    static const std::vector<Preset> list = {
        { { "Punt de partida", "Punto de partida", "Starting point" }, gBase, [] (P&) {} },
        { { "Net i natural", "Limpio y natural", "Clean & natural" }, gBase, [] (P& p) { p.fetThr = -8; p.optoAmt = 0.2f; p.fetColor = 0; } },
        { { "Només neteja", "Solo limpieza", "Cleanup only" }, gBase, [] (P& p) { p.fetOn = p.optoOn = false; p.suOn = true; p.suDepth = 0.4f; p.gateThr = -55; p.outLim = false; } },
        { { "Doble compressió clàssica", "Doble compresión clásica", "Classic double compression" }, gBase, [] (P& p) { p.fetThr = -16; p.fetRatio = 5; p.optoAmt = 0.42f; } },
        { { "Paella de diumenge", "Paella de domingo", "Sunday paella" }, gBase, [] (P& p) { p.suOn = true; p.suDepth = 0.35f; p.fetThr = -14; p.optoAmt = 0.36f; p.eqLg = 1.5f; p.eqPg = 1.5f; p.eqAg = 2; p.satOn = true; p.satMode = 1; p.satDrive = 3; p.rvOn = true; p.rvType = 3; p.rvLevel = 0.103f; p.rvDecay = 1.2f; p.rvDuck = 0.4f; } },
        // Pop
        { { "Pop brillant", "Pop brillante", "Bright pop" }, gPop, [] (P& p) { p.fetThr = -15; p.optoAmt = 0.4f; p.eqPg = 2.5f; p.eqAg = 4; p.suOn = true; p.rvOn = true; p.rvType = 0; p.rvLevel = 0.058f; p.rvDuck = 0.4f; } },
        { { "Pop modern de ràdio", "Pop moderno de radio", "Modern radio pop" }, gPop, [] (P& p) { p.rideOn = true; p.fetThr = -18; p.fetRatio = 6; p.optoAmt = 0.45f; p.eqPg = 3; p.eqAg = 4.5f; p.satOn = true; p.satDrive = 4; p.dlyOn = true; p.dlySync = 3; p.dlyLevel = 0.088f; p.rvOn = true; p.rvLevel = 0.041f; p.rvDuck = 0.4f; } },
        { { "Pop íntim", "Pop íntimo", "Intimate pop" }, gPop, [] (P& p) { p.fetThr = -10; p.optoAmt = 0.32f; p.eqLg = 1.5f; p.eqAg = 2.5f; p.rvOn = true; p.rvType = 1; p.rvLevel = 0.052f; p.rvSize = 0.3f; p.rvDuck = 0.4f; } },
        { { "Balada amb aire", "Balada con aire", "Airy ballad" }, gPop, [] (P& p) { p.optoAmt = 0.38f; p.eqAg = 4; p.rvOn = true; p.rvType = 2; p.rvLevel = 0.138f; p.rvDecay = 2.2f; p.rvPre = 40; p.dlyOn = true; p.dlySync = 5; p.dlyLevel = 0.099f; p.rvDuck = 0.4f; } },
        { { "Veu femenina pop", "Voz femenina pop", "Female pop vocal" }, gPop, [] (P& p) { p.hpf = 110; p.dsFreq = 7000; p.fetThr = -14; p.eqPf = 4500; p.eqPg = 2; p.eqAg = 3.5f; p.rvOn = true; p.rvLevel = 0.058f; p.rvDuck = 0.4f; } },
        { { "Veu masculina pop", "Voz masculina pop", "Male pop vocal" }, gPop, [] (P& p) { p.hpf = 80; p.dsFreq = 5000; p.fetThr = -14; p.eqLg = 1; p.eqPf = 3000; p.eqPg = 2; p.eqAg = 2.5f; p.rvOn = true; p.rvLevel = 0.058f; p.rvDuck = 0.4f; } },
        // Cantautor
        { { "Cantautor càlid", "Cantautor cálido", "Warm singer-songwriter" }, gCant, [] (P& p) { p.optoAmt = 0.34f; p.eqLg = 2; p.eqBg = 1; p.eqAg = 1; p.satOn = true; p.satMode = 0; p.satDrive = 4; p.rvOn = true; p.rvType = 3; p.rvLevel = 0.078f; p.rvDuck = 0.4f; } },
        { { "Cantautor nu", "Cantautor desnudo", "Bare singer-songwriter" }, gCant, [] (P& p) { p.fetThr = -8; p.optoAmt = 0.25f; p.rvOn = true; p.rvType = 1; p.rvLevel = 0.034f; p.rvSize = 0.25f; p.rvDuck = 0.4f; } },
        { { "Veu i guitarra en directe", "Voz y guitarra en directo", "Live voice & guitar" }, gCant, [] (P& p) { p.hpf = 120; p.slope = 1; p.gateThr = -50; p.gateRange = 6; p.suOn = true; p.suDepth = 0.5f; p.fetThr = -12; } },
        { { "Xiuxiueig", "Susurro", "Whisper" }, gCant, [] (P& p) { p.inGain = 6; p.dsThr = -14; p.dsRange = 12; p.fetThr = -24; p.fetRatio = 6; p.optoAmt = 0.5f; p.eqLg = 2; p.eqAg = 3; p.gateThr = -60; } },
        { { "Nit al Maestrat", "Noche en el Maestrat", "Night in the Maestrat" }, gCant, [] (P& p) { p.optoAmt = 0.35f; p.eqLg = 1.5f; p.eqAg = 1.5f; p.rvOn = true; p.rvType = 2; p.rvDecay = 2.6f; p.rvLevel = 0.148f; p.rvDamp = 0.7f; p.dlyOn = true; p.dlySync = 6; p.dlyLevel = 0.088f; p.dlyFb = 0.25f; p.rvDuck = 0.4f; } },
        // Rock i urbà
        { { "Rock al davant", "Rock al frente", "Upfront rock" }, gRock, [] (P& p) { p.fetThr = -18; p.fetRatio = 6; p.fetColor = 0.5f; p.optoAmt = 0.4f; p.satOn = true; p.satMode = 1; p.satDrive = 7; p.eqPg = 3; p.dlyOn = true; p.dlyMode = 3; p.dlyLevel = 0.128f; } },
        { { "Rock a crits", "Rock a gritos", "Screamed rock" }, gRock, [] (P& p) { p.fetThr = -22; p.fetRatio = 10; p.fetColor = 0.7f; p.optoAmt = 0.5f; p.optoLimit = true; p.satOn = true; p.satMode = 2; p.satDrive = 10; p.suOn = true; p.suDepth = 0.6f; } },
        { { "Indie lo-fi", "Indie lo-fi", "Lo-fi indie" }, gRock, [] (P& p) { p.satOn = true; p.satMode = 0; p.satDrive = 9; p.satTone = -0.4f; p.eqLpf = 9000; p.hpf = 150; p.dlyOn = true; p.dlyMode = 3; p.dlyLevel = 0.127f; } },
        { { "Grunge doblat", "Grunge doblado", "Doubled grunge" }, gRock, [] (P& p) { p.fetThr = -18; p.fetRatio = 6; p.satOn = true; p.satMode = 2; p.satDrive = 8; p.dblOn = true; p.dblAmt = 0.45f; p.dblDet = 12; } },
        { { "Rap sec i a la cara", "Rap seco y en la cara", "Dry in-your-face rap" }, gRock, [] (P& p) { p.rideOn = true; p.fetThr = -18; p.fetRatio = 6; p.optoAmt = 0.4f; p.eqLg = 2; p.eqPg = 3; p.gateThr = -50; } },
        { { "Trap amb eco", "Trap con eco", "Trap with echo" }, gRock, [] (P& p) { p.fetThr = -18; p.fetRatio = 6; p.eqAg = 4; p.satOn = true; p.satDrive = 3; p.dlyOn = true; p.dlySync = 4; p.dlyMode = 2; p.dlyFb = 0.28f; p.dlyLevel = 0.163f; p.rvOn = true; p.rvLevel = 0.032f; p.rvDuck = 0.4f; } },
        { { "Urbà brillant", "Urbano brillante", "Shiny urban" }, gRock, [] (P& p) { p.fetThr = -16; p.optoAmt = 0.4f; p.eqPg = 3; p.eqAg = 5; p.dblOn = true; p.dblAmt = 0.2f; p.rvOn = true; p.rvType = 0; p.rvLevel = 0.047f; p.rvDuck = 0.4f; } },
        { { "Ad-libs", "Ad-libs", "Ad-libs" }, gRock, [] (P& p) { p.hpf = 200; p.eqLpf = 8000; p.dblOn = true; p.dblAmt = 0.4f; p.dblWidth = 1; p.dlyOn = true; p.dlyMode = 2; p.dlySync = 3; p.dlyLevel = 0.206f; } },
        // Mediterrani
        { { "Cante jondo", "Cante jondo", "Cante jondo" }, gMed, [] (P& p) { p.optoAmt = 0.4f; p.fetThr = -10; p.eqBg = 1.5f; p.eqPg = 1.5f; p.rvOn = true; p.rvType = 3; p.rvLevel = 0.091f; p.rvDecay = 1.5f; p.rvDuck = 0.4f; } },
        { { "Copla amb orquestra", "Copla con orquesta", "Copla with orchestra" }, gMed, [] (P& p) { p.optoAmt = 0.38f; p.eqLg = 1; p.eqAg = 2.5f; p.rvOn = true; p.rvType = 2; p.rvDecay = 2.0f; p.rvLevel = 0.129f; p.rvDuck = 0.4f; } },
        { { "Electro-copla", "Electro-copla", "Electro-copla" }, gMed, [] (P& p) { p.fetThr = -16; p.eqAg = 4; p.satOn = true; p.satMode = 1; p.satDrive = 5; p.dlyOn = true; p.dlySync = 4; p.dlyMode = 2; p.dlyLevel = 0.145f; p.rvOn = true; p.rvType = 0; p.rvLevel = 0.046f; p.rvDuck = 0.4f; } },
        { { "Bulería al tablao", "Bulería en el tablao", "Bulería at the tablao" }, gMed, [] (P& p) { p.fetThr = -14; p.fetAtt = 1.5f; p.eqPg = 2; p.rvOn = true; p.rvType = 1; p.rvSize = 0.35f; p.rvLevel = 0.062f; p.rvDuck = 0.4f; } },
        { { "Bacallà amb tomaca", "Bacalao con tomate", "Salt cod with tomato" }, gMed, [] (P& p) { p.rideOn = true; p.optoAmt = 0.36f; p.eqLg = 1; p.eqBg = 1.5f; p.eqPg = 1; p.satOn = true; p.satMode = 0; p.satDrive = 5; p.satTone = -0.2f; p.rvOn = true; p.rvType = 3; p.rvLevel = 0.079f; p.rvDuck = 0.4f; } },
        // Jazz i soul
        { { "Club de jazz", "Club de jazz", "Jazz club" }, gSoul, [] (P& p) { p.fetThr = -8; p.optoAmt = 0.3f; p.eqLg = 1.5f; p.eqAg = -1; p.rvOn = true; p.rvType = 1; p.rvLevel = 0.081f; p.rvDamp = 0.7f; p.rvDuck = 0.4f; } },
        { { "Soul vintage", "Soul vintage", "Vintage soul" }, gSoul, [] (P& p) { p.optoAmt = 0.42f; p.satOn = true; p.satMode = 1; p.satDrive = 6; p.eqLpf = 12000; p.eqBg = 1.5f; p.rvOn = true; p.rvType = 0; p.rvLevel = 0.065f; p.rvDuck = 0.4f; } },
        { { "Gospel / R&B amb força", "Gospel / R&B con fuerza", "Powerful gospel / R&B" }, gSoul, [] (P& p) { p.fetThr = -16; p.fetRatio = 5; p.optoAmt = 0.4f; p.eqPg = 2; p.eqAg = 3; p.rvOn = true; p.rvType = 2; p.rvLevel = 0.129f; p.rvDuck = 0.4f; } },
        // Electrònica i ambient
        { { "Electro-pop", "Electro-pop", "Electro-pop" }, gElec, [] (P& p) { p.fetThr = -18; p.fetRatio = 6; p.eqAg = 5; p.dblOn = true; p.dblAmt = 0.25f; p.dlyOn = true; p.dlySync = 3; p.dlyMode = 2; p.dlyLevel = 0.131f; } },
        { { "Techno-pop", "Techno-pop", "Techno-pop" }, gElec, [] (P& p) { p.fetThr = -20; p.fetRatio = 8; p.hpf = 150; p.eqLpf = 12000; p.satOn = true; p.satMode = 2; p.satDrive = 6; p.dlyOn = true; p.dlySync = 2; p.dlyLevel = 0.123f; } },
        { { "Veu etèria", "Voz etérea", "Ethereal voice" }, gElec, [] (P& p) { p.eqAg = 5; p.rvOn = true; p.rvType = 4; p.rvDecay = 3.8f; p.rvLevel = 0.187f; p.rvPre = 60; p.dlyOn = true; p.dlySync = 6; p.dlyLevel = 0.11f; p.dlyRev = 0.4f; p.rvDuck = 0.4f; } },
        { { "Ambient infinit", "Ambient infinito", "Endless ambient" }, gElec, [] (P& p) { p.rvOn = true; p.rvType = 4; p.rvDecay = 7.0f; p.rvLevel = 0.206f; p.rvMod = 0.7f; p.rvDuck = 0.25f; p.dlyOn = true; p.dlyFb = 0.45f; p.dlySync = 7; p.dlyRev = 0.6f; p.dlyLevel = 0.163f; } },
        // Cors
        { { "Cors pop", "Coros pop", "Pop backing vocals" }, gCors, [] (P& p) { p.hpf = 180; p.fetThr = -18; p.eqLg = -3; p.eqAg = 3; p.dblOn = true; p.dblAmt = 0.3f; p.rvOn = true; p.rvLevel = 0.084f; p.rvDuck = 0.4f; } },
        { { "Cors llunyans", "Coros lejanos", "Distant backing vocals" }, gCors, [] (P& p) { p.hpf = 250; p.eqLpf = 8000; p.eqPg = -3; p.rvOn = true; p.rvType = 2; p.rvLevel = 0.312f; p.rvPre = 0; } },
        { { "Paret de veus", "Pared de voces", "Wall of voices" }, gCors, [] (P& p) { p.fetThr = -20; p.fetRatio = 6; p.dblOn = true; p.dblAmt = 0.6f; p.dblWidth = 1; p.dblDet = 14; p.rvOn = true; p.rvLevel = 0.096f; p.rvDuck = 0.4f; } },
        { { "Uníson doblat", "Unísono doblado", "Doubled unison" }, gCors, [] (P& p) { p.dblOn = true; p.dblAmt = 0.5f; p.dblDet = 6; p.dblDly = 25; p.dblWidth = 0.6f; } },
        // Veu parlada
        { { "Locució de ràdio", "Locución de radio", "Radio voice-over" }, gParla, [] (P& p) { p.rideOn = true; p.fetThr = -18; p.fetRatio = 5; p.optoAmt = 0.45f; p.eqLg = 3; p.eqPg = 2; p.gateThr = -50; } },
        { { "Pòdcast", "Podcast", "Podcast" }, gParla, [] (P& p) { p.rideOn = true; p.hpf = 90; p.gateThr = -52; p.gateRange = 10; p.suOn = true; p.suDepth = 0.4f; p.fetThr = -14; p.optoAmt = 0.4f; p.eqLg = 1.5f; p.eqPg = 1.5f; } },
        { { "Teatre / veu en off", "Teatro / voz en off", "Theatre / voice-off" }, gParla, [] (P& p) { p.rideOn = true; p.optoAmt = 0.35f; p.eqLg = 2; p.rvOn = true; p.rvType = 1; p.rvLevel = 0.035f; p.rvDuck = 0.4f; } },
        { { "Audiollibre", "Audiolibro", "Audiobook" }, gParla, [] (P& p) { p.rideOn = true; p.rideRange = 4; p.gateThr = -55; p.fetThr = -10; p.optoAmt = 0.3f; p.outCeil = -3; } },
        // Efectes
        { { "Telèfon", "Teléfono", "Telephone" }, gFx, [] (P& p) { p.hpf = 400; p.slope = 1; p.eqLpf = 3200; p.eqPf = 1500; p.eqPg = 6; p.satOn = true; p.satMode = 2; p.satDrive = 8; } },
        { { "Ràdio antiga", "Radio antigua", "Old radio" }, gFx, [] (P& p) { p.hpf = 300; p.slope = 1; p.eqLpf = 4500; p.satOn = true; p.satMode = 3; p.satDrive = 10; p.satTone = -0.5f; } },
        { { "Megàfon", "Megáfono", "Megaphone" }, gFx, [] (P& p) { p.hpf = 600; p.slope = 1; p.eqLpf = 4000; p.eqPf = 2000; p.eqPg = 8; p.satOn = true; p.satMode = 2; p.satDrive = 16; } },
        { { "Distorsió total", "Distorsión total", "Total distortion" }, gFx, [] (P& p) { p.satOn = true; p.satMode = 2; p.satDrive = 24; p.satMix = 0.8f; p.fetThr = -24; p.fetRatio = 10; } },
        { { "Catedral", "Catedral", "Cathedral" }, gFx, [] (P& p) { p.rvOn = true; p.rvType = 2; p.rvSize = 1; p.rvDecay = 5.5f; p.rvLevel = 0.169f; p.rvPre = 80; p.rvDamp = 0.3f; } },
        { { "Cova", "Cueva", "Cave" }, gFx, [] (P& p) { p.rvOn = true; p.rvType = 4; p.rvSize = 0.7f; p.rvDecay = 2.8f; p.rvLevel = 0.286f; p.rvDamp = 0.8f; p.dlyOn = true; p.dlyMode = 0; p.dlyTime = 180; p.dlyFb = 0.3f; p.dlyLevel = 0.122f; } },
        // afegit: el de la làmina de la família (a la fi, perquè els projectes antics conservin els números)
        { { "Cantautor proper", "Cantautor cercano", "Close singer-songwriter" }, gCant, [] (P& p) { p.optoAmt = 0.3f; p.eqLg = 1.5f; p.eqAg = 1.5f; p.satOn = true; p.satMode = 0; p.satDrive = 3; p.rvOn = true; p.rvType = 1; p.rvLevel = 0.042f; p.rvSize = 0.3f; p.rvDuck = 0.4f; } },
    };
    return list;
}

// Guany d'entrada que demana el preset mateix
inline float presetInGain (int i) { const auto& l = presets(); if (i < 0 || i >= (int) l.size()) return 0; Params p = basePreset(); l[(size_t) i].make (p); return p.inGain; }

// Guany de sortida (dB) que deixa cada preset al volum de l'original amb una veu a kWorkLufs. Mesurat amb fitToVoice i
// dues veus reals, a -26 i -16 LUFS: comprovat amb trossos de veu que no s'havien fet servir: ±0,4 dB entre presets. Mateix ordre que presets(); si en canvies un, torna'l a mesurar.
inline float presetTrimDb (int i)
{
    static const float t[] = {
        -5.6f, -5.2f, 0.6f, -4.8f, -4.5f, -5.4f, -7.6f, -5.3f, -4.9f, -6.0f,
        -6.1f, -7.3f, -5.2f, -5.2f, -4.3f, -5.1f, -6.0f, -9.6f, -8.1f, -10.6f,
        -6.6f, -6.9f, -5.7f, -5.8f, -5.4f, -4.9f, -5.0f, -6.2f, -8.6f, -5.1f,
        -5.1f, -5.5f, -6.0f, -9.4f, -5.5f, -5.6f, -5.7f, -4.7f, -7.3f, -6.4f,
        -5.9f, -6.1f, -6.2f, -6.3f, -11.4f, -7.9f, -14.1f, -8.1f, -5.4f, -5.7f,
        -6.7f,
    };
    return i >= 0 && i < (int) (sizeof (t) / sizeof (t[0])) ? t[i] : 0.0f;
}

} // namespace veu
