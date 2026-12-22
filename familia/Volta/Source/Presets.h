#pragma once
#include <vector>
#include <string>
#include "Spaces.h"

namespace volta
{

struct PresetVals
{
    float predelay = 20.0f, durada = 1.0f, mida = 1.0f, porta = 0.0f;
    float spkX = -1.0f, spkY = -1.0f, micX = -1.0f, micY = -1.0f;   // -1 = posició per defecte de la cambra
    int   altaveu = 2, micro = 1;
    float cinta = 0.3f, wow = 0.2f, valvula = 0.3f;
    float greus = 0.0f, aguts = 0.0f, edat = 0.25f;
    bool  ambient = false;
    float ress = 0.5f;
    int   nota = -1;                                                  // -1 = nota per defecte de la cambra
    float mix = 30.0f, sortida = 0.0f;
};

struct Preset
{
    std::string name[3];   // nom complet (ca, es, en): "El Bufador · Llevant al Bufador", "El Bufador · Veu"
    std::string item[3];   // nom curt dins del submenú de la cambra: "★ Llevant al Bufador", "Veu"
    int sala = 0;
    PresetVals v;
    bool featured = false;
};

inline const std::vector<Preset>& getPresets()
{
    static const std::vector<Preset> presets = []
    {
        std::vector<Preset> list;
        auto feat = [&list] (const char* ca, const char* es, const char* en, int sala, PresetVals v)
        {
            Preset p; p.item[0] = ca; p.item[1] = es; p.item[2] = en; p.sala = sala; p.v = v; p.featured = true;
            list.push_back (p);
        };

        // ── Inici
        feat ("Inici", "Inicio", "Init", 9, {});

        // ── Destacats
        feat ("Llevant al Bufador", "Levante en el Bufador", "Easterly at the Blowhole", 0,
              { .predelay = 25, .durada = 1.2f, .porta = 0.35f, .altaveu = 2, .micro = 0, .cinta = 0.35f, .wow = 0.3f,
                .valvula = 0.35f, .greus = -2, .edat = 0.55f, .ambient = true, .ress = 1.0f, .mix = 35 });
        feat ("Papa Luna", "Papa Luna", "Papa Luna", 1,
              { .predelay = 35, .durada = 1.3f, .porta = 0.5f, .micro = 1, .cinta = 0.4f, .valvula = 0.4f,
                .greus = -2, .aguts = -1, .edat = 0.5f, .mix = 32 });
        feat ("Repic de Festa", "Repique de Fiesta", "Festival Bell Peal", 2,
              { .predelay = 15, .durada = 1.2f, .porta = 0.25f, .altaveu = 1, .micro = 2, .cinta = 0.3f,
                .edat = 0.3f, .ress = 1.0f, .nota = 7, .mix = 30 });
        feat ("Barques al Port", "Barcas en el Puerto", "Boats in the Harbour", 3,
              { .predelay = 10, .durada = 1.0f, .porta = 0.3f, .micro = 0, .cinta = 0.3f, .wow = 0.35f,
                .edat = 0.45f, .ambient = true, .mix = 30 });
        feat ("Matinada a Irta", "Madrugada en Irta", "Dawn at Irta", 4,
              { .predelay = 30, .durada = 1.2f, .porta = 0.7f, .micro = 0, .cinta = 0.25f, .wow = 0.3f,
                .aguts = -2, .edat = 0.4f, .ambient = true, .mix = 38 });
        feat ("Cor de Morella", "Coro de Morella", "Morella Choir", 5,
              { .predelay = 40, .durada = 1.15f, .porta = 0.3f, .micro = 1, .cinta = 0.2f, .valvula = 0.25f,
                .greus = -3, .edat = 0.2f, .mix = 35 });
        feat ("Mans de Pagès", "Manos de Labrador", "Farmer's Hands", 6,
              { .predelay = 5, .durada = 1.0f, .altaveu = 1, .micro = 2, .cinta = 0.55f, .valvula = 0.5f,
                .greus = -2, .aguts = 1, .edat = 0.35f, .mix = 25 });
        feat ("Ombra de les Oliveres", "Sombra de los Olivos", "Olive Tree Shade", 7,
              { .predelay = 12, .porta = 0.4f, .micro = 0, .edat = 0.3f, .ambient = true, .mix = 30 });
        feat ("Eco Rupestre", "Eco Rupestre", "Cave Painting Echo", 8,
              { .predelay = 0, .durada = 1.2f, .porta = 0.5f, .micro = 0, .cinta = 0.4f, .wow = 0.3f,
                .edat = 0.45f, .mix = 30 });
        feat ("Cantautor a la Barraca", "Cantautor en la Barraca", "Songwriter in the Barraca", 9,
              { .predelay = 8, .durada = 1.0f, .altaveu = 2, .micro = 0, .cinta = 0.35f, .valvula = 0.35f,
                .greus = -1, .edat = 0.3f, .mix = 20 });
        feat ("Sol de l'Horta", "Sol de la Huerta", "Orchard Sun", 10,
              { .predelay = 10, .porta = 0.25f, .micro = 1, .aguts = 2, .edat = 0.15f, .ambient = true, .mix = 28 });
        feat ("Albada a l'Albufera", "Alba en la Albufera", "Dawn on the Albufera", 11,
              { .predelay = 20, .durada = 1.3f, .porta = 0.2f, .micro = 0, .cinta = 0.3f, .wow = 0.5f,
                .edat = 0.5f, .ambient = true, .mix = 35 });
        feat ("Pansa al Sol", "Pasas al Sol", "Raisins in the Sun", 12,
              { .predelay = 6, .altaveu = 1, .micro = 2, .cinta = 0.45f, .valvula = 0.4f, .edat = 0.3f, .mix = 28 });
        feat ("Micalet a Mitjanit", "Micalet a Medianoche", "Micalet at Midnight", 14,
              { .predelay = 25, .durada = 1.2f, .porta = 0.5f, .micro = 1, .edat = 0.4f, .ress = 0.9f, .mix = 35 });
        feat ("Mercat de Dissabte", "Mercado de Sábado", "Saturday Market", 15,
              { .predelay = 15, .durada = 0.6f, .altaveu = 1, .micro = 2, .cinta = 0.4f, .edat = 0.3f, .mix = 28 });
        feat ("Misteri", "Misteri", "Misteri", 16,
              { .predelay = 45, .durada = 1.0f, .porta = 0.45f, .micro = 1, .cinta = 0.2f, .valvula = 0.2f,
                .greus = -3, .edat = 0.15f, .mix = 40 });
        feat ("Riu de Fosc", "Río de Oscuridad", "River of Darkness", 17,
              { .predelay = 30, .durada = 1.3f, .porta = 0.6f, .micro = 0, .wow = 0.35f, .aguts = -3,
                .edat = 0.45f, .ambient = true, .ress = 0.8f, .mix = 40 });
        feat ("Neu de Mariola", "Nieve de Mariola", "Mariola Snow", 18,
              { .predelay = 20, .durada = 1.1f, .micro = 0, .cinta = 0.3f, .edat = 0.4f, .ress = 0.85f, .mix = 32 });
        feat ("Fossar de les Moreres", "Fossar de les Moreres", "Fossar de les Moreres", 19,
              { .predelay = 35, .durada = 1.0f, .porta = 0.6f, .micro = 1, .greus = -2, .edat = 0.2f, .mix = 35 });
        feat ("Taüll", "Taüll", "Taüll", 20,
              { .predelay = 25, .durada = 1.1f, .porta = 0.4f, .micro = 0, .cinta = 0.3f, .edat = 0.35f, .mix = 32 });
        feat ("Caixa a les Golfes", "Caja en las Golfas", "Snare in the Attic", 21,
              { .predelay = 0, .durada = 0.8f, .altaveu = 1, .micro = 2, .cinta = 0.6f, .valvula = 0.55f,
                .greus = -4, .aguts = 1, .edat = 0.3f, .mix = 28 });
        feat ("Ràdio de 1955", "Radio de 1955", "1955 Radio", 22,
              { .predelay = 30, .durada = 0.9f, .altaveu = 0, .micro = 0, .cinta = 0.7f, .wow = 0.45f, .valvula = 0.6f,
                .edat = 0.8f, .mix = 35 });
        feat ("Platea Modernista", "Platea Modernista", "Modernista Stalls", 23,
              { .predelay = 22, .porta = 0.2f, .micro = 1, .greus = -1, .edat = 0.1f, .mix = 30 });
        feat ("Eco del Canigó", "Eco del Canigó", "Canigó Echo", 24,
              { .predelay = 0, .porta = 0.5f, .micro = 0, .cinta = 0.3f, .wow = 0.25f, .edat = 0.35f, .ambient = true, .mix = 32 });
        feat ("Gòtic Infinit", "Gótico Infinito", "Endless Gothic", 25,
              { .predelay = 60, .durada = 1.3f, .porta = 0.4f, .micro = 1, .greus = -3, .aguts = -1, .edat = 0.2f, .mix = 45 });
        feat ("Concert al Llac", "Concierto en el Lago", "Concert on the Lake", 26,
              { .predelay = 40, .durada = 1.3f, .porta = 0.8f, .micro = 0, .wow = 0.3f, .edat = 0.35f, .ambient = true, .mix = 42 });
        feat ("Pedra Antiga", "Piedra Antigua", "Ancient Stone", 27,
              { .predelay = 3, .altaveu = 0, .micro = 2, .cinta = 0.5f, .valvula = 0.5f, .edat = 0.6f, .mix = 25 });
        feat ("Ones de Neptú", "Olas de Neptuno", "Neptune's Waves", 28,
              { .predelay = 30, .durada = 1.2f, .porta = 0.3f, .micro = 0, .wow = 0.3f, .edat = 0.45f,
                .ambient = true, .ress = 1.0f, .mix = 38 });


        // ── Destacats de les cambres noves (1.2)
        feat ("Romeria de Sant Gregori", "Romería de San Gregorio", "Saint Gregory Pilgrimage", 29,
              { .predelay = 15, .micro = 1, .cinta = 0.3f, .edat = 0.3f, .mix = 28 });
        feat ("Vespres a Vinaròs", "Vísperas en Vinaròs", "Vespers in Vinaròs", 30,
              { .predelay = 40, .durada = 1.1f, .porta = 0.3f, .micro = 1, .greus = -2, .edat = 0.2f, .ress = 0.7f, .mix = 35 });
        feat ("Pedra de Godall", "Piedra de Godall", "Godall Stone", 31,
              { .predelay = 20, .micro = 0, .cinta = 0.35f, .edat = 0.35f, .mix = 30 });
        feat ("Silenci de la Valldigna", "Silencio de la Valldigna", "Valldigna Silence", 32,
              { .predelay = 45, .durada = 1.15f, .porta = 0.4f, .micro = 1, .greus = -3, .edat = 0.15f, .mix = 38 });
        feat ("Gota a l'Aljub", "Gota en el Aljibe", "Drop in the Cistern", 33,
              { .predelay = 5, .porta = 0.2f, .micro = 0, .cinta = 0.4f, .wow = 0.3f, .edat = 0.45f, .ambient = true, .ress = 0.9f, .mix = 32 });
        feat ("Nit d'Estrena", "Noche de Estreno", "Opening Night", 34,
              { .predelay = 18, .micro = 1, .edat = 0.05f, .mix = 26 });
        feat ("Dins de l'Ull", "Dentro del Ojo", "Inside the Eye", 35,
              { .predelay = 10, .durada = 1.2f, .micro = 0, .wow = 0.25f, .edat = 0.2f, .mix = 34 });
        feat ("Concert al Riu", "Concierto en el Río", "Riverbed Concert", 36,
              { .predelay = 25, .micro = 1, .greus = -1, .edat = 0.05f, .mix = 30 });
        feat ("Tragèdia a Sagunt", "Tragedia en Sagunto", "Tragedy at Sagunt", 37,
              { .predelay = 0, .porta = 0.3f, .micro = 0, .edat = 0.3f, .ambient = true, .mix = 30 });
        feat ("Llotja de Platea", "Palco de Platea", "Stalls Box", 38,
              { .predelay = 12, .micro = 1, .cinta = 0.2f, .edat = 0.2f, .mix = 24 });
        feat ("Salve de Poblet", "Salve de Poblet", "Poblet Salve", 39,
              { .predelay = 50, .durada = 1.2f, .porta = 0.3f, .micro = 1, .greus = -3, .aguts = -1, .edat = 0.2f, .mix = 42 });
        feat ("Llum de Vitrall", "Luz de Vidriera", "Stained-Glass Light", 40,
              { .predelay = 70, .durada = 1.1f, .porta = 0.4f, .micro = 1, .greus = -3, .aguts = -1, .edat = 0.1f, .mix = 45 });
        feat ("Sirenes al Refugi", "Sirenas en el Refugio", "Sirens in the Shelter", 41,
              { .predelay = 2, .porta = 0.4f, .altaveu = 0, .micro = 2, .cinta = 0.55f, .wow = 0.35f, .valvula = 0.5f, .edat = 0.7f, .mix = 30 });
        feat ("Nit a la Pedrera", "Noche en la Cantera", "Night at the Quarry", 42,
              { .predelay = 0, .porta = 0.2f, .micro = 0, .edat = 0.25f, .ambient = true, .mix = 28 });
        feat ("Capitell d'Elna", "Capitel de Elna", "Elna Capital", 43,
              { .predelay = 8, .porta = 0.3f, .micro = 1, .edat = 0.25f, .ambient = true, .mix = 28 });
        feat ("Primer Faristol", "Primer Atril", "First Desk", 44,
              { .predelay = 22, .micro = 1, .greus = -1, .edat = 0.05f, .mix = 30 });
        feat ("Ple del Consell", "Pleno del Consell", "Council in Session", 45,
              { .predelay = 18, .micro = 1, .cinta = 0.25f, .edat = 0.25f, .mix = 30 });
        feat ("Festa al Tinell", "Fiesta en el Tinell", "Feast at the Tinell", 46,
              { .predelay = 28, .durada = 1.1f, .porta = 0.3f, .micro = 1, .greus = -2, .edat = 0.2f, .mix = 34 });
        feat ("Ària de la Rambla", "Aria de la Rambla", "Rambla Aria", 47,
              { .predelay = 15, .micro = 1, .edat = 0.1f, .mix = 26 });
        feat ("Ronda de Bellver", "Ronda de Bellver", "Bellver Round", 48,
              { .predelay = 5, .micro = 0, .cinta = 0.3f, .edat = 0.3f, .ambient = true, .mix = 28 });
        feat ("Contraban de Nit", "Contrabando de Noche", "Night Contraband", 49,
              { .predelay = 25, .durada = 1.1f, .porta = 0.3f, .micro = 0, .wow = 0.3f, .edat = 0.45f, .ambient = true, .ress = 0.8f, .mix = 35 });
        feat ("Mercaders de Palma", "Mercaderes de Palma", "Palma Merchants", 50,
              { .predelay = 35, .durada = 1.1f, .porta = 0.25f, .micro = 1, .greus = -2, .edat = 0.2f, .mix = 36 });

        // ── Tres variants per a cada cambra
        const PresetVals veu  { .predelay = 30, .durada = 0.8f, .altaveu = 2, .micro = 1, .cinta = 0.3f, .wow = 0.15f,
                                .valvula = 0.3f, .greus = -3, .aguts = 0, .edat = 0.2f, .ress = 0.3f, .mix = 22 };
        const PresetVals perc { .predelay = 8, .durada = 0.6f, .altaveu = 1, .micro = 2, .cinta = 0.5f, .wow = 0.1f,
                                .valvula = 0.5f, .greus = -4, .aguts = 1, .edat = 0.3f, .ress = 0.4f, .mix = 26 };
        const PresetVals amb  { .predelay = 60, .durada = 1.6f, .porta = 0.6f, .altaveu = 2, .micro = 0, .cinta = 0.2f,
                                .wow = 0.4f, .valvula = 0.2f, .greus = 0, .aguts = -2, .edat = 0.45f, .ambient = true,
                                .ress = 0.7f, .mix = 45 };
        static const char* vn[3][3] = { { "Veu", "Voz", "Vocal" }, { "Percussió", "Percusión", "Percussion" }, { "Ambient", "Ambiente", "Ambient" } };
        const SpaceDef* sp = getSpaces();
        for (int s = 0; s < kNumSpaces; ++s)
        {
            const PresetVals* vs[3] = { &veu, &perc, &amb };
            for (int k = 0; k < 3; ++k)
            {
                Preset p; p.sala = s; p.v = *vs[k];
                for (int l = 0; l < 3; ++l) { p.item[l] = vn[k][l]; p.name[l] = std::string (sp[s].name) + " · " + vn[k][l]; }
                list.push_back (p);
            }
        }

        // Ordre final, igual a Logic i al menú de la Volta: Inici, i després cambra per cambra
        // (el destacat de la cambra primer, i a continuació Veu, Percussió i Ambient)
        std::vector<Preset> ordered;
        Preset init = list.front();
        for (int l = 0; l < 3; ++l) init.name[l] = init.item[l];
        ordered.push_back (init);
        for (int s = 0; s < kNumSpaces; ++s)
        {
            for (size_t i = 1; i < list.size(); ++i)
                if (list[i].featured && list[i].sala == s)
                {
                    Preset f = list[i];
                    for (int l = 0; l < 3; ++l) { f.name[l] = std::string (sp[s].name) + " · " + f.item[l]; f.item[l] = "\u2605 " + f.item[l]; }
                    ordered.push_back (f);
                }
            for (size_t i = 1; i < list.size(); ++i)
                if (! list[i].featured && list[i].sala == s)
                    ordered.push_back (list[i]);
        }
        return ordered;
    }();
    return presets;
}

} // namespace volta
