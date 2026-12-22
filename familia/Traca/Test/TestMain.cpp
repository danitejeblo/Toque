#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init; const juce::String out = argc > 1 ? argv[1] : "."; int fails = 0; const double fs = 48000;
    TracaProcessor p; p.setPlayConfigDetails (0, 2, fs, 512); p.prepareToPlay (fs, 512);
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
    for (int k = 0; k < p.getNumPrograms(); ++k)
    {
        p.setCurrentProgram (k); midi.clear(); for (int n : { 45, 48, 52 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
        double rms = 0; float pk = 0;
        for (int b = 0; b < 300; ++b) { p.processBlock (buf, midi); midi.clear(); rms += buf.getRMSLevel (0, 0, 512); pk = std::max (pk, buf.getMagnitude (0, 512)); }
        for (int n : { 45, 48, 52 }) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0); p.processBlock (buf, midi); midi.clear();
        std::printf ("%-24s rms %.3f pic %.2f acord %s\n", p.getProgramName (k).toRawUTF8(), rms / 300, pk, p.engine.chordText);
        if (rms / 300 < 0.005 || ! std::isfinite (pk)) { ++fails; std::printf ("   -> massa fluix o NaN\n"); }
    }
    // pad del Launchkey (canal 10) canvia la frase
    midi.addEvent (juce::MidiMessage::noteOn (10, 40, (juce::uint8) 100), 0); p.processBlock (buf, midi); midi.clear();
    if (p.engine.phrase != 4) { ++fails; std::printf ("pad\n"); }
    // MIDI arrossegable
    for (int n : { 43, 47, 50 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0); p.processBlock (buf, midi); midi.clear();
    auto f = p.writePhraseMidi(); juce::MidiFile mf; juce::FileInputStream is (f); mf.readFrom (is);
    std::printf ("MIDI: %s, %d esdeveniments\n", f.getFileName().toRawUTF8(), mf.getNumTracks() ? mf.getTrack (0)->getNumEvents() : 0);
    if (mf.getNumTracks() == 0 || mf.getTrack (0)->getNumEvents() < 4) ++fails;
    juce::MemoryBlock mb; p.setCurrentProgram (5); p.getStateInformation (mb); TracaProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    if (q.getCurrentProgram() != 5) { ++fails; std::printf ("estat\n"); }
    for (int pass = 0; pass < 2; ++pass)
    {
        p.lang = pass ? champin::Lang::en : champin::Lang::ca;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        if (pass) dynamic_cast<TracaEditor*> (ed.get())->showDetail (0);
        for (int b = 0; b < 30; ++b) { p.processBlock (buf, midi); juce::MessageManager::getInstance()->runDispatchLoopUntil (20); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File o (out + "/traca-" + juce::String (pass) + ".png"); o.deleteFile(); juce::FileOutputStream os (o); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    std::printf (fails ? "HI HA ERRORS (%d)\n" : "TOT CORRECTE\n", fails); return fails;
}
