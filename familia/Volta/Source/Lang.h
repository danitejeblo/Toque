#pragma once
#include <JuceHeader.h>

namespace volta
{

enum Lang { CA = 0, ES = 1, EN = 2, NumLangs };

enum TextKey
{
    T_Subtitle, T_Sala, T_Preset, T_Language,
    T_SecCambra, T_SecCadena, T_SecRetorn,
    T_Predelay, T_Durada, T_Mida, T_Porta, T_Ressonancia, T_Nota,
    T_Altaveu, T_Micro, T_Cinta, T_Wow, T_Valvula,
    T_Greus, T_Aguts, T_Edat, T_Ambient, T_Mix, T_Sortida,
    T_PlanHint, T_PortaTo, T_Speaker, T_Mic,
    T_SpkRadio, T_SpkBotzina, T_SpkCinema,
    T_MicCinta, T_MicValvules, T_MicDinamic,
    T_VarVeu, T_VarPercussio, T_VarAmbient,
    T_Featured, T_Init, T_Bells,
    T_Calib0, T_Calib1, T_Calib2, T_Calib3,
    T_Custom,
    NumTextKeys
};

inline const char* rawText (TextKey k, int lang)
{
    static const char* table[NumTextKeys][NumLangs] = {
        { "Cambres d'eco dels Països Catalans", "Cámaras de eco de los Països Catalans", "Echo chambers of the Catalan Lands" },
        { "Cambra", "Cámara", "Chamber" },
        { "Preset", "Preset", "Preset" },
        { "Idioma", "Idioma", "Language" },

        { "LA CAMBRA", "LA CÁMARA", "THE CHAMBER" },
        { "LA CADENA", "LA CADENA", "THE CHAIN" },
        { "EL RETORN", "EL RETORNO", "THE RETURN" },

        { "Predelay", "Predelay", "Pre-delay" },
        { "Durada", "Duración", "Decay" },
        { "Mida", "Tamaño", "Size" },
        { "Porta", "Puerta", "Door" },
        { "Ressonància", "Resonancia", "Resonance" },
        { "Nota", "Nota", "Note" },

        { "Altaveu", "Altavoz", "Speaker" },
        { "Micro", "Micro", "Mic" },
        { "Cinta", "Cinta", "Tape" },
        { "Wow", "Wow", "Wow" },
        { "Vàlvula", "Válvula", "Tube" },

        { "Greus", "Graves", "Bass" },
        { "Aguts", "Agudos", "Treble" },
        { "Edat", "Edad", "Age" },
        { "Ambient", "Ambiente", "Ambience" },
        { "Mescla", "Mezcla", "Mix" },
        { "Sortida", "Salida", "Output" },

        { "Arrossega l'altaveu i el micro pel plànol", "Arrastra el altavoz y el micro por el plano", "Drag the speaker and the mic around the plan" },
        { "La porta dona a", "La puerta da a", "The door opens onto" },
        { "Altaveu", "Altavoz", "Speaker" },
        { "Micro", "Micro", "Mic" },

        { "Ràdio", "Radio", "Radio" },
        { "Botzina", "Bocina", "Horn" },
        { "Cinema", "Cine", "Cinema" },

        { "Cinta", "Cinta", "Ribbon" },
        { "Vàlvules", "Válvulas", "Tube" },
        { "Dinàmic", "Dinámico", "Dynamic" },

        { "Veu", "Voz", "Vocal" },
        { "Percussió", "Percusión", "Percussion" },
        { "Ambient", "Ambiente", "Ambient" },

        { "Destacats", "Destacados", "Featured" },
        { "Inici", "Inicio", "Init" },
        { "campanes", "campanas", "bells" },
        { "Mesures acústiques publicades", "Mediciones acústicas publicadas", "Published acoustic measurements" },
        { "Mides reals + càlcul acústic", "Medidas reales + cálculo acústico", "Real dimensions + acoustic model" },
        { "Mides estimades + càlcul", "Medidas estimadas + cálculo", "Estimated dimensions + model" },
        { "Espai obert: ecos del paisatge", "Espacio abierto: ecos del paisaje", "Open air: echoes from the landscape" },
        { "personalitzat", "personalizado", "custom" },
    };
    return table[k][lang];
}

inline juce::String U (const char* s)            { return juce::String (juce::CharPointer_UTF8 (s)); }
inline juce::String tr (TextKey k, int lang)     { return U (rawText (k, juce::jlimit (0, 2, lang))); }

inline juce::String noteName (int n, int lang)
{
    static const char* latin[12] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
    static const char* anglo[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    n = juce::jlimit (0, 11, n);
    return U (lang == EN ? anglo[n] : latin[n]);
}

} // namespace volta
