// ChampinAudio Bacallà — textos en català, castellà i anglès
#pragma once
#include <JuceHeader.h>

namespace bacalla
{
enum class S
{
    subtitle, credits,
    secHora, secMotors, secFilter, secFx, secRuta, secRitme, secDilluns,
    engAsp, engAcid, engEstoc, engOrq, engCrit, engSir,
    chAsp, chAcid, chEstoc, chOrq, chCrit, chSir, level,
    estocType, chord,
    cutoff, reso, envAmt, fDecay, accent, attack, decay, sustain, release, glide, mono, octave,
    bits, pa, chorus, delay, room, roomMix, pump,
    rutaOn, split, latch, gate, rutaHint, rutaIdle,
    ritmeOn, pattern, drLevel, kick, snareClap, hats, swing, ritmeHint,
    dillunsOn, ressaca, boira, lentitud, dillunsText,
    eraNewBeat, eraBacalao, eraMaquina, eraDilluns,
    dayFri, daySat, daySun, dayMon,
    volume, minor, major,
    tipHora, tipRuta, tipSplit, tipLatch, tipDilluns, tipRessaca, tipBoira, tipLent,
    tipBits, tipPa, tipPump, tipChord, tipAsp, tipAccent, tipGlide, tipPattern, tipMono,
    mBrill, mPes, mBrut, mEspai, secChar, secAct, more, less, simpleHint,
    count
};

inline const char* tr (int lang, S key)
{
    static const char* const t[(int) S::count][3] =
    {
        { u8"Sinte de la Ruta del Bakalao", u8"Sinte de la Ruta del Bakalao", u8"Valencian Route synth" },
        { u8"ChampinAudio Devices  ·  danitejedor.com  ·  Fet en català", u8"ChampinAudio Devices  ·  danitejedor.com  ·  Hecho en catalán", u8"ChampinAudio Devices  ·  danitejedor.com  ·  Made in Catalan" },

        { u8"Hora de la Ruta", u8"Hora de la Ruta", u8"Route time" },
        { u8"Motors", u8"Motores", u8"Engines" },
        { u8"Filtre i envolupant", u8"Filtro y envolvente", u8"Filter & envelope" },
        { u8"Efectes", u8"Efectos", u8"Effects" },
        { u8"Ruta · frases", u8"Ruta · frases", u8"Route · phrases" },
        { u8"Exta", u8"Éxtasis", u8"Ecstasy" },
        { u8"Dilluns al matí", u8"Lunes por la mañana", u8"Monday morning" },

        { u8"Aspiradora", u8"Aspiradora", u8"Hoover" },
        { u8"Àcid", u8"Ácido", u8"Acid" },
        { u8"Estoc", u8"Stab", u8"Stab" },
        { u8"Orquestra", u8"Orquesta", u8"Orchestra" },
        { u8"Crit", u8"Grito", u8"Shout" },
        { u8"Sirena", u8"Sirena", u8"Siren" },

        { u8"Caiguda", u8"Caída", u8"Dive" },
        { u8"Forma", u8"Forma", u8"Shape" },
        { u8"Durada", u8"Duración", u8"Length" },
        { u8"Durada", u8"Duración", u8"Length" },
        { u8"Vocal", u8"Vocal", u8"Vowel" },
        { u8"Velocitat", u8"Velocidad", u8"Speed" },
        { u8"Nivell", u8"Nivel", u8"Level" },

        { u8"So", u8"Sonido", u8"Sound" },
        { u8"Acord", u8"Acorde", u8"Chord" },

        { u8"Tall", u8"Corte", u8"Cutoff" },
        { u8"Ressonància", u8"Resonancia", u8"Resonance" },
        { u8"Env. filtre", u8"Env. filtro", u8"Filter env" },
        { u8"Caiguda F.", u8"Caída F.", u8"Filter decay" },
        { u8"Accent", u8"Acento", u8"Accent" },
        { u8"Atac", u8"Ataque", u8"Attack" },
        { u8"Caiguda", u8"Caída", u8"Decay" },
        { u8"Sosteniment", u8"Sostenido", u8"Sustain" },
        { u8"Alliberament", u8"Relajación", u8"Release" },
        { u8"Glide", u8"Glide", u8"Glide" },
        { u8"Mono", u8"Mono", u8"Mono" },
        { u8"Octava", u8"Octava", u8"Octave" },

        { u8"12 bits", u8"12 bits", u8"12 bits" },
        { u8"Equip", u8"Equipo", u8"PA" },
        { u8"Chorus", u8"Chorus", u8"Chorus" },
        { u8"Delay", u8"Delay", u8"Delay" },
        { u8"Sala", u8"Sala", u8"Room" },
        { u8"Quantitat", u8"Cantidad", u8"Amount" },
        { u8"Bombeig", u8"Bombeo", u8"Pump" },

        { u8"Ruta", u8"Ruta", u8"Route" },
        { u8"Divisió", u8"División", u8"Split" },
        { u8"Manté", u8"Retener", u8"Latch" },
        { u8"Durada", u8"Duración", u8"Gate" },
        { u8"Esquerra: to  ·  Dreta: frase", u8"Izquierda: tono  ·  Derecha: frase", u8"Left: key  ·  Right: phrase" },
        { u8"Toca una tecla de la dreta", u8"Toca una tecla de la derecha", u8"Play a key on the right" },

        { u8"Exta sí / no", u8"Éxtasis sí / no", u8"Ecstasy on / off" },
        { u8"Patró", u8"Patrón", u8"Pattern" },
        { u8"Nivell", u8"Nivel", u8"Level" },
        { u8"Bombo", u8"Bombo", u8"Kick" },
        { u8"Caixa · palmes", u8"Caja · palmas", u8"Snare · clap" },
        { u8"Xarles", u8"Charles", u8"Hi-hats" },
        { u8"Swing", u8"Swing", u8"Swing" },
        { u8"Exta: el so es desmadra de cop: bombeig més fort, crusher, delay i sala més humits. En apagar-la, baixa a poc a poc.", u8"Éxtasis: el sonido se desmadra de golpe: bombeo más fuerte, crusher, delay y sala más húmedos. Al apagar baja poco a poco.", u8"Ecstasy: the sound goes wild at once: harder pump, crusher, delay and room. Turning it off fades slowly." },

        { u8"Dilluns", u8"Lunes", u8"Monday" },
        { u8"Ressaca", u8"Resaca", u8"Hangover" },
        { u8"Boira", u8"Niebla", u8"Haze" },
        { u8"Lentitud", u8"Lentitud", u8"Slowness" },
        { u8"Persianes abaixades. Tot va més lent.", u8"Persianas bajadas. Todo va más lento.", u8"Blinds down. Everything slows down." },

        { u8"New beat", u8"New beat", u8"New beat" },
        { u8"Bacalao", u8"Bacalao", u8"Bacalao" },
        { u8"Màquina", u8"Máquina", u8"Mákina" },
        { u8"Dilluns al matí", u8"Lunes por la mañana", u8"Monday morning" },

        { u8"Dv", u8"Vi", u8"Fri" },
        { u8"Ds", u8"Sá", u8"Sat" },
        { u8"Dg", u8"Do", u8"Sun" },
        { u8"Dl", u8"Lu", u8"Mon" },

        { u8"Volum", u8"Volumen", u8"Volume" },
        { u8"menor", u8"menor", u8"minor" },
        { u8"major", u8"mayor", u8"major" },

        { u8"De divendres a les 23 h fins a diumenge al matí: el so passa de new beat fosc a bacalao i acaba en màquina (més brillant, més dur, frases més plenes). Automatitza-ho al llarg del tema.",
          u8"Del viernes a las 23 h al domingo por la mañana: el sonido pasa de new beat oscuro a bacalao y acaba en máquina (más brillante, más duro, frases más llenas). Automatízalo a lo largo del tema.",
          u8"From Friday 11 pm to Sunday morning: the sound moves from dark new beat to bacalao and ends in mákina (brighter, harder, busier phrases). Automate it across the track." },
        { u8"Amb la Ruta activa, les tecles de sota la divisió trien la tonalitat (menor o major segons l'acord) i les de dalt disparen frases sincronitzades amb el tempo.",
          u8"Con la Ruta activa, las teclas por debajo de la división eligen la tonalidad (menor o mayor según el acorde) y las de arriba disparan frases sincronizadas con el tempo.",
          u8"With Route on, keys below the split choose the key (minor or major from the chord) and keys above fire tempo-synced phrases." },
        { u8"Nota on comença la mà dreta", u8"Nota donde empieza la mano derecha", u8"Note where the right hand starts" },
        { u8"La frase continua quan deixes la tecla. Torna-la a tocar per aturar-la.", u8"La frase sigue al soltar la tecla. Vuelve a tocarla para pararla.", u8"The phrase keeps going after you let go. Play it again to stop it." },
        { u8"El dilluns al matí: tot a mig temps, la cinta balla, el so s'enfosqueix i hi ha soroll de vinil.",
          u8"El lunes por la mañana: todo a medio tiempo, la cinta baila, el sonido se oscurece y hay ruido de vinilo.",
          u8"Monday morning: everything at half time, wobbly tape, darker sound and vinyl noise." },
        { u8"La cinta balla i les notes es desafinen una mica.", u8"La cinta baila y las notas se desafinan un poco.", u8"Wobbly tape and slightly drifting notes." },
        { u8"Enfosqueix el so i hi afegeix sala i soroll de vinil.", u8"Oscurece el sonido y añade sala y ruido de vinilo.", u8"Darkens the sound and adds room and vinyl noise." },
        { u8"Velocitat de les frases i del ritme el dilluns.", u8"Velocidad de las frases y del ritmo el lunes.", u8"Speed of phrases and drums on Monday." },
        { u8"El gra dels samplers de l'època.", u8"El grano de los samplers de la época.", u8"The grit of the era's samplers." },
        { u8"Saturació d'equip de discoteca, amb greus de més.", u8"Saturación de equipo de discoteca, con graves de más.", u8"Club sound system saturation, with extra low end." },
        { u8"El so respira amb el bombo (o a negres, si el ritme està apagat).", u8"El sonido respira con el bombo (o a negras, si el ritmo está apagado).", u8"The sound breathes with the kick (or on quarter notes if the drums are off)." },
        { u8"Toques una nota i l'Estoc fa l'acord. «Auto» segueix la mà esquerra de la Ruta.", u8"Tocas una nota y el Stab hace el acorde. «Auto» sigue la mano izquierda de la Ruta.", u8"Play one note and the Stab plays the chord. \"Auto\" follows the Route's left hand." },
        { u8"Quant cau el to de l'aspiradora en entrar i en deixar la tecla.", u8"Cuánto cae el tono de la aspiradora al entrar y al soltar la tecla.", u8"How much the hoover pitch dives on note on and release." },
        { u8"Toca fort (o les notes amb accent de les frases) i el filtre s'obre més, com una 303.", u8"Toca fuerte (o las notas con acento de las frases) y el filtro se abre más, como una 303.", u8"Play hard (or accented phrase notes) and the filter opens more, like a 303." },
        { u8"Temps que tarda a lliscar d'una nota a l'altra.", u8"Tiempo que tarda en deslizarse de una nota a otra.", u8"Time to slide from one note to the next." },
        { u8"«Auto» tria el patró segons l'Hora de la Ruta (i el de dilluns si el Dilluns està encès).", u8"«Auto» elige el patrón según la Hora de la Ruta (y el del lunes si el Lunes está encendido).", u8"\"Auto\" picks the pattern from the Route time (and the Monday one if Monday is on)." },
        { u8"Una sola veu, amb lligats: per a baixos i àcids.", u8"Una sola voz, con ligados: para bajos y ácidos.", u8"Single voice with legato: for basses and acid." },
        { u8"Brillantor", u8"Brillo", u8"Brightness" },
        { u8"Contundència", u8"Contundencia", u8"Punch" },
        { u8"Brutor", u8"Suciedad", u8"Dirt" },
        { u8"Espai", u8"Espacio", u8"Space" },
        { u8"Caràcter", u8"Carácter", u8"Character" },
        { u8"La nit", u8"La noche", u8"The night" },
        { u8"Més controls", u8"Más controles", u8"More controls" },
        { u8"Vista simple", u8"Vista simple", u8"Simple view" },
        { u8"Cada knob de Caràcter mou diversos paràmetres alhora, per sobre del preset. «Més controls» obre l'editor complet.", u8"Cada knob de Carácter mueve varios parámetros a la vez, por encima del preset. «Más controles» abre el editor completo.", u8"Each Character knob moves several parameters at once, on top of the preset. \"More controls\" opens the full editor." },
    };
    return t[(int) key][juce::jlimit (0, 2, lang)];
}

inline juce::String trS (int lang, S key) { return juce::String::fromUTF8 (tr (lang, key)); }

inline juce::StringArray optEstoc (int l)
{
    static const char* t[3][3] = { { u8"Orgue", u8"Piano", u8"Serres" }, { u8"Órgano", u8"Piano", u8"Sierras" }, { u8"Organ", u8"Piano", u8"Saws" } };
    juce::StringArray a; for (auto* s : t[juce::jlimit (0, 2, l)]) a.add (juce::String::fromUTF8 (s)); return a;
}
inline juce::StringArray optChord (int l)
{
    static const char* t[3][8] = {
        { u8"Nota sola", u8"Auto", u8"Menor", u8"Major", u8"Menor 7", u8"Quinta", u8"Sus4", u8"Menor 9" },
        { u8"Nota sola", u8"Auto", u8"Menor", u8"Mayor", u8"Menor 7", u8"Quinta", u8"Sus4", u8"Menor 9" },
        { u8"Single", u8"Auto", u8"Minor", u8"Major", u8"Minor 7", u8"Fifth", u8"Sus4", u8"Minor 9" } };
    juce::StringArray a; for (auto* s : t[juce::jlimit (0, 2, l)]) a.add (juce::String::fromUTF8 (s)); return a;
}
inline juce::StringArray optRoom (int l)
{
    static const char* t[3][4] = {
        { u8"Nau industrial", u8"Pineda de platja", u8"Pàrquing a l'alba", u8"Sala petita" },
        { u8"Nave industrial", u8"Pinar de playa", u8"Parking al alba", u8"Sala pequeña" },
        { u8"Warehouse", u8"Beach pines", u8"Car park at dawn", u8"Small room" } };
    juce::StringArray a; for (auto* s : t[juce::jlimit (0, 2, l)]) a.add (juce::String::fromUTF8 (s)); return a;
}
inline juce::StringArray optPattern (int l)
{
    static const char* t[3][8] = {
        { u8"Auto (Hora)", u8"New beat", u8"Bacalao", u8"Bacalao amb redoble", u8"Màquina", u8"Màquina amb redoble", u8"Trencat", u8"Dilluns" },
        { u8"Auto (Hora)", u8"New beat", u8"Bacalao", u8"Bacalao con redoble", u8"Máquina", u8"Máquina con redoble", u8"Roto", u8"Lunes" },
        { u8"Auto (time)", u8"New beat", u8"Bacalao", u8"Bacalao with roll", u8"Mákina", u8"Mákina with roll", u8"Breakbeat", u8"Monday" } };
    juce::StringArray a; for (auto* s : t[juce::jlimit (0, 2, l)]) a.add (juce::String::fromUTF8 (s)); return a;
}
inline juce::StringArray optLent (int)
{
    return { juce::String::fromUTF8 (u8"×1"), juce::String::fromUTF8 (u8"×¾"), juce::String::fromUTF8 (u8"×½") };
}

// Hora de la Ruta: 0 = divendres 23:00 … 1 = diumenge 09:00
inline juce::String horaText (float h, int lang)
{
    const int minutes = 23 * 60 + (int) std::lround (juce::jlimit (0.f, 1.f, h) * 34.f * 60.f / 10.f) * 10;
    const int day = minutes / (24 * 60);
    const int hh = (minutes / 60) % 24, mm = minutes % 60;
    const S d = day == 0 ? S::dayFri : (day == 1 ? S::daySat : S::daySun);
    return trS (lang, d) + " " + juce::String (hh).paddedLeft ('0', 2) + ":" + juce::String (mm).paddedLeft ('0', 2);
}
inline int eraOf (float h, bool monday) { return monday ? 3 : (h < 0.3f ? 0 : (h < 0.62f ? 1 : 2)); }
inline juce::String eraName (int era, int lang)
{
    const S k[4] = { S::eraNewBeat, S::eraBacalao, S::eraMaquina, S::eraDilluns };
    return trS (lang, k[juce::jlimit (0, 3, era)]);
}

inline juce::String noteName (int note, int lang)
{
    static const char* lat[12] = { "Do", "Do#", "Re", "Mib", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "Sib", "Si" };
    static const char* eng[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "G#", "A", "Bb", "B" };
    const int pc = ((note % 12) + 12) % 12;
    const int oct = note / 12 - 2;   // conveni de Logic: Do3 = 60
    return juce::String (lang == 2 ? eng[pc] : lat[pc]) + juce::String (oct);
}
inline juce::String pcName (int note, int lang)
{
    static const char* lat[12] = { "Do", "Do#", "Re", "Mib", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "Sib", "Si" };
    static const char* eng[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "G#", "A", "Bb", "B" };
    const int pc = ((note % 12) + 12) % 12;
    return lang == 2 ? eng[pc] : lat[pc];
}
} // namespace bacalla
