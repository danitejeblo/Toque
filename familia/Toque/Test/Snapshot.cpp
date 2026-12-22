// Renderitza l'editor del plugin a un PNG sense obrir Logic.
#include <JuceHeader.h>
#include "PluginProcessor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    ToqueProcessor p;
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
    e->setVisible (true);
    auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f);
    juce::File out (juce::String (argc > 1 ? argv[1] : "snapshot.png"));
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat().writeImageToStream (img, os);
    std::cout << "SNAPSHOT_OK " << img.getWidth() << "x" << img.getHeight() << std::endl;
    return 0;
}
