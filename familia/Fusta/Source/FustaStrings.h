// ChampinAudio Fusta 2 — textos en català, castellà i anglès
#pragma once
#include <JuceHeader.h>

namespace fusta
{
struct Tr { const char* ca; const char* es; const char* en; };

inline juce::String tr (const Tr& t, int lang)
{
    return juce::String::fromUTF8 (lang == 1 ? t.es : (lang == 2 ? t.en : t.ca));
}

namespace txt
{
    inline const Tr subtitle { u8"Salva guitarres acústiques mal gravades", u8"Rescata guitarras acústicas mal grabadas", u8"Rescues badly recorded acoustic guitars" };

    // Controls principals
    inline const Tr correccio { u8"Correcció",  u8"Corrección", u8"Correction" };
    inline const Tr greus     { u8"Greus",      u8"Graves",     u8"Boom" };
    inline const Tr calidesa  { u8"Calidesa",   u8"Calidez",    u8"Warmth" };
    inline const Tr brillantor{ u8"Brillantor", u8"Brillo",     u8"Brightness" };
    inline const Tr control   { u8"Control",    u8"Control",    u8"Control" };

    inline const Tr tCorreccio{ u8"Porta la presa cap al so d'una acústica ben gravada a l'estudi: treu la capsa, el nasal i les ressonàncies de la sala, i retorna el que falta. Prem ESCOLTA perquè l'aprengui.",
                                u8"Lleva la toma hacia el sonido de una acústica bien grabada en estudio: quita la caja, lo nasal y las resonancias de la sala, y devuelve lo que falta. Pulsa ESCUCHA para que lo aprenda.",
                                u8"Moves the take toward a well-recorded studio acoustic: removes boxiness, nasal tone and room resonances, and restores what's missing. Press LISTEN to learn the take." };
    inline const Tr tGreus    { u8"Doma el greu que retumba: actua sobretot quan una nota greu salta.",
                                u8"Doma el grave que retumba: actúa sobre todo cuando salta una nota grave.",
                                u8"Tames boom, mostly when a low note jumps out." };
    inline const Tr tCalidesa { u8"Cos i densitat: greu ample, una mica menys de vidre i saturació suau de cinta.",
                                u8"Cuerpo y densidad: grave amplio, un poco menos de cristal y saturación suave de cinta.",
                                u8"Body and density: broad lows, less glassiness and gentle tape saturation." };
    inline const Tr tBrillantor{ u8"Al mig, neutre. Cap a l'esquerra, més fosc i suau; cap a la dreta, presència, aire i un excitador que crea harmònics nous on una presa apagada no en té.",
                                u8"En el centro, neutro. A la izquierda, más oscuro y suave; a la derecha, presencia, aire y un excitador que crea armónicos nuevos donde una toma apagada no los tiene.",
                                u8"Centre is neutral. Left: darker and softer. Right: presence, air and an exciter that creates new harmonics on dull takes." };
    inline const Tr tControl  { u8"Iguala la dinàmica amb un compressor òptic i torna l'atac de la pua perquè no soni aixafat. Amb piezo, arrodoneix l'atac massa ràpid.",
                                u8"Iguala la dinámica con un compresor óptico y devuelve el ataque de la púa para que no suene aplastado. Con piezo, redondea el ataque demasiado rápido.",
                                u8"Evens dynamics with an opto compressor and restores pick attack. With piezo, rounds off the over-fast attack." };

    // Secundaris
    inline const Tr font      { u8"Gravada amb", u8"Grabada con", u8"Recorded with" };
    inline const Tr fMic      { u8"Micròfon",   u8"Micrófono",  u8"Microphone" };
    inline const Tr fPhone    { u8"Mòbil",      u8"Móvil",      u8"Phone" };
    inline const Tr fPiezo    { u8"Pastilla piezo", u8"Pastilla piezo", u8"Piezo pickup" };
    inline const Tr amplada   { u8"Amplada",    u8"Anchura",    u8"Width" };
    inline const Tr tAmplada  { u8"Obre una guitarra gravada en mono, sense perdre res quan s'escolta en mono.",
                                u8"Abre una guitarra grabada en mono, sin perder nada al escucharla en mono.",
                                u8"Widens a mono guitar with full mono compatibility." };
    inline const Tr tallaGreus{ u8"Talla greus", u8"Corte graves", u8"Low cut" };
    inline const Tr autoT     { u8"Auto",       u8"Auto",       u8"Auto" };
    inline const Tr brunzit   { u8"Brunzit",    u8"Zumbido",    u8"Hum" };
    inline const Tr no        { u8"No",         u8"No",         u8"Off" };
    inline const Tr mescla    { u8"Mescla",     u8"Mezcla",     u8"Mix" };
    inline const Tr sortida   { u8"Sortida",    u8"Salida",     u8"Output" };
    inline const Tr autog     { u8"Iguala volum", u8"Iguala volumen", u8"Match level" };
    inline const Tr tAutog    { u8"Amb i sense Fusta sona igual de fort, perquè el bypass no t'enganyi.",
                                u8"Con y sin Fusta suena igual de fuerte, para que el bypass no te engañe.",
                                u8"Same loudness with and without Fusta, so bypass doesn't fool you." };

    // Escolta
    inline const Tr escolta   { u8"ESCOLTA",    u8"ESCUCHA",    u8"LISTEN" };
    inline const Tr escoltant { u8"Escoltant… deixa sonar la guitarra", u8"Escuchando… deja sonar la guitarra", u8"Listening… let the guitar play" };
    inline const Tr prem      { u8"Prem ESCOLTA i reprodueix 12 s de la presa: Fusta l'analitza i ho ajusta tot.",
                                u8"Pulsa ESCUCHA y reproduce 12 s de la toma: Fusta la analiza y lo ajusta todo.",
                                u8"Press LISTEN and play 12 s of the take: Fusta analyses it and sets everything." };
    inline const Tr fet       { u8"Ajustat a aquesta presa. Retoca a gust.", u8"Ajustado a esta toma. Retoca a tu gusto.", u8"Tuned to this take. Tweak to taste." };
    inline const Tr aprenent  { u8"Aprenent la presa mentre sona…", u8"Aprendiendo la toma mientras suena…", u8"Learning the take as it plays…" };

    // Diagnòstic
    inline const Tr diag      { u8"QUÈ HI HA TROBAT", u8"QUÉ HA ENCONTRADO", u8"WHAT IT FOUND" };
    inline const Tr dBoom     { u8"Greu que retumba", u8"Grave que retumba", u8"Boomy low end" };
    inline const Tr dBox      { u8"So de capsa", u8"Sonido de caja", u8"Boxy tone" };
    inline const Tr dThin     { u8"Prima, li falta cos", u8"Delgada, le falta cuerpo", u8"Thin, lacks body" };
    inline const Tr dDull     { u8"Apagada, sense aire", u8"Apagada, sin aire", u8"Dull, no air" };
    inline const Tr dPres     { u8"Li falta presència", u8"Le falta presencia", u8"Lacks presence" };
    inline const Tr dPhone    { u8"Sembla gravada amb mòbil", u8"Parece grabada con móvil", u8"Sounds like a phone recording" };
    inline const Tr dPiezo    { u8"Sembla una pastilla piezo", u8"Parece una pastilla piezo", u8"Sounds like a piezo pickup" };
    inline const Tr dGood     { u8"La presa està prou bé: retocs suaus", u8"La toma está bastante bien: retoques suaves", u8"The take is fairly good: gentle touches" };

    inline const Tr curve     { u8"EL QUE FA FUSTA", u8"LO QUE HACE FUSTA", u8"WHAT FUSTA DOES" };
    inline const Tr legIn     { u8"Entrada", u8"Entrada", u8"Input" };
    inline const Tr legOut    { u8"Sortida", u8"Salida", u8"Output" };
    inline const Tr legEq     { u8"Correcció", u8"Corrección", u8"Correction" };
    inline const Tr legTam    { u8"Ressonància domada", u8"Resonancia domada", u8"Tamed resonance" };
    inline const Tr comp      { u8"Comp.", u8"Comp.", u8"Comp." };
}
} // namespace fusta
