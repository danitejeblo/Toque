// ChampinAudio Orella — textos en català, castellà i anglès
#pragma once
#include <JuceHeader.h>

namespace orella
{
enum class S
{
    subtitle, headphones, hpNone, hpVsx,
    note0, note1, note2, note3, note4, note5, note6, note7,
    amount, bass, treble, xfeed,
    match, mono, bypass, renderBypass,
    curve, curveHint, gainOut, limiting, credits,
    tipMatch, tipRender, tipXfeed, tipAmount, tipBass, tipTreble,
    legCorr, legRaw, legLive, bandSub, bandLow, bandMid, bandHigh,
    target, tHarman, tStudio, tipHarman, tipStudio, measuredBy, overEar, inEar, live,
    moreModels, moreSub, moreTip,
    catStudio, catHome, catWireless, catInEar,
    hpTitle, asTitle, asNeutral, asOwn, asReal, asFun, asNote, asFunNote,
    count
};

inline const char* tr (int lang, S key)
{
    static const char* const t[(int) S::count][3] =
    {
        { u8"Correcció d'auriculars per mesclar", u8"Corrección de auriculares para mezclar", u8"Headphone correction for mixing" },
        { u8"Auriculars", u8"Auriculares", u8"Headphones" },
        { u8"Cap (sense correcció)", u8"Ninguno (sin corrección)", u8"None (no correction)" },
        { u8"Steven Slate VSX (sense el plugin VSX)", u8"Steven Slate VSX (sin el plugin VSX)", u8"Steven Slate VSX (without the VSX plugin)" },

        { u8"Mesura d'oratory1990. Tancats i aïllen bé: bons per al tren.",
          u8"Medición de oratory1990. Cerrados y aíslan bien: buenos para el tren.",
          u8"Measured by oratory1990. Closed and well isolating: good for the train." },
        { u8"Mesura d'oratory1990, sense el plugin VSX. Si fas servir el plugin VSX, no hi posis Orella al davant (o tria «Cap»).",
          u8"Medición de oratory1990, sin el plugin VSX. Si usas el plugin VSX, no pongas Orella delante (o elige «Ninguno»).",
          u8"Measured by oratory1990, VSX plugin off. If you use the VSX plugin, don't stack Orella on it (or pick \"None\")." },
        { u8"Mesura de Rtings. Bluetooth: per mesclar sí, per gravar no (latència). Fes-los servir sempre amb el mateix mode de cancel·lació.",
          u8"Medición de Rtings. Bluetooth: para mezclar sí, para grabar no (latencia). Úsalos siempre con el mismo modo de cancelación.",
          u8"Measured by Rtings. Bluetooth: fine for mixing, not for tracking (latency). Always use the same noise-cancelling mode." },
        { u8"Sense correcció: només crossfeed, mono i els ajustos de greus i aguts.",
          u8"Sin corrección: solo crossfeed, mono y los ajustes de graves y agudos.",
          u8"No correction: only crossfeed, mono and the bass/treble trims." },
        { u8"Comprova que el model coincideix exactament: la versió i els coixinets canvien la corba.",
          u8"Comprueba que el modelo coincide exactamente: la versión y las almohadillas cambian la curva.",
          u8"Check the model matches exactly: the version and the earpads change the curve." },
        { u8"K141 Monitor antic de 600 Ω, no el MKII de 55 Ω. Mesura de DIY-Audio-Heaven amb coixinets de vellut: corba aproximada. Harman i Estudi hi sonen igual.",
          u8"K141 Monitor antiguo de 600 Ω, no el MKII de 55 Ω. Medición de DIY-Audio-Heaven con almohadillas de terciopelo: curva aproximada. Harman y Estudio suenan igual.",
          u8"Old 600 Ω K141 Monitor, not the 55 Ω MKII. Measured by DIY-Audio-Heaven with velour pads: approximate curve. Harman and Studio sound the same." },
        { u8"Sense fil: corba orientativa (canvia amb la cancel·lació i el firmware). Per gravar no: hi ha latència.",
          u8"Inalámbrico: curva orientativa (cambia con la cancelación y el firmware). Para grabar no: hay latencia.",
          u8"Wireless: approximate curve (varies with noise cancelling and firmware). Not for tracking: latency." },
        { u8"De botó: corba orientativa. Els greus depenen molt de com t'encaixen a l'orella.",
          u8"De botón: curva orientativa. Los graves dependen mucho de cómo te encajan en el oído.",
          u8"In-ear: approximate curve. The lows depend a lot on how they fit your ear." },

        { u8"Correcció", u8"Corrección", u8"Correction" },
        { u8"Greus", u8"Graves", u8"Bass" },
        { u8"Aguts", u8"Agudos", u8"Treble" },
        { u8"Crossfeed", u8"Crossfeed", u8"Crossfeed" },

        { u8"Iguala volum", u8"Iguala volumen", u8"Match level" },
        { u8"Mono", u8"Mono", u8"Mono" },
        { u8"Bypass", u8"Bypass", u8"Bypass" },
        { u8"Bypass en exportar", u8"Bypass al exportar", u8"Bypass on bounce" },

        { u8"CORBA DE CORRECCIÓ", u8"CURVA DE CORRECCIÓN", u8"CORRECTION CURVE" },
        { u8"taronja = el que aplica Orella · gris = com sonen els auriculars sense corregir",
          u8"naranja = lo que aplica Orella · gris = cómo suenan los auriculares sin corregir",
          u8"orange = what Orella applies · grey = how the headphones sound uncorrected" },
        { u8"Sortida", u8"Salida", u8"Output" },
        { u8"LIMITANT", u8"LIMITANDO", u8"LIMITING" },
        { u8"Corbes: AutoEQ · mesures d'oratory1990, Rtings, crinacle i DIY-Audio-Heaven · 94 auriculars", u8"Curvas: AutoEQ · mediciones de oratory1990, Rtings, crinacle y DIY-Audio-Heaven · 94 auriculares", u8"Curves: AutoEQ · measurements by oratory1990, Rtings, crinacle and DIY-Audio-Heaven · 94 headphones" },

        { u8"Amb i sense Orella sona igual de fort. Tot baixa uns dB per no saturar: apuja el volum dels auriculars",
          u8"Con y sin Orella suena igual de fuerte. Todo baja unos dB para no saturar: sube el volumen de los auriculares",
          u8"Same loudness with and without Orella. Everything drops a few dB to avoid clipping: turn your headphones up" },
        { u8"Quan exportes (bounce) Orella no fa res: la correcció és només per escoltar",
          u8"Al exportar (bounce) Orella no hace nada: la corrección es solo para escuchar",
          u8"Orella passes audio untouched when bouncing: correction is for listening only" },
        { u8"Passa una mica de greu d'un costat a l'altre: la imatge surt del cap, com amb altaveus. El mono no canvia.",
          u8"Pasa un poco de grave de un lado al otro: la imagen sale de la cabeza, como con altavoces. El mono no cambia.",
          u8"Feeds some low end across channels so the image leaves your head, like speakers. Mono is unchanged." },
        { u8"Quant de la correcció s'aplica (100 % = corba completa)",
          u8"Cuánta corrección se aplica (100 % = curva completa)",
          u8"How much of the correction is applied (100% = full curve)" },
        { u8"Prestatge a 105 Hz per afinar el greu al teu gust, damunt de l'objectiu triat",
          u8"Estantería a 105 Hz para afinar el grave a tu gusto, sobre el objetivo elegido",
          u8"Shelf at 105 Hz to fine-tune the lows on top of the chosen target" },
        { u8"Prestatge a 10 kHz, per al teu gust o les teves orelles",
          u8"Estantería a 10 kHz, a tu gusto o para tus oídos",
          u8"Shelf at 10 kHz, to taste or for your ears" },

        { u8"Correcció d'Orella", u8"Corrección de Orella", u8"Orella correction" },
        { u8"Auriculars sense corregir", u8"Auriculares sin corregir", u8"Uncorrected headphones" },
        { u8"Sortida en directe", u8"Salida en directo", u8"Live output" },
        { u8"SUB", u8"SUB", u8"SUB" },
        { u8"GREUS", u8"GRAVES", u8"LOWS" },
        { u8"MITJOS", u8"MEDIOS", u8"MIDS" },
        { u8"AGUTS", u8"AGUDOS", u8"HIGHS" },

        { u8"Objectiu", u8"Objetivo", u8"Target" },
        { u8"Harman", u8"Harman", u8"Harman" },
        { u8"Estudi", u8"Estudio", u8"Studio" },
        { u8"Harman: la corba que la majoria de gent prefereix, amb greus generosos.",
          u8"Harman: la curva que prefiere la mayoría de gente, con graves generosos.",
          u8"Harman: the curve most listeners prefer, with generous lows." },
        { u8"Estudi: Harman sense el realç de greus (com AutoEQ). Més pla i honest per mesclar.",
          u8"Estudio: Harman sin el realce de graves (como AutoEQ). Más plano y honesto para mezclar.",
          u8"Studio: Harman without the bass lift (as in AutoEQ). Flatter and more honest for mixing." },
        { u8"mesura de", u8"medición de", u8"measured by" },
        { u8"De diadema", u8"De diadema", u8"Over-ear" },
        { u8"De botó", u8"De botón", u8"In-ear" },
        { u8"EN DIRECTE", u8"EN DIRECTO", u8"LIVE" },
        { u8"Més models", u8"Más modelos", u8"More models" },
        { u8"Per tipus i marca", u8"Por tipo y marca", u8"By type and brand" },
        { u8"Tria un auricular estàndard d'estudi (Sony, Beyerdynamic, AKG, Sennheiser…)",
          u8"Elige un auricular estándar de estudio (Sony, Beyerdynamic, AKG, Sennheiser…)",
          u8"Pick a studio-standard headphone (Sony, Beyerdynamic, AKG, Sennheiser…)" },
        { u8"Estudi", u8"Estudio", u8"Studio" },
        { u8"Casa", u8"Casa", u8"Home" },
        { u8"Sense fil", u8"Inalámbricos", u8"Wireless" },
        { u8"De botó", u8"De botón", u8"In-ear" },
        { u8"Els teus auriculars", u8"Tus auriculares", u8"Your headphones" },
        { u8"Com els vols sentir", u8"Cómo los quieres oír", u8"How you want to hear them" },
        { u8"Nets, amb la correcció d'Orella", u8"Limpios, con la corrección de Orella", u8"Clean, with Orella's correction" },
        { u8"Ajust teu", u8"Ajuste tuyo", u8"Your own setting" },
        { u8"Com si fossin uns altres (to mesurat)", u8"Como si fueran otros (tono medido)", u8"As if they were others (measured tone)" },
        { u8"De broma (inventats)", u8"De broma (inventados)", u8"Just for fun (made up)" },
        { u8"Imita el to d'un altre auricular, no l'espai ni la distorsió. Correcció, Greus i Objectiu no hi actuen. No exportis en temps real.",
          u8"Imita el tono de otro auricular, no el espacio ni la distorsión. Corrección, Graves y Objetivo no actúan. No exportes en tiempo real.",
          u8"Mimics another headphone's tone, not its space or distortion. Correction, Bass and Target don't apply. Don't bounce in real time." },
        { u8"De broma: no és cap mesura, però si la veu s'entén aquí, s'entén a tot arreu.",
          u8"De broma: no es ninguna medición, pero si la voz se entiende aquí, se entiende en todas partes.",
          u8"Just for fun: not a measurement, but if the vocal survives here, it survives anywhere." },
    };
    return t[(int) key][juce::jlimit (0, 2, lang)];
}

inline juce::String trS (int lang, S key) { return juce::String::fromUTF8 (tr (lang, key)); }
} // namespace orella
