#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <random>
using namespace veu;
static void setP (VeuProcessor& p, const char* id, float v){ auto* prm = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (id)); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); }
static const char* mods[] = {"cl_on","ds_on","su_on","fet_on","opto_on","sat_on","eq_on","dbl_on","dly_on","rv_on","out_lim"};
static void only(VeuProcessor& p, std::initializer_list<const char*> on){ for(auto m:mods){ bool o=false; for(auto x:on) if(!strcmp(x,m)) o=true; setP(p,m,o?1:0);} }
// energy in band via biquad bandpass
static double bandDb(const std::vector<float>& x, double f, double q, int from){ Biquad b; b.setBandPass(48000,f,q); double e=0; for(size_t i=0;i<x.size();++i){ float y=b.process(x[i],0); if((int)i>=from) e+=y*y;} return 10*log10(e/(x.size()-from)+1e-20);}
static std::vector<float> run(VeuProcessor& p, const std::vector<float>& x){ const int bs=512; juce::AudioBuffer<float> buf(2,bs); juce::MidiBuffer mb; std::vector<float> out(x.size()); for(size_t b=0;b+bs<=x.size();b+=bs){ for(int c=0;c<2;++c) std::copy(x.begin()+b,x.begin()+b+bs,buf.getWritePointer(c)); p.processBlock(buf,mb); std::copy(buf.getReadPointer(0),buf.getReadPointer(0)+bs,out.begin()+b);} return out;}
static VeuProcessor* mk(){ auto* p=new VeuProcessor(); p->setPlayConfigDetails(2,2,48000,512); p->prepareToPlay(48000,512); return p;}
int main(){ juce::ScopedJuceInitialiser_GUI init; const double fs=48000; const int n=48000*4;
 std::mt19937 rng(1); std::normal_distribution<float> nd(0,1);
 // voice-ish: saw 150Hz through pink-ish lowpass + resonance at 3150 Hz (+14 dB narrow)
 std::vector<float> v(n); { Biquad lp, res, res2; lp.setLowPass(fs,2500,0.7); res.setPeak(fs,3150,12,14); double ph=0; for(int i=0;i<n;++i){ ph+=150.0*(1+0.004*sin(i*0.0007))/fs; if(ph>1)ph-=1; float s=(float)(2*ph-1); v[i]=0.12f*res.process(lp.process(s,0),0);} }
 { auto* p=mk(); only(*p,{}); auto a=run(*p,v); only(*p,{}); delete p;
   for (float depth : {30.f, 60.f, 100.f}) { auto* q=mk(); only(*q,{"su_on"}); setP(*q,"su_depth",depth); auto b=run(*q,v);
   std::printf("Suau depth %3.0f: 3150Hz %+.1f dB | 1000Hz %+.1f dB | 6000Hz %+.1f dB\n", depth, bandDb(b,3150,10,n/2)-bandDb(a,3150,10,n/2), bandDb(b,1000,4,n/2)-bandDb(a,1000,4,n/2), bandDb(b,6000,4,n/2)-bandDb(a,6000,4,n/2)); delete q; } }
 // de-esser: vowel (saw) + sibilant bursts
 std::vector<float> s(n); { Biquad hp; hp.setHighPass(fs,5000,0.7); Biquad lp; lp.setLowPass(fs,3000,0.7); double ph=0; for(int i=0;i<n;++i){ ph+=200.0/fs; if(ph>1)ph-=1; bool sib = (i/12000)%2==1; s[i]= sib? 0.25f*hp.process(nd(rng),0) : 0.3f*lp.process((float)(2*ph-1),0);} }
 { auto* p=mk(); only(*p,{}); auto a=run(*p,s); auto* q=mk(); only(*q,{"ds_on"}); auto b=run(*q,s);
   // measure in vowel segments and sibilant segments separately
   auto segE=[&](const std::vector<float>& x, bool sib){ double e=0; int c=0; for(int i=n/4;i<n;++i){ if(((i-2169)/12000)%2==(sib?1:0) && (i-2169)%12000>2000){ e+=x[i]*x[i]; ++c;} } return 10*log10(e/c); };
   std::printf("De-esser: sibilantes %+.1f dB, vocales %+.1f dB\n", segE(b,true)-segE(a,true), segE(b,false)-segE(a,false)); delete p; delete q; }
 // saturator autogain
 for (int mode=0; mode<4; ++mode){ std::printf("Sat modo %d:", mode); for (float d : {0.f,10.f,20.f,30.f}){ auto* p=mk(); only(*p,{"sat_on"}); setP(*p,"sat_mode",mode); setP(*p,"sat_drive",d); auto a=run(*p,v); double e=0; for(int i=n/2;i<n;++i) e+=a[i]*a[i]; double e0=0; for(int i=n/2;i<n;++i) e0+=v[i]*v[i]; std::printf("  %2.0fdB->%+.1f", d, 10*log10(e/e0)); delete p;} std::printf("\n"); }
 // reverb RT60 check: impulse
 for (int type=0; type<5; ++type) for (float dec : {1.0f, 3.0f}) { auto* p=mk(); only(*p,{"rv_on"}); setP(*p,"rv_type",type); setP(*p,"rv_decay",dec); setP(*p,"rv_level",0); setP(*p,"rv_duck",0); setP(*p,"rv_pre",0); setP(*p,"rv_lowcut",20);
   std::vector<float> imp(48000*5); for(int i=0;i<2000;++i) imp[1000+i]=nd(rng)*0.3f; auto o=run(*p,imp);
   // energy envelope in 50ms windows after source ends
   int st=1000+2000+2169+4800; auto wdb=[&](int i0){ double e=0; for(int i=i0;i<i0+2400;++i) e+=o[i]*o[i]; return 10*log10(e/2400+1e-30);};
   double d0=wdb(st), d1=wdb(st+24000); double slope=(d1-d0)/0.5; std::printf("Reverb tipo %d decay %.1fs: RT60 medido %.2fs (nivel cola %.1f dB)\n", type, dec, -60.0/slope, d0); delete p; }
 // opto / fet GR at steady -18 dBFS RMS sine
 { std::vector<float> sn(n); for(int i=0;i<n;++i) sn[i]=0.1778f*1.414f*sinf(2*M_PI*440*i/fs);
   auto* p=mk(); only(*p,{"fet_on"}); run(*p,sn); std::printf("FET defecto con seno -18 dBFS RMS: GR %.1f dB\n", p->fet.grMeter.getAndReset()); delete p;
   p=mk(); only(*p,{"opto_on"}); run(*p,sn); std::printf("Opto defecto con seno -18 dBFS RMS: GR %.1f dB\n", p->opto.grMeter.getAndReset()); delete p; }
}
