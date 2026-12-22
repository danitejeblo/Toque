#include "PluginProcessor.h"
#include "MasterCheckCard.h"
#include "PluginEditor.h"

//==============================================================================
class MasterCheckProcessor::RefLoader : public juce::Thread
{
public:
    RefLoader (MasterCheckProcessor& p, juce::Array<juce::File> f, juce::String nm)
        : juce::Thread ("MasterCheck ref loader"), owner (p), files (std::move (f)), profileName (std::move (nm)) {}
    ~RefLoader() override { stopThread (4000); }

    void run() override
    {
        std::vector<mc::Reference> refs;
        juce::StringArray failed;
        for (int fi = 0; fi < files.size(); ++fi)
        {
            const auto& file = files.getReference (fi);
            std::unique_ptr<juce::AudioFormatReader> reader (owner.formatManager.createReaderFor (file));
            if (reader == nullptr) { failed.add (file.getFileName()); continue; }

            auto an = std::make_unique<mc::MasterAnalyzer>();
            an->prepare (reader->sampleRate);
            const int chunk = 8192;
            juce::AudioBuffer<float> buf ((int) juce::jlimit (1u, 2u, reader->numChannels), chunk);
            const juce::int64 total = reader->lengthInSamples;
            for (juce::int64 pos = 0; pos < total; pos += chunk)
            {
                if (threadShouldExit()) return;
                const int n = (int) juce::jmin ((juce::int64) chunk, total - pos);
                reader->read (&buf, 0, n, pos, true, buf.getNumChannels() > 1);
                an->process (buf.getReadPointer (0), buf.getNumChannels() > 1 ? buf.getReadPointer (1) : nullptr, n);
                const double frac = (double) pos / (double) juce::jmax ((juce::int64) 1, total);
                owner.refProgress = (float) ((fi + frac) / files.size());
            }
            mc::Results r;
            an->getResults (r);
            if (r.spectrumValid) refs.push_back (mc::Reference::fromResults (r, file.getFileNameWithoutExtension().toStdString()));
            else failed.add (file.getFileName());
        }
        if (refs.empty()) { fail ("No se ha podido analizar: " + failed.joinIntoString (", ")); return; }
        if (refs.size() == 1) owner.addReference (refs[0]);
        else owner.addReference (mc::averageReferences (refs, profileName.toStdString() + " (" + std::to_string (refs.size()) + " temas)"));
        owner.refStatus = 3;
    }

private:
    void fail (const juce::String& msg) { owner.refError = msg; owner.refStatus = 2; }
    MasterCheckProcessor& owner;
    juce::Array<juce::File> files;
    juce::String profileName;
};

//==============================================================================
MasterCheckProcessor::MasterCheckProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      juce::Thread ("MasterCheck analysis")
{
    formatManager.registerBasicFormats();
    analyzer.prepare (48000.0);
    loadLibrary();
}

MasterCheckProcessor::~MasterCheckProcessor()
{
    refLoader.reset();
    stopThread (2000);
}

void MasterCheckProcessor::prepareToPlay (double sampleRate, int)
{
    stopThread (2000);
    prepared = false;
    analyzer.prepare (sampleRate);
    monSampleRate = sampleRate;
    for (auto& ch : monLp) for (auto& f : ch) { f.setLowpass (sampleRate, 150.0, 0.70710678); f.clear(); }
    currentMonitor = 0;
    const int size = juce::nextPowerOfTwo ((int) (sampleRate * 2.0));
    fifoBuffer.setSize (2, size, false, true, false);
    fifo.setTotalSize (size);
    fifo.reset();
    {
        std::lock_guard<std::mutex> l (snapMutex);
        analyzer.getResults (snapshot);
    }
    prepared = true;
    startThread (juce::Thread::Priority::low);
}

void MasterCheckProcessor::releaseResources()
{
    stopThread (2000);
    prepared = false;
}

bool MasterCheckProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void MasterCheckProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (! prepared) return;

    bool playing = true, hasTransport = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            playing = pos->getIsPlaying();
            hasTransport = true;
        }
    hostHasTransport = hasTransport;
    transportPlaying = playing;

    if (playing && ! wasPlaying && hasTransport && autoReset.load())
        resetRequested = true;
    wasPlaying = playing;

    // 1) medir siempre la senal original
    if (playing) pushToAnalyzer (buffer);
    // 2) escucha opcional (mono / side / graves): solo cambia lo que oyes
    applyMonitor (buffer);
}

void MasterCheckProcessor::pushToAnalyzer (const juce::AudioBuffer<float>& buffer)
{
    const int n = buffer.getNumSamples();
    const int chans = buffer.getNumChannels();
    if (chans < 1 || n <= 0) return;

    // En bounce offline esperamos a que el hilo de analisis vacie la cola
    if (isNonRealtime())
        for (int tries = 0; fifo.getFreeSpace() < n && tries < 500; ++tries)
            juce::Thread::sleep (1);

    if (fifo.getFreeSpace() < n) return; // cola llena: descartamos este bloque

    int s1, n1, s2, n2;
    fifo.prepareToWrite (n, s1, n1, s2, n2);
    for (int c = 0; c < 2; ++c)
    {
        const float* src = buffer.getReadPointer (juce::jmin (c, chans - 1));
        if (n1 > 0) fifoBuffer.copyFrom (c, s1, src, n1);
        if (n2 > 0) fifoBuffer.copyFrom (c, s2, src + n1, n2);
    }
    fifo.finishedWrite (n1 + n2);
}

void MasterCheckProcessor::applyMonitor (juce::AudioBuffer<float>& buffer)
{
    const int target = isNonRealtime() ? 0 : monitorMode.load();
    if (buffer.getNumChannels() < 2 || (target == 0 && currentMonitor == 0)) { currentMonitor = target; return; }

    const int n = buffer.getNumSamples();
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    const int from = currentMonitor;
    const bool needLp = (target == 3 || from == 3);
    if (target == 3 && from != 3) for (auto& ch : monLp) for (auto& f : ch) f.clear();

    for (int i = 0; i < n; ++i)
    {
        const float l = L[i], r = R[i];
        float ll = 0, lr = 0;
        if (needLp)
        {
            ll = (float) monLp[0][1].process (monLp[0][0].process (l));
            lr = (float) monLp[1][1].process (monLp[1][0].process (r));
        }
        auto render = [&] (int m, float& ol, float& orr)
        {
            switch (m)
            {
                case 1: ol = orr = 0.5f * (l + r); break;
                case 2: ol = orr = 0.5f * (l - r); break;
                case 3: ol = ll; orr = lr; break;
                default: ol = l; orr = r; break;
            }
        };
        float tl, tr;
        render (target, tl, tr);
        if (from != target)
        {
            float fl, fr;
            render (from, fl, fr);
            const float g = (float) (i + 1) / (float) n;   // fundido de un bloque, sin clics
            tl = fl + (tl - fl) * g;
            tr = fr + (tr - fr) * g;
        }
        L[i] = tl; R[i] = tr;
    }
    currentMonitor = target;
}

void MasterCheckProcessor::run()
{
    auto lastPublish = juce::Time::getMillisecondCounterHiRes();
    while (! threadShouldExit())
    {
        if (resetRequested.exchange (false))
            analyzer.reset();

        int ready = fifo.getNumReady();
        while (ready > 0 && ! threadShouldExit())
        {
            int s1, n1, s2, n2;
            const int todo = juce::jmin (ready, 4096);
            fifo.prepareToRead (todo, s1, n1, s2, n2);
            if (n1 > 0) analyzer.process (fifoBuffer.getReadPointer (0, s1), fifoBuffer.getReadPointer (1, s1), n1);
            if (n2 > 0) analyzer.process (fifoBuffer.getReadPointer (0, s2), fifoBuffer.getReadPointer (1, s2), n2);
            fifo.finishedRead (n1 + n2);
            ready = fifo.getNumReady();
            if (resetRequested.load()) break;
        }

        const auto now = juce::Time::getMillisecondCounterHiRes();
        if (now - lastPublish > 40.0)
        {
            mc::Results r;
            analyzer.getResults (r);
            std::lock_guard<std::mutex> l (snapMutex);
            snapshot = r;
            lastPublish = now;
        }
        wait (8);
    }
}

void MasterCheckProcessor::getSnapshot (mc::Results& out)
{
    std::lock_guard<std::mutex> l (snapMutex);
    out = snapshot;
}

//==============================================================================
mc::Reference MasterCheckProcessor::getReference()
{
    std::lock_guard<std::mutex> l (refMutex);
    if (selectedRef >= 0 && selectedRef < (int) library.size()) return library[(size_t) selectedRef];
    return {};
}

juce::StringArray MasterCheckProcessor::getLibraryNames()
{
    std::lock_guard<std::mutex> l (refMutex);
    juce::StringArray a;
    for (auto& r : library) a.add (juce::String::fromUTF8 (r.name.c_str()));
    return a;
}

int MasterCheckProcessor::getSelectedReference()
{
    std::lock_guard<std::mutex> l (refMutex);
    return selectedRef;
}

void MasterCheckProcessor::selectReference (int index)
{
    {
        std::lock_guard<std::mutex> l (refMutex);
        selectedRef = (index >= 0 && index < (int) library.size()) ? index : -1;
    }
    ++libraryVersion;
}

void MasterCheckProcessor::addReference (const mc::Reference& r)
{
    {
        std::lock_guard<std::mutex> l (refMutex);
        // mismo nombre: sustituye
        for (size_t i = 0; i < library.size(); ++i)
            if (library[i].name == r.name) { library[i] = r; selectedRef = (int) i; saveLibraryLocked(); ++libraryVersion; return; }
        library.push_back (r);
        selectedRef = (int) library.size() - 1;
        saveLibraryLocked();
    }
    ++libraryVersion;
}

void MasterCheckProcessor::removeSelectedReference()
{
    {
        std::lock_guard<std::mutex> l (refMutex);
        if (selectedRef < 0 || selectedRef >= (int) library.size()) return;
        library.erase (library.begin() + selectedRef);
        selectedRef = -1;
        saveLibraryLocked();
    }
    refStatus = 0;
    ++libraryVersion;
}

void MasterCheckProcessor::captureReferenceFromLive()
{
    mc::Results r;
    getSnapshot (r);
    if (r.spectrumValid)
    {
        const auto name = "Captura " + juce::Time::getCurrentTime().formatted ("%d/%m %H:%M");
        addReference (mc::Reference::fromResults (r, name.toStdString()));
        refStatus = 3;
    }
}

void MasterCheckProcessor::loadReferenceFiles (const juce::Array<juce::File>& files, const juce::String& profileName)
{
    if (files.isEmpty()) return;
    refLoader.reset();
    refStatus = 1;
    refProgress = 0.0f;
    refLoader = std::make_unique<RefLoader> (*this, files, profileName);
    refLoader->startThread (juce::Thread::Priority::low);
}

//==============================================================================
static juce::String floatsToString (const float* v, int n)
{
    juce::StringArray a;
    for (int i = 0; i < n; ++i) a.add (juce::String (v[i], 3));
    return a.joinIntoString (",");
}
static void stringToFloats (const juce::String& s, float* v, int n)
{
    auto a = juce::StringArray::fromTokens (s, ",", "");
    for (int i = 0; i < n && i < a.size(); ++i) v[i] = a[i].getFloatValue();
}

static void refToXml (const mc::Reference& ref, juce::XmlElement& e)
{
    e.setAttribute ("name", juce::String::fromUTF8 (ref.name.c_str()));
    e.setAttribute ("bands", floatsToString (ref.bandsDb, mc::kNumBands));
    e.setAttribute ("width", floatsToString (ref.widthMacro, mc::kNumMacro));
    e.setAttribute ("integrated", ref.integrated);
    e.setAttribute ("lra", ref.lra);
    e.setAttribute ("tp", ref.truePeakMax);
    e.setAttribute ("plr", ref.plr);
    e.setAttribute ("corr", ref.corrLong);
    e.setAttribute ("tilt", ref.tiltPerOct);
}

static mc::Reference refFromXml (const juce::XmlElement& e)
{
    mc::Reference ref;
    ref.valid = true;
    ref.name = e.getStringAttribute ("name").toStdString();
    stringToFloats (e.getStringAttribute ("bands"), ref.bandsDb, mc::kNumBands);
    stringToFloats (e.getStringAttribute ("width"), ref.widthMacro, mc::kNumMacro);
    ref.integrated = (float) e.getDoubleAttribute ("integrated");
    ref.lra = (float) e.getDoubleAttribute ("lra");
    ref.truePeakMax = (float) e.getDoubleAttribute ("tp");
    ref.plr = (float) e.getDoubleAttribute ("plr");
    ref.corrLong = (float) e.getDoubleAttribute ("corr");
    ref.tiltPerOct = (float) e.getDoubleAttribute ("tilt");
    return ref;
}

juce::File MasterCheckProcessor::libraryFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
             .getChildFile ("Master Check").getChildFile ("referencias.xml");
}

void MasterCheckProcessor::loadLibrary()
{
    std::lock_guard<std::mutex> l (refMutex);
    library.clear();
    if (auto xml = juce::XmlDocument::parse (libraryFile()))
        for (auto* e : xml->getChildWithTagNameIterator ("Reference"))
            library.push_back (refFromXml (*e));
}

void MasterCheckProcessor::saveLibraryLocked()
{
    juce::XmlElement xml ("MasterCheckReferences");
    for (auto& r : library) refToXml (r, *xml.createNewChildElement ("Reference"));
    auto f = libraryFile();
    f.getParentDirectory().createDirectory();
    xml.writeTo (f);
}

void MasterCheckProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement xml ("MasterCheck");
    xml.setAttribute ("targetLufs", (double) targetLufs.load());
    xml.setAttribute ("targetCeiling", (double) targetCeiling.load());
    xml.setAttribute ("preset", presetIndex.load());
    xml.setAttribute ("autoReset", autoReset.load());
    xml.setAttribute ("lang", uiLang.load());
    xml.setAttribute ("cardPreset", cardPreset.load());
    const auto ref = getReference();
    if (ref.valid) refToXml (ref, *xml.createNewChildElement ("Reference"));
    copyXmlToBinary (xml, destData);
}

void MasterCheckProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName ("MasterCheck")) return;
    targetLufs = (float) xml->getDoubleAttribute ("targetLufs", -14.0);
    targetCeiling = (float) xml->getDoubleAttribute ("targetCeiling", -1.0);
    presetIndex = xml->getIntAttribute ("preset", 5);
    autoReset = xml->getBoolAttribute ("autoReset", true);
    uiLang = xml->getIntAttribute ("lang", 1);
    cardPreset = xml->getIntAttribute ("cardPreset", 0);
    if (auto* e = xml->getChildByName ("Reference"))
    {
        // la referencia del proyecto viaja con el proyecto; si no esta en tu biblioteca, se anade
        addReference (refFromXml (*e));
        refStatus = 3;
    }
    else selectReference (-1);
}

juce::AudioProcessorEditor* MasterCheckProcessor::createEditor() { return new MasterCheckCardEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MasterCheckProcessor(); }
