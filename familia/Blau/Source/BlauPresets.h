// ChampinAudio Blau — guitarristes, variants (presets) i paràmetres
#pragma once
#include <functional>
#include <vector>
#include "BlauDsp.h"
#if defined (BLAU_NO_JUCE)
namespace champin { struct Tr { const char* ca; const char* es; const char* en; }; }
#else
#include "../../ChampinShared/ChampinLook.h"
#endif

namespace blau
{
using champin::Tr;

// ------------------------------------------------------------------ guitarristes
struct Guitarist { const char* name; const char* years; Tr gear; };
inline const std::vector<Guitarist>& guitarists()
{
    static const std::vector<Guitarist> g = {
        { "Freddie Green", "1911-1987", { "Archtop acústica, sense ampli: el rellotge de Count Basie", "Archtop acústica, sin ampli: el reloj de Count Basie", "Acoustic archtop, no amp: Count Basie's clock" } },
        { "Charlie Christian", "1916-1942", { "ES-150, pastilla de barra i ampli petit dels anys 40", "ES-150, pastilla de barra y ampli pequeño de los 40", "ES-150, bar pickup, small 1940s amp" } },
        { "Wes Montgomery", "1923-1968", { "L-5, el polze i un ampli americà gran", "L-5, el pulgar y un ampli americano grande", "L-5, the thumb and a big American amp" } },
        { "Joe Pass", "1929-1994", { "Archtop, ampli de jazz d'estat sòlid, net i rodó", "Archtop, ampli de jazz de estado sólido, limpio y redondo", "Archtop, solid-state jazz amp, clean and round" } },
        { "Jim Hall", "1930-2013", { "Archtop amb el to tancat: fosc, suau i íntim", "Archtop con el tono cerrado: oscuro, suave e íntimo", "Archtop, tone rolled off: dark, soft, intimate" } },
        { "George Benson", "1943", { "Archtop, compressió i brillantor: el so de soul-jazz", "Archtop, compresión y brillo: el sonido soul-jazz", "Archtop, compression and sparkle: soul-jazz tone" } },
        { "John Scofield", "1951", { "Semi-hollow, overdrive i chorus: blues que mossega", "Semi-hollow, overdrive y chorus: blues que muerde", "Semi-hollow, overdrive and chorus: biting blues" } },
        { "Bill Frisell", "1951", { "Tele, crescendos de violí, ecos i revers", "Tele, crescendos de violín, ecos y reverso", "Tele, violin swells, echoes and reverse" } },
        { "Pat Metheny", "1954", { "ES-175, ampli d'estat sòlid, retards doblats i sala gran", "ES-175, ampli de estado sólido, retardos doblados y sala grande", "ES-175, solid-state amp, doubling delays, big hall" } },
        { "Scott Henderson", "1954", { "Strat, overdrive boutique i fusió elèctrica", "Strat, overdrive boutique y fusión eléctrica", "Strat, boutique overdrive, electric fusion" } },
        { "Kurt Rosenwinkel", "1970", { "Semi-hollow comprimida, un punt de drive i molt d'espai", "Semi-hollow comprimida, un punto de drive y mucho espacio", "Compressed semi-hollow, a touch of drive, lots of space" } },
        { "Lage Lund", "1977", { "Archtop moderna: neta, càlida i precisa", "Archtop moderna: limpia, cálida y precisa", "Modern archtop: clean, warm and precise" } },
        { "Julian Lage", "1987", { "Tele, ampli petit i molla: natural i viu", "Tele, ampli pequeño y muelle: natural y vivo", "Tele, small amp and spring: natural and alive" } },
    };
    return g;
}

// ------------------------------------------------------------------ variants
struct Preset { int who; Tr name; Tr desc; std::function<void (Settings&)> make; };

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = [] {
        std::vector<Preset> v;
        auto add = [&v] (int who, Tr n, Tr d, std::function<void (Settings&)> f) { v.push_back ({ who, n, d, std::move (f) }); };
        // peces que es repeteixen
        auto acoustic = [] (Settings& s) { s.pickup = puArchtopAcoustic; s.ampOn = false; s.cabOn = true; s.cab = cbRoomMic; s.micPos = 0.4f; s.room = 0.35f; s.compOn = true; s.comp = 0.2f; };
        auto amp = [] (Settings& s, int m, float gain, float b, float mi, float t, float pres, float master) { s.ampOn = true; s.amp = m; s.gain = gain; s.bass = b; s.mid = mi; s.treble = t; s.presence = pres; s.master = master; };
        auto cab = [] (Settings& s, int c, float mic, float room) { s.cabOn = true; s.cab = c; s.micPos = mic; s.room = room; };
        auto rev = [] (Settings& s, int t, float decay, float mix, float pre = 15, float tone = 0.5f) { s.revOn = true; s.revType = t; s.revDecay = decay; s.revMix = mix; s.revPre = pre; s.revTone = tone; };
        auto dly = [] (Settings& s, int t, float ms, float fb, float mix, float tone = 0.6f) { s.dlyOn = true; s.dlyType = t; s.dlyMs = ms; s.dlyFb = fb; s.dlyMix = mix; s.dlyTone = tone; };
        auto modu = [] (Settings& s, int t, float rate, float depth, float mix) { s.modOn = true; s.modType = t; s.modRate = rate; s.modDepth = depth; s.modMix = mix; };
        auto drv = [] (Settings& s, int t, float d, float tone, float lvl = 0) { s.driveOn = true; s.driveType = t; s.drive = d; s.driveTone = tone; s.driveLevel = lvl; };
        auto cmp = [] (Settings& s, float a) { s.compOn = true; s.comp = a; };

        // 0 · Freddie Green
        add (0, { "Quatre a la barra", "Cuatro por compás", "Four to the bar" }, { "Acústica, micro de sala, cop sec", "Acústica, micro de sala, golpe seco", "Acoustic, room mic, dry chop" },
             [=] (Settings& s) { acoustic (s); s.tone = 0.58f; s.room = 0.4f; rev (s, rvClub, 0.3f, 0.13f); s.width = 0.8f; });
        add (0, { "Sala de ball", "Sala de baile", "Ballroom" }, { "La big band sencera al voltant", "La big band entera alrededor", "The whole big band around you" },
             [=] (Settings& s) { acoustic (s); s.tone = 0.5f; s.room = 0.5f; rev (s, rvHall, 0.4f, 0.24f, 25); s.width = 0.85f; });
        add (0, { "Disc del 39", "Disco del 39", "1939 record" }, { "Com sona als discos de pedra", "Como suena en los discos de pizarra", "As heard on the shellac records" },
             [=] (Settings& s) { acoustic (s); s.tone = 0.55f; rev (s, rvRoom, 0.3f, 0.12f); s.era = 0.65f; s.width = 0.3f; });

        // 1 · Charlie Christian
        auto christian = [=] (Settings& s) { s.pickup = puCharlieBar; s.tone = 0.68f; amp (s, amAntic, 0.55f, 6.8f, 5.5f, 5.5f, 0.15f, 0.55f); cab (s, cb1x12, 0.35f, 0.3f); rev (s, rvClub, 0.35f, 0.15f); };
        add (1, { "Minton's, 1941", "Minton's, 1941", "Minton's, 1941" }, { "Jam session: just al límit de trencar", "Jam session: justo al límite de romper", "Jam session: right on the edge of breakup" }, christian);
        add (1, { "Amb la big band", "Con la big band", "With the big band" }, { "Més net, per sobre de la secció de vents", "Más limpio, por encima de la sección de vientos", "Cleaner, riding over the horn section" },
             [=] (Settings& s) { christian (s); s.gain = 0.4f; s.master = 0.45f; s.room = 0.25f; rev (s, rvHall, 0.35f, 0.18f, 20); });
        add (1, { "Solo calent", "Solo caliente", "Hot solo" }, { "L'ampli empès: so de saxo tenor", "El ampli empujado: sonido de saxo tenor", "Amp pushed: tenor-sax tone" },
             [=] (Settings& s) { christian (s); s.gain = 0.78f; s.master = 0.68f; s.treble = 6.0f; s.bass = 7.0f; });
        add (1, { "Disc antic", "Disco antiguo", "Old record" }, { "El de Minton's, tal com va quedar gravat", "El de Minton's, tal como quedó grabado", "Minton's, as it was recorded" },
             [=] (Settings& s) { christian (s); s.era = 0.6f; s.width = 0.3f; });

        // 2 · Wes Montgomery
        auto wes = [=] (Settings& s) { s.pickup = puArchtopNeck; s.tone = 0.46f; s.thumb = 0.85f; amp (s, amTwin, 0.28f, 5.2f, 5.2f, 4.5f, 0.2f, 0.38f); cab (s, cb2x12, 0.5f, 0.25f); rev (s, rvRoom, 0.35f, 0.13f); };
        add (2, { "Polze i Twin", "Pulgar y Twin", "Thumb and Twin" }, { "Sense púa: atac rodó i greu ple", "Sin púa: ataque redondo y grave lleno", "No pick: round attack, full low end" }, wes);
        add (2, { "Octaves", "Octavas", "Octaves" }, { "Afegeix l'octava de dalt a la melodia", "Añade la octava de arriba a la melodía", "Adds the upper octave to the line" },
             [=] (Settings& s) { wes (s); s.octOn = true; s.octMode = ocUp; s.octMix = 0.55f; });
        add (2, { "En directe al club", "En directo en el club", "Live at the club" }, { "Una mica més d'ampli i de sala", "Un poco más de ampli y de sala", "A bit more amp and room" },
             [=] (Settings& s) { wes (s); s.thumb = 0.8f; s.gain = 0.38f; s.room = 0.35f; rev (s, rvClub, 0.4f, 0.2f); cmp (s, 0.15f); });
        add (2, { "Amb cordes", "Con cuerdas", "With strings" }, { "Els discos tardans: suau i amb placa", "Los discos tardíos: suave y con placa", "The late records: smooth, with plate" },
             [=] (Settings& s) { wes (s); s.tone = 0.45f; cmp (s, 0.35f); rev (s, rvPlate, 0.5f, 0.22f, 30); s.warmth = 0.2f; });

        // 3 · Joe Pass
        auto pass = [=] (Settings& s) { s.pickup = puArchtopNeck; s.tone = 0.5f; cmp (s, 0.2f); amp (s, amJazzBox, 0.25f, 5.5f, 5, 5, 0.2f, 0.4f); cab (s, cb1x15, 0.4f, 0.2f); rev (s, rvRoom, 0.4f, 0.14f); };
        add (3, { "Virtuoso sol", "Virtuoso solo", "Solo virtuoso" }, { "Guitarra sola: baix, acords i melodia", "Guitarra sola: bajo, acordes y melodía", "Solo guitar: bass, chords and melody" }, pass);
        add (3, { "Duo amb veu", "Dúo con voz", "Duo with voice" }, { "Càlid i a prop, per acompanyar", "Cálido y cercano, para acompañar", "Warm and close, for accompanying" },
             [=] (Settings& s) { pass (s); s.tone = 0.45f; s.room = 0.25f; rev (s, rvClub, 0.45f, 0.18f); s.warmth = 0.15f; });
        add (3, { "Trio en directe", "Trío en directo", "Live trio" }, { "Més definició per sortir del trio", "Más definición para salir del trío", "More definition to cut through the trio" },
             [=] (Settings& s) { pass (s); s.tone = 0.6f; s.gain = 0.3f; s.treble = 5.5f; s.room = 0.35f; rev (s, rvClub, 0.4f, 0.2f); });

        // 4 · Jim Hall
        auto hall = [=] (Settings& s) { s.pickup = puArchtopNeck; s.tone = 0.37f; s.thumb = 0.2f; amp (s, amJazzBox, 0.2f, 4.3f, 5.0f, 4.2f, 0.1f, 0.35f); cab (s, cb1x15, 0.55f, 0.2f); rev (s, rvRoom, 0.3f, 0.11f); };
        add (4, { "Fosc i íntim", "Oscuro e íntimo", "Dark and intimate" }, { "El to gairebé tancat: tot calidesa", "El tono casi cerrado: todo calidez", "Tone almost off: all warmth" }, hall);
        add (4, { "Trio de cambra", "Trío de cámara", "Chamber trio" }, { "Una mica més d'aire al voltant", "Un poco más de aire alrededor", "A little more air around it" },
             [=] (Settings& s) { hall (s); s.tone = 0.4f; s.room = 0.3f; rev (s, rvClub, 0.3f, 0.14f); });
        add (4, { "Concierto", "Concierto", "Concierto" }, { "Anys 70: un chorus discret i placa", "Años 70: un chorus discreto y placa", "The 70s: subtle chorus and plate" },
             [=] (Settings& s) { hall (s); s.tone = 0.43f; modu (s, mdChorus, 0.55f, 0.25f, 0.3f); rev (s, rvPlate, 0.45f, 0.18f, 25); });
        add (4, { "Els darrers anys", "Los últimos años", "The later years" }, { "Chorus, eco curt i sala gran", "Chorus, eco corto y sala grande", "Chorus, short echo, big hall" },
             [=] (Settings& s) { hall (s); s.tone = 0.43f; modu (s, mdChorus, 0.5f, 0.3f, 0.35f); dly (s, dlDigital, 380, 0.25f, 0.14f, 0.4f); rev (s, rvHall, 0.45f, 0.17f, 25); });

        // 5 · George Benson
        auto benson = [=] (Settings& s) { s.pickup = puArchtopNeck; s.tone = 0.5f; cmp (s, 0.5f); amp (s, amTwin, 0.22f, 5.5f, 5.6f, 4.4f, 0.05f, 0.38f); cab (s, cb2x12, 0.5f, 0.18f); rev (s, rvPlate, 0.45f, 0.2f, 25); };
        add (5, { "Suau dels 70", "Suave de los 70", "Smooth 70s" }, { "Comprimit, brillant i amb un chorus lleu", "Comprimido, brillante y con un chorus leve", "Compressed, bright, with light chorus" },
             [=] (Settings& s) { benson (s); modu (s, mdChorus, 0.5f, 0.2f, 0.25f); });
        add (5, { "Trio d'orgue", "Trío de órgano", "Organ trio" }, { "Els 60: més ampli i menys poliment", "Los 60: más ampli y menos pulido", "The 60s: more amp, less polish" },
             [=] (Settings& s) { benson (s); s.tone = 0.58f; s.treble = 5.0f; s.comp = 0.2f; s.gain = 0.4f; s.master = 0.45f; s.room = 0.3f; rev (s, rvClub, 0.3f, 0.14f); });
        add (5, { "Octaves", "Octavas", "Octaves" }, { "Melodia doblada a l'octava, ben neta", "Melodía doblada a la octava, bien limpia", "Line doubled at the octave, very clean" },
             [=] (Settings& s) { benson (s); s.octOn = true; s.octMode = ocUp; s.octMix = 0.5f; rev (s, rvRoom, 0.4f, 0.14f); });
        add (5, { "Cant i guitarra", "Canto y guitarra", "Scat and guitar" }, { "Mitjos al davant per cantar a l'uníson", "Medios delante para cantar al unísono", "Mids forward for unison scat" },
             [=] (Settings& s) { benson (s); s.tone = 0.6f; s.comp = 0.45f; amp (s, amSolid, 0.25f, 5.5f, 6.3f, 5, 0.2f, 0.4f); rev (s, rvPlate, 0.4f, 0.16f); });

        // 6 · John Scofield
        auto sco = [=] (Settings& s) { s.pickup = puSemiHollow; s.tone = 0.66f; cmp (s, 0.3f); drv (s, drScreamer, 0.45f, 0.5f); amp (s, amCali, 0.15f, 7.2f, 5.2f, 5.2f, 0.2f, 0.45f); cab (s, cb2x12, 0.4f, 0.22f); rev (s, rvRoom, 0.4f, 0.12f); };
        add (6, { "Anys 80 amb chorus", "Años 80 con chorus", "80s with chorus" }, { "Overdrive suau, chorus ample i eco", "Overdrive suave, chorus ancho y eco", "Soft overdrive, wide chorus and echo" },
             [=] (Settings& s) { sco (s); modu (s, mdChorus, 0.8f, 0.45f, 0.5f); dly (s, dlDigital, 300, 0.25f, 0.15f); });
        add (6, { "Groove cruixent", "Groove crujiente", "Crunchy groove" }, { "Ampli britànic empès i molla", "Ampli británico empujado y muelle", "Pushed British amp and spring" },
             [=] (Settings& s) { sco (s); s.tone = 0.6f; s.drive = 0.35f; amp (s, amBrit, 0.45f, 7.5f, 5.2f, 4.8f, 0.15f, 0.55f); cab (s, cb2x12, 0.45f, 0.22f); rev (s, rvSpring, 0.4f, 0.15f); });
        add (6, { "Distorsió de blues", "Distorsión de blues", "Blues distortion" }, { "Distorsió amb mossegada i eco de cinta", "Distorsión con mordida y eco de cinta", "Biting distortion and tape echo" },
             [=] (Settings& s) { sco (s); drv (s, drRata, 0.4f, 0.45f, -2); amp (s, amBrit, 0.35f, 7.2f, 5.6f, 4.8f, 0.2f, 0.5f); dly (s, dlTape, 280, 0.2f, 0.12f); rev (s, rvRoom, 0.4f, 0.14f); });
        add (6, { "Net amb mossegada", "Limpio con mordida", "Clean with bite" }, { "Sense pedals: l'ampli i prou", "Sin pedales: el ampli y basta", "No pedals: just the amp" },
             [=] (Settings& s) { sco (s); s.driveOn = false; amp (s, amDeluxe, 0.5f, 6.2f, 5.5f, 5.0f, 0.2f, 0.5f); cab (s, cb1x12, 0.4f, 0.22f); rev (s, rvRoom, 0.35f, 0.12f); });

        // 7 · Bill Frisell
        auto fri = [=] (Settings& s) { s.pickup = puTele; s.tone = 0.5f; cmp (s, 0.3f); amp (s, amDeluxe, 0.35f, 5.6f, 5, 5.0f, 0.15f, 0.4f); cab (s, cb1x12, 0.45f, 0.28f); };
        add (7, { "Crescendos", "Crescendos", "Swells" }, { "Cada nota neix com un arc de violí", "Cada nota nace como un arco de violín", "Every note blooms like a violin bow" },
             [=] (Settings& s) { fri (s); s.swellOn = true; s.swellMs = 600; dly (s, dlTape, 520, 0.5f, 0.35f, 0.5f); rev (s, rvHall, 0.7f, 0.35f, 30); });
        add (7, { "Americana", "Americana", "Americana" }, { "Tele, trèmolo d'ampli i molla", "Tele, trémolo de ampli y muelle", "Tele, amp tremolo and spring" },
             [=] (Settings& s) { fri (s); s.tone = 0.65f; s.gain = 0.45f; modu (s, mdTremolo, 4.5f, 0.45f, 1.0f); rev (s, rvSpring, 0.55f, 0.25f); });
        add (7, { "Revers", "Reverso", "Reverse" }, { "Ecos al revés i crescendos", "Ecos al revés y crescendos", "Backwards echoes and swells" },
             [=] (Settings& s) { fri (s); s.gain = 0.3f; s.swellOn = true; s.swellMs = 300; dly (s, dlReverse, 650, 0.35f, 0.5f, 0.6f); rev (s, rvHall, 0.6f, 0.3f, 20); });
        add (7, { "Fum i distorsió", "Humo y distorsión", "Smoke and fuzz" }, { "Fuzz, cinta i boira", "Fuzz, cinta y niebla", "Fuzz, tape and fog" },
             [=] (Settings& s) { fri (s); drv (s, drFuzz, 0.35f, 0.4f, -2); dly (s, dlTape, 420, 0.45f, 0.3f, 0.45f); rev (s, rvClub, 0.5f, 0.2f); });
        add (7, { "Ombra", "Sombra", "Shadow" }, { "Octava avall, crescendos i eco llarg", "Octava abajo, crescendos y eco largo", "Octave down, swells and long echo" },
             [=] (Settings& s) { fri (s); s.swellOn = true; s.swellMs = 450; s.octOn = true; s.octMode = ocDown; s.octMix = 0.5f; dly (s, dlAnalog, 700, 0.45f, 0.3f, 0.5f); rev (s, rvHall, 0.65f, 0.3f, 25); });

        // 8 · Pat Metheny
        auto pat = [=] (Settings& s) { s.pickup = puArchtopNeck; s.tone = 0.55f; cmp (s, 0.2f); amp (s, amSolid, 0.2f, 5.5f, 5, 5, 0.2f, 0.4f); cab (s, cb2x12, 0.5f, 0.2f); };
        add (8, { "Bright Size Life", "Bright Size Life", "Bright Size Life" }, { "1976: doblat discret, eco i sala", "1976: doblado discreto, eco y sala", "1976: subtle doubling, echo and hall" },
             [=] (Settings& s) { pat (s); modu (s, mdDouble, 0.3f, 0.3f, 0.35f); dly (s, dlDigital, 330, 0.2f, 0.12f, 0.5f); rev (s, rvHall, 0.45f, 0.18f, 20); });
        add (8, { "El Group, anys 80", "El Group, años 80", "The Group, 80s" }, { "Els dos retards desafinats: el so de sempre", "Los dos retardos desafinados: el sonido de siempre", "The two detuned delays: the classic sound" },
             [=] (Settings& s) { pat (s); s.gain = 0.25f; s.warmth = 0.15f; modu (s, mdDouble, 0.3f, 0.5f, 0.6f); dly (s, dlDigital, 380, 0.3f, 0.22f, 0.5f); rev (s, rvHall, 0.6f, 0.28f, 25); s.width = 1.2f; });
        add (8, { "Trio sec", "Trío seco", "Dry trio" }, { "Menys efectes, el doblat i poc més", "Menos efectos, el doblado y poco más", "Fewer effects: the doubling and little else" },
             [=] (Settings& s) { pat (s); s.tone = 0.5f; modu (s, mdDouble, 0.3f, 0.35f, 0.3f); rev (s, rvRoom, 0.3f, 0.12f); });
        add (8, { "Modern, amb placa", "Moderno, con placa", "Modern, with plate" }, { "Chorus, eco llarg i placa", "Chorus, eco largo y placa", "Chorus, long echo and plate" },
             [=] (Settings& s) { pat (s); s.gain = 0.3f; modu (s, mdChorus, 0.4f, 0.3f, 0.35f); dly (s, dlDigital, 450, 0.35f, 0.18f, 0.5f); rev (s, rvPlate, 0.55f, 0.22f, 25); });

        // 9 · Scott Henderson
        auto sh = [=] (Settings& s) { s.pickup = puSingleCoil; s.tone = 0.64f; cmp (s, 0.2f); amp (s, amBoutique, 0.7f, 7.5f, 6.2f, 5.0f, 0.2f, 0.55f); cab (s, cb4x12, 0.45f, 0.22f); };
        add (9, { "Fusió solista", "Fusión solista", "Fusion lead" }, { "Boutique empès, chorus i eco", "Boutique empujado, chorus y eco", "Pushed boutique amp, chorus and echo" },
             [=] (Settings& s) { sh (s); drv (s, drScreamer, 0.3f, 0.55f); modu (s, mdChorus, 0.5f, 0.3f, 0.3f); dly (s, dlDigital, 420, 0.3f, 0.18f); rev (s, rvPlate, 0.45f, 0.15f); });
        add (9, { "Blues elèctric", "Blues eléctrico", "Electric blues" }, { "Només l'ampli cridant, i un eco analògic", "Solo el ampli gritando, y un eco analógico", "Just the amp singing, plus analog echo" },
             [=] (Settings& s) { sh (s); s.gain = 0.55f; cab (s, cb2x12, 0.4f, 0.2f); dly (s, dlAnalog, 320, 0.25f, 0.12f); rev (s, rvPlate, 0.4f, 0.14f); });
        add (9, { "Net amb chorus", "Limpio con chorus", "Clean with chorus" }, { "Single coil net, chorus ample i sala", "Single coil limpio, chorus ancho y sala", "Clean single coil, wide chorus, hall" },
             [=] (Settings& s) { sh (s); s.tone = 0.58f; cmp (s, 0.4f); amp (s, amTwin, 0.25f, 6, 5.2f, 4.5f, 0.1f, 0.4f); cab (s, cb2x12, 0.5f, 0.2f); modu (s, mdChorus, 0.6f, 0.45f, 0.5f); dly (s, dlDigital, 380, 0.3f, 0.2f); rev (s, rvHall, 0.5f, 0.2f); });
        add (9, { "Alt guany", "Alta ganancia", "High gain" }, { "Ampli californià al màxim de sosteniment", "Ampli californiano al máximo de sustain", "Californian amp, maximum sustain" },
             [=] (Settings& s) { sh (s); amp (s, amCali, 0.65f, 7.5f, 6, 5.0f, 0.2f, 0.5f); drv (s, drScreamer, 0.2f, 0.5f); dly (s, dlDigital, 450, 0.35f, 0.2f); rev (s, rvHall, 0.5f, 0.16f); });

        // 10 · Kurt Rosenwinkel
        auto kurt = [=] (Settings& s) { s.pickup = puSemiHollow; s.tone = 0.5f; cmp (s, 0.45f); drv (s, drBoost, 0.35f, 0.4f); amp (s, amDeluxe, 0.35f, 6, 5.3f, 4.6f, 0.1f, 0.4f); cab (s, cb1x12, 0.55f, 0.22f);
                                       dly (s, dlDigital, 380, 0.28f, 0.15f, 0.42f); rev (s, rvHall, 0.66f, 0.33f, 30, 0.42f); s.warmth = 0.2f; };
        add (10, { "Boirós", "Brumoso", "Hazy" }, { "Comprimit, un punt de drive i molta sala", "Comprimido, un punto de drive y mucha sala", "Compressed, touch of drive, lots of hall" }, kurt);
        add (10, { "Net i càlid", "Limpio y cálido", "Clean and warm" }, { "Sense drive, la mateixa boira", "Sin drive, la misma niebla", "No drive, the same haze" },
             [=] (Settings& s) { kurt (s); s.driveOn = false; s.comp = 0.35f; amp (s, amTwin, 0.25f, 5, 5.5f, 5, 0.2f, 0.4f); dly (s, dlAnalog, 300, 0.2f, 0.1f); rev (s, rvHall, 0.45f, 0.22f, 25); });
        add (10, { "Doblat", "Doblado", "Doubled" }, { "L'octava de dalt per sota, com si cantés", "La octava de arriba por debajo, como si cantara", "Upper octave underneath, as if singing along" },
             [=] (Settings& s) { kurt (s); s.octOn = true; s.octMode = ocUp; s.octMix = 0.3f; });
        add (10, { "Brasil", "Brasil", "Brazil" }, { "Més brillant, amb chorus i placa", "Más brillante, con chorus y placa", "Brighter, with chorus and plate" },
             [=] (Settings& s) { kurt (s); s.driveOn = false; s.pickup = puArchtopModern; s.tone = 0.65f; modu (s, mdChorus, 0.6f, 0.35f, 0.35f); dly (s, dlDigital, 330, 0.2f, 0.12f); rev (s, rvPlate, 0.4f, 0.18f); s.warmth = 0; });

        // 11 · Lage Lund
        auto lund = [=] (Settings& s) { s.pickup = puArchtopModern; s.tone = 0.55f; cmp (s, 0.25f); amp (s, amSolid, 0.2f, 5, 5, 5, 0.2f, 0.4f); cab (s, cb1x12, 0.45f, 0.2f); rev (s, rvPlate, 0.35f, 0.14f); };
        add (11, { "Modern i net", "Moderno y limpio", "Modern and clean" }, { "Definició, calidesa i res que sobri", "Definición, calidez y nada que sobre", "Definition, warmth, nothing extra" }, lund);
        add (11, { "Ambient", "Ambiente", "Ambient" }, { "Eco, doblat lleu i sala gran", "Eco, doblado leve y sala grande", "Echo, light doubling, big hall" },
             [=] (Settings& s) { lund (s); modu (s, mdDouble, 0.3f, 0.2f, 0.2f); dly (s, dlDigital, 420, 0.3f, 0.15f, 0.45f); rev (s, rvHall, 0.55f, 0.25f, 25); });
        add (11, { "Un punt de drive", "Un punto de drive", "A touch of drive" }, { "L'ampli comença a cantar", "El ampli empieza a cantar", "The amp starts to sing" },
             [=] (Settings& s) { lund (s); drv (s, drBoost, 0.4f, 0.5f); amp (s, amDeluxe, 0.35f, 5, 5.5f, 5, 0.2f, 0.45f); rev (s, rvRoom, 0.4f, 0.14f); });

        // 12 · Julian Lage
        auto lage = [=] (Settings& s) { s.pickup = puTele; s.tone = 0.58f; amp (s, amDeluxe, 0.4f, 5.8f, 5.2f, 5.0f, 0.12f, 0.45f); cab (s, cb1x12, 0.4f, 0.3f); rev (s, rvSpring, 0.5f, 0.24f, 5); };
        add (12, { "Tele i molla", "Tele y muelle", "Tele and spring" }, { "Ampli petit, molla i dits", "Ampli pequeño, muelle y dedos", "Small amp, spring and fingers" }, lage);
        add (12, { "Archtop de cambra", "Archtop de cámara", "Chamber archtop" }, { "Archtop amb ampli suau i sala", "Archtop con ampli suave y sala", "Archtop, soft amp and room" },
             [=] (Settings& s) { lage (s); s.pickup = puArchtopNeck; s.tone = 0.55f; s.gain = 0.25f; s.room = 0.35f; rev (s, rvRoom, 0.45f, 0.15f); });
        add (12, { "Cruixent", "Crujiente", "Crunchy" }, { "L'ampli empès: rock'n'roll d'arrel", "El ampli empujado: rock'n'roll de raíz", "Pushed amp: roots rock'n'roll" },
             [=] (Settings& s) { lage (s); drv (s, drBoost, 0.5f, 0.55f); s.gain = 0.6f; s.master = 0.55f; rev (s, rvSpring, 0.4f, 0.18f, 5); });
        add (12, { "Acústic", "Acústico", "Acoustic" }, { "Sense ampli: la fusta i la sala", "Sin ampli: la madera y la sala", "No amp: the wood and the room" },
             [=] (Settings& s) { acoustic (s); s.tone = 0.6f; rev (s, rvRoom, 0.4f, 0.15f); });
        // volum igualat entre presets (sonoritat ponderada K, mesurada amb Test/Render trims sobre la guitarra de Test/FakeGuitar.h)
        static const float kTrim[] = { 1.7f, 2.2f, 1.8f, -9.1f, -6.3f, -13.1f, -9.1f, 4.1f, 3.5f, 1.0f, 1.2f, -0.4f, -0.1f, -1.1f, 4.1f, 3.9f, 4.4f, 4.4f, 0.6f, -2.4f, -0.4f, -3.0f, -12.7f, -14.9f, -15.4f, -8.3f, 6.3f, -3.9f, 2.6f, -8.3f, 4.2f, -2.0f, -2.6f, -1.6f, -1.4f, -14.7f, -12.6f, 0.2f, -14.0f, -9.1f, -1.3f, -9.2f, -3.4f, -2.3f, -2.4f, -10.4f, -2.8f, -1.2f, -12.1f, 1.6f };
        for (size_t i = 0; i < v.size() && i < sizeof (kTrim) / sizeof (float); ++i)
        { auto f = v[i].make; const float t = kTrim[i]; v[i].make = [f, t] (Settings& s) { f (s); s.outGain += t; }; }
        return v;
    }();
    return p;
}

// llista de variants d'un guitarrista
inline std::vector<int> presetsOf (int who)
{
    std::vector<int> r; const auto& p = presets();
    for (int i = 0; i < (int) p.size(); ++i) if (p[(size_t) i].who == who) r.push_back (i);
    return r;
}

// ------------------------------------------------------------------ mòduls i paràmetres
enum Module { mGuitar, mComp, mSwell, mDrive, mOct, mAmp, mCab, mMod, mDly, mRev, mOut, kNumModules };
inline const Tr moduleNames[kNumModules] = {
    { "Guitarra", "Guitarra", "Guitar" }, { "Compressor", "Compresor", "Compressor" }, { "Violí", "Violín", "Swell" }, { "Drive", "Drive", "Drive" },
    { "Octava", "Octava", "Octave" }, { "Ampli", "Ampli", "Amp" }, { "Altaveu", "Altavoz", "Cabinet" }, { "Modulació", "Modulación", "Modulation" },
    { "Eco", "Eco", "Echo" }, { "Espai", "Espacio", "Space" }, { "Sortida", "Salida", "Output" } };
// identificador de l'interruptor de cada mòdul ("" = sempre encès)
inline const char* moduleSwitch (int m)
{
    static const char* s[kNumModules] = { "", "compOn", "swellOn", "driveOn", "octOn", "ampOn", "cabOn", "modOn", "dlyOn", "revOn", "" };
    return s[m];
}

enum class Kind { real, toggle, choice };
struct ParamDef { const char* id; Module mod; Tr name; Kind kind; float lo, hi, def, skew; const char* unit; std::vector<Tr> choices;
                  std::function<void (Settings&, float)> apply; std::function<float (const Settings&)> get; };
#define BF(m) [] (Settings& s, float v) { s.m = v; }, [] (const Settings& s) { return (float) s.m; }
#define BI(m) [] (Settings& s, float v) { s.m = (int) std::lround (v); }, [] (const Settings& s) { return (float) s.m; }
#define BB(m) [] (Settings& s, float v) { s.m = v > 0.5f; }, [] (const Settings& s) { return s.m ? 1.0f : 0.0f; }

inline const std::vector<ParamDef>& paramDefs()
{
    static const Settings d0;
    static const std::vector<ParamDef> d = {
        // Guitarra
        { "pickup", mGuitar, { "Guitarra", "Guitarra", "Guitar" }, Kind::choice, 0, kNumPickups - 1, (float) d0.pickup, 0, "",
          { { "Archtop acústica", "Archtop acústica", "Acoustic archtop" }, { "Archtop, mànec", "Archtop, mástil", "Archtop, neck" }, { "Pastilla de barra", "Pastilla de barra", "Bar pickup" },
            { "Semi-hollow", "Semi-hollow", "Semi-hollow" }, { "Tele", "Tele", "Tele" }, { "Single coil", "Single coil", "Single coil" }, { "Archtop moderna", "Archtop moderna", "Modern archtop" } }, BI (pickup) },
        { "tone", mGuitar, { "To", "Tono", "Tone" }, Kind::real, 0, 1, d0.tone, 0, "", {}, BF (tone) },
        { "thumb", mGuitar, { "Polze", "Pulgar", "Thumb" }, Kind::real, 0, 1, d0.thumb, 0, "", {}, BF (thumb) },
        { "inGain", mGuitar, { "Entrada", "Entrada", "Input" }, Kind::real, -18, 18, 0, 0, "dB", {}, BF (inGain) },
        // Compressor
        { "compOn", mComp, { "Compressor", "Compresor", "Compressor" }, Kind::toggle, 0, 1, 0, 0, "", {}, BB (compOn) },
        { "comp", mComp, { "Quantitat", "Cantidad", "Amount" }, Kind::real, 0, 1, d0.comp, 0, "", {}, BF (comp) },
        { "compLevel", mComp, { "Nivell", "Nivel", "Level" }, Kind::real, -12, 12, 0, 0, "dB", {}, BF (compLevel) },
        // Violí
        { "swellOn", mSwell, { "Violí", "Violín", "Swell" }, Kind::toggle, 0, 1, 0, 0, "", {}, BB (swellOn) },
        { "swellMs", mSwell, { "Temps", "Tiempo", "Time" }, Kind::real, 30, 2000, d0.swellMs, 400, "ms", {}, BF (swellMs) },
        // Drive
        { "driveOn", mDrive, { "Drive", "Drive", "Drive" }, Kind::toggle, 0, 1, 0, 0, "", {}, BB (driveOn) },
        { "driveType", mDrive, { "Tipus", "Tipo", "Type" }, Kind::choice, 0, kNumDrives - 1, 0, 0, "",
          { { "Verd (mitjos)", "Verde (medios)", "Green (mids)" }, { "Rata (distorsió)", "Rata (distorsión)", "Rat (distortion)" }, { "Fuzz", "Fuzz", "Fuzz" }, { "Boost", "Boost", "Boost" } }, BI (driveType) },
        { "drive", mDrive, { "Guany", "Ganancia", "Gain" }, Kind::real, 0, 1, d0.drive, 0, "", {}, BF (drive) },
        { "driveTone", mDrive, { "To", "Tono", "Tone" }, Kind::real, 0, 1, d0.driveTone, 0, "", {}, BF (driveTone) },
        { "driveLevel", mDrive, { "Nivell", "Nivel", "Level" }, Kind::real, -12, 12, 0, 0, "dB", {}, BF (driveLevel) },
        // Octava
        { "octOn", mOct, { "Octava", "Octava", "Octave" }, Kind::toggle, 0, 1, 0, 0, "", {}, BB (octOn) },
        { "octMode", mOct, { "Quina", "Cuál", "Which" }, Kind::choice, 0, 2, 0, 0, "",
          { { "Avall", "Abajo", "Down" }, { "Amunt", "Arriba", "Up" }, { "Totes dues", "Ambas", "Both" } }, BI (octMode) },
        { "octMix", mOct, { "Mescla", "Mezcla", "Mix" }, Kind::real, 0, 1, d0.octMix, 0, "", {}, BF (octMix) },
        // Ampli
        { "ampOn", mAmp, { "Ampli", "Ampli", "Amp" }, Kind::toggle, 0, 1, 1, 0, "", {}, BB (ampOn) },
        { "amp", mAmp, { "Model", "Modelo", "Model" }, Kind::choice, 0, kNumAmps - 1, (float) d0.amp, 0, "",
          { { "Directe", "Directo", "Direct" }, { "Antic 40", "Antiguo 40", "Vintage 40" }, { "Jazz box", "Jazz box", "Jazz box" }, { "Americà gran", "Americano grande", "Big American" },
            { "Americà petit", "Americano pequeño", "Small American" }, { "Estat sòlid", "Estado sólido", "Solid state" }, { "Californià", "Californiano", "Californian" },
            { "Boutique", "Boutique", "Boutique" }, { "Britànic", "Británico", "British" } }, BI (amp) },
        { "gain", mAmp, { "Guany", "Ganancia", "Gain" }, Kind::real, 0, 1, d0.gain, 0, "", {}, BF (gain) },
        { "bass", mAmp, { "Greus", "Graves", "Bass" }, Kind::real, 0, 10, 5, 0, "", {}, BF (bass) },
        { "mid", mAmp, { "Mitjos", "Medios", "Middle" }, Kind::real, 0, 10, 5, 0, "", {}, BF (mid) },
        { "treble", mAmp, { "Aguts", "Agudos", "Treble" }, Kind::real, 0, 10, 5, 0, "", {}, BF (treble) },
        { "presence", mAmp, { "Presència", "Presencia", "Presence" }, Kind::real, 0, 1, d0.presence, 0, "", {}, BF (presence) },
        { "master", mAmp, { "Màster", "Máster", "Master" }, Kind::real, 0, 1, d0.master, 0, "", {}, BF (master) },
        // Altaveu
        { "cabOn", mCab, { "Altaveu", "Altavoz", "Cabinet" }, Kind::toggle, 0, 1, 1, 0, "", {}, BB (cabOn) },
        { "cab", mCab, { "Caixa", "Caja", "Cabinet" }, Kind::choice, 0, kNumCabs - 1, (float) d0.cab, 0, "",
          { { "Cap", "Ninguna", "None" }, { "1x12 oberta", "1x12 abierta", "1x12 open" }, { "1x15 jazz", "1x15 jazz", "1x15 jazz" }, { "2x12 oberta", "2x12 abierta", "2x12 open" },
            { "4x12 tancada", "4x12 cerrada", "4x12 closed" }, { "Micro de sala", "Micro de sala", "Room mic" } }, BI (cab) },
        { "micPos", mCab, { "Micro", "Micro", "Mic" }, Kind::real, 0, 1, d0.micPos, 0, "", {}, BF (micPos) },
        { "room", mCab, { "Sala", "Sala", "Room" }, Kind::real, 0, 1, d0.room, 0, "", {}, BF (room) },
        // Modulació
        { "modOn", mMod, { "Modulació", "Modulación", "Modulation" }, Kind::toggle, 0, 1, 0, 0, "", {}, BB (modOn) },
        { "modType", mMod, { "Tipus", "Tipo", "Type" }, Kind::choice, 0, kNumMods - 1, 0, 0, "",
          { { "Chorus", "Chorus", "Chorus" }, { "Doblat", "Doblado", "Doubler" }, { "Vibrato", "Vibrato", "Vibrato" }, { "Trèmolo", "Trémolo", "Tremolo" } }, BI (modType) },
        { "modRate", mMod, { "Velocitat", "Velocidad", "Rate" }, Kind::real, 0.05f, 10, d0.modRate, 1.0f, "Hz", {}, BF (modRate) },
        { "modDepth", mMod, { "Profunditat", "Profundidad", "Depth" }, Kind::real, 0, 1, d0.modDepth, 0, "", {}, BF (modDepth) },
        { "modMix", mMod, { "Mescla", "Mezcla", "Mix" }, Kind::real, 0, 1, d0.modMix, 0, "", {}, BF (modMix) },
        // Eco
        { "dlyOn", mDly, { "Eco", "Eco", "Echo" }, Kind::toggle, 0, 1, 0, 0, "", {}, BB (dlyOn) },
        { "dlyType", mDly, { "Tipus", "Tipo", "Type" }, Kind::choice, 0, kNumDlys - 1, 0, 0, "",
          { { "Digital", "Digital", "Digital" }, { "Cinta", "Cinta", "Tape" }, { "Analògic", "Analógico", "Analog" }, { "Revers", "Reverso", "Reverse" }, { "Ping-pong", "Ping-pong", "Ping-pong" } }, BI (dlyType) },
        { "dlySync", mDly, { "Sincronia", "Sincronía", "Sync" }, Kind::choice, 0, 6, 0, 0, "",
          { { "Lliure (ms)", "Libre (ms)", "Free (ms)" }, { "1/4", "1/4", "1/4" }, { "1/8 amb punt", "1/8 con puntillo", "Dotted 1/8" }, { "1/8", "1/8", "1/8" },
            { "1/4 tresillo", "1/4 tresillo", "1/4 triplet" }, { "1/4 amb punt", "1/4 con puntillo", "Dotted 1/4" }, { "1/2", "1/2", "1/2" } }, BI (dlySync) },
        { "dlyMs", mDly, { "Temps", "Tiempo", "Time" }, Kind::real, 20, 2000, d0.dlyMs, 400, "ms", {}, BF (dlyMs) },
        { "dlyFb", mDly, { "Repeticions", "Repeticiones", "Feedback" }, Kind::real, 0, 0.95f, d0.dlyFb, 0, "", {}, BF (dlyFb) },
        { "dlyMix", mDly, { "Mescla", "Mezcla", "Mix" }, Kind::real, 0, 1, d0.dlyMix, 0, "", {}, BF (dlyMix) },
        { "dlyTone", mDly, { "To", "Tono", "Tone" }, Kind::real, 0, 1, d0.dlyTone, 0, "", {}, BF (dlyTone) },
        // Espai
        { "revOn", mRev, { "Espai", "Espacio", "Space" }, Kind::toggle, 0, 1, 1, 0, "", {}, BB (revOn) },
        { "revType", mRev, { "Lloc", "Lugar", "Place" }, Kind::choice, 0, kNumRevs - 1, 0, 0, "",
          { { "Sala petita", "Sala pequeña", "Small room" }, { "Club", "Club", "Club" }, { "Sala de concerts", "Sala de conciertos", "Concert hall" }, { "Placa", "Placa", "Plate" }, { "Molla", "Muelle", "Spring" } }, BI (revType) },
        { "revDecay", mRev, { "Durada", "Duración", "Decay" }, Kind::real, 0, 1, d0.revDecay, 0, "", {}, BF (revDecay) },
        { "revMix", mRev, { "Mescla", "Mezcla", "Mix" }, Kind::real, 0, 1, d0.revMix, 0, "", {}, BF (revMix) },
        { "revPre", mRev, { "Predelay", "Predelay", "Predelay" }, Kind::real, 0, 150, d0.revPre, 0, "ms", {}, BF (revPre) },
        { "revTone", mRev, { "To", "Tono", "Tone" }, Kind::real, 0, 1, d0.revTone, 0, "", {}, BF (revTone) },
        // Sortida
        { "era", mOut, { "Època", "Época", "Era" }, Kind::real, 0, 1, 0, 0, "", {}, BF (era) },
        { "width", mOut, { "Amplada", "Anchura", "Width" }, Kind::real, 0, 1.5f, 1, 0, "", {}, BF (width) },
        { "outGain", mOut, { "Volum", "Volumen", "Volume" }, Kind::real, -24, 12, 0, 0, "dB", {}, BF (outGain) },
    };
    return d;
}
#undef BF
#undef BI
#undef BB

// macros: per sobre del preset (no es desen als presets)
struct Macro { const char* id; Tr name; Tr tip; float lo, hi, def; };
inline const std::array<Macro, 3>& macros()
{
    static const std::array<Macro, 3> m = { {
        { "warmth", { "Calidesa", "Calidez", "Warmth" }, { "Més greu i menys agut (o al revés)", "Más grave y menos agudo (o al revés)", "More low end, less top (or the opposite)" }, -1, 1, 0 },
        { "grit", { "Greix", "Grasa", "Grit" }, { "Més o menys guany a l'ampli i al drive. Al mig, el preset tal qual", "Más o menos ganancia en el ampli y el drive. En el centro, el preset tal cual", "More or less gain in amp and drive. Centre = the preset as is" }, 0, 1, 0.5f },
        { "ambience", { "Ambient", "Ambiente", "Ambience" }, { "Més o menys eco, espai i modulació. Al mig, el preset tal qual", "Más o menos eco, espacio y modulación. En el centro, el preset tal cual", "More or less echo, space and modulation. Centre = the preset as is" }, 0, 1, 0.5f },
    } };
    return m;
}

} // namespace blau
