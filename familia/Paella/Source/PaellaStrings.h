// ChampinAudio Paella — textos en català, castellà i anglès
#pragma once
#include <JuceHeader.h>

namespace paella
{
enum class S
{
    subtitle,
    stSofregit, stBrou, stSocarrat, stSafra, stPaella, stAlPunt,
    dsSofregit, dsBrou, dsSocarrat, dsSafra, dsPaella, dsAlPunt,
    kHpf, kTilt, kAmount, kRatio, kAttack, kSc, kMix, kBottom, kFreq, kWidth, kMono, kEmpenta, kCeiling, kReposar, kOut,
    bTape, bTube, bAuto, bTastar, bDiumenge, bLlimona, bFoc,
    zCru, zAlPunt, zSocarrat, zCremat,
    mBrou, mLimiter, mLufsI, mLufsS, mTp, target, quality, presets, coccio,
    cremat, xorico1, xorico2,
    tastando, tastarDone, tastarNoFit, tastarOff,
    load0, load1, load2,
    tipCoccio, tipHpf, tipTilt, tipAmount, tipRatio, tipAttack, tipSc, tipMix, tipSoc, tipBottom, tipChar,
    tipSafra, tipSafraF, tipWidth, tipMono, tipEmpenta, tipCeiling, tipReposar, tipAuto, tipOut,
    tipTastar, tipDiumenge, tipLlimona, tipFoc, tipMeters, tipQuality,
    credits,
    count
};

inline const char* tr (int lang, S key)
{
    static const char* const t[(int) S::count][3] =
    {
        { u8"El màster final", u8"El máster final", u8"The final master" },

        { u8"Sofregit", u8"Sofrito", u8"Sofregit" },
        { u8"Brou", u8"Caldo", u8"Brou" },
        { u8"Socarrat", u8"Socarrat", u8"Socarrat" },
        { u8"Safrà", u8"Azafrán", u8"Safrà" },
        { u8"Paella", u8"Paella", u8"Paella" },
        { u8"Al punt", u8"Al punto", u8"Al punt" },

        { u8"base i equilibri", u8"base y equilibrio", u8"base & balance" },
        { u8"cola de bus", u8"cola de bus", u8"bus glue" },
        { u8"saturació del greu", u8"saturación del grave", u8"low-end saturation" },
        { u8"aire daurat", u8"aire dorado", u8"golden air" },
        { u8"mojo", u8"mojo", u8"mojo" },
        { u8"limitador i volum", u8"limitador y volumen", u8"limiter & loudness" },

        { u8"Tall greus", u8"Corte graves", u8"Low cut" },
        { u8"Balanç", u8"Balance", u8"Tilt" },
        { u8"Quantitat", u8"Cantidad", u8"Amount" },
        { u8"Ràtio", u8"Ratio", u8"Ratio" },
        { u8"Atac", u8"Ataque", u8"Attack" },
        { u8"Filtre SC", u8"Filtro SC", u8"SC filter" },
        { u8"Mix", u8"Mix", u8"Mix" },
        { u8"Fons", u8"Fondo", u8"Bottom" },
        { u8"Freqüència", u8"Frecuencia", u8"Frequency" },
        { u8"Mojo", u8"Mojo", u8"Mojo" },
        { u8"Greu mono", u8"Grave mono", u8"Mono bass" },
        { u8"Empenta", u8"Empuje", u8"Drive" },
        { u8"Sostre", u8"Techo", u8"Ceiling" },
        { u8"Reposar", u8"Reposo", u8"Release" },
        { u8"Sortida", u8"Salida", u8"Output" },

        { u8"Cinta", u8"Cinta", u8"Tape" },
        { u8"Vàlvula", u8"Válvula", u8"Tube" },
        { u8"Auto", u8"Auto", u8"Auto" },
        { u8"Tastar", u8"Probar", u8"Taste" },
        { u8"Mode Diumenge", u8"Modo Domingo", u8"Sunday mode" },
        { u8"Llimona", u8"Limón", u8"Lemon" },
        { u8"Apagar el foc", u8"Apagar el fuego", u8"Fire off" },

        { u8"Cru", u8"Crudo", u8"Raw" },
        { u8"Al punt", u8"Al punto", u8"Just right" },
        { u8"Socarrat", u8"Socarrat", u8"Crispy" },
        { u8"Cremat", u8"Quemado", u8"Burnt" },

        { u8"Brou", u8"Caldo", u8"Glue" },
        { u8"Limitador", u8"Limitador", u8"Limiter" },
        { u8"LUFS integrats", u8"LUFS integrados", u8"Integrated LUFS" },
        { u8"Curt termini", u8"Corto plazo", u8"Short-term" },
        { u8"True peak", u8"True peak", u8"True peak" },
        { u8"Objectiu", u8"Objetivo", u8"Target" },
        { u8"Qualitat", u8"Calidad", u8"Quality" },
        { u8"Receptes", u8"Recetas", u8"Recipes" },
        { u8"Cocció", u8"Cocción", u8"Cooking" },

        { u8"Fa olor de cremat…", u8"Huele a quemado…", u8"Something's burning…" },
        { u8"Això no és paella, és arròs amb coses.", u8"Esto no es paella, es arroz con cosas.", u8"That's not paella, that's rice with stuff." },
        { u8"Tria una altra recepta per tornar a cuinar.", u8"Elige otra receta para volver a cocinar.", u8"Pick another recipe to cook again." },

        { u8"Tastant… posa la part més forta de la cançó", u8"Probando… pon la parte más fuerte de la canción", u8"Tasting… play the loudest part of the song" },
        { u8"Al punt:", u8"Al punto:", u8"Just right:" },
        { u8"Això no hi cap a la paella: baixa l'objectiu o la cocció", u8"Esto no cabe en la paellera: baja el objetivo o la cocción", u8"That won't fit in the pan: lower the target or the heat" },
        { u8"Tria un objectiu primer", u8"Elige un objetivo primero", u8"Pick a target first" },

        { u8"L'arròs no es remena.", u8"El arroz no se remueve.", u8"Don't stir the rice." },
        { u8"Deixa-la reposar cinc minuts.", u8"Déjala reposar cinco minutos.", u8"Let it rest for five minutes." },
        { u8"La paella es fa amb llenya, però també amb plugin.", u8"La paella se hace con leña, pero también con plugin.", u8"Paella is cooked over a wood fire. Or a plugin." },

        { u8"Cocció: mou el Brou, el Socarrat i el Safrà alhora. Al 45 % tot sona tal com està ajustat. Arrossega la vora de la paella. Doble clic: 45 %.",
          u8"Cocción: mueve el Caldo, el Socarrat y el Azafrán a la vez. Al 45 % todo suena tal como está ajustado. Arrastra el borde de la paella. Doble clic: 45 %.",
          u8"Cooking: drives Glue, Socarrat and Safrà together. At 45 % everything sounds exactly as set. Drag the rim of the pan. Double-click: 45 %." },
        { u8"Treu els subgreus que no se senten però gasten marge.", u8"Quita los subgraves que no se oyen pero gastan margen.", u8"Removes inaudible sub-lows that waste headroom." },
        { u8"Inclina l'equilibri tonal al voltant de 800 Hz: positiu = més brillant, negatiu = més fosc.", u8"Inclina el equilibrio tonal alrededor de 800 Hz: positivo = más brillante, negativo = más oscuro.", u8"Tilts the tonal balance around 800 Hz: positive = brighter, negative = darker." },
        { u8"Quanta cola: com més, més baix és el llindar del compressor.", u8"Cuánta cola: cuanto más, más bajo es el umbral del compresor.", u8"How much glue: more = lower compressor threshold." },
        { u8"Relació de compressió. 2:1 és el clàssic de bus.", u8"Relación de compresión. 2:1 es el clásico de bus.", u8"Compression ratio. 2:1 is the classic bus setting." },
        { u8"Atac lent = deixa passar el cop de la bateria.", u8"Ataque lento = deja pasar el golpe de la batería.", u8"Slow attack lets the drum transients through." },
        { u8"El compressor no escolta el greu per sota d'aquí: el bombo no fa bombejar la mescla.", u8"El compresor no escucha el grave por debajo de aquí: el bombo no hace bombear la mezcla.", u8"The compressor ignores lows below this, so the kick doesn't pump the mix." },
        { u8"Compressió paral·lela: 100 % = tot comprimit.", u8"Compresión paralela: 100 % = todo comprimido.", u8"Parallel compression: 100 % = fully compressed." },
        { u8"Saturació només al greu: cruixent i amb cos, sense enfangar els mitjos.", u8"Saturación solo en el grave: crujiente y con cuerpo, sin embarrar los medios.", u8"Saturation on the lows only: crisp and full without muddying the mids." },
        { u8"Fins on arriba el fons de la paella (el greu que se satura).", u8"Hasta dónde llega el fondo de la paella (el grave que se satura).", u8"How high the bottom of the pan goes (the lows that get saturated)." },
        { u8"Cinta: suau, harmònics senars. Vàlvula: rodona i càlida, harmònics parells.", u8"Cinta: suave, armónicos impares. Válvula: redonda y cálida, armónicos pares.", u8"Tape: smooth, odd harmonics. Tube: round and warm, even harmonics." },
        { u8"Afegeix harmònics als aguts en lloc d'apujar-los: brilla sense fer mal.", u8"Añade armónicos a los agudos en lugar de subirlos: brilla sin hacer daño.", u8"Adds harmonics to the highs instead of boosting them: shine without harshness." },
        { u8"On comença el daurat.", u8"Dónde empieza el dorado.", u8"Where the gold starts." },
        { u8"Mojo: amplada i harmònics al Side. 0 % = pla, 100 % = màxim.", u8"Mojo: anchura y armónicos en el Side. 0 % = plano, 100 % = máximo.", u8"Mojo: width and Side harmonics. 0 % = flat, 100 % = max." },
        { u8"Per sota d'aquesta freqüència tot va al centre, com ha de ser en un màster.", u8"Por debajo de esta frecuencia todo va al centro, como debe ser en un máster.", u8"Below this frequency everything goes to the centre, as a master should." },
        { u8"Guany cap al limitador: més empenta = més fort.", u8"Ganancia hacia el limitador: más empuje = más fuerte.", u8"Gain into the limiter: more drive = louder." },
        { u8"Pic màxim de sortida (true peak). −1 dBTP és el que demanen les plataformes.", u8"Pico máximo de salida (true peak). −1 dBTP es lo que piden las plataformas.", u8"Maximum output peak (true peak). −1 dBTP is what streaming platforms ask for." },
        { u8"Release del compressor i del limitador.", u8"Release del compresor y del limitador.", u8"Release of the compressor and the limiter." },
        { u8"El release s'adapta sol a la música.", u8"El release se adapta solo a la música.", u8"The release adapts to the music." },
        { u8"Guany final.", u8"Ganancia final.", u8"Final gain." },
        { u8"Escolta uns 12 segons de la part més forta i ajusta l'Empenta perquè el màster quedi a l'objectiu.", u8"Escucha unos 12 segundos de la parte más fuerte y ajusta el Empuje para que el máster quede en el objetivo.", u8"Listens to about 12 seconds of the loudest part and sets the Drive so the master hits the target." },
        { u8"A taula, totes les paelles es jutgen al mateix volum. (A/B amb el volum igualat. En exportar no s'aplica.)", u8"En la mesa, todas las paellas se juzgan al mismo volumen. (A/B con el volumen igualado. Al exportar no se aplica.)", u8"At the table, every paella is judged at the same volume. (Level-matched A/B. Not applied on bounce.)" },
        { u8"Ho respectem, però no ho compartim.", u8"Lo respetamos, pero no lo compartimos.", u8"We respect it, but we don't share it." },
        { u8"Bypass: el so passa tal qual, amb la mateixa latència.", u8"Bypass: el sonido pasa tal cual, con la misma latencia.", u8"Bypass: audio passes untouched, with the same latency." },
        { u8"Clic per reiniciar els LUFS integrats i el true peak.", u8"Clic para reiniciar los LUFS integrados y el true peak.", u8"Click to reset integrated LUFS and true peak." },
        { u8"Sobremostreig de la saturació. 2x és el punt; 4x per a l'exportació final.", u8"Sobremuestreo de la saturación. 2x es el punto; 4x para la exportación final.", u8"Oversampling of the saturation. 2x is fine; 4x for the final bounce." },

        { u8"Paella cuina · Master Check tasta · Mirall compara", u8"Paella cocina · Master Check prueba · Mirall compara", u8"Paella cooks · Master Check tastes · Mirall compares" },
    };
    return t[(int) key][juce::jlimit (0, 2, lang)];
}

inline juce::String trS (int lang, S key) { return juce::String::fromUTF8 (tr (lang, key)); }
} // namespace paella
