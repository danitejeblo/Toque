#include "../Source/Analyzer.h"
#include <cstdio>
#include <random>
using namespace mc;

static Results run(double fs, double secs, auto gen) {
    MasterAnalyzer a; a.prepare(fs);
    int n = (int)(fs*secs); std::vector<float> L(n), R(n);
    for (int i=0;i<n;++i) gen(i, L[i], R[i]);
    for (int i=0;i<n;i+=512) a.process(L.data()+i, R.data()+i, std::min(512,n-i));
    Results r; a.getResults(r); return r;
}
int main(){
    for (double fs : {44100.0, 48000.0, 96000.0}) {
        // EBU Tech 3341 test 1: seno 1 kHz -23 dBFS en ambos canales -> -23.0 LUFS
        double A = std::pow(10,-23/20.0);
        auto r = run(fs, 20, [&](int i,float&l,float&rr){ l=rr=(float)(A*std::sin(2*M_PI*1000*i/fs)); });
        printf("fs=%.0f  sine1k -23dBFS: I=%.2f M=%.2f S=%.2f LRA=%.2f TP=%.2f corr=%.2f width=%.3f\n", fs, r.integrated, r.momentary, r.shortTerm, r.lra, r.truePeakMax, r.corrLong, r.widthOverall);
        // true peak: seno fs/4 con fase 45 grados, amplitud 1 -> sample peak -3.01, TP 0
        auto t = run(fs, 2, [&](int i,float&l,float&rr){ l=rr=(float)(0.5*std::sin(M_PI/2*i + M_PI/4)); });
        printf("   fs/4 45deg amp0.5: SP=%.2f TP=%.2f (esperado -9.03 / -6.02)\n", t.samplePeakMax, t.truePeakMax);
    }
    // Tech 3341 test 3/4 style: -36 dBFS 20s, then -23 for 20s... Test: 10s -36 + 60s -23 + 10s -36 => I = -23.0 (gating)
    {
        double fs=48000;
        auto r = run(fs, 80, [&](int i,float&l,float&rr){ double t=i/fs; double A=std::pow(10,((t<10||t>=70)?-36:-23)/20.0); l=rr=(float)(A*std::sin(2*M_PI*1000*t)); });
        printf("gating test: I=%.2f (esp -23.0)\n", r.integrated);
    }
    // LRA EBU 3342 test 1: 20s -20 dBFS + 20s -30 dBFS stereo 1k -> LRA 10
    {
        double fs=48000;
        auto r = run(fs, 40, [&](int i,float&l,float&rr){ double t=i/fs; double A=std::pow(10,(t<20?-20:-30)/20.0); l=rr=(float)(A*std::sin(2*M_PI*1000*t)); });
        printf("LRA test: LRA=%.2f (esp 10 +-1)\n", r.lra);
    }
    // ruido rosa estereo descorrelado: espectro plano en tercios, tilt ~0, corr ~0, width 0.5
    {
        std::mt19937 g(1); std::normal_distribution<double> nd;
        double b[2][7]={};
        auto pink=[&](int c){ double w=nd(g); auto&s=b[c];
            s[0]=0.99886*s[0]+w*0.0555179; s[1]=0.99332*s[1]+w*0.0750759; s[2]=0.96900*s[2]+w*0.1538520;
            s[3]=0.86650*s[3]+w*0.3104856; s[4]=0.55000*s[4]+w*0.5329522; s[5]=-0.7616*s[5]-w*0.0168980;
            double p=s[0]+s[1]+s[2]+s[3]+s[4]+s[5]+s[6]+w*0.5362; s[6]=w*0.115926; return p*0.03; };
        auto r = run(48000, 30, [&](int,float&l,float&rr){ l=(float)pink(0); rr=(float)pink(1); });
        printf("pink: tilt=%.2f corr=%.2f width=%.2f lowcorr=%.2f bands:", r.tiltPerOct, r.corrLong, r.widthOverall, r.corrLowLong);
        for(int i=0;i<kNumBands;++i) printf(" %.1f", r.bandsDb[i]); printf("\n");
        printf("   monoLoss:"); for(int m=0;m<kNumMacro;++m) printf(" %.2f", r.monoLossMacro[m]); printf("  clip=%d\n", r.clipEvents);
    }
    // recorte duro: seno 100 Hz amplitud 2 recortado a 0.8
    {
        auto r = run(48000, 1, [&](int i,float&l,float&rr){ double x=2*std::sin(2*M_PI*100*i/48000.0); l=rr=(float)std::clamp(x,-0.8,0.8); });
        printf("clip test: clipEvents=%d (esp ~200)  overs=%d\n", r.clipEvents, r.overSamples);
        auto r2 = run(48000, 1, [&](int i,float&l,float&rr){ l=rr=(float)(0.95*std::sin(2*M_PI*20*i/48000.0)); });
        printf("no-clip sine20Hz: clipEvents=%d\n", r2.clipEvents);
        auto r3 = run(48000, 5, [&](int i,float&l,float&rr){ double x=0.5*std::sin(2*M_PI*440*i/48000.0); l=(float)x; rr=(float)-x; });
        printf("antifase: corr=%.2f monoLoss medios=%.1f\n", r3.corrLong, r3.monoLossMacro[3]);
    }

    // inicio/final, cortes, eses
    {
        double fs=48000; std::mt19937 g(5); std::normal_distribution<double> nd;
        // 2 s silencio, 40 s de ruido+seno, corte seco a los 30 s durante 1 s, final en seco a 42 s, 3 s silencio
        auto r = run(fs, 45, [&](int i,float&l,float&rr){ double t=i/fs; double x=0;
            if (t>=2 && t<42 && !(t>=30 && t<31)) { x = 0.3*std::sin(2*M_PI*220*t) + 0.05*nd(g);
                // rafagas de agudos (eses) cada 5 s
                if (std::fmod(t,5.0) < 0.15) x += 0.25*std::sin(2*M_PI*7000*t); }
            l=rr=(float)x; });
        printf("inicio=%.2f final=%.2f ended=%d endMom=%.1f I=%.1f clicks=%d cuts=%d cutTimes:", r.headSilence, r.tailSilence, r.songEnded, r.endMomentary, r.integrated, r.clickEvents, r.cutEvents);
        for(int i=0;i<r.cutTimesCount;++i) printf(" %.2f", r.cutTimes[i]); printf("\n");
        printf("eses: median=%.1f spikes=%d frac=%.3f times:", r.sibMedian, r.sibSpikes, r.sibSpikeFrac);
        for(int i=0;i<r.sibTimesCount;++i) printf(" %.1f", r.sibTimes[i]); printf("\n");
    }
}
