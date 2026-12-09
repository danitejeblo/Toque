// ChampinAudio Traca - frases y estilos
//
// Mini-lenguaje de patrones (1 carácter = 1 semicorchea, '|' y espacios se ignoran):
//   Carriles B (bajo), C (acorde), P (quinta+octava), R (raíz):
//     X = acento, x = normal, o = nota fantasma (sólo con más energía), - = ligar, . = silencio
//   Carril T (notas del acorde): 1..9 = nota n del acorde (si se pasa, sube octava), - = ligar, . = silencio
// minE = energía mínima (0 Suau, 1 Base, 2 Plena, 3 Clímax) para que suene el carril.
#pragma once
#include <vector>
#include <string>

namespace traca
{
struct LaneDef  { char target; int octave; int minE; const char* pattern; };
struct PhraseDef { const char* name; std::vector<LaneDef> lanes; };
struct StyleDef  { const char* name; float swing; std::vector<PhraseDef> phrases; };

struct Step { char c = '.'; };
struct Lane
{
    char target = 'C'; int octave = 0; int minE = 0;
    std::string steps; // ya limpio
};
struct Phrase
{
    std::string name;
    std::vector<Lane> lanes;
    int length = 16;
};

inline std::string cleanPattern (const char* p)
{
    std::string s;
    for (const char* c = p; *c; ++c) if (*c != '|' && *c != ' ') s += *c;
    return s;
}

inline Phrase buildPhrase (const PhraseDef& d)
{
    Phrase ph; ph.name = d.name; ph.length = 16;
    for (auto& l : d.lanes)
    {
        Lane ln; ln.target = l.target; ln.octave = l.octave; ln.minE = l.minE; ln.steps = cleanPattern (l.pattern);
        if ((int) ln.steps.size() > ph.length) ph.length = (int) ln.steps.size();
        ph.lanes.push_back (ln);
    }
    // completa carriles cortos repitiéndolos
    for (auto& ln : ph.lanes)
    {
        if (ln.steps.empty()) ln.steps = ".";
        std::string full;
        while ((int) full.size() < ph.length) full += ln.steps;
        ln.steps = full.substr (0, (size_t) ph.length);
    }
    return ph;
}

inline const std::vector<StyleDef>& styleDefs()
{
    static const std::vector<StyleDef> s = {
    { "Electro", 0.0f, {
        { "Pols",      { { 'B',0,0,"x.x.|x.x.|x.x.|x.x." }, { 'C',0,1,"....|X...|....|X..." }, { 'T',1,2,"..3.|..2.|..3.|..1." } } },
        { "Acid",      { { 'B',0,0,"X.xx|.x.X|.xx.|x.xo" }, { 'T',1,2,"....|..5.|....|3..." } } },
        { "Arp 16",    { { 'T',0,0,"1234|3212|1234|3212" }, { 'B',0,1,"X...|....|X...|...." } } },
        { "Stabs",     { { 'C',0,0,"X..x|..X.|.x..|X..." }, { 'B',0,1,"X..x|..X.|.x..|X..." } } },
        { "Octaves",   { { 'B',0,0,"x.x.|x.x.|x.x.|x.x." }, { 'B',1,0,".x.x|.x.x|.x.x|.x.x" }, { 'C',0,2,"X---|----|X---|----" } } },
        { "Pad lent",  { { 'C',0,0,"X---|----|----|----" }, { 'T',1,1,"....|....|1...|2..." }, { 'B',0,2,"X...|....|X...|...." } } },
        { "Rebot",     { { 'B',0,0,"X..x|..x.|x..x|..x.|X..x|..x.|x.x.|xxxx" }, { 'T',1,1,"3...|....|2...|....|3...|....|1...|...." } } },
        { "Climax",    { { 'B',0,0,"XxXx|XxXx|XxXx|XxXx" }, { 'C',0,1,"X.x.|X.x.|X.x.|X.x." }, { 'T',2,2,"1.2.|3.4.|3.2.|1.4." } } },
    } },
    { "Synth-pop 80", 0.0f, {
        { "Corxeres",  { { 'B',0,0,"x.x.|x.x.|x.x.|x.x." }, { 'C',0,1,"X---|----|X---|----" }, { 'T',1,2,"..1.|..2.|..3.|..2." } } },
        { "Arpegi",    { { 'T',0,0,"1.2.|3.4.|3.2.|1.2." }, { 'B',0,1,"X.x.|x.x.|X.x.|x.x." } } },
        { "Sincopat",  { { 'C',0,0,"X..X|..X.|..X.|X..." }, { 'B',0,0,"X..x|..x.|..x.|x.x." } } },
        { "Balada 86", { { 'C',0,0,"X---|----|----|----" }, { 'T',1,1,"1..2|..3.|1..2|..3." }, { 'B',0,2,"X...|..x.|X...|..x." } } },
        { "Galop",     { { 'B',0,0,"x.xx|x.xx|x.xx|x.xx" }, { 'C',0,1,"....|X...|....|X..." } } },
        { "Arpegi 16", { { 'T',0,0,"1231|2312|3123|4321" }, { 'B',0,1,"X...|X...|X...|X..." } } },
        { "Tornada",   { { 'C',0,0,"X---|----|---.|x.x.|X---|----|x.x.|x.x." }, { 'B',0,1,"X.x.|x.x.|X.x.|x.x.|X.x.|x.x.|X.x.|xxxx" } } },
        { "Estadi",    { { 'B',0,0,"XxXx|XxXx|XxXx|XxXx" }, { 'C',0,1,"X.X.|X.X.|X.X.|X.X." }, { 'T',2,2,"1...|2...|3...|4..." } } },
    } },
    { "Rumba", 0.12f, {
        { "Ventilador",{ { 'C',0,0,"X.ox|.xX.|X.ox|.xX." }, { 'B',0,1,"X...|..x.|X...|..x." } } },
        { "Rumba lenta",{ { 'C',0,0,"X..x|..X.|X..x|..X." }, { 'B',0,1,"X...|..x.|x...|..x." } } },
        { "Tumbao",    { { 'B',0,0,"...x|..X.|...x|..X." }, { 'C',0,1,"..x.|x..x|..x.|x..x" } } },
        { "Catalana",  { { 'C',0,0,"Xox.|Xox.|Xox.|Xox." }, { 'B',0,0,"X...|x...|X...|x..." } } },
        { "Arpegi",    { { 'T',0,0,"1.32|1.32|1.32|1.32" }, { 'B',0,1,"X...|..x.|X...|..x." } } },
        { "Skank",     { { 'C',0,0,"..X.|..X.|..X.|..X." }, { 'B',0,0,"X..x|..x.|X..x|..x." } } },
        { "Doble",     { { 'C',0,0,"X.ox|.xX.|X.ox|.xX.|X.ox|.xX.|XoXo|XxXx" }, { 'B',0,1,"X...|..x.|X...|..x.|X...|..x.|X.x.|X.x." } } },
        { "Festa",     { { 'C',0,0,"XoxX|oxXo|XoxX|oxXo" }, { 'B',0,0,"X.xX|.xX.|X.xX|.xX." }, { 'T',2,2,"..1.|..2.|..3.|..2." } } },
    } },
    { "Americana", 0.35f, {
        { "Picking",   { { 'T',-1,0,"1...|3...|1...|3..." }, { 'T',0,0,"..3.|.2.3|..3.|.2.3" } } },
        { "Train",     { { 'C',0,0,"x.ox|x.ox|x.ox|x.ox" }, { 'B',0,0,"X...|X...|X...|X..." } } },
        { "Shuffle",   { { 'B',0,0,"X.x.|X.x.|X.x.|X.x." }, { 'C',0,1,"..X.|..X.|..X.|..X." } } },
        { "Porch",     { { 'C',0,0,"X---|----|X---|----" }, { 'T',1,1,"1.2.|3...|2.1.|...." } } },
        { "Rasgueig",  { { 'C',0,0,"X.xx|.xx.|X.xx|.xx." }, { 'B',0,1,"X...|....|X...|...." } } },
        { "Banjo roll",{ { 'T',0,0,"1231|2312|1231|2312" }, { 'B',0,1,"X...|....|X...|...." } } },
        { "Highway",   { { 'B',0,0,"X..x|X..x|X..x|X..x|X..x|X..x|X..x|X.xx" }, { 'T',1,1,"....|..3.|....|..2.|....|..3.|....|1..." } } },
        { "Hoedown",   { { 'B',0,0,"X...|x...|X...|x..." }, { 'C',0,0,"..X.|..X.|..X.|..X." }, { 'T',1,2,"1231|2312|1231|2312" } } },
    } },
    { "Copla electronica", 0.0f, {
        { "Pols greu", { { 'B',0,0,"X...|....|X..x|...." }, { 'C',0,1,"X---|----|----|----" } } },
        { "Drone",     { { 'C',0,0,"X---|----|----|----" }, { 'T',1,1,"....|1---|....|2---" }, { 'B',0,2,"X...|....|....|...." } } },
        { "Arpegi tens",{ { 'T',0,0,"1213|1214|1213|1214" }, { 'B',0,1,"X...|....|X...|...." } } },
        { "Saeta",     { { 'T',1,0,"1---|----|2---|3---|2---|----|1---|----" }, { 'C',0,1,"X---|----|----|----|X---|----|----|----" } } },
        { "Pulsacio",  { { 'B',0,0,"x.x.|x.x.|x.x.|x.x." }, { 'T',1,1,"...1|...2|...1|...3" } } },
        { "Compas",    { { 'C',0,0,"X..X|..X.|X..X|..X." }, { 'B',0,1,"X..x|..x.|X..x|..x." } } },
        { "Ostinat",   { { 'T',0,0,"1321|1321|1321|1324" }, { 'B',0,1,"X...|....|X...|...." } } },
        { "Climax",    { { 'B',0,0,"XxXx|XxXx|XxXx|XxXx" }, { 'C',0,1,"X..X|..X.|X..X|..X." }, { 'T',1,2,"1.2.|3.2.|1.2.|3.4." } } },
    } },
    { "Cantautor", 0.08f, {
        { "Balada",    { { 'C',0,0,"X---|----|X---|----" }, { 'B',0,1,"X...|....|x...|...." }, { 'T',1,2,"....|.1..|....|.2.." } } },
        { "Arpegi obert",{ { 'T',0,0,"1.2.|3.4.|3.2.|1.2." }, { 'B',0,1,"X...|....|X...|...." } } },
        { "Acompanyar",{ { 'C',0,0,"X..x|..x.|X..x|..x." }, { 'B',0,1,"X...|..x.|X...|..x." } } },
        { "Folk",      { { 'C',0,0,"X.xx|.xx.|X.xx|.xx." }, { 'B',0,1,"X...|....|X...|...." } } },
        { "Piano",     { { 'B',0,0,"X...|X...|X...|X..." }, { 'C',0,0,"..x.|..x.|..x.|..x." } } },
        { "Pausa",     { { 'C',0,0,"X---|----|----|----" }, { 'B',0,1,"X---|----|----|----" } } },
        { "Creixent",  { { 'T',0,0,"1.2.|3.2.|1.2.|3.2.|1232|3232|1232|3434" }, { 'B',0,1,"X...|....|X...|....|X...|x...|X...|x..." } } },
        { "Tornada",   { { 'C',0,0,"X.x.|X.x.|X.x.|X.x." }, { 'B',0,0,"X...|x...|X...|x..." }, { 'T',1,2,"...1|...2|...3|...2" } } },
    } },
    };
    return s;
}

// Redobles y fills comunes a todos los estilos (pads 9-12)
inline const std::vector<PhraseDef>& fillDefs()
{
    static const std::vector<PhraseDef> f = {
        { "Redoble", { { 'C',0,0,"x...|x.x.|xxxx|XXXX" }, { 'B',0,0,"X...|x.x.|xxxx|XXXX" } } },
        { "Caiguda", { { 'T',1,0,"9876|5432|1---|----" }, { 'B',0,0,"X...|....|X---|----" } } },
        { "Pujada",  { { 'T',0,0,"1234|5678|9---|----" }, { 'B',0,0,"X...|....|....|X..." } } },
        { "Talls",   { { 'C',0,0,"X...|....|X.X.|X..." }, { 'B',0,0,"X...|....|X.X.|X..." } } },
    };
    return f;
}

inline const PhraseDef& breakDef()
{
    static const PhraseDef b { "Break", { { 'C',0,0,"X---|----|----|----" } } };
    return b;
}

struct StyleBank
{
    std::vector<std::vector<Phrase>> styles; // [estilo][frase]
    std::vector<std::string> styleNames;
    std::vector<float> swing;
    std::vector<Phrase> fills;
    Phrase breakPhrase;

    StyleBank()
    {
        for (auto& sd : styleDefs())
        {
            std::vector<Phrase> v;
            for (auto& pd : sd.phrases) v.push_back (buildPhrase (pd));
            styles.push_back (v);
            styleNames.push_back (sd.name);
            swing.push_back (sd.swing);
        }
        for (auto& fd : fillDefs()) fills.push_back (buildPhrase (fd));
        breakPhrase = buildPhrase (breakDef());
    }
};

inline const StyleBank& bank() { static const StyleBank b; return b; }
} // namespace traca
