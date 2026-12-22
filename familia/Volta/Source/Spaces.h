#pragma once
// ============================================================================
//  VOLTA — Cambres d'eco dels Països Catalans
//  Definició de les cambres. Són evocacions acústiques (forma, materials i mides
//  aproximades), no rèpliques mesurades dels espais reals.
// ============================================================================

namespace volta
{

enum class Shape { Rect, Hut, Octagon, Circle, Arches, Nave, Dome, Cave, Trees, Water, Rock, Open };

enum Region { Maestrat = 0, PaisValencia, Catalunya, Illes, NumRegions };

enum Ambience { AmbNone = 0, AmbWind, AmbSea, AmbCave };

struct SpaceDef
{
    const char* name   = "";
    const char* place  = "";
    const char* desc[3]      { "", "", "" };   // ca, es, en
    const char* portaName[3] { "", "", "" };   // on dona la Porta
    int   region = Maestrat;
    Shape shape  = Shape::Rect;

    // Geometria (metres)
    float L = 10.0f, W = 6.0f, H = 4.0f;

    // Cua (late)
    float rt = 1.5f;          // RT60 a freqüències mitjanes (s)
    float hf = 0.6f;          // RT aguts / RT mitjans
    float lf = 1.1f;          // RT greus / RT mitjans
    float lateGain  = 1.0f;
    float density   = 1.0f;   // multiplica les longituds de la xarxa de retards
    float diffusion = 0.6f;
    float mod       = 0.3f;   // modulació interna (aire, humitat)

    // Primeres reflexions
    float rWall = 0.8f, rFloor = 0.7f, rCeil = 0.7f;
    float erGain = 0.8f;
    float erLP   = 9000.0f;
    float jitter = 0.0f;      // irregularitat de les parets (coves, pedra seca)

    int   scatterN = 0; float scatterMin = 5.0f, scatterMax = 40.0f, scatterGain = 0.0f;
    float flutter = 0.0f, flutterMs = 20.0f;   // eco aleteig / focus de cúpula
    float arches  = 0.0f, archMs    = 10.0f;   // arcs periòdics
    float echoMs[3]   { 0, 0, 0 };
    float echoGain[3] { 0, 0, 0 };

    // Ressonàncies
    float modeHz[3] { 0, 0, 0 };
    float modeQ = 6.0f, modeGain = 0.0f;
    float bells = 0.0f;       // campanes per simpatia
    int   bellNote = 7;       // 0 = Do ... 11 = Si
    float breath = 0.0f;      // respiració lenta (onades)
    int   ambience = AmbNone;
    int   calib = 2;          // 0 mesures publicades, 1 mides reals + càlcul, 2 mides estimades, 3 espai obert

    // La Porta: segona sala acoblada
    float pRT = 2.0f, pSize = 1.2f, pDelay = 40.0f, pHF = 0.6f;

    // Posicions per defecte al plànol (0..1)
    float spkX = 0.25f, spkY = 0.5f, micX = 0.72f, micY = 0.5f;

    int kind = -1;            // tipus de so al selector (-1 = deduït de la forma i la durada)
};

inline const char* regionName (int region, int lang)
{
    static const char* names[NumRegions][3] = {
        { "El Baix Maestrat i voltants", "El Baix Maestrat y alrededores", "Baix Maestrat & surroundings" },
        { "País Valencià",               "País Valenciano",                "Valencian Country" },
        { "Catalunya i Catalunya Nord",  "Cataluña y Cataluña Norte",      "Catalonia & Northern Catalonia" },
        { "Illes Balears i l'Alguer",    "Islas Baleares y l'Alguer",      "Balearic Islands & l'Alguer" },
    };
    return names[region][lang];
}

// Tipus de so, per endreçar el selector (a més de per lloc)
enum Kind { KindSmall = 0, KindRoom, KindNave, KindCave, KindOutdoor, NumKinds };

inline int kindOf (const SpaceDef& sp)
{
    if (sp.kind >= 0) return sp.kind;
    if (sp.shape == Shape::Trees || sp.shape == Shape::Water || sp.shape == Shape::Rock || sp.shape == Shape::Open) return KindOutdoor;
    if (sp.shape == Shape::Cave || (sp.shape == Shape::Circle && sp.rt >= 2.0f)) return KindCave;
    if (sp.rt < 1.0f) return KindSmall;
    if (sp.rt < 2.6f) return KindRoom;
    return KindNave;
}

inline const char* kindName (int kind, int lang)
{
    static const char* names[NumKinds][3] = {
        { "Racons petits i secs",     "Rincones pequeños y secos",   "Small, dry spaces" },
        { "Sales i capelles",         "Salas y capillas",            "Rooms and chapels" },
        { "Esglésies i grans naus",   "Iglesias y grandes naves",    "Churches and great halls" },
        { "Coves i aljubs",           "Cuevas y aljibes",            "Caves and cisterns" },
        { "A l'aire lliure",          "Al aire libre",               "Outdoors" },
    };
    return names[kind][lang];
}

inline const char* menuPerTipus (int lang) { static const char* t[3] = { "PER TIPUS DE SO", "POR TIPO DE SONIDO", "BY SOUND" }; return t[lang]; }
inline const char* menuPerLloc  (int lang) { static const char* t[3] = { "PER LLOC", "POR LUGAR", "BY PLACE" }; return t[lang]; }

inline const SpaceDef* getSpaces()
{
    static const SpaceDef spaces[] = {
    // ───────────────────────── EL BAIX MAESTRAT I VOLTANTS ─────────────────────────
    { .name = "El Bufador", .place = "Peníscola · Baix Maestrat",
      .desc = { "La cavitat de roca on entra el mar i bufa. Greu d'onada que respira.",
                "La cavidad de roca donde entra el mar y resopla. Grave de ola que respira.",
                "The rock blowhole where the sea rushes in. A breathing wave-like low end." },
      .portaName = { "la cova endins", "la cueva interior", "the inner cave" },
      .region = Maestrat, .shape = Shape::Cave, .L = 65, .W = 3, .H = 4, .rt = 1.2f, .hf = 0.7f, .lf = 1.25f,
      .lateGain = 1.0f, .density = 1.0f, .diffusion = 0.75f, .mod = 0.5f, .rWall = 0.85f, .rFloor = 0.8f,
      .rCeil = 0.85f, .erGain = 0.85f, .erLP = 6500, .jitter = 0.6f, .scatterN = 18, .scatterMin = 6,
      .scatterMax = 50, .scatterGain = 0.25f, .modeHz = { 43, 57, 86 }, .modeQ = 7, .modeGain = 0.55f,
      .breath = 1.0f, .ambience = AmbSea, .calib = 1, .pRT = 4.5f, .pSize = 1.6f, .pDelay = 60, .pHF = 0.4f,
      .spkX = 0.2f, .spkY = 0.55f, .micX = 0.7f, .micY = 0.45f },

    { .name = "El Castell del Papa Luna", .place = "Peníscola · Baix Maestrat",
      .desc = { "Sales de volta de pedra damunt del penyal, envoltades de mar.",
                "Salas de bóveda de piedra sobre el peñón, rodeadas de mar.",
                "Stone-vaulted halls on the rock, surrounded by the sea." },
      .portaName = { "el pati d'armes", "el patio de armas", "the parade ground" },
      .region = Maestrat, .shape = Shape::Nave, .L = 25, .W = 9, .H = 10, .rt = 3, .hf = 0.6f, .lf = 1.15f,
      .diffusion = 0.65f, .mod = 0.25f, .rWall = 0.9f, .rFloor = 0.8f, .rCeil = 0.9f, .erGain = 0.8f,
      .erLP = 8000, .calib = 2, .pRT = 1.0f, .pSize = 1.8f, .pDelay = 40, .pHF = 0.75f },

    { .name = "El Campanar de Benicarló", .place = "Sant Bartomeu · Benicarló",
      .desc = { "El campanar octogonal exempt. A dalt, les campanes vibren per simpatia.",
                "El campanario octogonal exento. Arriba, las campanas vibran por simpatía.",
                "The free-standing octagonal bell tower. Up top, the bells ring in sympathy." },
      .portaName = { "l'escala de la torre", "la escalera de la torre", "the tower staircase" },
      .region = Maestrat, .shape = Shape::Octagon, .L = 5, .W = 5, .H = 6, .rt = 0.55f, .hf = 0.9f, .lf = 0.95f,
      .diffusion = 0.55f, .rWall = 0.55f, .rFloor = 0.75f, .rCeil = 0.8f, .erGain = 0.85f, .erLP = 9500,
      .flutter = 0.45f, .flutterMs = 29, .bells = 0.6f, .bellNote = 7, .ambience = AmbWind, .calib = 2,
      .pRT = 3.2f, .pSize = 1.3f, .pDelay = 35, .pHF = 0.5f },

    { .name = "El Port de Benicarló", .place = "Benicarló · Baix Maestrat",
      .desc = { "Entre els cascos de fusta de les barques, amb el moll al fons. Obert i salat.",
                "Entre los cascos de madera de las barcas, con el muelle al fondo. Abierto y salado.",
                "Among the wooden hulls of the fishing boats, the quay behind. Open and salty." },
      .portaName = { "la llotja del peix", "la lonja del pescado", "the fish market hall" },
      .region = Maestrat, .shape = Shape::Water, .L = 40, .W = 25, .H = 10, .rt = 0.7f, .hf = 0.7f, .lf = 1.0f,
      .lateGain = 0.12f, .diffusion = 0.3f, .mod = 0.5f, .rWall = 0.0f, .rFloor = 0.85f, .rCeil = 0.0f,
      .erGain = 0.75f, .erLP = 10000, .scatterN = 12, .scatterMin = 8, .scatterMax = 60, .scatterGain = 0.3f,
      .echoMs = { 180, 410, 650 }, .echoGain = { 0.35f, 0.2f, 0.1f }, .breath = 0.4f, .ambience = AmbSea, .calib = 3,
      .pRT = 1.6f, .pSize = 1.2f, .pDelay = 70, .pHF = 0.7f },

    { .name = "La Torre Badum", .place = "Serra d'Irta · Peníscola",
      .desc = { "Torre de guaita rodona damunt del penya-segat. Obrint la porta, el mar.",
                "Torre vigía redonda sobre el acantilado. Abriendo la puerta, el mar.",
                "A round watchtower on the cliff. Open the door and there is the sea." },
      .portaName = { "el mar obert", "el mar abierto", "the open sea" },
      .region = Maestrat, .shape = Shape::Circle, .L = 3.3f, .W = 3.3f, .H = 4, .rt = 0.8f, .hf = 0.75f,
      .lf = 1.05f, .diffusion = 0.5f, .rWall = 0.88f, .rFloor = 0.75f, .rCeil = 0.85f, .erGain = 0.85f,
      .erLP = 8500, .flutter = 0.55f, .flutterMs = 19, .ambience = AmbSea, .calib = 1, .pRT = 0.8f,
      .pSize = 2.0f, .pDelay = 150, .pHF = 0.6f },

    { .name = "Santa Maria de Morella", .place = "Morella · Els Ports",
      .desc = { "La basílica gòtica del cor elevat i l'escala de cargol. Gran i noble.",
                "La basílica gótica del coro elevado y la escalera de caracol. Grande y noble.",
                "The Gothic basilica with its raised choir and spiral stair. Grand and noble." },
      .portaName = { "les naus laterals", "las naves laterales", "the side aisles" },
      .region = Maestrat, .shape = Shape::Nave, .L = 40, .W = 22, .H = 18, .rt = 4.3f, .hf = 0.59f, .lf = 1.1f,
      .diffusion = 0.7f, .mod = 0.2f, .rWall = 0.93f, .rFloor = 0.85f, .rCeil = 0.9f, .erGain = 0.7f,
      .erLP = 7500, .calib = 2, .pRT = 3.0f, .pSize = 0.8f, .pDelay = 25, .pHF = 0.6f },

    { .name = "La Caseta de Pedra Seca", .place = "El Maestrat",
      .desc = { "Pedres sense morter: la cambra més seca de totes, minúscula, rugosa i terrosa.",
                "Piedras sin mortero: la cámara más seca de todas, minúscula, rugosa y terrosa.",
                "Dry-stone walls with no mortar: the driest room of all — tiny, rough and earthy." },
      .portaName = { "el bancal", "el bancal", "the terrace field" },
      .region = Maestrat, .shape = Shape::Hut, .L = 3.4f, .W = 3.4f, .H = 2.6f, .rt = 0.25f, .hf = 0.75f,
      .lf = 1.25f, .lateGain = 0.8f, .density = 1.2f, .diffusion = 0.85f, .rWall = 0.6f, .rFloor = 0.5f,
      .rCeil = 0.55f, .erGain = 0.9f, .erLP = 7000, .jitter = 0.8f, .scatterN = 30, .scatterMin = 1,
      .scatterMax = 15, .scatterGain = 0.5f, .ambience = AmbWind, .calib = 1, .pRT = 0.5f, .pSize = 2.0f,
      .pDelay = 20, .pHF = 0.8f, .spkX = 0.3f, .micX = 0.7f },

    { .name = "Les Oliveres Mil·lenàries", .place = "Territori del Sénia",
      .desc = { "A l'aire lliure, entre troncs retorçats. Fusta, terra i temps.",
                "Al aire libre, entre troncos retorcidos. Madera, tierra y tiempo.",
                "Open air among twisted ancient trunks. Wood, earth and time." },
      .portaName = { "el mas", "la masía", "the farmhouse" },
      .region = Maestrat, .shape = Shape::Trees, .L = 30, .W = 30, .H = 8, .rt = 0.6f, .hf = 0.55f, .lf = 0.9f,
      .lateGain = 0.15f, .diffusion = 0.8f, .mod = 0.4f, .rWall = 0.0f, .rFloor = 0.35f, .rCeil = 0.0f,
      .erGain = 0.7f, .erLP = 7000, .scatterN = 30, .scatterMin = 3, .scatterMax = 40, .scatterGain = 0.3f,
      .echoMs = { 240, 0, 0 }, .echoGain = { 0.15f, 0, 0 }, .ambience = AmbWind, .calib = 3, .pRT = 1.0f,
      .pSize = 0.8f, .pDelay = 50, .pHF = 0.6f },

    { .name = "La Valltorta", .place = "Tírig · Alt Maestrat",
      .desc = { "Abrics de roca amb pintures rupestres. L'eco torna de l'altra banda del barranc.",
                "Abrigos de roca con pinturas rupestres. El eco vuelve del otro lado del barranco.",
                "Rock shelters with prehistoric paintings. The echo returns from across the ravine." },
      .portaName = { "el barranc", "el barranco", "the ravine" },
      .region = Maestrat, .shape = Shape::Rock, .L = 30, .W = 15, .H = 10, .rt = 0.9f, .hf = 0.55f, .lf = 1.0f,
      .lateGain = 0.1f, .diffusion = 0.3f, .mod = 0.3f, .rWall = 0.0f, .rFloor = 0.5f, .rCeil = 0.0f,
      .erGain = 0.75f, .erLP = 8000, .jitter = 0.4f, .scatterN = 15, .scatterMin = 5, .scatterMax = 40,
      .scatterGain = 0.3f, .echoMs = { 35, 520, 760 }, .echoGain = { 0.45f, 0.4f, 0.2f }, .ambience = AmbWind,
      .calib = 3, .pRT = 2.2f, .pSize = 2.2f, .pDelay = 120, .pHF = 0.5f },

    // ───────────────────────── PAÍS VALENCIÀ ─────────────────────────
    { .name = "La Barraca", .place = "L'Horta de València",
      .desc = { "Fang emblanquinat i coberta de canyís: el sostre s'empassa els aguts i deixa un greu rodó i càlid.",
                "Barro encalado y cubierta de cañizo: el techo se traga los agudos y deja un grave redondo y cálido.",
                "Whitewashed mud and reed thatch: the roof swallows the highs and leaves a round, warm low end." },
      .portaName = { "l'horta", "la huerta", "the orchard fields" },
      .region = PaisValencia, .shape = Shape::Hut, .L = 9, .W = 6, .H = 4, .rt = 0.45f, .hf = 0.82f, .lf = 1.6f,
      .lateGain = 0.8f, .diffusion = 0.7f, .mod = 0.2f, .rWall = 0.6f, .rFloor = 0.55f, .rCeil = 0.3f,
      .erGain = 0.9f, .erLP = 5500, .ambience = AmbWind, .calib = 1, .pRT = 0.5f, .pSize = 2.0f, .pDelay = 30,
      .pHF = 0.8f },

    { .name = "El Taronger", .place = "La Plana · L'Horta",
      .desc = { "Aire lliure: el so es dispersa entre les fulles i torna de la paret de l'alqueria.",
                "Aire libre: el sonido se dispersa entre las hojas y vuelve de la pared de la alquería.",
                "Open air: sound scatters through the leaves and returns from the farmhouse wall." },
      .portaName = { "l'alqueria", "la alquería", "the farmhouse" },
      .region = PaisValencia, .shape = Shape::Trees, .L = 25, .W = 20, .H = 6, .rt = 0.5f, .hf = 0.8f,
      .lf = 0.85f, .lateGain = 0.15f, .diffusion = 0.85f, .mod = 0.4f, .rWall = 0.0f, .rFloor = 0.4f,
      .rCeil = 0.0f, .erGain = 0.75f, .erLP = 12000, .scatterN = 30, .scatterMin = 3, .scatterMax = 35,
      .scatterGain = 0.3f, .echoMs = { 140, 0, 0 }, .echoGain = { 0.2f, 0, 0 }, .ambience = AmbWind, .calib = 3,
      .pRT = 1.1f, .pSize = 0.9f, .pDelay = 40, .pHF = 0.6f },

    { .name = "L'Albufera", .place = "València",
      .desc = { "L'aigua fa de mirall: ecos llargs i escassos que tornen del canyar.",
                "El agua hace de espejo: ecos largos y escasos que vuelven del cañaveral.",
                "The water is a mirror: long, sparse echoes returning from the reed beds." },
      .portaName = { "la barraca del pescador", "la barraca del pescador", "the fisherman's hut" },
      .region = PaisValencia, .shape = Shape::Water, .L = 60, .W = 40, .H = 10, .rt = 1.2f, .hf = 0.55f,
      .lf = 1.0f, .lateGain = 0.1f, .diffusion = 0.5f, .mod = 0.5f, .rWall = 0.0f, .rFloor = 0.9f,
      .rCeil = 0.0f, .erGain = 0.6f, .erLP = 9000, .scatterN = 20, .scatterMin = 20, .scatterMax = 120,
      .scatterGain = 0.12f, .echoMs = { 310, 690, 1050 }, .echoGain = { 0.35f, 0.22f, 0.12f }, .breath = 0.3f,
      .ambience = AmbSea, .calib = 3, .pRT = 0.6f, .pSize = 0.5f, .pDelay = 15, .pHF = 0.5f },

    { .name = "El Riurau", .place = "La Marina Alta",
      .desc = { "El porxo d'arcs on s'assecava la pansa: ressons rítmics entre els arcs.",
                "El porche de arcos donde se secaba la pasa: resonancias rítmicas entre los arcos.",
                "The arched porch where raisins were dried: rhythmic resonances between arches." },
      .portaName = { "la casa", "la casa", "the house" },
      .region = PaisValencia, .shape = Shape::Arches, .L = 20, .W = 5, .H = 6, .rt = 0.77f, .hf = 0.89f,
      .lf = 0.9f, .lateGain = 0.7f, .diffusion = 0.55f, .rWall = 0.5f, .rFloor = 0.7f, .rCeil = 0.75f,
      .erGain = 0.85f, .erLP = 9000, .arches = 0.5f, .archMs = 20, .ambience = AmbWind, .calib = 1, .pRT = 1.3f,
      .pSize = 0.9f, .pDelay = 25, .pHF = 0.6f },

    { .name = "La Llotja de la Seda", .place = "València",
      .desc = { "Gòtic civil: sostres alts i columnes helicoidals. Majestuosa.",
                "Gótico civil: techos altos y columnas helicoidales. Majestuosa.",
                "Civil Gothic: high vaults and twisted columns. Majestic." },
      .portaName = { "el pati dels tarongers", "el patio de los naranjos", "the orange-tree courtyard" },
      .region = PaisValencia, .shape = Shape::Nave, .L = 35.6f, .W = 21.4f, .H = 16, .rt = 3.1f, .hf = 0.6f,
      .lf = 1.1f, .diffusion = 0.7f, .mod = 0.2f, .rWall = 0.92f, .rFloor = 0.85f, .rCeil = 0.9f, .erGain = 0.7f,
      .erLP = 8000, .scatterN = 20, .scatterMin = 10, .scatterMax = 60, .scatterGain = 0.2f, .calib = 0,
      .pRT = 0.7f, .pSize = 1.8f, .pDelay = 40, .pHF = 0.8f },

    { .name = "El Micalet", .place = "La Catedral · València",
      .desc = { "La sala de les catorze campanes, dalt de la torre: ressonen per simpatia.",
                "La sala de las catorce campanas, en lo alto de la torre: resuenan por simpatía.",
                "The room of the fourteen bells at the top of the tower: they ring in sympathy." },
      .portaName = { "la catedral", "la catedral", "the cathedral" },
      .region = PaisValencia, .shape = Shape::Octagon, .L = 10, .W = 10, .H = 8, .rt = 1.1f, .hf = 0.85f,
      .lf = 0.9f, .diffusion = 0.55f, .rWall = 0.6f, .rFloor = 0.8f, .rCeil = 0.75f, .erGain = 0.8f,
      .erLP = 9000, .flutter = 0.3f, .flutterMs = 58, .bells = 0.8f, .bellNote = 2, .ambience = AmbWind,
      .calib = 1, .pRT = 4.7f, .pSize = 2.0f, .pDelay = 90, .pHF = 0.55f },

    { .name = "El Mercat Central", .place = "València",
      .desc = { "Modernisme de ferro, vidre i ceràmica. Brillant i viu.",
                "Modernismo de hierro, vidrio y cerámica. Brillante y vivo.",
                "Modernista iron, glass and ceramics. Bright and lively." },
      .portaName = { "la cúpula", "la cúpula", "the dome" },
      .region = PaisValencia, .shape = Shape::Dome, .L = 100, .W = 82, .H = 18, .rt = 6.9f, .hf = 0.57f,
      .lf = 0.9f, .diffusion = 0.65f, .mod = 0.25f, .rWall = 0.9f, .rFloor = 0.85f, .rCeil = 0.9f,
      .erGain = 0.7f, .erLP = 12000, .scatterN = 30, .scatterMin = 10, .scatterMax = 80, .scatterGain = 0.25f,
      .calib = 1, .pRT = 4.0f, .pSize = 1.4f, .pDelay = 50, .pHF = 0.75f },

    { .name = "Santa Maria d'Elx", .place = "El Misteri · Elx",
      .desc = { "La basílica del Misteri: cúpula alta i una veu que baixa del cel.",
                "La basílica del Misteri: cúpula alta y una voz que baja del cielo.",
                "The basilica of the Misteri: a high dome and a voice descending from heaven." },
      .portaName = { "la cúpula", "la cúpula", "the dome" },
      .region = PaisValencia, .shape = Shape::Dome, .L = 45, .W = 13, .H = 26, .rt = 6.37f, .hf = 0.56f,
      .lf = 1.15f, .diffusion = 0.7f, .mod = 0.2f, .rWall = 0.92f, .rFloor = 0.85f, .rCeil = 0.92f,
      .erGain = 0.7f, .erLP = 8000, .flutter = 0.25f, .flutterMs = 120, .calib = 0, .pRT = 5.0f, .pSize = 1.3f,
      .pDelay = 60, .pHF = 0.6f },

    { .name = "Les Coves de Sant Josep", .place = "La Vall d'Uixó",
      .desc = { "El riu subterrani navegable: túnel de roca i aigua quieta.",
                "El río subterráneo navegable: túnel de roca y agua quieta.",
                "The navigable underground river: a rock tunnel over still water." },
      .portaName = { "el riu endins", "el río adentro", "deeper down the river" },
      .region = PaisValencia, .shape = Shape::Cave, .L = 60, .W = 8, .H = 6, .rt = 1.7f, .hf = 0.69f, .lf = 1,
      .diffusion = 0.75f, .mod = 0.35f, .rWall = 0.88f, .rFloor = 0.92f, .rCeil = 0.85f, .erGain = 0.75f,
      .erLP = 6500, .jitter = 0.6f, .scatterN = 20, .scatterMin = 10, .scatterMax = 90, .scatterGain = 0.2f,
      .modeHz = { 55, 0, 0 }, .modeQ = 5, .modeGain = 0.3f, .ambience = AmbCave, .calib = 2, .pRT = 5.5f,
      .pSize = 2.0f, .pDelay = 120, .pHF = 0.4f },

    { .name = "La Cava de Neu", .place = "Serra de Mariola",
      .desc = { "Pou de neu de pedra, cilíndric i soterrat. Rodó, fosc i fred.",
                "Pozo de nieve de piedra, cilíndrico y soterrado. Redondo, oscuro y frío.",
                "A buried cylindrical stone snow-well. Round, dark and cold." },
      .portaName = { "la boca", "la boca", "the opening" },
      .region = PaisValencia, .shape = Shape::Circle, .L = 15, .W = 15, .H = 12, .rt = 3.8f, .hf = 0.59f,
      .lf = 1.1f, .diffusion = 0.6f, .mod = 0.2f, .rWall = 0.9f, .rFloor = 0.8f, .rCeil = 0.85f, .erGain = 0.8f,
      .erLP = 6500, .flutter = 0.4f, .flutterMs = 87, .modeHz = { 29, 43, 57 }, .modeQ = 5, .modeGain = 0.35f,
      .ambience = AmbCave, .calib = 1, .pRT = 0.5f, .pSize = 2.0f, .pDelay = 20, .pHF = 0.8f },

    // ───────────────────────── CATALUNYA I CATALUNYA NORD ─────────────────────────
    { .name = "Santa Maria del Mar", .place = "La Ribera · Barcelona",
      .desc = { "Gòtic català de nau ampla i columnes primes. Llarga, clara i equilibrada.",
                "Gótico catalán de nave ancha y columnas finas. Larga, clara y equilibrada.",
                "Catalan Gothic, wide nave, slender columns. Long, clear and balanced." },
      .portaName = { "el Fossar de les Moreres", "el Fossar de les Moreres", "the Fossar de les Moreres square" },
      .region = Catalunya, .shape = Shape::Nave, .L = 80, .W = 27, .H = 30, .rt = 5.9f, .hf = 0.53f, .lf = 1.08f,
      .diffusion = 0.72f, .mod = 0.2f, .rWall = 0.94f, .rFloor = 0.88f, .rCeil = 0.92f, .erGain = 0.65f,
      .erLP = 8500, .calib = 1, .pRT = 0.8f, .pSize = 2.0f, .pDelay = 60, .pHF = 0.8f },

    { .name = "Sant Climent de Taüll", .place = "Vall de Boí · Alta Ribagorça",
      .desc = { "Romànic del Pirineu, de pedra i absis. Íntima, freda i mística.",
                "Románico del Pirineo, de piedra y ábside. Íntima, fría y mística.",
                "Pyrenean Romanesque, stone and apse. Intimate, cold and mystical." },
      .portaName = { "el campanar", "el campanario", "the bell tower" },
      .region = Catalunya, .shape = Shape::Nave, .L = 18, .W = 12, .H = 8, .rt = 2.5f, .hf = 0.63f, .lf = 1.19f,
      .diffusion = 0.6f, .rWall = 0.9f, .rFloor = 0.8f, .rCeil = 0.88f, .erGain = 0.8f, .erLP = 7000, .calib = 2,
      .pRT = 1.4f, .pSize = 0.7f, .pDelay = 30, .pHF = 0.55f },

    { .name = "Les Golfes Catenàries", .place = "Passeig de Gràcia · Barcelona",
      .desc = { "Arcs catenaris de maó: un passadís ondulat on el so rebota estrany i preciós.",
                "Arcos catenarios de ladrillo: un pasillo ondulado donde el sonido rebota extraño y precioso.",
                "Brick catenary arches: an undulating corridor where sound bounces strangely and beautifully." },
      .portaName = { "el terrat", "la azotea", "the rooftop" },
      .region = Catalunya, .shape = Shape::Arches, .L = 60, .W = 6, .H = 4.5f, .rt = 1.4f, .hf = 0.6f,
      .lf = 0.9f, .lateGain = 0.85f, .diffusion = 0.5f, .rWall = 0.82f, .rFloor = 0.75f, .rCeil = 0.85f,
      .erGain = 0.85f, .erLP = 8000, .arches = 0.45f, .archMs = 7, .ambience = AmbWind, .calib = 2, .pRT = 0.6f,
      .pSize = 2.0f, .pDelay = 30, .pHF = 0.8f },

    { .name = "La Catedral del Vi", .place = "Pinell de Brai · Terra Alta",
      .desc = { "Una catedral del vi: arcs parabòlics de maó i grans dipòsits.",
                "Una catedral del vino: arcos parabólicos de ladrillo y grandes depósitos.",
                "A wine cathedral: parabolic brick arches and great tanks." },
      .portaName = { "els dipòsits", "los depósitos", "the wine tanks" },
      .region = Catalunya, .shape = Shape::Arches, .L = 31.5f, .W = 30, .H = 8, .rt = 2.7f, .hf = 0.52f,
      .lf = 0.9f, .diffusion = 0.65f, .mod = 0.2f, .rWall = 0.9f, .rFloor = 0.85f, .rCeil = 0.88f,
      .erGain = 0.75f, .erLP = 7500, .arches = 0.3f, .archMs = 26, .calib = 1, .pRT = 4.0f, .pSize = 0.6f,
      .pDelay = 20, .pHF = 0.7f },

    { .name = "La Sala Modernista", .place = "Ciutat Vella · Barcelona",
      .desc = { "Sala de concerts modernista de vidre i ceràmica. Brillant i vibrant.",
                "Sala de conciertos modernista de vidrio y cerámica. Brillante y vibrante.",
                "Modernista concert hall of glass and ceramics. Bright and vibrant." },
      .portaName = { "la sala petita", "la sala pequeña", "the small hall" },
      .region = Catalunya, .shape = Shape::Rect, .L = 32, .W = 20, .H = 16, .rt = 1.7f, .hf = 0.85f, .lf = 0.95f,
      .diffusion = 0.7f, .mod = 0.15f, .rWall = 0.85f, .rFloor = 0.7f, .rCeil = 0.88f, .erGain = 0.75f,
      .erLP = 11000, .scatterN = 20, .scatterMin = 8, .scatterMax = 50, .scatterGain = 0.2f, .calib = 0,
      .pRT = 1.0f, .pSize = 0.6f, .pDelay = 25, .pHF = 0.7f },

    { .name = "El Canigó", .place = "Catalunya Nord",
      .desc = { "Muntanya oberta: l'eco torna de la vall. Obrint la porta, el monestir.",
                "Montaña abierta: el eco vuelve del valle. Abriendo la puerta, el monasterio.",
                "Open mountain: the echo returns from the valley. Open the door: the monastery." },
      .portaName = { "Sant Martí del Canigó", "Sant Martí del Canigó", "Sant Martí del Canigó" },
      .region = Catalunya, .shape = Shape::Open, .L = 60, .W = 40, .H = 20, .rt = 0.6f, .hf = 0.6f, .lf = 1.0f,
      .lateGain = 0.08f, .diffusion = 0.5f, .mod = 0.4f, .rWall = 0.0f, .rFloor = 0.4f, .rCeil = 0.0f,
      .erGain = 0.6f, .erLP = 9000, .scatterN = 10, .scatterMin = 10, .scatterMax = 80, .scatterGain = 0.15f,
      .echoMs = { 420, 900, 1350 }, .echoGain = { 0.25f, 0.35f, 0.2f }, .ambience = AmbWind, .calib = 3,
      .pRT = 2.4f, .pSize = 1.0f, .pDelay = 200, .pHF = 0.55f },

    // ───────────────────────── ILLES BALEARS I L'ALGUER ─────────────────────────
    { .name = "La Seu de Mallorca", .place = "Palma · Mallorca",
      .desc = { "Una de les naus gòtiques més altes d'Europa. Immensa, gairebé infinita.",
                "Una de las naves góticas más altas de Europa. Inmensa, casi infinita.",
                "One of the tallest Gothic naves in Europe. Immense, almost endless." },
      .portaName = { "la capella del Santíssim", "la capilla del Santísimo", "the Blessed Sacrament chapel" },
      .region = Illes, .shape = Shape::Nave, .L = 109.5f, .W = 33, .H = 38, .rt = 7.8f, .hf = 0.48f, .lf = 1.07f,
      .density = 1.1f, .diffusion = 0.75f, .mod = 0.2f, .rWall = 0.94f, .rFloor = 0.88f, .rCeil = 0.92f,
      .erGain = 0.6f, .erLP = 7500, .calib = 1, .pRT = 3.0f, .pSize = 0.7f, .pDelay = 50, .pHF = 0.7f },

    { .name = "El Llac Subterrani", .place = "Portocristo · Mallorca",
      .desc = { "El llac subterrani dels concerts amb barques: ecos sobre l'aigua i una cua humida.",
                "El lago subterráneo de los conciertos en barca: ecos sobre el agua y una cola húmeda.",
                "The underground lake of the boat concerts: echoes over water, a long humid tail." },
      .portaName = { "el llac gran", "el lago grande", "the great lake" },
      .region = Illes, .shape = Shape::Cave, .L = 115, .W = 30, .H = 12, .rt = 4, .hf = 0.58f, .lf = 1.05f,
      .density = 1.1f, .diffusion = 0.8f, .mod = 0.4f, .rWall = 0.88f, .rFloor = 0.92f, .rCeil = 0.85f,
      .erGain = 0.65f, .erLP = 6500, .jitter = 0.7f, .scatterN = 40, .scatterMin = 10, .scatterMax = 120,
      .scatterGain = 0.25f, .ambience = AmbCave, .calib = 1, .pRT = 7.0f, .pSize = 2.2f, .pDelay = 150,
      .pHF = 0.4f },

    { .name = "La Naveta des Tudons", .place = "Ciutadella · Menorca",
      .desc = { "Sepulcre prehistòric de pedra seca. Minúscula i arcaica: el so més antic.",
                "Sepulcro prehistórico de piedra seca. Minúscula y arcaica: el sonido más antiguo.",
                "A prehistoric dry-stone tomb. Tiny and archaic: the oldest sound of all." },
      .portaName = { "la cambra de dalt", "la cámara superior", "the upper chamber" },
      .region = Illes, .shape = Shape::Rect, .L = 7.45f, .W = 2.45f, .H = 2.25f, .rt = 0.4f, .hf = 0.7f,
      .lf = 1.2f, .lateGain = 0.8f, .density = 1.2f, .diffusion = 0.6f, .rWall = 0.75f, .rFloor = 0.6f,
      .rCeil = 0.7f, .erGain = 0.9f, .erLP = 6500, .jitter = 0.5f, .flutter = 0.55f, .flutterMs = 14.3f,
      .calib = 1, .pRT = 0.22f, .pSize = 0.4f, .pDelay = 6, .pHF = 0.5f, .spkX = 0.15f, .micX = 0.8f },

    { .name = "Coves de Neptú", .place = "Capo Caccia · l'Alguer",
      .desc = { "Cova marina oberta al mar: greu d'onada i roca humida.",
                "Cueva marina abierta al mar: grave de ola y roca húmeda.",
                "A sea cave open to the waves: surging lows and wet rock." },
      .portaName = { "el mar obert", "el mar abierto", "the open sea" },
      .region = Illes, .shape = Shape::Cave, .L = 100, .W = 25, .H = 12, .rt = 3.4f, .hf = 0.61f, .lf = 1,
      .diffusion = 0.75f, .mod = 0.45f, .rWall = 0.88f, .rFloor = 0.9f, .rCeil = 0.85f, .erGain = 0.7f,
      .erLP = 6500, .jitter = 0.6f, .scatterN = 25, .scatterMin = 10, .scatterMax = 100, .scatterGain = 0.2f,
      .modeHz = { 38, 60, 0 }, .modeQ = 5, .modeGain = 0.4f, .breath = 0.6f, .ambience = AmbSea, .calib = 1,
      .pRT = 0.5f, .pSize = 2.0f, .pDelay = 200, .pHF = 0.7f },

    // ═════════════════════════ 1.2 · NOVES CAMBRES ═════════════════════════
    // (s'afegeixen al final perquè els projectes i els presets antics continuen igual)

    // ── El Baix Maestrat i voltants
    { .name = "L'Ermita de Sant Gregori", .place = "Benicarló · Baix Maestrat",
      .desc = { "Ermita blanca de nau única, de romeria i de festa. Pedra emblanquinada: íntima i clara.",
                "Ermita blanca de nave única, de romería y de fiesta. Piedra encalada: íntima y clara.",
                "A whitewashed single-nave hermitage of pilgrimages and feasts. Intimate and clear." },
      .portaName = { "el porxo de la romeria", "el porche de la romería", "the pilgrims' porch" },
      .region = Maestrat, .shape = Shape::Nave, .L = 18, .W = 7, .H = 8, .rt = 1.9f, .hf = 0.7f, .lf = 1.08f,
      .diffusion = 0.6f, .mod = 0.2f, .rWall = 0.88f, .rFloor = 0.8f, .rCeil = 0.85f, .erGain = 0.85f, .erLP = 8500,
      .calib = 2, .pRT = 0.5f, .pSize = 1.4f, .pDelay = 25, .pHF = 0.8f },

    { .name = "L'Arxiprestal de Vinaròs", .place = "L'Assumpció · Vinaròs",
      .desc = { "Gran nau única renaixentista, amb capelles i portada barroca. Ampla, solemne i de mar.",
                "Gran nave única renacentista, con capillas y portada barroca. Amplia, solemne y marinera.",
                "A great Renaissance single nave with side chapels. Broad, solemn and seaside." },
      .portaName = { "el campanar", "el campanario", "the bell tower" },
      .region = Maestrat, .shape = Shape::Nave, .L = 50, .W = 16, .H = 18, .rt = 4.3f, .hf = 0.56f, .lf = 1.15f,
      .diffusion = 0.7f, .mod = 0.2f, .rWall = 0.92f, .rFloor = 0.85f, .rCeil = 0.9f, .erGain = 0.7f, .erLP = 8000,
      .scatterN = 12, .scatterMin = 12, .scatterMax = 60, .scatterGain = 0.15f,
      .bells = 0.35f, .bellNote = 5, .calib = 2, .pRT = 1.2f, .pSize = 0.7f, .pDelay = 45, .pHF = 0.6f },

    { .name = "La Pietat d'Ulldecona", .place = "Serra de Godall · Ulldecona",
      .desc = { "Santuari gòtic als peus de la serra. Nau estreta de pedra viva, ressonant i recollida.",
                "Santuario gótico al pie de la sierra. Nave estrecha de piedra viva, resonante y recogida.",
                "A Gothic sanctuary below the hills. A narrow nave of bare stone, resonant and close." },
      .portaName = { "la casa de l'ermità", "la casa del ermitaño", "the hermit's house" },
      .region = Maestrat, .shape = Shape::Nave, .L = 25, .W = 8, .H = 10, .rt = 2.6f, .hf = 0.64f, .lf = 1.15f,
      .diffusion = 0.6f, .mod = 0.2f, .rWall = 0.9f, .rFloor = 0.82f, .rCeil = 0.88f, .erGain = 0.8f, .erLP = 7500,
      .flutter = 0.2f, .flutterMs = 23, .calib = 2, .pRT = 0.7f, .pSize = 0.8f, .pDelay = 30, .pHF = 0.7f },

    // ── País Valencià
    { .name = "El Monestir de la Valldigna", .place = "Simat de la Valldigna · La Safor",
      .desc = { "L'església del monestir cistercenc, entre tarongers. Pedra clara, cua llarga i serena.",
                "La iglesia del monasterio cisterciense, entre naranjos. Piedra clara, cola larga y serena.",
                "The Cistercian monastery church among orange groves. Pale stone, a long serene tail." },
      .portaName = { "el claustre del silenci", "el claustro del silencio", "the cloister of silence" },
      .region = PaisValencia, .shape = Shape::Nave, .L = 45, .W = 14, .H = 18, .rt = 4.5f, .hf = 0.55f, .lf = 1.18f,
      .diffusion = 0.7f, .mod = 0.2f, .rWall = 0.92f, .rFloor = 0.86f, .rCeil = 0.9f, .erGain = 0.7f, .erLP = 8000,
      .calib = 2, .pRT = 1.1f, .pSize = 1.3f, .pDelay = 50, .pHF = 0.75f },

    { .name = "L'Aljub del Castell", .place = "Castell de Xàtiva · La Costera",
      .desc = { "Cisterna de volta estucada sota el castell. Petita però interminable: aigua i calç.",
                "Aljibe de bóveda estucada bajo el castillo. Pequeño pero interminable: agua y cal.",
                "A lime-plastered vaulted cistern under the castle. Small yet endless: water and lime." },
      .portaName = { "la boca de l'aljub", "la boca del aljibe", "the cistern mouth" },
      .region = PaisValencia, .shape = Shape::Rect, .L = 12, .W = 5, .H = 6, .rt = 3.2f, .hf = 0.64f, .lf = 0.95f,
      .density = 0.8f, .diffusion = 0.45f, .mod = 0.3f, .rWall = 0.95f, .rFloor = 0.95f, .rCeil = 0.95f, .erGain = 0.9f,
      .erLP = 7000, .flutter = 0.5f, .flutterMs = 29, .modeHz = { 29, 34, 57 }, .modeQ = 6, .modeGain = 0.35f,
      .ambience = AmbCave, .calib = 2, .pRT = 0.8f, .pSize = 1.8f, .pDelay = 20, .pHF = 0.7f, .kind = KindCave },

    { .name = "L'Òpera Blanca", .place = "Ciutat de les Arts · València",
      .desc = { "Sala d'òpera moderna en ferradura, sota la closca blanca. Clara, propera i amb cos.",
                "Sala de ópera moderna en herradura, bajo la cáscara blanca. Clara, cercana y con cuerpo.",
                "A modern horseshoe opera hall under the white shell. Clear, close and full." },
      .portaName = { "el vestíbul de vidre", "el vestíbulo de vidrio", "the glass foyer" },
      .region = PaisValencia, .shape = Shape::Rect, .L = 30, .W = 26, .H = 22, .rt = 1.4f, .hf = 0.89f, .lf = 1.0f,
      .diffusion = 0.75f, .mod = 0.15f, .rWall = 0.8f, .rFloor = 0.6f, .rCeil = 0.85f, .erGain = 0.75f, .erLP = 11000,
      .scatterN = 24, .scatterMin = 8, .scatterMax = 45, .scatterGain = 0.2f, .calib = 2,
      .pRT = 3.5f, .pSize = 1.6f, .pDelay = 60, .pHF = 0.7f },

    { .name = "L'Ull", .place = "Ciutat de les Arts · València",
      .desc = { "La cúpula en forma d'ull damunt de l'aigua. Formigó que focalitza: el so torna al centre.",
                "La cúpula en forma de ojo sobre el agua. Hormigón que focaliza: el sonido vuelve al centro.",
                "The eye-shaped dome above the water. Focusing concrete: sound returns to the centre." },
      .portaName = { "la bassa de fora", "el estanque exterior", "the outside pool" },
      .region = PaisValencia, .shape = Shape::Dome, .L = 26, .W = 26, .H = 16, .rt = 2.3f, .hf = 0.72f, .lf = 1.04f,
      .diffusion = 0.55f, .mod = 0.2f, .rWall = 0.92f, .rFloor = 0.7f, .rCeil = 0.95f, .erGain = 0.8f, .erLP = 10000,
      .flutter = 0.55f, .flutterMs = 76, .calib = 2, .pRT = 0.6f, .pSize = 2.2f, .pDelay = 80, .pHF = 0.8f },

    { .name = "La Sala del Túria", .place = "Jardí del Túria · València",
      .desc = { "Sala de concerts al vell llit del riu, de fusta i pedra. Rodona, càlida i precisa.",
                "Sala de conciertos en el viejo cauce del río, de madera y piedra. Redonda, cálida y precisa.",
                "A concert hall in the old riverbed, wood and stone. Rounded, warm and precise." },
      .portaName = { "el vestíbul de vidre", "el vestíbulo de vidrio", "the glass foyer" },
      .region = PaisValencia, .shape = Shape::Rect, .L = 45, .W = 30, .H = 16, .rt = 2.0f, .hf = 0.82f, .lf = 1.05f,
      .diffusion = 0.75f, .mod = 0.15f, .rWall = 0.85f, .rFloor = 0.65f, .rCeil = 0.88f, .erGain = 0.7f, .erLP = 10500,
      .scatterN = 20, .scatterMin = 10, .scatterMax = 55, .scatterGain = 0.18f, .calib = 2,
      .pRT = 4.0f, .pSize = 1.3f, .pDelay = 55, .pHF = 0.65f },

    { .name = "El Teatre Romà de Sagunt", .place = "Sagunt · Camp de Morvedre",
      .desc = { "Teatre romà excavat al turó, amb el gran mur d'escena restituït. Grades de pedra al vent.",
                "Teatro romano excavado en la colina, con el gran muro de escena restituido. Gradas al viento.",
                "A Roman theatre cut into the hill, its great stage wall restored. Stone tiers in the wind." },
      .portaName = { "el castell de dalt", "el castillo de arriba", "the castle above" },
      .region = PaisValencia, .shape = Shape::Open, .L = 90, .W = 45, .H = 25, .rt = 0.9f, .hf = 0.7f, .lf = 1.0f,
      .lateGain = 0.12f, .diffusion = 0.55f, .mod = 0.3f, .rWall = 0.0f, .rFloor = 0.6f, .rCeil = 0.0f,
      .erGain = 0.75f, .erLP = 9500, .scatterN = 34, .scatterMin = 8, .scatterMax = 90, .scatterGain = 0.3f,
      .echoMs = { 58, 175, 290 }, .echoGain = { 0.45f, 0.25f, 0.15f }, .ambience = AmbWind, .calib = 3,
      .pRT = 2.8f, .pSize = 1.0f, .pDelay = 180, .pHF = 0.6f, .spkX = 0.5f, .spkY = 0.2f, .micX = 0.5f, .micY = 0.7f },

    { .name = "El Teatre Principal", .place = "València",
      .desc = { "Teatre a la italiana de 1832: ferradura, llotges i vellut. Proper, sec i elegant.",
                "Teatro a la italiana de 1832: herradura, palcos y terciopelo. Cercano, seco y elegante.",
                "An 1832 Italian-style theatre: horseshoe, boxes and velvet. Close, dry and elegant." },
      .portaName = { "l'escenari buit", "el escenario vacío", "the empty stage" },
      .region = PaisValencia, .shape = Shape::Rect, .L = 26, .W = 20, .H = 17, .rt = 1.2f, .hf = 0.88f, .lf = 1.04f,
      .diffusion = 0.7f, .mod = 0.15f, .rWall = 0.7f, .rFloor = 0.6f, .rCeil = 0.85f, .erGain = 0.75f, .erLP = 10000,
      .scatterN = 22, .scatterMin = 6, .scatterMax = 40, .scatterGain = 0.2f, .calib = 2,
      .pRT = 2.2f, .pSize = 1.1f, .pDelay = 30, .pHF = 0.6f },

    // ── Catalunya i Catalunya Nord
    { .name = "El Monestir de Poblet", .place = "Vimbodí i Poblet · Conca de Barberà",
      .desc = { "L'església cistercenca de tres naus, panteó dels reis. Austera, immensa i greu.",
                "La iglesia cisterciense de tres naves, panteón de los reyes. Austera, inmensa y grave.",
                "The three-nave Cistercian church, pantheon of kings. Austere, vast and deep." },
      .portaName = { "el claustre", "el claustro", "the cloister" },
      .region = Catalunya, .shape = Shape::Nave, .L = 85, .W = 22, .H = 21, .rt = 5.6f, .hf = 0.5f, .lf = 1.2f,
      .density = 1.05f, .diffusion = 0.72f, .mod = 0.2f, .rWall = 0.94f, .rFloor = 0.88f, .rCeil = 0.92f,
      .erGain = 0.65f, .erLP = 7500, .scatterN = 14, .scatterMin = 15, .scatterMax = 70, .scatterGain = 0.15f,
      .calib = 2, .pRT = 1.2f, .pSize = 1.2f, .pDelay = 55, .pHF = 0.7f },

    { .name = "El Bosc de Pedra", .place = "L'Eixample · Barcelona",
      .desc = { "La gran basílica de columnes arbòries i vitralls de colors. Una cua que no s'acaba mai.",
                "La gran basílica de columnas arbóreas y vidrieras de colores. Una cola que no acaba nunca.",
                "The great basilica of tree-like columns and coloured glass. A tail that never ends." },
      .portaName = { "les torres", "las torres", "the towers" },
      .region = Catalunya, .shape = Shape::Nave, .L = 90, .W = 45, .H = 45, .rt = 7.5f, .hf = 0.45f, .lf = 1.0f,
      .density = 1.15f, .diffusion = 0.8f, .mod = 0.25f, .rWall = 0.93f, .rFloor = 0.88f, .rCeil = 0.92f,
      .erGain = 0.55f, .erLP = 8000, .scatterN = 48, .scatterMin = 12, .scatterMax = 110, .scatterGain = 0.3f,
      .calib = 1, .pRT = 9.0f, .pSize = 1.4f, .pDelay = 90, .pHF = 0.5f },

    { .name = "El Refugi Antiaeri", .place = "Poble-sec · Barcelona",
      .desc = { "Galeries de volta excavades a mà durant la guerra. Estretes, de maó i terra: el so corre pel túnel.",
                "Galerías de bóveda excavadas a mano durante la guerra. Estrechas, de ladrillo y tierra.",
                "Hand-dug wartime vaulted galleries. Narrow brick and earth: sound runs down the tunnel." },
      .portaName = { "la galeria del fons", "la galería del fondo", "the far gallery" },
      .region = Catalunya, .shape = Shape::Cave, .L = 40, .W = 1.8f, .H = 2.2f, .rt = 0.8f, .hf = 0.55f, .lf = 0.9f,
      .lateGain = 0.9f, .density = 0.9f, .diffusion = 0.5f, .mod = 0.2f, .rWall = 0.85f, .rFloor = 0.7f, .rCeil = 0.85f,
      .erGain = 0.9f, .erLP = 6000, .jitter = 0.35f, .flutter = 0.55f, .flutterMs = 10.5f, .ambience = AmbCave,
      .calib = 2, .pRT = 2.2f, .pSize = 2.5f, .pDelay = 70, .pHF = 0.5f },

    { .name = "L'Amfiteatre de Montjuïc", .place = "Montjuïc · Barcelona",
      .desc = { "Teatre a l'aire lliure dins d'una antiga pedrera. La paret de roca retorna la veu.",
                "Teatro al aire libre dentro de una antigua cantera. La pared de roca devuelve la voz.",
                "An open-air theatre inside an old quarry. The rock face sends the voice back." },
      .portaName = { "els jardins", "los jardines", "the gardens" },
      .region = Catalunya, .shape = Shape::Open, .L = 70, .W = 50, .H = 30, .rt = 0.8f, .hf = 0.65f, .lf = 1.0f,
      .lateGain = 0.12f, .diffusion = 0.5f, .mod = 0.35f, .rWall = 0.0f, .rFloor = 0.6f, .rCeil = 0.0f,
      .erGain = 0.7f, .erLP = 9000, .scatterN = 26, .scatterMin = 10, .scatterMax = 80, .scatterGain = 0.25f,
      .echoMs = { 95, 240, 0 }, .echoGain = { 0.35f, 0.2f, 0.0f }, .ambience = AmbWind, .calib = 3,
      .pRT = 0.9f, .pSize = 1.5f, .pDelay = 120, .pHF = 0.7f, .spkX = 0.5f, .spkY = 0.2f, .micX = 0.5f, .micY = 0.75f },

    { .name = "El Claustre d'Elna", .place = "Elna · Rosselló",
      .desc = { "Claustre romànic i gòtic de marbre, obert al cel. Arcs que repiquen al voltant del jardí.",
                "Claustro románico y gótico de mármol, abierto al cielo. Arcos que repican alrededor del jardín.",
                "A Romanesque-Gothic marble cloister open to the sky. Arches ringing round the garden." },
      .portaName = { "la catedral", "la catedral", "the cathedral" },
      .region = Catalunya, .shape = Shape::Arches, .L = 30, .W = 30, .H = 5, .rt = 0.9f, .hf = 0.75f, .lf = 0.95f,
      .lateGain = 0.45f, .diffusion = 0.55f, .mod = 0.3f, .rWall = 0.85f, .rFloor = 0.8f, .rCeil = 0.6f,
      .erGain = 0.8f, .erLP = 10000, .arches = 0.4f, .archMs = 9, .ambience = AmbWind, .calib = 2,
      .pRT = 4.5f, .pSize = 1.4f, .pDelay = 60, .pHF = 0.55f, .kind = KindOutdoor },

    { .name = "La Caixa de Fusta", .place = "Glòries · Barcelona",
      .desc = { "Gran sala simfònica en forma de caixa de sabates, tota de fusta. Ampla, envoltant i càlida.",
                "Gran sala sinfónica en forma de caja de zapatos, toda de madera. Amplia, envolvente y cálida.",
                "A great shoebox symphony hall, all in wood. Broad, enveloping and warm." },
      .portaName = { "el vestíbul", "el vestíbulo", "the foyer" },
      .region = Catalunya, .shape = Shape::Rect, .L = 62, .W = 31, .H = 18, .rt = 2.1f, .hf = 0.78f, .lf = 1.08f,
      .density = 1.05f, .diffusion = 0.8f, .mod = 0.15f, .rWall = 0.88f, .rFloor = 0.65f, .rCeil = 0.88f,
      .erGain = 0.7f, .erLP = 10500, .scatterN = 26, .scatterMin = 10, .scatterMax = 60, .scatterGain = 0.2f,
      .calib = 1, .pRT = 1.2f, .pSize = 0.9f, .pDelay = 40, .pHF = 0.7f },

    { .name = "El Saló de Cent", .place = "Casa de la Ciutat · Barcelona",
      .desc = { "La sala del Consell de Cent (1372): arcs de diafragma i embigat pintat. Pedra amb sostre de fusta.",
                "La sala del Consell de Cent (1372): arcos diafragma y artesonado pintado. Piedra con techo de madera.",
                "The Council of One Hundred hall (1372): diaphragm arches and painted beams. Stone under timber." },
      .portaName = { "el pati gòtic", "el patio gótico", "the Gothic courtyard" },
      .region = Catalunya, .shape = Shape::Arches, .L = 27, .W = 13, .H = 13, .rt = 3.0f, .hf = 0.64f, .lf = 0.9f,
      .diffusion = 0.65f, .mod = 0.15f, .rWall = 0.9f, .rFloor = 0.8f, .rCeil = 0.75f, .erGain = 0.8f, .erLP = 8500,
      .arches = 0.25f, .archMs = 30, .calib = 2, .pRT = 0.9f, .pSize = 0.9f, .pDelay = 35, .pHF = 0.75f },

    { .name = "El Saló del Tinell", .place = "Palau Reial Major · Barcelona",
      .desc = { "Sala reial de 1370 amb sis grans arcs de diafragma. Pedra i fusta: majestuosa i rodona.",
                "Sala real de 1370 con seis grandes arcos diafragma. Piedra y madera: majestuosa y redonda.",
                "A 1370 royal hall with six great diaphragm arches. Stone and timber: majestic and round." },
      .portaName = { "la capella de Santa Àgata", "la capilla de Santa Àgata", "St Agatha's chapel" },
      .region = Catalunya, .shape = Shape::Arches, .L = 33.5f, .W = 17, .H = 12, .rt = 4.2f, .hf = 0.61f, .lf = 0.88f,
      .diffusion = 0.65f, .mod = 0.15f, .rWall = 0.92f, .rFloor = 0.82f, .rCeil = 0.78f, .erGain = 0.75f, .erLP = 8000,
      .arches = 0.3f, .archMs = 32, .calib = 1, .pRT = 3.0f, .pSize = 0.6f, .pDelay = 30, .pHF = 0.6f },

    { .name = "El Teatre de la Rambla", .place = "La Rambla · Barcelona",
      .desc = { "Gran teatre d'òpera en ferradura, amb cinc pisos de llotges. Vellut, or i una veu que vola.",
                "Gran teatro de ópera en herradura, con cinco pisos de palcos. Terciopelo, oro y una voz que vuela.",
                "A grand horseshoe opera house with five tiers of boxes. Velvet, gold and a voice that soars." },
      .portaName = { "el saló dels miralls", "el salón de los espejos", "the hall of mirrors" },
      .region = Catalunya, .shape = Shape::Rect, .L = 33, .W = 28, .H = 22, .rt = 1.3f, .hf = 0.87f, .lf = 1.04f,
      .diffusion = 0.72f, .mod = 0.15f, .rWall = 0.7f, .rFloor = 0.6f, .rCeil = 0.85f, .erGain = 0.75f, .erLP = 10500,
      .scatterN = 30, .scatterMin = 6, .scatterMax = 45, .scatterGain = 0.22f, .calib = 2,
      .pRT = 1.6f, .pSize = 0.6f, .pDelay = 30, .pHF = 0.8f },

    // ── Illes Balears i l'Alguer
    { .name = "El Pati de Bellver", .place = "Castell de Bellver · Palma",
      .desc = { "El pati rodó del castell gòtic, envoltat de dos pisos d'arcs. Un eco circular que gira.",
                "El patio redondo del castillo gótico, rodeado de dos pisos de arcos. Un eco circular que gira.",
                "The round courtyard of the Gothic castle, ringed by two storeys of arches. A circling echo." },
      .portaName = { "la torre de l'homenatge", "la torre del homenaje", "the keep" },
      .region = Illes, .shape = Shape::Circle, .L = 20, .W = 20, .H = 12, .rt = 0.9f, .hf = 0.75f, .lf = 1.0f,
      .lateGain = 0.4f, .diffusion = 0.5f, .mod = 0.3f, .rWall = 0.9f, .rFloor = 0.8f, .rCeil = 0.0f,
      .erGain = 0.85f, .erLP = 9500, .flutter = 0.6f, .flutterMs = 58, .arches = 0.25f, .archMs = 11,
      .ambience = AmbWind, .calib = 2, .pRT = 1.8f, .pSize = 0.5f, .pDelay = 25, .pHF = 0.6f, .kind = KindOutdoor },

    { .name = "La Cova del Contrabandista", .place = "Sant Miquel · Eivissa",
      .desc = { "Cova de penya-segat que feien servir els contrabandistes. Estalactites, aigua i mar a sota.",
                "Cueva de acantilado que usaban los contrabandistas. Estalactitas, agua y mar debajo.",
                "A cliff cave once used by smugglers. Stalactites, dripping water and the sea below." },
      .portaName = { "la boca sobre el mar", "la boca sobre el mar", "the mouth above the sea" },
      .region = Illes, .shape = Shape::Cave, .L = 50, .W = 15, .H = 8, .rt = 2.0f, .hf = 0.68f, .lf = 1.0f,
      .diffusion = 0.78f, .mod = 0.4f, .rWall = 0.88f, .rFloor = 0.9f, .rCeil = 0.85f, .erGain = 0.75f, .erLP = 6500,
      .jitter = 0.65f, .scatterN = 28, .scatterMin = 8, .scatterMax = 80, .scatterGain = 0.25f,
      .modeHz = { 47, 0, 0 }, .modeQ = 5, .modeGain = 0.25f, .breath = 0.4f, .ambience = AmbSea, .calib = 2,
      .pRT = 0.5f, .pSize = 2.0f, .pDelay = 150, .pHF = 0.7f },

    { .name = "La Llotja de Palma", .place = "Palma · Mallorca",
      .desc = { "La gran sala gòtica de mercaders, amb columnes helicoïdals com palmeres. Pedra i llum.",
                "La gran sala gótica de mercaderes, con columnas helicoidales como palmeras. Piedra y luz.",
                "The great Gothic merchants' hall, spiral columns like palm trees. Stone and light." },
      .portaName = { "el port", "el puerto", "the harbour" },
      .region = Illes, .shape = Shape::Rect, .L = 40, .W = 28, .H = 16, .rt = 5.0f, .hf = 0.52f, .lf = 1.18f,
      .diffusion = 0.75f, .mod = 0.2f, .rWall = 0.93f, .rFloor = 0.88f, .rCeil = 0.92f, .erGain = 0.7f, .erLP = 8000,
      .scatterN = 18, .scatterMin = 10, .scatterMax = 60, .scatterGain = 0.2f, .calib = 2,
      .pRT = 0.7f, .pSize = 2.0f, .pDelay = 70, .pHF = 0.7f },
    };
    return spaces;
}

constexpr int kNumSpaces = 51;

} // namespace volta
