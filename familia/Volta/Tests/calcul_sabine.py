"""
Volta · càlcul de temps de reverberació per bandes (Sabine + absorció de l'aire)
per a les cambres sense mesures publicades. Bandes: 125 250 500 1k 2k 4k Hz.
Els resultats alimenten Source/Spaces.h (rt = mitjana 500-1k, lf = 125-250 / mid, hf = 4k / mid).
"""
import math
B = [125, 250, 500, 1000, 2000, 4000]
# coeficients d'absorció típics (taules de referència d'acústica arquitectònica)
MAT = {
    "pedra":        [0.02, 0.02, 0.03, 0.04, 0.05, 0.05],
    "pedra_rugosa": [0.04, 0.05, 0.06, 0.07, 0.08, 0.09],   # roca natural, maçoneria irregular
    "pedra_seca":   [0.10, 0.15, 0.20, 0.25, 0.30, 0.35],   # pedra sense morter, amb buits
    "mao":          [0.03, 0.03, 0.03, 0.04, 0.05, 0.07],
    "marbre":       [0.01, 0.01, 0.015, 0.02, 0.02, 0.02],
    "aigua":        [0.01, 0.01, 0.01, 0.015, 0.02, 0.02],
    "atovo":        [0.03, 0.03, 0.04, 0.05, 0.06, 0.07],
    "canyis":       [0.15, 0.30, 0.50, 0.60, 0.65, 0.70],   # coberta de canyís i palla
    "terra":        [0.15, 0.25, 0.40, 0.55, 0.60, 0.60],
    "fusta":        [0.15, 0.11, 0.10, 0.07, 0.06, 0.07],
    "vidre":        [0.35, 0.25, 0.18, 0.12, 0.07, 0.04],
    "obert":        [1, 1, 1, 1, 1, 1],                    # finestres i boques obertes
    "mobiliari":    [0.20, 0.25, 0.30, 0.35, 0.35, 0.35],   # bancs, retaules, parades, vitrines (m2 equivalents)
}
# Calibratge: amb els coeficients de taula, el mètode allarga massa les esglésies mesurades
# (Llotja, Catedral de València, Santa Maria d'Elx). Multiplicant l'absorció de la pedra,
# el maó i el marbre per 2,7 la mitjana dels tres casos coincideix amb les mesures (±40 %).
STONE_K = 2.7
for _k in ("pedra", "pedra_rugosa", "marbre", "mao"):
    MAT[_k] = [x * STONE_K for x in MAT[_k]]
# Els greus també surten massa llargs respecte a Elx (1,15 mesurat): correcció 0,68
LF_K, HF_K = 0.68, 1.10
AIR_M = [0.0001, 0.0003, 0.0006, 0.0010, 0.0024, 0.0060]    # 1/m, 20 °C, 50 % HR

def rt(V, surfaces):
    out = []
    for i in range(6):
        A = sum(area * MAT[m][i] for m, area in surfaces) + 4 * AIR_M[i] * V
        out.append(0.161 * V / A)
    return out

def show(name, V, surfaces, note=""):
    r = rt(V, surfaces)
    mid = (r[2] + r[3]) / 2
    lf = (r[0] + r[1]) / 2 / mid
    hf = r[5] / mid
    lf = min(1.8, max(0.85, lf * LF_K)); hf = min(1.0, hf * HF_K)
    print(f"{name:28s} V={V:8.0f} m3  " + " ".join(f"{x:5.2f}" for x in r) + f"  | rt {mid:4.2f} s  lf {lf:4.2f}  hf {hf:4.2f}  {note}")
    return mid, lf, hf

print("Bandes (s):                                 125   250   500    1k    2k    4k")
# El Bufador: túnel de 65 m (real); secció ~3 x 4 m (estimada); boca al mar ~12 m2
L, w, h = 65, 3, 4
show("El Bufador", L*w*h, [("pedra_rugosa", 2*L*(w+h) + w*h), ("obert", w*h)], "túnel L real, secció estimada")
# Torre Badum: Ø ext 5,75 m, murs ~1,2 m -> Ø int ~3,3 m; cambra ~4 m d'alt; porta/espitlleres ~1,5 m2
r_ = 1.65; h = 4
show("La Torre Badum", math.pi*r_**2*h, [("pedra", 2*math.pi*r_**2 + 2*math.pi*r_*h - 1.5), ("obert", 1.5)])
# Campanar de Benicarló, sala de campanes: octògon ~5 m, 6 m d'alt, 8 finestres de mig punt ~1,2 x 3 m
a = 5; h = 6; area_oct = 0.828*a*a; per = 8*0.414*a
show("Campanar de Benicarló", area_oct*h, [("pedra", 2*area_oct + per*h - 8*3.6), ("obert", 8*3.6)], "dimensions interiors estimades")
# Micalet, sala de campanes: Ø ext ~15 m (perímetre 51 m), interior ~10 m, 8 m d'alt, finestrals ~8 x 8 m2
a = 10; h = 8; area_oct = 0.828*a*a; per = 8*0.414*a
show("El Micalet", area_oct*h, [("pedra", 2*area_oct + per*h - 64), ("obert", 64)])
# Caseta de pedra seca: Ø <= 3,5 m, murs 1,5 m + falsa cúpula; porta ~1,2 m2
r_ = 1.7; h = 2.6
show("Caseta de pedra seca", math.pi*r_**2*h*0.8, [("pedra_seca", math.pi*r_**2 + 2*math.pi*r_*h*1.1 - 1.2), ("terra", math.pi*r_**2), ("obert", 1.2)])
# Barraca: murs d'atovó de 2,5 m, ~9 x 6 m, coberta de canyís molt alta
L, W = 9, 6
show("La Barraca", L*W*4.0, [("terra", L*W), ("atovo", 2*(L+W)*2.5), ("canyis", 2*L*4.2 + 2*(W*3.5/2)), ("mobiliari", 6)])
# Riurau: ~20 x 5 x 6 m, façana d'arcs oberta
L, W, H = 20, 5, 6
show("El Riurau", L*W*H, [("pedra", 2*L*W + 2*W*H + L*H), ("obert", L*H*0.7), ("pedra", L*H*0.3)])
# Cava Gran d'Agres: Ø 15 m, 12 m de fondària; amb la cúpula original; 6 portes de 1,5 x 2 m
r_ = 7.5; h = 12
V = math.pi*r_**2*h + 2/3*math.pi*r_**3
show("La Cava de Neu", V, [("pedra", 2*math.pi*r_*h + math.pi*r_**2 + 2*math.pi*r_**2 - 18), ("obert", 18)], "amb la cúpula original")
# Naveta des Tudons, cambra inferior: 7,45 x 2,45 x 2,25 m (real); pedra ciclòpia; boca ~0,5 m2
L, W, H = 7.45, 2.45, 2.25
show("Naveta des Tudons", L*W*H, [("pedra_seca", 2*(L*W + L*H + W*H) - 0.5), ("obert", 0.5)])
show("  (cambra superior)", 7.10*1.90*0.85, [("pedra_seca", 2*(7.1*1.9 + 7.1*0.85 + 1.9*0.85))])
# Santa Maria del Mar: nau 80 x 12 x 32, laterals 2 x (80 x 6 x 27), capelles; superfície real ~1,3 x caixa
V = 80*12*32 + 2*80*6*27 + 6.5*80*12
S = 2*(80*33.5 + 80*30 + 33.5*30) * 1.3
show("Santa Maria del Mar", V, [("pedra", S*0.85), ("marbre", 80*27*0.5), ("vidre", 600), ("mobiliari", 400)])
# La Seu de Mallorca: nau 75,5 x 19,5 x 44, laterals 2 x (86 x 10 x 30), capçalera i capelles
V = 75.5*19.5*44 + 2*86*10*30 + 20000
S = 2*(109.5*33 + 109.5*38 + 33*38) * 1.3
show("La Seu de Mallorca", V, [("pedra", S*0.85), ("marbre", 109.5*33*0.5), ("vidre", 1200), ("mobiliari", 900)])
# Coves del Drac: llac Martel 115 x 30 m; volta ~12 m (estimada)
L, W, H = 115, 30, 12
show("Coves del Drac", L*W*H, [("aigua", L*W), ("pedra_rugosa", L*W*1.5 + 2*(L+W)*H)])
# Coves de Neptú: llac Lamarmora ~100 m; sala ~25 x 12 m; boca al mar ~50 m2
L, W, H = 100, 25, 12
show("Coves de Neptú", L*W*H, [("aigua", L*W*0.8), ("pedra_rugosa", L*W*1.5 + 2*(L+W)*H + L*W*0.2), ("obert", 50)])
# Celler del Pinell: tres naus de 10 x 31,5 m; alçada mitjana ~8 m (estimada); bótes, dipòsits
L, W, H = 31.5, 30, 8
show("Celler del Pinell", L*W*H, [("mao", 2*(L*W + L*H + W*H)*1.2), ("obert", 20), ("mobiliari", 250)])
# Mercat Central: ~8.160 m2, alçada mitjana ~18 m (cúpula 30 m); vidre, ferro, ceràmica, parades
V = 8160*18
show("El Mercat Central", V, [("marbre", 8160), ("vidre", 4000), ("pedra", 5000 + 5700), ("mobiliari", 3000)])

print("\n— Calibratge del mètode amb espais mesurats —")
# Llotja de la Seda (sala de contractació): V mesurat 12.100 m3, RT mid mesurat 3,1 s
L, W, H = 35.6, 21.4, 16
m_llotja, _, _ = show("Llotja (mètode)", 12100, [("pedra", 2*(L*W + L*H + W*H)*1.3*0.85), ("marbre", L*W*0.5), ("vidre", 150), ("mobiliari", 50)])
# Catedral de València: V 55.924 m3, L 94 m, transsepte 53,65 m; T30 mitjà ~4,7 s
V = 55924; L, W = 94, 30; H = V / (L*W)
m_vlc, _, _ = show("Catedral de València (mètode)", V, [("pedra", 2*(L*W + L*H + W*H)*1.3*0.85), ("marbre", L*W*0.5), ("vidre", 500), ("mobiliari", 600)])
# Santa Maria d'Elx: T30 mesurat 500-1k = 6,37 s; nau única + creuer; V aprox. 15.000 m3
L, W, H = 45, 13, 26
m_elx, _, _ = show("Santa Maria d'Elx (mètode)", L*W*H, [("pedra", 2*(L*W + L*H + W*H)*1.3*0.85), ("marbre", L*W*0.5), ("vidre", 60), ("mobiliari", 150)])
k = [3.1/m_llotja, 4.7/m_vlc, 6.37/m_elx]
print("factors mesurat/mètode:", " ".join(f"{x:.2f}" for x in k), " -> mitjana", f"{sum(k)/len(k):.2f}")

print("\n— Cambres amb mides estimades (sense plànols publicats) —")
L, W, H = 25, 9, 10
show("Castell de Peníscola (sala)", L*W*H, [("pedra", 2*(L*W + L*H + W*H)), ("obert", 6)], "volta de canó de pedra calcària")
L, W, H = 40, 22, 18
show("Santa Maria de Morella", L*W*H, [("pedra", 2*(L*W + L*H + W*H)*1.3*0.85), ("marbre", L*W*0.5), ("vidre", 120), ("mobiliari", 300)], "retaule, orgue i cor")
L, W, H = 18, 12, 8
show("Sant Climent de Taüll", L*W*H, [("pedra", 2*(L*W + L*H + W*H)*1.2), ("mobiliari", 15)], "sense finestres")
L, W, H = 60, 6, 4.5
show("Golfes de la Pedrera", L*W*H, [("mao", 2*(L*W + L*H + W*H)*1.3), ("mobiliari", 60), ("vidre", 30)], "espai museïtzat")
L, W, H = 60, 8, 6
show("Coves de Sant Josep", L*W*H, [("aigua", L*W*0.8), ("pedra_rugosa", L*W*1.2 + 2*(L+W)*H + L*W*0.2)])
L, W, H = 14, 7, 9
show("Sant Martí del Canigó (porta)", L*W*H, [("pedra", 2*(L*W + L*H + W*H)), ("mobiliari", 10)])
