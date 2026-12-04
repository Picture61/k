#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

// ================================================================= parametreler
AudioProcessorValueTreeState::ParameterLayout MBsonicProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto F = [&] (const String& id, const String& nm, float lo, float hi, float def,
                  float centre = 0.f, const String& unit = {}, float interval = 0.f)
    {
        NormalisableRange<float> r (lo, hi, interval);
        if (centre > 0.f) r.setSkewForCentre (centre);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, nm, r, def,
                                                           AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto C = [&] (const String& id, const String& nm, StringArray items, int def)
    { layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, nm, items, def)); };
    auto I = [&] (const String& id, const String& nm, int lo, int hi, int def)
    { layout.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, nm, lo, hi, def)); };
    auto B = [&] (const String& id, const String& nm, bool def)
    { layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, nm, def)); };

    F ("master", "Master Vol", 0, 1, .7f);

    // filtre
    F ("cutoff", "Cutoff", 20, 20000, 8000, 1000, " Hz");
    F ("reso", "Resonance", 0, 1, .2f);
    C ("ftype", "Filter Type", { "reson.LP24", "reson.LP12", "reson.HP24", "reson.HP12", "reson.BP", "notch" }, 0);
    F ("fapmode", "Filter AP Mode", -1, 1, 0);
    F ("keytrk", "Filter KeyTrk", 0, 1, .3f);
    F ("fvel", "Filter Vel", 0, 1, .2f);
    F ("route", "Filter Route", 0, 1, 1);

    // amp
    F ("attack", "Attack", .001f, 10, .005f, .4f, " s");
    F ("decay", "Decay", .001f, 10, .3f, .4f, " s");
    F ("sustain", "Sustain", 0, 1, .7f);
    F ("release", "Release", .001f, 10, .25f, .4f, " s");
    F ("aapmode", "Amp AP Mode", -1, 1, 0);
    F ("avel", "Amp Vel", 0, 1, .5f);
    F ("pan", "Pan", -1, 1, 0);
    F ("volume", "Volume", 0, 1, .8f);

    // reverb
    B ("revon", "Reverb On", true);
    F ("revwet", "Reverb Wet", 0, 1, .25f);
    F ("revdamp", "Reverb Damp", 0, 1, .5f);
    F ("revwidth", "Reverb Width", 0, 1, 1);
    F ("revroom", "Reverb Room", 0, 1, .5f);
    F ("revlevel", "Reverb Level", 0, 1, .8f);
    F ("revearly", "Reverb Early", 0, 1, .3f);
    F ("revdelay", "Reverb Delay", 0, 100, 10, 0, " ms");
    C ("revtype", "Reverb Type", { "hall", "room", "plate", "chamber", "cathedral" }, 0);

    // delay
    B ("delon", "Delay On", true);
    F ("deltime", "Delay Time", 10, 1500, 350, 300, " ms");
    F ("delfb", "Delay Feedback", 0, .95f, .35f);
    C ("deltype", "Delay Type", { "stereo", "mono", "ping-pong" }, 0);
    C ("delsync", "Delay Sync", { "free", "1/2", "1/4", "1/8", "1/16", "1/8d", "1/4d", "1/8t" }, 2);

    // glide
    B ("glideon", "Glide On", false);
    F ("glidetime", "Glide Time", 0, 2000, 80, 300, " ms");
    I ("glidespeed", "Glide Speed", 1, 24, 12);

    // pitch
    F ("bend", "Bend Range", 0, 12, 2, 0, " st", 1.f);
    F ("depth", "Vibrato Depth", 0, 1, 0);
    I ("voices", "Voices", 1, 16, 12);

    // oscilatorler
    const StringArray waves { "sine", "triangle", "sawtooth", "square", "pulse 25%", "bandpass saw", "super saw", "noise" };
    const float dets[3] = { 0.f, 7.f, -7.f }, vcos[3] = { .8f, .6f, 0.f };
    const int semis[3] = { 0, 0, -12 };
    for (int k = 1; k <= 3; ++k)
    {
        const String s = "o" + String (k);
        F (s + "det", "Osc" + String (k) + " Det", -100, 100, dets[k - 1], 0, " ct");
        I (s + "semi", "Osc" + String (k) + " Semi", -24, 24, semis[k - 1]);
        C (s + "wave", "Osc" + String (k) + " Wave", waves, k == 1 ? 2 : 2);
        F (s + "vco", "Osc" + String (k) + " VCO", 0, 1, vcos[k - 1]);
    }

    // zarflar
    for (int j = 1; j <= 2; ++j)
    {
        const String e = "e" + String (j), n = "Env" + String (j) + " ";
        F (e + "a", n + "A", .001f, 10, .01f, .4f, " s");
        F (e + "d", n + "D", .001f, 10, .3f, .4f, " s");
        F (e + "s", n + "S", 0, 1, .5f);
        F (e + "r", n + "R", .001f, 10, .3f, .4f, " s");
        F (e + "level", n + "Level", 0, 1, 0);
        F (e + "pan", n + "Pan", -1, 1, 0);
        F (e + "cutoff", n + "Cutoff", -1, 1, 0);
        F (e + "speed", n + "Speed", .25f, 4, 1, 1, " x");
    }

    B ("arp", "Arp", false);
    B ("stp", "Step", false);
    return layout;
}

// ================================================================= olusturma
MBsonicProcessor::MBsonicProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MBSONIC", createLayout())
{
    defaults.clear();
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
            defaults[rp->getParameterID()] = rp->convertFrom0to1 (rp->getDefaultValue());

    bank = Presets::makeFactoryBank (defaults);
    applyPreset (0);
}

std::map<String, float> MBsonicProcessor::currentValues() const
{
    std::map<String, float> m;
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
            m[rp->getParameterID()] = rp->convertFrom0to1 (rp->getValue());
    return m;
}

void MBsonicProcessor::applyPreset (int index)
{
    index = jlimit (0, (int) bank.size() - 1, index);
    currentProgram = index;
    for (auto& kv : bank[(size_t) index].values)
        if (auto* p = apvts.getParameter (kv.first))
            p->setValueNotifyingHost (p->convertTo0to1 (kv.second));
}

void MBsonicProcessor::setCurrentProgram (int index) { applyPreset (index); }
const String MBsonicProcessor::getProgramName (int index)
{ return (index >= 0 && index < (int) bank.size()) ? bank[(size_t) index].name : String(); }
void MBsonicProcessor::changeProgramName (int index, const String& n)
{ if (index >= 0 && index < (int) bank.size()) bank[(size_t) index].name = n; }

void MBsonicProcessor::changeProgramBy (int delta)
{
    const int n = (int) bank.size();
    selectProgramFromUI (((currentProgram + delta) % n + n) % n);
}
void MBsonicProcessor::selectProgramFromUI (int index) { applyPreset (index); updateHostDisplay(); }

// ================================================================= dosya islemleri
bool MBsonicProcessor::savePresetFile (const File& f)
{
    XmlElement x ("MBsonicPreset");
    x.setAttribute ("name", f.getFileNameWithoutExtension());
    for (auto& kv : currentValues()) x.setAttribute (kv.first, (double) kv.second);
    return x.writeTo (f.withFileExtension ("mbpreset"));
}

bool MBsonicProcessor::loadPresetFile (const File& f)
{
    auto xml = parseXML (f);
    if (xml == nullptr || ! xml->hasTagName ("MBsonicPreset")) return false;
    Preset p; p.name = xml->getStringAttribute ("name", "User"); p.values = defaults;
    for (int i = 0; i < xml->getNumAttributes(); ++i)
    {
        const auto n = xml->getAttributeName (i);
        if (n != "name") p.values[n] = (float) xml->getDoubleAttribute (n);
    }
    bank[(size_t) currentProgram] = p;
    applyPreset (currentProgram);
    updateHostDisplay();
    return true;
}

bool MBsonicProcessor::saveBankFile (const File& f)
{
    bank[(size_t) currentProgram].values = currentValues();     // sesi de kaydet
    XmlElement x ("MBsonicBank");
    for (auto& p : bank)
    {
        auto* e = x.createNewChildElement ("Preset");
        e->setAttribute ("name", p.name);
        for (auto& kv : p.values) e->setAttribute (kv.first, (double) kv.second);
    }
    return x.writeTo (f.withFileExtension ("mbbank"));
}

bool MBsonicProcessor::loadBankFile (const File& f)
{
    auto xml = parseXML (f);
    if (xml == nullptr || ! xml->hasTagName ("MBsonicBank")) return false;
    int i = 0;
    for (auto* e : xml->getChildWithTagNameIterator ("Preset"))
    {
        if (i >= (int) bank.size()) break;
        Preset p; p.name = e->getStringAttribute ("name", "Init"); p.values = defaults;
        for (int a = 0; a < e->getNumAttributes(); ++a)
        {
            const auto n = e->getAttributeName (a);
            if (n != "name") p.values[n] = (float) e->getDoubleAttribute (n);
        }
        bank[(size_t) i++] = p;
    }
    applyPreset (currentProgram);
    updateHostDisplay();
    return i > 0;
}

void MBsonicProcessor::getStateInformation (MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void MBsonicProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (ValueTree::fromXml (*xml));
            currentProgram = jlimit (0, (int) bank.size() - 1, (int) apvts.state.getProperty ("program", 0));
        }
}

AudioProcessorEditor* MBsonicProcessor::createEditor() { return new MBsonicEditor (*this); }

// ================================================================= ses motoru
void MBsonicProcessor::prepareToPlay (double sampleRate, int blockSize)
{
    sr = sampleRate;
    synth.prepare (sr);
    dlL.init ((int) (3.3 * sr)); dlR.init ((int) (3.3 * sr));
    preL.init ((int) (0.3 * sr)); preR.init ((int) (0.3 * sr));
    delSm = 0.f; fbL = fbR = 0.f;
    reverb.setSampleRate (sr); reverb.reset();
    revBuf.setSize (4, jmax (512, blockSize));
    arpHeld.clear(); arpCounter = arpStep = 0; arpSounding = -1;
}

SynthParams MBsonicProcessor::makeParams() const
{
    SynthParams s;
    s.cutoff = P ("cutoff"); s.reso = P ("reso"); s.ftype = (int) P ("ftype");
    s.fapmode = P ("fapmode"); s.keytrk = P ("keytrk"); s.fvel = P ("fvel"); s.route = P ("route");
    s.aA = P ("attack"); s.aD = P ("decay"); s.aS = P ("sustain"); s.aR = P ("release");
    s.aapmode = P ("aapmode"); s.avel = P ("avel"); s.pan = P ("pan");
    for (int k = 0; k < 3; ++k)
    {
        const String o = "o" + String (k + 1);
        s.wave[k] = (int) P ((o + "wave").toRawUTF8());
        s.det[k]  = P ((o + "det").toRawUTF8());
        s.semi[k] = P ((o + "semi").toRawUTF8());
        s.vco[k]  = P ((o + "vco").toRawUTF8());
    }
    for (int j = 0; j < 2; ++j)
    {
        const String e = "e" + String (j + 1);
        auto& d = s.env[j];
        d.a = P ((e + "a").toRawUTF8()); d.d = P ((e + "d").toRawUTF8());
        d.s = P ((e + "s").toRawUTF8()); d.r = P ((e + "r").toRawUTF8());
        d.level = P ((e + "level").toRawUTF8()); d.pan = P ((e + "pan").toRawUTF8());
        d.cutoff = P ((e + "cutoff").toRawUTF8()); d.speed = P ((e + "speed").toRawUTF8());
    }
    s.glideOn = P ("glideon") > .5f; s.glideTime = P ("glidetime") * 0.001f; s.glideSpeed = P ("glidespeed");
    s.bendRange = P ("bend"); s.vibDepth = P ("depth"); s.voices = (int) P ("voices");
    return s;
}

void MBsonicProcessor::updateTransport (int n)
{
    int num = 4, den = 4;
    double ppq = 0.0;
    bool hostPpq = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) curBpm = *b;
            if (auto ts = pos->getTimeSignature()) { num = ts->numerator; den = ts->denominator; }
            if (auto pp = pos->getPpqPosition()) { ppq = *pp; hostPpq = true; }
        }
    curBpm = jlimit (20.0, 400.0, curBpm);
    if (! hostPpq) { internalPpq += (double) n * curBpm / 60.0 / sr; ppq = internalPpq; }
    dispBpm = curBpm; dispPpq = ppq; dispNum = jmax (1, num); dispDen = jmax (1, den);
}

void MBsonicProcessor::runArp (MidiBuffer& in, MidiBuffer& out, int n, bool stepMode)
{
    const int stepLen = jmax (64, (int) (sr * 60.0 / curBpm / 4.0));     // 1/16
    const int gateLen = (int) (stepLen * (stepMode ? 0.45 : 0.62));
    auto it = in.begin();

    for (int i = 0; i < n; ++i)
    {
        while (it != in.end() && (*it).samplePosition <= i)
        {
            const auto m = (*it).getMessage();
            if (m.isNoteOn())
            {
                if (std::find (arpHeld.begin(), arpHeld.end(), m.getNoteNumber()) == arpHeld.end())
                { arpHeld.push_back (m.getNoteNumber()); std::sort (arpHeld.begin(), arpHeld.end()); }
            }
            else if (m.isNoteOff())
                arpHeld.erase (std::remove (arpHeld.begin(), arpHeld.end(), m.getNoteNumber()), arpHeld.end());
            else
                out.addEvent (m, i);
            ++it;
        }

        if (arpHeld.empty())
        {
            if (arpSounding >= 0) { out.addEvent (MidiMessage::noteOff (1, arpSounding), i); arpSounding = -1; }
            arpCounter = 0; arpStep = 0;
            continue;
        }

        if (arpCounter == 0)
        {
            if (arpSounding >= 0) { out.addEvent (MidiMessage::noteOff (1, arpSounding), i); arpSounding = -1; }
            const int sz = (int) arpHeld.size();
            int idx;
            if (! stepMode) idx = arpStep % sz;
            else { const int cyc = jmax (1, 2 * sz - 2); const int k = arpStep % cyc; idx = k < sz ? k : cyc - k; }
            const bool play = ! stepMode || (((0xDB6D >> (arpStep & 15)) & 1) != 0);
            if (play)
            {
                const int note = arpHeld[(size_t) jlimit (0, sz - 1, idx)];
                const uint8 vel = (uint8) ((stepMode && (arpStep % 4 == 0)) ? 122 : 98);
                out.addEvent (MidiMessage::noteOn (1, note, vel), i);
                arpSounding = note;
            }
            ++arpStep;
        }
        else if (arpSounding >= 0 && arpCounter == gateLen)
        {
            out.addEvent (MidiMessage::noteOff (1, arpSounding), i);
            arpSounding = -1;
        }
        if (++arpCounter >= stepLen) arpCounter = 0;
    }
    // (blok sonunda kalan olaylar bir sonraki blokta islenir)
}

static inline float softClip (float x)
{
    const float a = std::abs (x);
    if (a < 0.7f) return x;
    const float y = 0.7f + 0.3f * std::tanh ((a - 0.7f) / 0.3f);
    return x < 0.f ? -y : y;
}

void MBsonicProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() < 2 || n <= 0) return;
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    updateTransport (n);
    const SynthParams sp = makeParams();

    const bool arpOn = P ("arp") > .5f;
    if (arpOn != lastArp)
    {
        synth.allNotesOff(); arpHeld.clear(); arpSounding = -1; arpCounter = arpStep = 0;
        lastArp = arpOn;
    }

    MidiBuffer arpOut;
    MidiBuffer* src = &midi;
    if (arpOn) { runArp (midi, arpOut, n, P ("stp") > .5f); src = &arpOut; }

    auto handle = [&] (const MidiMessage& m)
    {
        if (m.isNoteOn())             synth.noteOn (m.getNoteNumber(), m.getFloatVelocity(), sp);
        else if (m.isNoteOff())       synth.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) synth.allNotesOff();
        else if (m.isPitchWheel())    synth.setPitchWheel ((float) (m.getPitchWheelValue() - 8192) / 8192.f);
        else if (m.isController())
        {
            if (m.getControllerNumber() == 1)  synth.setModWheel ((float) m.getControllerValue() / 127.f);
            if (m.getControllerNumber() == 64) synth.setSustain (m.getControllerValue() >= 64);
        }
    };

    int pos = 0;
    for (const auto meta : *src)
    {
        const int t = jlimit (0, n, meta.samplePosition);
        if (t > pos) { synth.render (L + pos, R + pos, t - pos, sp); pos = t; }
        handle (meta.getMessage());
    }
    if (pos < n) synth.render (L + pos, R + pos, n - pos, sp);

    const float vol = P ("volume") * 0.35f;
    for (int i = 0; i < n; ++i) { L[i] *= vol; R[i] *= vol; }

    processEffects (L, R, n);

    const float master = P ("master");
    int w = scopeW.load();
    for (int i = 0; i < n; ++i)
    {
        L[i] = softClip (L[i] * master);
        R[i] = softClip (R[i] * master);
        scopeBuf[(size_t) (w & (kScopeSize - 1))] = 0.5f * (L[i] + R[i]);
        ++w;
    }
    scopeW.store (w & 0x3fffffff);
}

void MBsonicProcessor::processEffects (float* L, float* R, int n)
{
    // ------------------------------------------------ delay
    const bool delOn = P ("delon") > .5f;
    if (delOn)
    {
        static const float beats[8] = { 0.f, 2.f, 1.f, .5f, .25f, .75f, 1.5f, 1.f / 3.f };
        const int sync = (int) P ("delsync"), type = (int) P ("deltype");
        const float fb = P ("delfb");
        const float tms = sync == 0 ? P ("deltime") : beats[jlimit (0, 7, sync)] * 60000.f / (float) curBpm;
        const float target = jlimit (2.f, (float) dlL.size() - 4.f, tms * 0.001f * (float) sr);
        if (delSm < 1.f) delSm = target;

        for (int i = 0; i < n; ++i)
        {
            delSm += (target - delSm) * 0.0008f;
            const float inL = L[i], inR = R[i];
            const float yL = dlL.read (delSm), yR = dlR.read (delSm);
            fbL += 0.6f * (yL - fbL); fbR += 0.6f * (yR - fbR);
            const float m = 0.5f * (inL + inR);
            if (type == 0)      { dlL.write (inL + fbL * fb); dlR.write (inR + fbR * fb); }
            else if (type == 1) { dlL.write (m + fbL * fb);   dlR.write (m + fbR * fb); }
            else                { dlL.write (m + fbR * fb);   dlR.write (fbL * fb); }
            L[i] = inL + yL * 0.45f;
            R[i] = inR + yR * 0.45f;
        }
    }
    else if (delWasOn) { dlL.clear(); dlR.clear(); fbL = fbR = 0.f; }
    delWasOn = delOn;

    // ------------------------------------------------ reverb
    if (P ("revon") > .5f)
    {
        static const float tRoom[5] = { .7f, .35f, .6f, .5f, .95f }, tDamp[5] = { .5f, .4f, .2f, .6f, .35f };
        const int t = jlimit (0, 4, (int) P ("revtype"));
        Reverb::Parameters rp;
        rp.roomSize = jlimit (0.f, 1.f, 0.3f * tRoom[t] + 0.7f * P ("revroom"));
        rp.damping  = jlimit (0.f, 1.f, 0.5f * tDamp[t] + 0.5f * P ("revdamp"));
        rp.width = P ("revwidth"); rp.wetLevel = 0.33f; rp.dryLevel = 0.f; rp.freezeMode = 0.f;
        reverb.setParameters (rp);

        if (revBuf.getNumSamples() < n) revBuf.setSize (4, n, false, false, true);
        float* wl = revBuf.getWritePointer (0); float* wr = revBuf.getWritePointer (1);
        float* el = revBuf.getWritePointer (2); float* er = revBuf.getWritePointer (3);

        const float pd = jmax (1.f, P ("revdelay") * 0.001f * (float) sr);
        static const float tapL[4] = { 7.f, 13.f, 23.f, 31.f }, tapR[4] = { 9.f, 17.f, 27.f, 37.f }, tapG[4] = { .7f, .55f, .4f, .3f };
        for (int i = 0; i < n; ++i)
        {
            preL.write (L[i]); preR.write (R[i]);
            wl[i] = preL.read (pd); wr[i] = preR.read (pd);
            float a = 0.f, b = 0.f;
            for (int k = 0; k < 4; ++k)
            {
                a += tapG[k] * preL.read (tapL[k] * 0.001f * (float) sr);
                b += tapG[k] * preR.read (tapR[k] * 0.001f * (float) sr);
            }
            el[i] = a * 0.35f; er[i] = b * 0.35f;
        }
        reverb.processStereo (wl, wr, n);

        const float wet = P ("revwet"), lvl = P ("revlevel"), early = P ("revearly");
        for (int i = 0; i < n; ++i)
        {
            L[i] += wet * (wl[i] * lvl * 1.5f + el[i] * early);
            R[i] += wet * (wr[i] * lvl * 1.5f + er[i] * early);
        }
    }
}

void MBsonicProcessor::copyScope (float* dest, int num) const
{
    const int w = scopeW.load();
    for (int i = 0; i < num; ++i)
        dest[i] = scopeBuf[(size_t) ((unsigned) (w - num + i) & (unsigned) (kScopeSize - 1))];
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MBsonicProcessor(); }
