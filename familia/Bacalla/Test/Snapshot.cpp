// Renderitza l'editor del plugin a un PNG sense obrir Logic.
#include <JuceHeader.h>
#include "PluginProcessor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    BacallaProcessor p;
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
    e->setVisible (true);
    auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f);
    juce::File out (juce::String (argc > 1 ? argv[1] : "snapshot.png"));
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat().writeImageToStream (img, os);
    for (auto* c : e->getChildren())
        if (auto* tb = dynamic_cast<juce::TextButton*> (c))
            if (tb->getButtonText().startsWith (juce::String::fromUTF8 (u8"Més")) && tb->onClick)
            {
                tb->onClick();
                auto img2 = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f);
                juce::File o2 (out.getSiblingFile ("snapshot-mes.png")); o2.deleteFile();
                juce::FileOutputStream os2 (o2); juce::PNGImageFormat().writeImageToStream (img2, os2);
                break;
            }
    std::cout << "SNAPSHOT_OK " << img.getWidth() << "x" << img.getHeight() << std::endl;
    return 0;
}
