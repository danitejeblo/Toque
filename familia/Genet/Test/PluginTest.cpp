// Prova del processador sencer: playhead fals, desar/recuperar estat, editor sense pantalla no
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
struct FakeHead : juce::AudioPlayHead {
    juce::int64 t = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying (playing); p.setTimeInSamples (t); return p; }
};
int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    auto* p = new GenetProcessor(); FakeHead head; p->setPlayHead (&head);
    p->setPlayConfigDetails (2, 2, 44100, 256); p->prepareToPlay (44100, 256);
    juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m; juce::Random r;
    for (int pass = 0; pass < 2; ++pass) {
        head.t = 0; double outE = 0;
        for (int k = 0; k < 44100 * 10 / 256; ++k) {
            const float amp = (k / 200) % 2 ? 0.3f : 0.03f;
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i)
                b.setSample (c, i, amp * std::sin (2 * M_PI * 180 * (head.t + i) / 44100.0) + 0.0005f * (r.nextFloat() - .5f));
            p->processBlock (b, m); head.t += 256;
            for (int i = 0; i < 256; ++i) outE += b.getSample (0, i) * b.getSample (0, i);
            if (! std::isfinite (b.getSample (0, 0))) { printf ("NaN!\n"); return 1; }
        }
        juce::Thread::sleep (400);
        printf ("passada %d: energia %.2f, après=%d, guany %.2f dB, frames %d\n", pass, outE, (int) p->engine.curLearned.load(), p->engine.curGainDb.load(), p->engine.store.knownFrames.load());
    }
    juce::MemoryBlock st; p->getStateInformation (st);
    printf ("estat: %zu bytes\n", st.getSize());
    auto* q = new GenetProcessor(); q->setStateInformation (st.getData(), (int) st.getSize());
    juce::Thread::sleep (400);
    printf ("recuperat: frames %d, veu %.1f dB\n", q->engine.store.knownFrames.load(), q->engine.store.voiceDb.load());
    head.playing = false; p->processBlock (b, m);
    for (int f = 450; f < 520; ++f) p->engine.store.setEdit (f, 4.f);
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditorIfNeeded());
        ed->setBounds (0, 0, ed->getWidth(), ed->getHeight());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f ("/tmp/genet_ui.png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        printf ("captura %dx%d\n", img.getWidth(), img.getHeight());
        p->editorBeingDeleted (ed.get());
    }
    delete q; delete p; printf ("OK\n");
}
