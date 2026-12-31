#include "PluginEditor.h"

using champin::Lang;
using champin::Tr;

static champin::Palette pimentoPalette()
{
    champin::Palette p;
    p.bg = juce::Colour (0xff4a130a);  p.ink = juce::Colour (0xfffdebd3);
    p.accent = juce::Colour (0xffe8622a); p.accent2 = juce::Colour (0xfff2b441);
    p.line = juce::Colour (0x40fdebd3); p.chip = juce::Colour (0xff5e1b0e); p.stage = juce::Colour (0xff5a190c);
    p.knob = juce::Colour (0xff6a2213); p.onAccent = juce::Colour (0xff2a0a04); p.dark = true;
    return p;
}
using namespace pimento;
static constexpr int kHead = 128, kFoot = 50, kCard = 180;

//==============================================================================
struct PimentoPreset { int group; Tr name; float g[4], f[4], q[4], pim; int scale; };
// l'ordre no es toca: la sessió guarda el número. Els nous, al final
static const PimentoPreset kPresets[] = {
    { 6, { "Pla", "Plano", "Flat" }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 80.0f, 400.0f, 2500.0f, 10000.0f }, { 0.9f, 0.9f, 0.9f, 0.7f }, 0.3f, 0 },
    { 0, { "Veu principal", "Voz principal", "Lead vocal" }, { -3.0f, -2.5f, 2.5f, 2.5f }, { 90.0f, 280.0f, 3200.0f, 11000.0f }, { 0.7f, 1.0f, 0.8f, 0.7f }, 0.25f, 0 },
    { 1, { "Contrabaix natural", "Contrabajo natural", "Natural double bass" }, { 1.5f, -2.5f, 2.0f, 0.0f }, { 65.0f, 240.0f, 1000.0f, 8000.0f }, { 0.8f, 1.1f, 0.8f, 0.7f }, 0.3f, 0 },
    { 3, { "Bombo amb pes", "Bombo con peso", "Heavy kick" }, { 3.5f, -4.0f, 2.5f, 0.0f }, { 65.0f, 320.0f, 3200.0f, 8000.0f }, { 1.0f, 0.9f, 0.9f, 0.7f }, 0.35f, 0 },
    { 3, { "Caixa amb cos", "Caja con cuerpo", "Full snare" }, { -2.0f, 3.0f, 1.5f, 1.0f }, { 80.0f, 210.0f, 3000.0f, 9000.0f }, { 0.8f, 1.1f, 0.9f, 0.7f }, 0.35f, 0 },
    { 2, { "Guitarra ac\xc3\xba" "stica", "Guitarra ac\xc3\xba" "stica", "Acoustic guitar" }, { -3.0f, -1.5f, 1.5f, 2.0f }, { 90.0f, 240.0f, 3500.0f, 9000.0f }, { 0.8f, 1.0f, 0.8f, 0.7f }, 0.2f, 0 },
    { 2, { "Guitarra flamenca", "Guitarra flamenca", "Flamenco guitar" }, { -2.5f, -2.0f, 2.5f, 1.5f }, { 105.0f, 420.0f, 2800.0f, 8500.0f }, { 0.9f, 1.0f, 0.8f, 0.7f }, 0.3f, 0 },
    { 5, { "M\xc3\xa0" "ster suau", "M\xc3\xa1" "ster suave", "Gentle master" }, { 0.8f, -1.0f, 0.6f, 1.2f }, { 65.0f, 300.0f, 3000.0f, 12000.0f }, { 0.7f, 0.7f, 0.7f, 0.6f }, 0.15f, 0 },
    { 0, { "Veu propera i suau", "Voz cercana y suave", "Close, soft vocal" }, { 1.0f, -2.0f, -1.0f, 3.0f }, { 140.0f, 380.0f, 3000.0f, 11000.0f }, { 0.8f, 1.0f, 1.1f, 0.6f }, 0.25f, 0 },
    { 0, { "Veu amb m\xc3\xa9" "s pres\xc3\xa8" "ncia", "Voz con m\xc3\xa1" "s presencia", "Vocal with presence" }, { -4.0f, -2.5f, 3.5f, 1.5f }, { 100.0f, 300.0f, 3500.0f, 10000.0f }, { 0.7f, 1.0f, 0.8f, 0.7f }, 0.35f, 0 },
    { 0, { "Veu greu, m\xc3\xa9" "s neta", "Voz grave, m\xc3\xa1" "s limpia", "Deep voice, cleaner" }, { -2.5f, -3.5f, 2.0f, 2.0f }, { 120.0f, 240.0f, 2800.0f, 10000.0f }, { 0.9f, 1.2f, 0.8f, 0.7f }, 0.2f, 0 },
    { 0, { "Veu fina, amb m\xc3\xa9" "s cos", "Voz fina, con m\xc3\xa1" "s cuerpo", "Thin voice, fuller" }, { 2.0f, 2.0f, -1.0f, 0.5f }, { 170.0f, 280.0f, 3500.0f, 11000.0f }, { 0.8f, 0.8f, 1.2f, 0.7f }, 0.4f, 0 },
    { 0, { "Veu flamenca", "Voz flamenca", "Flamenco vocal" }, { -3.0f, 1.5f, 2.5f, 1.0f }, { 100.0f, 550.0f, 2500.0f, 9000.0f }, { 0.8f, 0.8f, 0.8f, 0.7f }, 0.45f, 0 },
    { 0, { "Cors", "Coros", "Backing vocals" }, { -5.0f, -2.5f, -1.5f, 2.5f }, { 120.0f, 350.0f, 2500.0f, 10000.0f }, { 0.6f, 0.9f, 0.8f, 0.6f }, 0.15f, 0 },
    { 0, { "Veu parlada", "Voz hablada", "Spoken voice" }, { -3.0f, -2.5f, 2.5f, 1.0f }, { 85.0f, 250.0f, 3000.0f, 9000.0f }, { 0.7f, 1.0f, 0.8f, 0.7f }, 0.1f, 0 },
    { 1, { "Contrabaix amb arc", "Contrabajo con arco", "Bowed double bass" }, { 1.5f, -2.0f, -2.0f, 0.5f }, { 80.0f, 250.0f, 2200.0f, 8000.0f }, { 0.8f, 1.0f, 1.0f, 0.7f }, 0.2f, 0 },
    { 1, { "Contrabaix amb m\xc3\xa9" "s definici\xc3\xb3" "", "Contrabajo con m\xc3\xa1" "s definici\xc3\xb3" "n", "Double bass, more definition" }, { -1.0f, -3.0f, 4.0f, 1.5f }, { 60.0f, 220.0f, 1000.0f, 5500.0f }, { 0.8f, 1.0f, 0.7f, 0.7f }, 0.4f, 0 },
    { 1, { "Baix el\xc3\xa8" "ctric rod\xc3\xb3" "", "Bajo el\xc3\xa9" "ctrico redondo", "Round electric bass" }, { 2.0f, -1.5f, 1.0f, -1.5f }, { 80.0f, 320.0f, 950.0f, 5500.0f }, { 0.8f, 0.9f, 0.8f, 0.7f }, 0.4f, 0 },
    { 1, { "Baix el\xc3\xa8" "ctric amb pua", "Bajo el\xc3\xa9" "ctrico con p\xc3\xba" "a", "Picked electric bass" }, { 1.5f, -2.5f, 3.0f, 1.0f }, { 80.0f, 300.0f, 1300.0f, 5500.0f }, { 0.9f, 1.0f, 0.8f, 0.7f }, 0.45f, 0 },
    { 1, { "Baix de sintetitzador", "Bajo de sintetizador", "Synth bass" }, { 3.0f, -2.5f, 1.5f, -1.0f }, { 50.0f, 280.0f, 1100.0f, 6000.0f }, { 0.8f, 0.8f, 0.8f, 0.7f }, 0.5f, 0 },
    { 2, { "Guitarra cl\xc3\xa0" "ssica", "Guitarra cl\xc3\xa1" "sica", "Classical guitar" }, { -2.0f, -2.0f, 2.0f, 2.0f }, { 110.0f, 480.0f, 2800.0f, 9000.0f }, { 0.9f, 0.9f, 0.8f, 0.6f }, 0.15f, 0 },
    { 2, { "Guitarra ac\xc3\xba" "stica rascada", "Guitarra ac\xc3\xba" "stica rasgueada", "Strummed acoustic guitar" }, { -3.5f, -2.5f, 1.0f, 2.0f }, { 100.0f, 250.0f, 3500.0f, 9000.0f }, { 0.6f, 0.8f, 0.9f, 0.6f }, 0.15f, 0 },
    { 2, { "Guitarra el\xc3\xa8" "ctrica neta", "Guitarra el\xc3\xa9" "ctrica limpia", "Clean electric guitar" }, { -4.0f, -1.5f, 2.0f, 1.5f }, { 90.0f, 350.0f, 2400.0f, 7500.0f }, { 0.7f, 0.9f, 0.8f, 0.7f }, 0.3f, 0 },
    { 2, { "Guitarra el\xc3\xa8" "ctrica distorsionada", "Guitarra el\xc3\xa9" "ctrica distorsionada", "Distorted electric guitar" }, { -4.0f, -2.0f, 2.0f, -2.0f }, { 100.0f, 400.0f, 1800.0f, 7500.0f }, { 0.7f, 0.9f, 0.8f, 0.7f }, 0.3f, 0 },
    { 2, { "Band\xc3\xba" "rria i lla\xc3\xbc" "t", "Bandurria y la\xc3\xba" "d", "Bandurria and lute" }, { -4.0f, 2.0f, -1.5f, 1.5f }, { 110.0f, 280.0f, 3200.0f, 9500.0f }, { 0.7f, 0.8f, 1.1f, 0.7f }, 0.2f, 0 },
    { 2, { "Piano de cua", "Piano de cola", "Grand piano" }, { 1.0f, -2.0f, 1.5f, 1.5f }, { 80.0f, 300.0f, 3500.0f, 10000.0f }, { 0.8f, 0.8f, 0.7f, 0.6f }, 0.15f, 0 },
    { 2, { "Piano de paret", "Piano de pared", "Upright piano" }, { 1.5f, -2.5f, 1.5f, 2.0f }, { 110.0f, 280.0f, 3000.0f, 9000.0f }, { 0.8f, 0.9f, 0.7f, 0.6f }, 0.25f, 0 },
    { 2, { "Cordes", "Cuerdas", "Strings" }, { -2.0f, 1.5f, -1.5f, 1.0f }, { 80.0f, 260.0f, 3100.0f, 10000.0f }, { 0.7f, 0.7f, 1.0f, 0.6f }, 0.15f, 0 },
    { 2, { "Metalls", "Metales", "Brass" }, { -2.0f, -1.5f, 1.5f, 1.0f }, { 80.0f, 600.0f, 2200.0f, 8000.0f }, { 0.7f, 1.1f, 0.8f, 0.7f }, 0.3f, 0 },
    { 3, { "Bombo sec", "Bombo seco", "Dry kick" }, { 1.5f, -5.0f, 4.0f, 1.0f }, { 80.0f, 350.0f, 3500.0f, 8000.0f }, { 1.3f, 0.8f, 0.9f, 0.7f }, 0.25f, 0 },
    { 3, { "Caixa brillant", "Caja brillante", "Bright snare" }, { -3.0f, -2.0f, 3.0f, 3.0f }, { 80.0f, 450.0f, 3500.0f, 8500.0f }, { 0.8f, 1.2f, 0.8f, 0.7f }, 0.35f, 0 },
    { 3, { "Toms", "Toms", "Toms" }, { 2.5f, -3.5f, 3.0f, 1.0f }, { 110.0f, 380.0f, 4000.0f, 9000.0f }, { 1.0f, 0.9f, 0.8f, 0.7f }, 0.3f, 0 },
    { 3, { "Plats", "Platos", "Cymbals" }, { -8.0f, -3.0f, -1.5f, 1.5f }, { 150.0f, 350.0f, 3500.0f, 10000.0f }, { 0.4f, 0.7f, 0.9f, 0.6f }, 0.1f, 0 },
    { 3, { "Caix\xc3\xb3" " flamenc", "Caj\xc3\xb3" "n flamenco", "Caj\xc3\xb3" "n" }, { 1.5f, -3.0f, 3.2f, 2.5f }, { 100.0f, 330.0f, 3500.0f, 9000.0f }, { 1.0f, 1.0f, 0.8f, 0.7f }, 0.3f, 0 },
    { 3, { "Congues", "Congas", "Congas" }, { 0.5f, 1.2f, 3.5f, 1.5f }, { 100.0f, 210.0f, 3000.0f, 8000.0f }, { 1.1f, 1.0f, 0.8f, 0.7f }, 0.25f, 0 },
    { 3, { "Darbuka", "Darbuka", "Darbuka" }, { 1.8f, -2.0f, 3.2f, 2.0f }, { 155.0f, 330.0f, 2800.0f, 8500.0f }, { 1.1f, 1.0f, 0.8f, 0.7f }, 0.3f, 0 },
    { 3, { "Tabals i surdos", "Tambores y surdos", "Bass drums and surdos" }, { 3.0f, -3.0f, 2.5f, 0.0f }, { 70.0f, 280.0f, 2500.0f, 8000.0f }, { 0.9f, 0.8f, 0.8f, 0.7f }, 0.35f, 0 },
    { 3, { "Palmes", "Palmas", "Hand claps" }, { -8.0f, -3.0f, 2.0f, 1.5f }, { 140.0f, 350.0f, 2200.0f, 8500.0f }, { 0.5f, 0.7f, 0.8f, 0.7f }, 0.2f, 0 },
    { 3, { "Shaker i cascavells", "Shaker y cascabeles", "Shaker and bells" }, { -10.0f, -6.0f, -1.0f, 1.5f }, { 150.0f, 450.0f, 3000.0f, 9000.0f }, { 0.4f, 0.5f, 0.9f, 0.6f }, 0.1f, 0 },
    { 4, { "Bus de bateria", "Bus de bater\xc3\xad" "a", "Drum bus" }, { 1.5f, -2.0f, 1.5f, 1.5f }, { 70.0f, 350.0f, 3500.0f, 10000.0f }, { 0.9f, 0.8f, 0.7f, 0.7f }, 0.3f, 0 },
    { 4, { "Bus de percussi\xc3\xb3" "", "Bus de percusi\xc3\xb3" "n", "Percussion bus" }, { 2.0f, -2.0f, 2.0f, 1.5f }, { 80.0f, 320.0f, 2800.0f, 9000.0f }, { 0.8f, 0.8f, 0.7f, 0.7f }, 0.35f, 0 },
    { 4, { "Bus de veus", "Bus de voces", "Vocal bus" }, { -2.5f, -1.5f, 1.2f, 1.5f }, { 100.0f, 300.0f, 3000.0f, 11000.0f }, { 0.7f, 0.8f, 0.7f, 0.6f }, 0.2f, 0 },
    { 4, { "Bus de guitarres", "Bus de guitarras", "Guitar bus" }, { -3.0f, -1.5f, -1.5f, 1.5f }, { 100.0f, 280.0f, 2800.0f, 9500.0f }, { 0.7f, 0.8f, 0.7f, 0.6f }, 0.2f, 0 },
    { 4, { "Base sense tapar la veu", "Base sin tapar la voz", "Backing track, vocal space" }, { 0.0f, -1.5f, -2.5f, 0.5f }, { 80.0f, 320.0f, 3000.0f, 11000.0f }, { 0.9f, 0.8f, 0.7f, 0.7f }, 0.1f, 0 },
    { 5, { "M\xc3\xa0" "ster m\xc3\xa9" "s brillant", "M\xc3\xa1" "ster m\xc3\xa1" "s brillante", "Brighter master" }, { 0.5f, -0.8f, 0.8f, 2.0f }, { 60.0f, 300.0f, 3500.0f, 11000.0f }, { 0.7f, 0.7f, 0.6f, 0.6f }, 0.12f, 0 },
    { 5, { "M\xc3\xa0" "ster m\xc3\xa9" "s c\xc3\xa0" "lid", "M\xc3\xa1" "ster m\xc3\xa1" "s c\xc3\xa1" "lido", "Warmer master" }, { 1.2f, 0.8f, -0.8f, -0.5f }, { 80.0f, 240.0f, 3200.0f, 10000.0f }, { 0.7f, 0.6f, 0.7f, 0.6f }, 0.3f, 0 },
    { 5, { "Mescla massa estrident", "Mezcla demasiado estridente", "Mix too harsh" }, { 0.8f, 0.5f, -2.2f, -1.0f }, { 80.0f, 300.0f, 3300.0f, 9000.0f }, { 0.7f, 0.7f, 0.9f, 0.6f }, 0.12f, 0 },
    { 5, { "Mescla massa t\xc3\xa8" "rbola", "Mezcla demasiado turbia", "Mix too muddy" }, { -0.5f, -2.2f, 1.2f, 1.0f }, { 70.0f, 270.0f, 2800.0f, 10000.0f }, { 0.7f, 0.8f, 0.7f, 0.6f }, 0.1f, 0 },
    { 6, { "Tel\xc3\xa8" "fon", "Tel\xc3\xa9" "fono", "Telephone" }, { -12.0f, -6.0f, 8.0f, -12.0f }, { 150.0f, 220.0f, 1700.0f, 5000.0f }, { 0.3f, 0.6f, 0.7f, 0.7f }, 0.7f, 0 },
    { 6, { "R\xc3\xa0" "dio antiga", "Radio antigua", "Old radio" }, { -12.0f, 4.0f, 4.0f, -10.0f }, { 110.0f, 800.0f, 1600.0f, 5500.0f }, { 0.3f, 0.8f, 0.9f, 0.7f }, 0.8f, 0 },
    { 6, { "So apagat", "Sonido apagado", "Muffled" }, { 3.0f, 0.0f, -12.0f, -12.0f }, { 90.0f, 300.0f, 3000.0f, 5000.0f }, { 0.7f, 0.8f, 0.4f, 0.6f }, 0.25f, 0 },
    { 6, { "Saturaci\xc3\xb3" " forta", "Saturaci\xc3\xb3" "n fuerte", "Heavy saturation" }, { 6.0f, 3.0f, 5.0f, 3.0f }, { 70.0f, 350.0f, 2200.0f, 8000.0f }, { 0.9f, 0.8f, 0.8f, 0.7f }, 1.0f, 0 },
    { 3, { "Bongos", "Bongos", "Bongos" }, { -3.0f, 1.5f, 2.5f, 1.5f }, { 100.0f, 280.0f, 3500.0f, 8500.0f }, { 0.7f, 1.0f, 0.8f, 0.7f }, 0.25f, 0 },
    { 2, { "Saxo", "Saxo", "Saxophone" }, { -2.0f, -2.0f, 1.5f, 1.0f }, { 90.0f, 650.0f, 2800.0f, 9000.0f }, { 0.7f, 1.1f, 0.8f, 0.7f }, 0.25f, 0 },
    { 0, { "Veu amb massa esses", "Voz con demasiadas eses", "Sibilant vocal" }, { -1.5f, -0.5f, 0.0f, -5.0f }, { 90.0f, 280.0f, 2500.0f, 6000.0f }, { 0.7f, 1.0f, 0.8f, 0.8f }, 0.1f, 0 },
    { 0, { "Veu nasal", "Voz nasal", "Nasal vocal" }, { -2.0f, 1.0f, -3.0f, 1.5f }, { 90.0f, 220.0f, 1000.0f, 10000.0f }, { 0.7f, 0.9f, 1.4f, 0.7f }, 0.2f, 0 },
    { 1, { "Contrabaix amb pastilla", "Contrabajo con pastilla", "Double bass pickup" }, { 1.5f, 1.5f, -3.0f, -2.0f }, { 70.0f, 350.0f, 1800.0f, 5500.0f }, { 0.8f, 0.9f, 0.9f, 0.7f }, 0.3f, 0 },
    { 2, { "Guitarra amb pastilla", "Guitarra con pastilla", "Acoustic guitar pickup" }, { -1.0f, 2.0f, -3.0f, 1.0f }, { 100.0f, 230.0f, 1600.0f, 9000.0f }, { 0.8f, 0.8f, 0.9f, 0.6f }, 0.2f, 0 },
    { 5, { "Mescla amb pocs greus", "Mezcla con pocos graves", "Mix lacking lows" }, { 2.2f, 0.5f, 0.0f, -0.3f }, { 75.0f, 220.0f, 3000.0f, 10000.0f }, { 0.7f, 0.7f, 0.7f, 0.6f }, 0.25f, 0 },
};
// 0.5: colp (-1) o cos (+1) per ingredient, escampa (Sofregit, Sal, Aire) i filtres. Per número de preset; el que no hi és, neutre
struct PimentoExtra { int preset; float t[4], w[3], lo, hi; };
static const PimentoExtra kExtras[] = {
    { 1, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.15f }, 70.0f, 20000.0f },
    { 2, { 0.0f, 0.0f, -0.3f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 35.0f, 20000.0f },
    { 3, { 0.3f, 0.4f, -0.7f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 30.0f, 20000.0f },
    { 4, { 0.0f, 0.4f, -0.5f, 0.0f }, { 0.0f, 0.0f, 0.15f }, 60.0f, 20000.0f },
    { 5, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.3f }, 65.0f, 20000.0f },
    { 6, { 0.0f, 0.0f, -0.4f, 0.0f }, { 0.0f, 0.0f, 0.2f }, 70.0f, 20000.0f },
    { 8, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.25f }, 60.0f, 20000.0f },
    { 9, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.1f }, 85.0f, 20000.0f },
    { 10, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 60.0f, 20000.0f },
    { 11, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 80.0f, 20000.0f },
    { 12, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.1f }, 80.0f, 20000.0f },
    { 13, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.7f }, 120.0f, 20000.0f },
    { 14, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 75.0f, 20000.0f },
    { 16, { 0.0f, 0.0f, -0.5f, -0.4f }, { 0.0f, 0.0f, 0.0f }, 38.0f, 20000.0f },
    { 18, { 0.0f, 0.0f, -0.4f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 35.0f, 20000.0f },
    { 20, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.1f, 0.25f }, 65.0f, 20000.0f },
    { 21, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.45f }, 85.0f, 20000.0f },
    { 22, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.2f, 0.4f }, 75.0f, 20000.0f },
    { 23, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.2f, 0.0f }, 80.0f, 11000.0f },
    { 24, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.3f }, 100.0f, 20000.0f },
    { 25, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.1f, 0.3f }, 30.0f, 20000.0f },
    { 27, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.2f, 0.0f, 0.4f }, 30.0f, 20000.0f },
    { 28, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.15f, 0.2f }, 60.0f, 20000.0f },
    { 29, { -0.4f, 0.6f, -0.7f, -0.5f }, { 0.0f, 0.0f, 0.0f }, 30.0f, 20000.0f },
    { 30, { 0.0f, 0.3f, -0.6f, -0.3f }, { 0.0f, 0.0f, 0.2f }, 70.0f, 20000.0f },
    { 31, { 0.0f, 0.6f, -0.7f, -0.5f }, { 0.0f, 0.0f, 0.2f }, 45.0f, 20000.0f },
    { 32, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.3f }, 200.0f, 20000.0f },
    { 33, { 0.0f, 0.4f, -0.6f, -0.4f }, { 0.0f, 0.0f, 0.2f }, 40.0f, 20000.0f },
    { 34, { 0.0f, 0.3f, -0.6f, -0.3f }, { 0.0f, 0.0f, 0.2f }, 50.0f, 20000.0f },
    { 35, { 0.0f, 0.3f, -0.6f, -0.3f }, { 0.0f, 0.0f, 0.2f }, 60.0f, 20000.0f },
    { 36, { 0.0f, 0.4f, -0.7f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 30.0f, 20000.0f },
    { 37, { 0.0f, 0.0f, -0.3f, 0.0f }, { 0.0f, 0.25f, 0.4f }, 160.0f, 20000.0f },
    { 38, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.4f }, 250.0f, 20000.0f },
    { 39, { 0.0f, 0.3f, -0.5f, 0.0f }, { 0.0f, 0.0f, 0.25f }, 30.0f, 20000.0f },
    { 40, { 0.0f, 0.3f, -0.5f, 0.0f }, { 0.0f, 0.1f, 0.3f }, 30.0f, 20000.0f },
    { 41, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.15f, 0.4f }, 70.0f, 20000.0f },
    { 42, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.35f }, 70.0f, 20000.0f },
    { 44, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.15f }, 30.0f, 20000.0f },
    { 48, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 350.0f, 3400.0f },
    { 49, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 220.0f, 4800.0f },
    { 50, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 30.0f, 3000.0f },
    { 52, { 0.0f, 0.2f, -0.6f, -0.3f }, { 0.0f, 0.0f, 0.2f }, 100.0f, 20000.0f },
    { 53, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.15f }, 80.0f, 20000.0f },
    { 54, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 70.0f, 20000.0f },
    { 55, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 70.0f, 20000.0f },
    { 56, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 35.0f, 20000.0f },
};
static PimentoExtra extraOf (int i)
{
    for (const auto& x : kExtras) if (x.preset == i) return x;
    return { i, {}, {}, 30.0f, 20000.0f };
}

static const Tr kGroups[] = {
    { "Veus", "Voces", "Vocals" },
    { "Baixos", "Bajos", "Basses" },
    { "Cordes, tecles i vent", "Cuerdas, teclas y viento", "Strings, keys and brass" },
    { "Bateria i percussi\xc3\xb3" "", "Bater\xc3\xad" "a y percusi\xc3\xb3" "n", "Drums and percussion" },
    { "Busos", "Buses", "Buses" },
    { "M\xc3\xa0" "ster", "M\xc3\xa1" "ster", "Master" },
    { "Efectes", "Efectos", "Effects" },
};

Lang PimentoAudioProcessorEditor::lang() const { return (Lang) (int) proc.apvts.state.getProperty ("lang", 0); }

PimentoAudioProcessorEditor::PimentoAudioProcessorEditor (PimentoAudioProcessor& p)
    : AudioProcessorEditor (p), proc (p), pal (pimentoPalette()), look (pal), plat (p, pal),
      nameFont (champin::serif (25.0f)), unitFont (champin::ui (11.0f, true)), labelFont (champin::ui (15.0f)), noteFont (champin::ui (14.0f))
{
    setLookAndFeel (&look);
    addAndMakeVisible (plat);
    plat.onSelect = [this] (int) { repaint(); };
    presets.getProperties().set ("big", true);
    presets.onChange = [this] { applyPreset (presets.getSelectedId() - 1); };
    addAndMakeVisible (presets);
    for (int i = 0; i < 2; ++i)
    {
        stepBtn[i].getProperties().set ("flat", true);
        stepBtn[i].setButtonText (juce::String::fromUTF8 (i == 0 ? "\xe2\x80\xb9" : "\xe2\x80\xba"));
        stepBtn[i].onClick = [this, i] { stepPreset (i == 0 ? -1 : 1); };
        addAndMakeVisible (stepBtn[i]);
    }

    for (auto* c : { &key, &scale })
    {
        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (c == &key ? "key" : "scale")))
            c->addItemList (ch->choices, 1);
        addAndMakeVisible (*c);
    }
    keyAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "key", key);
    scaleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "scale", scale);

    out.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    out.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    out.setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (out);
    outAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "out", out);
    out.textFromValueFunction = [] (double v) { return dbText (v) + " dB"; };
    out.setDoubleClickReturnValue (true, 0.0);

    // la fitxa de cada ingredient: Hz, dB i Q sempre a la vista. Arrossega, o doble clic i escriu
    const char* suffix[3] = { "F", "G", "Q" };
    for (int b = 0; b < 4; ++b)
    {
        for (int k = 0; k < 3; ++k)
        {
            auto& s = cell[b][k];
            s.setSliderStyle (juce::Slider::LinearBar);
            look.styleSlider (s);
            s.setColour (juce::Slider::trackColourId, juce::Colour (kCol[b]).withAlpha (0.26f));
            s.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff1c0603));
            s.setColour (juce::Slider::textBoxTextColourId, pal.ink);
            cellAtt[b][k] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, juce::String (kId[b]) + suffix[k], s);
            if (k == 0) s.textFromValueFunction = [this, b] (double v)       // la nota que sona, no la que has demanat
            { return hzText (b == 3 ? (float) v : snapToScale ((float) v, key.getSelectedItemIndex(), scale.getSelectedItemIndex())); };
            if (k == 1) s.textFromValueFunction = [] (double v) { return dbText (v); };
            if (k == 2) s.textFromValueFunction = [] (double v) { return comma ((float) v, 2); };
            s.valueFromTextFunction = [] (const juce::String& t)
            {
                const auto x = t.trim().replaceCharacter (',', '.');
                return x.getDoubleValue() * (x.containsIgnoreCase ("k") ? 1000.0 : 1.0);
            };
            s.onDragStart = [this, b] { plat.select (b); };
            s.updateText();
            addAndMakeVisible (s);
        }
        cell[b][1].setDoubleClickReturnValue (false, 0.0);
        tasteBtn[b].onStateChange = [this, b]
        {
            if (tasteBtn[b].isDown()) { plat.select (b); proc.taste.store (b); }
            else if (proc.taste.load() == b) proc.taste.store (-1);
        };
        addAndMakeVisible (tasteBtn[b]);

        colp[b].setSliderStyle (juce::Slider::LinearBar);
        colp[b].setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        colp[b].getProperties().set ("colp", true);
        colp[b].setColour (juce::Slider::trackColourId, juce::Colour (kCol[b]));
        colpAtt[b] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, juce::String (kId[b]) + "T", colp[b]);
        colp[b].setDoubleClickReturnValue (true, 0.0);
        colp[b].onDragStart = [this, b] { plat.select (b); };
        addAndMakeVisible (colp[b]);
        if (b == 0) continue;                 // els greus, sempre al centre
        auto& w = wide[b];
        w.setSliderStyle (juce::Slider::RotaryVerticalDrag);      // amunt = més
        w.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        w.setMouseDragSensitivity (150);
        w.setScrollWheelEnabled (false);
        w.getProperties().set ("wide", true);
        look.styleSlider (w);
        w.setColour (juce::Slider::trackColourId, juce::Colour (kCol[b]).withAlpha (0.34f));
        w.setColour (juce::Slider::backgroundColourId, pal.chip);
        w.setColour (juce::Slider::textBoxTextColourId, pal.ink);
        wideAtt[b] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, juce::String (kId[b]) + "W", w);
        w.textFromValueFunction = [this] (double v)
        {
            const auto t = champin::tr ({ "Escampa", "Esparce", "Spread" }, shownLang);
            return v < 0.005 ? t : t + " " + juce::String (juce::roundToInt (v * 100.0));
        };
        w.setDoubleClickReturnValue (true, 0.0);
        w.onDragStart = [this, b] { plat.select (b); };
        addAndMakeVisible (w);
    }

    compBtn.setClickingTogglesState (true);
    compAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "comp", compBtn);
    addAndMakeVisible (compBtn);

    for (int i = 0; i < 3; ++i)
    {
        langBtn[i].setButtonText (i == 0 ? "CA" : i == 1 ? "ES" : "EN");
        langBtn[i].getProperties().set ("flat", true);
        langBtn[i].onClick = [this, i] { proc.apvts.state.setProperty ("lang", i, nullptr); refreshTexts(); };
        addAndMakeVisible (langBtn[i]);
    }

    refreshTexts();
    setSize (920, 680);
    lastTime = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (40);
}

PimentoAudioProcessorEditor::~PimentoAudioProcessorEditor()
{
    stopTimer(); proc.taste.store (-1);
    outAtt.reset(); keyAtt.reset(); scaleAtt.reset(); compAtt.reset();
    for (auto& row : cellAtt) for (auto& a : row) a.reset();
    for (int b = 0; b < 4; ++b) { colpAtt[b].reset(); wideAtt[b].reset(); }
    setLookAndFeel (nullptr);
}

void PimentoAudioProcessorEditor::stepPreset (int d)
{
    const auto it = std::find (order.begin(), order.end(), (int) proc.apvts.state.getProperty ("preset", 0));
    const int n = (int) order.size(), at = it == order.end() ? 0 : (int) (it - order.begin());
    presets.setSelectedId (order[(size_t) ((at + d + n) % n)] + 1, juce::sendNotificationSync);
}

void PimentoAudioProcessorEditor::applyPreset (int i)
{
    if (i < 0 || i >= (int) std::size (kPresets)) return;
    const auto& pr = kPresets[i];
    auto set = [this] (const juce::String& id, float v)
    {
        auto* r = proc.apvts.getParameter (id);
        r->beginChangeGesture(); r->setValueNotifyingHost (r->convertTo0to1 (v)); r->endChangeGesture();
    };
    for (int b = 0; b < 4; ++b) { set (juce::String (kId[b]) + "G", pr.g[b]); set (juce::String (kId[b]) + "F", pr.f[b]); set (juce::String (kId[b]) + "Q", pr.q[b]); }
    const auto x = extraOf (i);
    for (int b = 0; b < 4; ++b) { set (juce::String (kId[b]) + "T", x.t[b]); if (b > 0) set (juce::String (kId[b]) + "W", x.w[b - 1]); }
    set ("locut", x.lo); set ("hicut", x.hi);
    set ("pim", pr.pim);
    set ("scale", (float) pr.scale);      // el to el tries tu: no es toca
    proc.apvts.state.setProperty ("preset", i, nullptr);
}

bool PimentoAudioProcessorEditor::matchesPreset (int i) const
{
    if (i < 0 || i >= (int) std::size (kPresets)) return false;
    auto near = [this] (const juce::String& id, float v)
    { auto* r = proc.apvts.getParameter (id); return std::abs (r->getValue() - r->convertTo0to1 (v)) < 0.004f; };
    const auto& pr = kPresets[i];
    for (int b = 0; b < 4; ++b) if (! near (juce::String (kId[b]) + "G", pr.g[b]) || ! near (juce::String (kId[b]) + "F", pr.f[b])
                                  || ! near (juce::String (kId[b]) + "Q", pr.q[b])) return false;
    const auto x = extraOf (i);
    for (int b = 0; b < 4; ++b) if (! near (juce::String (kId[b]) + "T", x.t[b]) || (b > 0 && ! near (juce::String (kId[b]) + "W", x.w[b - 1]))) return false;
    return near ("locut", x.lo) && near ("hicut", x.hi) && near ("pim", pr.pim) && near ("scale", (float) pr.scale);
}

void PimentoAudioProcessorEditor::refreshTexts()
{
    shownLang = lang();
    plat.setLang (shownLang);
    for (int i = 0; i < 3; ++i) langBtn[i].setToggleState (i == (int) shownLang, juce::dontSendNotification);
    presets.clear (juce::dontSendNotification);
    presets.getRootMenu()->addItem (1, champin::tr (kPresets[0].name, shownLang));      // «Pla», sempre a mà
    presets.getRootMenu()->addSeparator();
    order.assign (1, 0);
    for (int gr = 0; gr < (int) std::size (kGroups); ++gr)
    {
        juce::PopupMenu sub;
        for (int i = 1; i < (int) std::size (kPresets); ++i)
            if (kPresets[i].group == gr) { sub.addItem (i + 1, champin::tr (kPresets[i].name, shownLang)); order.push_back (i); }
        presets.getRootMenu()->addSubMenu (champin::tr (kGroups[gr], shownLang), sub);
    }
    presets.setTextWhenNothingSelected (champin::tr ({ "A la teva manera", "A tu manera", "Your own recipe" }, shownLang));
    const int pr = (int) proc.apvts.state.getProperty ("preset", 0);
    presets.setSelectedId (matchesPreset (pr) ? pr + 1 : 0, juce::dontSendNotification);
    compBtn.setButtonText (champin::tr ({ "Compensa", "Compensa", "Auto gain" }, shownLang));
    for (auto& t : tasteBtn) t.setButtonText (champin::tr ({ "Tasta", "Cata", "Taste" }, shownLang));
    look.leftTag = champin::tr ({ "Colp", "Golpe", "Hit" }, shownLang); look.rightTag = champin::tr ({ "Cos", "Cuerpo", "Body" }, shownLang);
    for (int b = 1; b < 4; ++b) wide[b].updateText();
    repaint();
}

// Fumet baix-esquerra, Sofregit dalt-esquerra, Sal dalt-dreta, Aire baix-dreta: com al plat
juce::Rectangle<int> PimentoAudioProcessorEditor::card (int b) const
{
    const bool left = b < 2, top = b == 1 || b == 2;
    return { left ? 18 : getWidth() - 18 - 204, bands.live.getY() + (top ? 12 : bands.live.getHeight() - 12 - kCard), 204, kCard };
}

void PimentoAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto L = lang();
    champin::card::paint (g, bands, pal, juce::String::fromUTF8 ("Piment\xc3\xb3"),
        champin::tr ({ "Equalitzador amb gust", "Ecualizador con gusto", "An EQ with flavour" }, L), "#4A130A");
    g.setColour (juce::Colour (0xff240905)); g.fillRect (bands.live);
    juce::Button* lb[] = { &langBtn[0], &langBtn[1], &langBtn[2] };
    champin::card::paintLangDots (g, lb, 3, pal);

    const char* units[3] = { "Hz", "dB", "Q" };
    for (int b = 0; b < 4; ++b)
    {
        const auto r = card (b);
        const auto col = juce::Colour (kCol[b]);
        if (b == plat.selected())
        {
            g.setColour (col.withAlpha (0.09f)); g.fillRoundedRectangle (r.toFloat(), 14.0f);
            g.setColour (col.withAlpha (0.55f)); g.drawRoundedRectangle (r.toFloat().reduced (0.75f), 14.0f, 1.5f);
        }
        icons.draw (g, b, { (float) r.getX() + 28.0f, (float) r.getY() + 28.0f }, 0.85f);
        g.setColour (col); g.setFont (nameFont);
        g.drawText (champin::tr (kName[b], L), r.getX() + 52, r.getY() + 10, 104, 32, juce::Justification::centredLeft, false);
        g.setColour (pal.ink.withAlpha (0.75f)); g.setFont (noteFont);
        g.drawText (notes[(size_t) b], r.getRight() - 54, r.getY() + 13, 42, 28, juce::Justification::centredRight, false);
        g.setFont (unitFont); g.setColour (pal.ink.withAlpha (0.55f));
        for (int k = 0; k < 3; ++k)
            g.drawText (units[k], cell[b][k].getX(), cell[b][k].getBottom() + 2, cell[b][k].getWidth(), 14, juce::Justification::centred, false);
    }
    g.setColour (pal.ink.withAlpha (0.6f)); g.setFont (noteFont);
    g.drawText (champin::tr ({ "Estira: cap a fora puja, cap a dins talla  \xc2\xb7  Rodeta: amplada  \xc2\xb7  Doble clic: zero",
                               "Estira: hacia fuera sube, hacia dentro corta  \xc2\xb7  Rueda: anchura  \xc2\xb7  Doble clic: cero",
                               "Drag: outwards boosts, inwards cuts  \xc2\xb7  Wheel: width  \xc2\xb7  Double-click: zero" }, L),
                bands.foot.withSizeKeepingCentre (560, bands.foot.getHeight()), juce::Justification::centred, false);
    g.setColour (pal.ink.withAlpha (0.8f)); g.setFont (labelFont);
    auto label = [&] (const juce::Component& c, const juce::String& t)
    { g.drawText (t, c.getX() - 30, c.getBottom() + 1, c.getWidth() + 60, 20, juce::Justification::centred); };
    label (out, champin::tr ({ "Sortida", "Salida", "Output" }, L));
    label (key, champin::tr ({ "To", "Tono", "Key" }, L));
    label (scale, champin::tr ({ "Escala", "Escala", "Scale" }, L));
}

void PimentoAudioProcessorEditor::resized()
{
    bands = champin::card::split (getLocalBounds(), kHead, getHeight() - kHead - kFoot, kFoot);
    auto lr = juce::Rectangle<int> (getWidth() - 196, 24, 156, 30);
    for (int i = 0; i < 3; ++i) langBtn[i].setBounds (lr.removeFromLeft (52));
    presets.setBounds (getWidth() - 40 - 38 - 322, 68, 322, 44);
    stepBtn[0].setBounds (presets.getX() - 38, 68, 34, 44);
    stepBtn[1].setBounds (presets.getRight() + 4, 68, 34, 44);
    plat.setBounds (juce::Rectangle<int> (474, bands.live.getHeight()).withCentre (bands.live.getCentre()));
    for (int b = 0; b < 4; ++b)
    {
        const auto r = card (b);
        const int y = r.getY() + 50, x = r.getX() + 10;
        cell[b][0].setBounds (x, y, 68, 28);
        cell[b][1].setBounds (x + 73, y, 58, 28);
        cell[b][2].setBounds (x + 136, y, 48, 28);
        colp[b].setBounds (x + 2, y + 47, 180, 26);
        tasteBtn[b].setBounds (x, y + 82, b == 0 ? 184 : 78, 30);
        if (b > 0) wide[b].setBounds (x + 84, y + 82, 100, 30);
    }
    const int cy = bands.live.getCentreY();
    key.setBounds (22, cy - 26, 78, 32);
    scale.setBounds (106, cy - 26, 112, 32);
    out.setBounds (getWidth() - 212, cy - 44, 66, 66);
    compBtn.setBounds (getWidth() - 126, cy - 24, 104, 28);
}

void PimentoAudioProcessorEditor::frame (float dt)
{
    if (lang() != shownLang) refreshTexts();
    const float b = proc.burn.load();
    shownBurn += (b - shownBurn) * (b > shownBurn ? 0.6f : 0.08f);
    plat.setBurning (shownBurn);
    plat.tick (dt);
    if (key.getSelectedItemIndex() != shownKey || scale.getSelectedItemIndex() != shownScale)
    {
        shownKey = key.getSelectedItemIndex(); shownScale = scale.getSelectedItemIndex();
        for (auto& row : cell) row[0].updateText();
    }
    if (++frames % 10 == 0 && ! presets.isPopupActive())
    {
        const int pr = (int) proc.apvts.state.getProperty ("preset", 0), id = matchesPreset (pr) ? pr + 1 : 0;
        if (id != presets.getSelectedId()) presets.setSelectedId (id, juce::dontSendNotification);
    }
    for (int i = 0; i < 4; ++i)
    {
        auto t = noteText (plat.freqOf (i));
        if (t != notes[(size_t) i]) { notes[(size_t) i] = t; repaint (card (i)); }
    }
}

void PimentoAudioProcessorEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.001, 0.1, (now - lastTime) * 0.001);
    lastTime = now;
    if (isShowing()) frame (dt);
}
