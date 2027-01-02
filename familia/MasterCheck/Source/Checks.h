// Master Check — evaluacion "tema acabado"
#pragma once
#include "Analyzer.h"
#include "MCLang.h"
#include <vector>
#include <string>
#include <cstdio>

namespace mc
{
enum Status { Pending = 0, Good = 1, Warn = 2, Bad = 3 };

struct Targets { float lufs = -9.0f, ceiling = -1.0f; };

struct Check
{
    std::string name, value, note;
    Status status = Pending;
    std::string why;                 // que significa / por que importa
    std::vector<std::string> tips;   // como arreglarlo
};

struct Evaluation
{
    std::vector<Check> checks;
    Status overall = Pending;
    std::string verdict, verdictNote;
    float macroDev[kNumMacro] {};   // vs referencia (o vs guia si no hay)
    bool vsReference = false;
};

inline std::string mmss (double t)
{
    char buf[16];
    const int s = (int) std::lround (std::max (0.0, t));
    std::snprintf (buf, sizeof (buf), "%d:%02d", s / 60, s % 60);
    return buf;
}
template <size_t N>
inline std::string timeList (const std::array<float, N>& t, int n, int maxShow = 5)
{
    std::string r;
    for (int i = 0; i < n && i < maxShow; ++i) r += (i ? ", " : "") + mmss (t[(size_t) i]);
    if (n > maxShow) r += "...";
    return r;
}

inline std::string fmt (const char* f, double a = 0, double b = 0, double c = 0)
{
    char buf[400];
    std::snprintf (buf, sizeof (buf), f, a, b, c);
    return buf;
}


// Consejos por punto (solo se rellenan cuando hay algo que mirar)
inline void addAdvice (Evaluation& ev, const Results& r, const Reference& ref, const Targets& t)
{
    auto& c = ev.checks;
    auto tips = [] (Check& ch, std::string why, std::vector<std::string> v) { ch.why = std::move (why); ch.tips = std::move (v); };

    // 0 Loudness
    if (c[0].status == Warn || c[0].status == Bad)
    {
        const double d = r.integrated - t.lufs;
        if (d > 0)
            tips (c[0], fmt (T("El máster está %.1f LU más fuerte que tu objetivo. Ojo: Spotify, YouTube y compañía lo van a bajar igual, así que ese volumen extra solo te cuesta pegada."), d),
                  { fmt (T("Baja %.1f dB la ganancia de entrada del limitador (o lo que empuje antes de él)."), d),
                    T("Compara antes/después igualando volumen: casi siempre suena mejor con 1-2 dB menos de limitación."),
                    T("Si el objetivo es de otro estilo, cambia el preset de objetivo arriba.") });
        else
            tips (c[0], fmt (T("Te faltan %.1f LU para el objetivo."), -d),
                  { T("Sube la entrada del limitador de 0,5 en 0,5 dB vigilando el PLR y los recortes."),
                    T("Si al subir se aplasta enseguida, gana loudness antes del limitador: compresión de bus suave (1-2 dB), saturación, o un clipper suave que se coma los picos del bombo y la caja."),
                    T("Los picos más altos suelen venir de bombo y caja: controlarlos en la mezcla da más loudness limpio que hacerlo en el máster.") });
    }
    // 1 True peak
    if (c[1].status == Warn || c[1].status == Bad)
        tips (c[1], T("Los picos reales (entre muestras) superan tu techo. Al convertir a MP3/AAC en las plataformas pueden convertirse en distorsión."),
              { T("Activa el modo True Peak del limitador (en Pro-L 2: botón True Peak) y sube su oversampling a 4x o más."),
                fmt (T("Baja el techo (output/ceiling) del limitador a %.1f dBTP."), t.ceiling - 0.2),
                T("Comprueba que no hay nada DESPUÉS del limitador que sume ganancia (plugins de color, fader del Stereo Out por encima de 0)."),
                T("Si el problema son agudos muy picudos (platos, eses), contrólalos antes con de-esser o EQ dinámica.") });
    // 2 Recortes
    if (c[2].status == Warn || c[2].status == Bad)
    {
        std::vector<std::string> v;
        if (r.overSamples > 0)
            v.push_back (T("Hay muestras por encima de 0 dBFS: algo detrás del limitador está subiendo nivel. El limitador tiene que ser lo último de la cadena (Master Check aparte) y el fader del Stereo Out a 0 dB."));
        else if (r.truePeakOvers > 0)
            v.push_back (T("Hay picos entre muestras por encima de 0 dBTP: activa el modo True Peak del limitador y baja su techo."));
        v.push_back (T("Busca clippers, saturadores en modo duro o el input de algún plugin muy alto. Desactívalos de uno en uno y mira si el contador baja (dale a Reset entre pruebas)."));
        if (r.clipTimesCount > 0)
            v.push_back (T("Los primeros recortes están en ") + timeList (r.clipTimes, r.clipTimesCount, 8) + T(" (carril 'Clip' de la línea de tiempo)."));
        v.push_back (T("Mira en la gráfica de loudness dónde está lo más fuerte: los recortes suelen estar en los estribillos y finales."));
        v.push_back (T("Si usas un clipper a propósito, que trabaje 1-2 dB como mucho y compara en bypass a igual volumen."));
        tips (c[2], T("Se han detectado tramos donde la forma de onda queda plana: eso es recorte duro y suele oírse como distorsión o pérdida de pegada en los golpes."), v);
    }
    // 3 PLR
    if (c[3].status == Warn || c[3].status == Bad)
        tips (c[3], fmt (T("Solo hay %.1f dB entre los picos y el loudness medio: los transitorios (bombo, caja, ataques) están muy aplastados."), r.plr),
              { T("Baja 1-2 dB la entrada del limitador. Si reduce más de 3-4 dB en los golpes, está trabajando demasiado."),
                T("Reparte el trabajo: clipper suave antes del limitador, o compresión de bus lenta para que el limitador no lo haga todo."),
                T("Prueba un modo/estilo de limitador más transparente y un release más largo."),
                T("Controla los transitorios en la mezcla (bus de batería) en lugar de en el máster.") });
    // 4 LRA
    if (c[4].status == Warn || c[4].status == Bad)
        tips (c[4], T("Todo el tema está prácticamente al mismo volumen: estrofas y estribillos no se diferencian y el oído se cansa antes."),
              { T("Automatiza: estrofas 1-2 dB más bajas que los estribillos (en la mezcla, no en el máster)."),
                T("Revisa si la compresión de bus del máster está aplanando las secciones; mejor comprimir en los grupos."),
                T("En electrónica y club un LRA bajo puede ser intencionado: si es así, ignoralo.") });
    // 5 Graves en mono
    if (c[5].status == Warn || c[5].status == Bad)
        tips (c[5], T("Hay información estéreo (o desfasada) por debajo de 150 Hz. En mono, en clubs y en muchos altavoces el grave pierde fuerza o cambia."),
              { T("Pon un EQ en modo M/S y quita el Side por debajo de 100-150 Hz (Pro-Q: banda en modo Side con low cut)."),
                T("Busca reverbs, chorus o wideners en bajo, bombo o pads con mucho grave."),
                T("Bajos de sinte con unison/detune: monoriza el sub con un plugin de mono por debajo de ~120 Hz."),
                T("Bajo grabado con dos micros (o DI + micro): revisa la alineación de fase entre ellos.") });
    // 6 Correlacion
    if (c[6].status == Warn || c[6].status == Bad)
        tips (c[6], fmt (T("La correlación media es %.2f y en algún momento baja a %.2f. Cuanto más cerca de 0 o negativa, más riesgo de que cosas desaparezcan en mono."), r.corrLong, r.corrMin),
              { T("Escucha en mono para encontrar el culpable (en Logic: Direction Mixer en el Stereo Out, o el botón Mono de Logic)."),
                T("Sospechosos habituales: wideners, efecto Haas, chorus extremos, reverbs muy anchas y doblajes de guitarra/voz."),
                T("Comprueba la polaridad de pistas multimicro (batería, bajo, guitarras con dos micros)."),
                T("Reduce el ancho solo en la banda conflictiva con un imager multibanda en vez de estrechar todo.") });
    // 7 Mono
    if (c[7].status == Warn || c[7].status == Bad)
        tips (c[7], T("Al sumar a mono se pierde mucho nivel en una banda: lo que suena en esa zona está en contrafase entre izquierda y derecha."),
              { T("Busca efectos estéreo o doblajes que trabajen en esa banda y bájales el ancho."),
                T("Dobles de guitarra: que sean tomas distintas, no la misma toma desplazada unos milisegundos (eso crea filtro peine)."),
                T("Un imager multibanda te deja estrechar solo esa zona."),
                T("Comprueba la barra de 'Anchura por banda': la que sale en rojo es la culpable.") });
    // 8 Balance tonal
    if (c[8].status == Warn || c[8].status == Bad)
    {
        const char* exc[kNumMacro] = {
            T("Sobra sub: filtra paso alto en pistas que no necesitan sub y controla el sub del bajo/808 con EQ dinámica en 30-60 Hz."),
            T("Sobran graves (60-200): bombo y bajo se pisan. Sidechain del bajo al bombo o EQ complementaria (cada uno su frecuencia)."),
            T("Sobra medio-grave (200-500): barro. Recorta en guitarras, pianos, coros y reverbs, no en el máster."),
            T("Sobran medios (500-2k): suena nasal o a cartón. Revisa guitarras y voces en 800-1,5k."),
            T("Sobran medio-agudos (2-5k): dureza y fatiga. EQ dinámica o un supresor de resonancias (tipo Soothe) en grupos o máster, con poca cantidad."),
            T("Sobra presencia (5-10k): eses y platos agresivos. De-esser en voces y EQ dinámica en 6-9 kHz."),
            T("Sobra aire (10-20k): brillo excesivo o siseo. Shelf suave hacia abajo a partir de 12 kHz.") };
        const char* lack[kNumMacro] = {
            T("Falta sub: sube el sub del bajo/bombo o añade saturación en graves para que se oigan también en altavoces pequeños."),
            T("Faltan graves: cuerpo de bajo y bombo. Low shelf suave (+1 dB) en el máster o refuerzo en los grupos."),
            T("Falta medio-grave: suena delgado. Quizá demasiados recortes en 250-400 Hz en mezcla."),
            T("Faltan medios: mezcla en 'sonrisa', voces y guitarras pierden cuerpo y presencia."),
            T("Faltan medio-agudos: poca definición e inteligibilidad. Sube presencia en voz y guitarras (2-4 kHz) con cuidado."),
            T("Falta presencia: suena apagado. Shelf suave desde 5 kHz o realza la voz."),
            T("Falta aire: shelf suave de +1-2 dB en 12-16 kHz o un excitador muy sutil.") };
        std::vector<std::string> v;
        if (ref.valid)
        {
            for (int m = 0; m < kNumMacro; ++m)
                if (std::abs (ev.macroDev[m]) > 2.0f)
                    v.push_back (fmt (T("%+.1f dB vs ref. "), ev.macroDev[m]) + (ev.macroDev[m] > 0 ? exc[m] : lack[m]));
            v.push_back (T("Si la diferencia es de más de 3 dB, arréglalo en la mezcla: en el máster los cambios grandes afectan a todo."));
            v.push_back (T("Asegúrate de que la referencia es del mismo estilo y de la misma época: el balance cambia mucho entre géneros."));
            tips (c[8], T("Tu balance de frecuencias se aleja de la referencia en estas zonas:"), v);
        }
        else
        {
            const float tilt = r.tiltPerOct - (float) kGuideSlopeBand;
            v.push_back (tilt > 0 ? T("Prueba un tilt EQ suave hacia oscuro (-0,5 a -1 dB/oct) o revisa medio-agudos y presencia.")
                                  : T("Prueba un tilt EQ suave hacia brillante o un shelf de agudos; revisa si sobran medio-graves."));
            v.push_back (T("Carga una referencia del mismo estilo con 'Cargar ref...': la guía genérica es solo orientativa."));
            tips (c[8], tilt > 0 ? T("El tema tiene una pendiente espectral más brillante que la de una mezcla típica.")
                                 : T("El tema tiene una pendiente espectral más oscura que la de una mezcla típica."), v);
        }
    }

    // 10 Eses / platos
    if (c.size() > 10 && (c[10].status == Warn || c[10].status == Bad))
        tips (c[10], T("Hay momentos en los que la zona de 5-9 kHz salta muy por encima de lo normal en el tema: eses de la voz, charles o platos que pinchan. En auriculares y en MP3 se nota mucho."),
              { T("Escucha los momentos marcados en la línea de tiempo (carril 'Eses'): son ") + timeList (r.sibTimes, r.sibTimesCount, 8) + ".",
                T("Si son las eses: de-esser en cada voz (5-8 kHz) antes de la compresión, o dibuja la ganancia de las eses más fuertes."),
                T("Si coinciden eses y charles: baja el charles en 6-9 kHz con EQ dinámica activada por la voz (sidechain), así ceden cuando canta."),
                T("Reverbs y delays de voz: un de-esser o low-pass en el envío evita que las eses se multipliquen."),
                T("En el máster, un supresor de resonancias (tipo Soothe) en 5-10 kHz con poca cantidad suaviza lo que quede.") });
    // 11 Inicio y final
    if (c.size() > 11 && (c[11].status == Warn || c[11].status == Bad))
    {
        std::vector<std::string> v;
        if (r.clickEvents + r.cutEvents > 0)
        {
            v.push_back (T("Hay saltos bruscos entre silencio y sonido en ") + timeList (r.cutTimes, r.cutTimesCount, 8) + T(": suenan como clic."));
            v.push_back (T("Pon fades de unos milisegundos en los bordes de esas regiones (en Logic, herramienta de fundido o el parámetro Fade In/Out de la región)."));
            v.push_back (T("Si es un sample o una pista que empieza cortada, recórtala en un paso por cero o con fundido."));
        }
        if (r.headSilence > 2.0f)
            v.push_back (fmt (T("El sonido empieza a los %.1f s de dar al Play. Para entregar, deja unos 0,3-0,5 s de silencio antes del primer golpe."), r.headSilence));
        if (r.songEnded && r.integratedValid && r.endMomentary > r.integrated - 12.0f)
        {
            v.push_back (T("El tema termina a mucho volumen y se corta. Si no es intencionado, haz un fade out o deja respirar la cola de la reverb."));
            v.push_back (T("Después del último sonido, deja 1-2 s de silencio en el bounce para que no se coma la cola."));
        }
        tips (c[11], T("El principio y el final son lo primero que nota quien escucha (y lo que más se oye en los cortes de las playlists)."), v);
    }
    // 9 DC
    if (c[9].status == Warn || c[9].status == Bad)
        tips (c[9], T("La onda no está centrada en cero. Resta margen al limitador y puede provocar clics en cortes y fundidos."),
              { T("Filtro paso alto a 10-20 Hz en el máster (o en la pista que lo genera)."),
                T("Suele venir de algun sample, sinte o plugin de saturación asimétrica: búscalo con Master Check en las pistas sueltas.") });
}

inline Evaluation evaluate (const Results& r, const Reference& ref, const Targets& t)
{
    Evaluation ev;
    const bool enough = r.measuredSeconds >= 30.0 && r.integratedValid;

    // --- 1. Loudness integrada
    {
        Check c { T("Loudness integrada"), "", "", Pending, {}, {} };
        if (! r.integratedValid) { c.value = "--"; c.note = T("Dale al Play"); }
        else
        {
            const double d = r.integrated - t.lufs;
            c.value = fmt ("%.1f LUFS", r.integrated);
            if (! enough) c.note = fmt (T("Midiendo... (%.0f s, mínimo 30 s)"), r.measuredSeconds);
            else
            {
                c.status = std::abs (d) <= 1.0 ? Good : (std::abs (d) <= 2.0 ? Warn : Bad);
                c.note = std::abs (d) < 0.3 ? fmt (T("Clavado al objetivo (%.1f)"), t.lufs)
                       : d > 0 ? fmt (T("%.1f LU por encima del objetivo (%.1f)"), d, t.lufs)
                               : fmt (T("Faltan %.1f LU para el objetivo (%.1f)"), -d, t.lufs);
            }
        }
        ev.checks.push_back (c);
    }
    // --- 2. True peak
    {
        Check c { "True peak", "", "", Pending, {}, {} };
        if (r.truePeakMax <= kSilence + 1) c.value = "--";
        else
        {
            c.value = fmt ("%.2f dBTP", r.truePeakMax);
            const double d = r.truePeakMax - t.ceiling;
            c.status = d <= 0.05 ? Good : (d <= 0.5 ? Warn : Bad);
            if (c.status == Good)
            {
                c.note = fmt (T("Por debajo del techo (%.1f dBTP)"), t.ceiling);
                if (r.integratedValid && r.integrated > -14 && r.truePeakMax > -2)
                    c.note = T("OK. Para masters > -14 LUFS, Spotify sugiere -2 dBTP");
            }
            else c.note = fmt (T("Supera el techo en %.2f dB"), d);
        }
        ev.checks.push_back (c);
    }
    // --- 3. Recortes
    {
        Check c { T("Recortes / overs"), "", "", Pending, {}, {} };
        if (r.measuredSeconds < 1) c.value = "--";
        else
        {
            c.value = fmt (T("%.0f recortes"), r.clipEvents);
            if (r.overSamples > 0 || r.truePeakOvers > 0)
            {
                c.status = Bad;
                c.note = fmt (T("%.0f muestras > 0 dBFS, %.0f overs intersample"), r.overSamples, r.truePeakOvers);
            }
            else if (r.clipEvents == 0) { c.status = Good; c.note = T("Sin recortes duros detectados"); }
            else if (r.clipEvents < 20) { c.status = Warn; c.note = T("Algún tramo plano: clipper o limitador al limite"); }
            else { c.status = Bad; c.note = T("Forma de onda recortada: posible distorsión audible"); }
            if (r.clipEvents > 0 && r.clipTimesCount > 0) c.note += " (" + timeList (r.clipTimes, r.clipTimesCount, 3) + ")";
        }
        ev.checks.push_back (c);
    }
    // --- 4. PLR
    {
        Check c { T("Dinámica (PLR)"), "", "", Pending, {}, {} };
        if (! enough) c.value = "--";
        else
        {
            c.value = fmt ("%.1f dB", r.plr);
            c.status = r.plr >= 8 ? Good : (r.plr >= 6 ? Warn : Bad);
            c.note = r.plr >= 8 ? T("Transitorios con aire") : (r.plr >= 6 ? T("Apretado: vigila que la pegada no se pierda") : T("Muy aplastado: afloja el limitador"));
            if (ref.valid) c.note += fmt (" (ref %.1f)", ref.plr);
        }
        ev.checks.push_back (c);
    }
    // --- 5. LRA
    {
        Check c { T("Rango (LRA)"), "", "", Pending, {}, {} };
        if (! enough) c.value = "--";
        else
        {
            c.value = fmt ("%.1f LU", r.lra);
            c.status = r.lra >= 2.5 ? Good : Warn;
            c.note = r.lra >= 2.5 ? T("Hay contraste entre secciones") : T("Muy plano: estrofas y estribillos suenan igual de fuertes");
            if (ref.valid) c.note += fmt (" (ref %.1f)", ref.lra);
        }
        ev.checks.push_back (c);
    }
    // --- 6. Graves en mono
    {
        Check c { T("Graves en mono (<150 Hz)"), "", "", Pending, {}, {} };
        if (r.measuredSeconds < 3) c.value = "--";
        else
        {
            c.value = fmt ("corr %.2f", r.corrLowLong);
            if (r.corrLowLong >= 0.9 && r.sideLowDb <= -12) { c.status = Good; c.note = T("Bombo y bajo centrados"); }
            else if (r.corrLowLong >= 0.7) { c.status = Warn; c.note = fmt (T("Algo de estéreo en graves (side %.0f dB)"), r.sideLowDb); }
            else { c.status = Bad; c.note = T("Graves abiertos o desfasados: monoriza por debajo de ~120 Hz"); }
        }
        ev.checks.push_back (c);
    }
    // --- 7. Correlacion / fase
    {
        Check c { T("Correlación / fase"), "", "", Pending, {}, {} };
        if (r.measuredSeconds < 3) c.value = "--";
        else
        {
            c.value = fmt ("%.2f (min %.2f)", r.corrLong, r.corrMin);
            if (r.corrLong >= 0.25 && r.fracNegative < 0.02) { c.status = Good; c.note = T("Imagen estable"); }
            else if (r.corrLong >= 0.0 && r.fracNegative < 0.10) { c.status = Warn; c.note = fmt (T("Muy abierto; %.0f%% del tiempo en fase negativa"), r.fracNegative * 100); }
            else { c.status = Bad; c.note = T("Problemas de fase: revisa wideners, doblajes y reverbs"); }
        }
        ev.checks.push_back (c);
    }
    // --- 8. Compatibilidad mono
    {
        Check c { T("Compatibilidad mono"), "", "", Pending, {}, {} };
        if (! r.spectrumValid) c.value = "--";
        else
        {
            int worst = 1;
            for (int m = 1; m <= 5; ++m) if (r.monoLossMacro[m] < r.monoLossMacro[worst]) worst = m;
            const float l = r.monoLossMacro[worst];
            c.value = fmt ("%.1f dB", l);
            c.status = l > -3.5f ? Good : (l > -6.0f ? Warn : Bad);
            c.note = c.status == Good ? T("Aguanta bien en mono")
                                      : std::string (T("En mono se hunden los ")) + T (macroName (worst)) + " (" + macroRange (worst) + " Hz)";
        }
        ev.checks.push_back (c);
    }
    // --- 9. Balance tonal
    {
        Check c { T("Balance tonal"), "", "", Pending, {}, {} };
        if (r.spectrumValid)
        {
            float guide[kNumBands];
            guideCurve (guide);
            const float* target = ref.valid ? ref.bandsDb : guide;
            ev.vsReference = ref.valid;
            for (int m = 0; m < kNumMacro; ++m)
            {
                double s = 0; int n = 0;
                for (int b = 0; b < kNumBands; ++b) if (macroOfBand (b) == m) { s += r.bandsDb[b] - target[b]; ++n; }
                ev.macroDev[m] = (float) (s / std::max (1, n));
            }
            if (ref.valid)
            {
                int worst = 0;
                for (int m = 0; m < kNumMacro; ++m) if (std::abs (ev.macroDev[m]) > std::abs (ev.macroDev[worst])) worst = m;
                const float d = ev.macroDev[worst];
                c.value = fmt ("max %+.1f dB", d);
                c.status = std::abs (d) <= 2 ? Good : (std::abs (d) <= 4 ? Warn : Bad);
                c.note = c.status == Good ? T("Muy cerca de la referencia")
                                          : std::string (d > 0 ? T("Sobran ") : T("Faltan ")) + T (macroName (worst)) + fmt (" (%+.1f dB vs ref)", d);
            }
            else
            {
                const float tilt = r.tiltPerOct - (float) kGuideSlopeBand;
                c.value = fmt ("%+.1f dB/oct", tilt);
                c.status = std::abs (tilt) <= 1.0f ? Good : (std::abs (tilt) <= 2.0f ? Warn : Bad);
                c.note = c.status == Good ? T("Pendiente sana (guía genérica; carga una ref)")
                                          : (tilt > 0 ? T("Más brillante que la guía") : T("Más oscuro que la guía")) + std::string (T(" - carga una ref"));
            }
        }
        else c.value = "--";
        ev.checks.push_back (c);
    }
    // --- 10. DC
    {
        Check c { "DC offset", "", "", Pending, {}, {} };
        if (r.measuredSeconds < 3) c.value = "--";
        else
        {
            const float d = std::max (std::abs (r.dcOffset[0]), std::abs (r.dcOffset[1]));
            c.value = d > 1e-6f ? fmt ("%.0f dB", 20 * std::log10 (d)) : "-inf";
            c.status = d < 0.0005f ? Good : (d < 0.005f ? Warn : Bad);
            c.note = c.status == Good ? T("Limpio") : T("Hay DC: pon un filtro paso alto suave (5-10 Hz)");
        }
        ev.checks.push_back (c);
    }


    // --- 11. Eses / platos
    {
        Check c { T("Eses / platos"), "", "", Pending, {}, {} };
        if (! enough || r.sibValidBlocks < 50) c.value = "--";
        else
        {
            c.value = fmt (T("%.0f picos"), r.sibSpikes);
            c.status = r.sibSpikeFrac < 0.015f ? Good : (r.sibSpikeFrac < 0.04f ? Warn : Bad);
            c.note = c.status == Good ? T("Agudos controlados")
                                      : T("Picos de 5-9 kHz en ") + timeList (r.sibTimes, r.sibTimesCount, 4);
        }
        ev.checks.push_back (c);
    }
    // --- 12. Inicio y final
    {
        Check c { T("Inicio y final"), "", "", Pending, {}, {} };
        if (! r.soundStarted) c.value = "--";
        else
        {
            c.value = fmt (T("inicio %.1f s"), r.headSilence);
            const bool cuts = (r.clickEvents + r.cutEvents) > 0;
            const bool dry = r.songEnded && r.integratedValid && r.endMomentary > r.integrated - 12.0f;
            if (cuts) { c.status = Bad; c.note = T("Corte o clic en ") + timeList (r.cutTimes, r.cutTimesCount, 4); }
            else if (r.headSilence > 2.0f) { c.status = Warn; c.note = T("Mucho silencio antes de empezar"); }
            else if (dry) { c.status = Warn; c.note = T("Termina en seco (¿intencionado?)"); }
            else
            {
                c.status = Good;
                c.note = r.songEnded ? fmt (T("Arranque y final limpios (cola %.1f s)"), r.tailSilence)
                                     : T("Arranque limpio. Para el final, deja sonar hasta el silencio");
            }
        }
        ev.checks.push_back (c);
    }

    addAdvice (ev, r, ref, t);

    // --- Veredicto
    int pending = 0, warn = 0, bad = 0;
    for (auto& c : ev.checks) { if (c.status == Pending) ++pending; if (c.status == Warn) ++warn; if (c.status == Bad) ++bad; }
    if (! enough) { ev.overall = Pending; ev.verdict = T("MIDIENDO"); ev.verdictNote = T("Reproduce el tema entero desde el principio"); }
    else if (bad > 0) { ev.overall = Bad; ev.verdict = T("REVISAR"); ev.verdictNote = fmt (T("%.0f punto(s) en rojo"), bad); }
    else if (warn > 0) { ev.overall = Warn; ev.verdict = T("CASI LISTO"); ev.verdictNote = fmt (T("%.0f aviso(s) que mirar"), warn); }
    else { ev.overall = Good; ev.verdict = T("LISTO PARA ENTREGAR"); ev.verdictNote = T("Todo en verde"); }
    return ev;
}

struct Platform { const char* name; float level; };
inline const Platform* platforms (int& n)
{
    static const Platform p[] = { { "Spotify", -14 }, { "YouTube", -14 }, { "Apple Music", -16 },
                                  { "Tidal", -14 }, { "Amazon Music", -14 }, { "Deezer", -15 } };
    n = 6;
    return p;
}
} // namespace mc
