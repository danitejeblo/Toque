#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <random>
int main(int argc, char** argv){ juce::ScopedJuceInitialiser_GUI init;
 VeuProcessor p; p.setPlayConfigDetails(2,2,48000,512); p.prepareToPlay(48000,512);
 p.applyFactoryPreset(4);
 // feed some audio so meters move
 std::mt19937 rng(3); std::normal_distribution<float> nd(0,1);
 juce::AudioBuffer<float> buf(2,512); juce::MidiBuffer mb; double ph=0;
 std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
 auto* ve = dynamic_cast<VeuEditor*>(ed.get());
 for (auto* c : ed->getChildren()) if (auto* cb = dynamic_cast<juce::ComboBox*>(c)) std::printf("combo id=%d n=%d text='%s' vis=%d w=%d\n", cb->getSelectedId(), cb->getNumItems(), cb->getText().toRawUTF8(), cb->isVisible(), cb->getWidth());
 int mods[] = { veu::M_CLEAN, veu::M_SUAU, veu::M_FET, veu::M_SPACE, veu::M_ECO, veu::M_SAT };
 const char* names[] = {"clean","suau","fet","space","eco","sat"};
 for (int k=0;k<6;++k){
   ve->selectModule(mods[k]);
   for (int it=0; it<40; ++it){
     for(int i=0;i<512;++i){ ph+=180.0/48000; if(ph>1)ph-=1; float s=(float)(2*ph-1)*0.25f + nd(rng)*0.01f; buf.setSample(0,i,s); buf.setSample(1,i,s);} p.processBlock(buf,mb);
     juce::MessageManager::getInstance()->runDispatchLoopUntil(5);
   }
   auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
   juce::File f (juce::String("/home/claude/veu/shot_") + names[k] + ".png"); f.deleteFile();
   juce::FileOutputStream os(f); juce::PNGImageFormat png; png.writeImageToStream(img, os);
 }
 p.setLanguage(0);
 juce::MessageManager::getInstance()->runDispatchLoopUntil(100);
 ve->selectModule(veu::M_EQ);
 auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
 juce::File f ("/home/claude/veu/shot_eq_es.png"); f.deleteFile(); juce::FileOutputStream os(f); juce::PNGImageFormat png; png.writeImageToStream(img, os);
 return 0; }
