"""Mesura T30 per bandes d'octava d'una resposta impulsional (ISO 3382, integració de Schroeder)."""
import sys, numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfiltfilt
BANDS = [125, 250, 500, 1000, 2000, 4000]
def t30(x, fs):
    e = np.cumsum((x**2)[::-1])[::-1]; e = 10*np.log10(e/e[0] + 1e-30)
    i5 = np.argmax(e <= -5); i35 = np.argmax(e <= -35)
    if i35 <= i5: return float('nan')
    t = np.arange(i5, i35)/fs; p = np.polyfit(t, e[i5:i35], 1)
    return -60/p[0]
def bands(path):
    fs, x = wavfile.read(path); x = x.astype(np.float64).mean(axis=1)
    out = []
    for f in BANDS:
        sos = butter(4, [f/np.sqrt(2), f*np.sqrt(2)], btype='band', fs=fs, output='sos')
        out.append(t30(sosfiltfilt(sos, x), fs))
    return out
if __name__ == '__main__':
    for p in sys.argv[1:]:
        r = bands(p); mid = (r[2]+r[3])/2
        print(f"{p.split('/')[-1]:12s} " + " ".join(f"{v:5.2f}" for v in r) + f"  | mid {mid:.2f}  lf {(r[0]+r[1])/2/mid:.2f}  hf(4k) {r[5]/mid:.2f}")
