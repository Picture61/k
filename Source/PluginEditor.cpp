#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;

MBsonicEditor::MBsonicEditor (MBsonicProcessor& p)
    : AudioProcessorEditor (&p), proc (p), lcd (p), spec (p)
{
    setLookAndFeel (&laf);
    bg = ImageCache::getFromMemory (BinaryData::MBsonic_png, BinaryData::MBsonic_pngSize);

    // ---- ekran + analizor
    place (lcd, 502.f, 67.f, 332.f, 78.f);
    lcd.onClick = [this] { showPresetMenu(); };
    place (spec, 594.f + 290.f, 170.f + 199.f, 580.f, 398.f);

    // ---- ust satir
    addKnob ("master", 226, 52, 28);
    addHit (698, 44, 36, 32, [this] { proc.changeProgramBy (-1); });
    addHit (698, 90, 36, 32, [this] { proc.changeProgramBy (+1); });
    addHit (855, 48, 36, 36, [this] { chooseFile (false, false); });   // preset load
    addHit (899, 48, 36, 36, [this] { chooseFile (true,  false); });   // preset save
    addHit (855, 90, 36, 36, [this] { chooseFile (false, true);  });   // bank load
    addHit (899, 90, 36, 36, [this] { chooseFile (true,  true);  });   // bank save
    addLed ("arp", 1033, 48);
    addLed ("stp", 1033, 90);

    // ---- filtre
    addKnob ("cutoff", 116, 225, 29);  addKnob ("reso", 198, 225, 29);
    addBox  ("ftype", 327, 228, 156, 46, true);
    addKnob ("fapmode", 460, 206, 21);
    addKnob ("keytrk", 177, 328, 24);  addKnob ("fvel", 272, 328, 24);  addKnob ("route", 378, 328, 24);

    // ---- amp
    addKnob ("attack", 111, 475, 26);  addKnob ("decay", 197, 475, 26);
    addKnob ("sustain", 281, 475, 26); addKnob ("release", 367, 475, 26);
    addKnob ("aapmode", 460, 455, 21);
    addKnob ("avel", 196, 570, 25);    addKnob ("pan", 281, 570, 25);   addKnob ("volume", 415, 566, 37);

    // ---- reverb
    addLed  ("revon", 460, 676);
    addKnob ("revwet", 116, 722, 24);  addKnob ("revdamp", 193, 722, 24); addKnob ("revwidth", 270, 722, 24);
    addKnob ("revroom", 349, 722, 24); addKnob ("revlevel", 422, 722, 24);
    addKnob ("revearly", 158, 806, 24); addKnob ("revdelay", 233, 806, 24);
    addBox  ("revtype", 381, 813, 120, 42, true);

    // ---- delay
    addLed  ("delon", 742, 678);
    addKnob ("deltime", 572, 747, 29); addKnob ("delfb", 647, 747, 29);
    addBox  ("deltype", 738, 729, 96, 48, false);
    addBox  ("delsync", 738, 793, 96, 48, false);

    // ---- glide
    addLed  ("glideon", 953, 678);
    addKnob ("glidetime", 866, 747, 29);
    addBox  ("glidespeed", 948, 754, 78, 54, false);

    // ---- pitch
    addKnob ("bend", 1067, 748, 29);   addKnob ("depth", 1142, 748, 29);
    addBox  ("voices", 1269, 762, 102, 48, false);

    // ---- osilatorler
    const float oy[3] = { 228.f, 341.f, 453.f }, vy[3] = { 220.f, 333.f, 447.f };
    for (int k = 0; k < 3; ++k)
    {
        const String s = "o" + String (k + 1);
        addKnob (s + "det", 1298, oy[k], 21);
        addKnob (s + "semi", 1354, oy[k], 21);
        addBox  (s + "wave", 1456, oy[k], 140, 46, false);
        addKnob (s + "vco", 1589, vy[k], 30);
    }

    // ---- zarflar
    const float ex[8] = { 1290, 1332, 1373, 1414, 1455, 1498, 1541, 1585 };
    const char* en[8] = { "a", "d", "s", "r", "level", "pan", "cutoff", "speed" };
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 8; ++i)
            addKnob ("e" + String (j + 1) + en[i], ex[i], j == 0 ? 601.f : 663.f, 14);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) ui::kW / ui::kH);
    setResizeLimits (842, 468, 2526, 1403);
    setSize (1122, 623);
    startTimerHz (30);
}

MBsonicEditor::~MBsonicEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MBsonicEditor::paint (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (bg, getLocalBounds().toFloat(), RectanglePlacement::stretchToFit);
}

void MBsonicEditor::resized()
{
    const float s = (float) getWidth() / ui::kW;
    for (auto& p : places)
        p.c->setBounds (roundToInt ((p.x - p.w * .5f) * s), roundToInt ((p.y - p.h * .5f) * s),
                        roundToInt (p.w * s), roundToInt (p.h * s));
}

void MBsonicEditor::timerCallback()
{
    spec.update();
    spec.repaint();
    if ((++tick % 3) == 0) lcd.repaint();
}

void MBsonicEditor::place (Component& c, float cx, float cy, float w, float h)
{
    addAndMakeVisible (c);
    places.push_back ({ &c, cx, cy, w, h });
}

void MBsonicEditor::showParam (const String& id)
{
    if (auto* p = proc.apvts.getParameter (id))
        lcd.setTransient (p->getName (24) + ": " + p->getText (p->getValue(), 24) + p->getLabel());
}

void MBsonicEditor::addKnob (const String& id, float cx, float cy, float r)
{
    auto k = std::make_unique<Knob>();
    auto* par = proc.apvts.getParameter (id);
    k->slider.setSliderStyle (Slider::RotaryVerticalDrag);
    k->slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    k->slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    k->slider.setMouseDragSensitivity (220);
    k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->slider);
    k->slider.setDoubleClickReturnValue (true, par->convertFrom0to1 (par->getDefaultValue()));
    auto* sl = &k->slider;
    k->slider.onValueChange = [this, id, sl] { if (sl->isMouseOverOrDragging()) showParam (id); };
    place (k->slider, cx, cy, 2 * r, 2 * r);
    knobs.push_back (std::move (k));
}

void MBsonicEditor::addBox (const String& id, float cx, float cy, float w, float h, bool arrow)
{
    auto b = std::make_unique<ui::BlueBox> (proc.apvts, id, arrow);
    place (*b, cx, cy, w, h);
    boxes.push_back (std::move (b));
}

void MBsonicEditor::addLed (const String& id, float cx, float cy)
{
    auto l = std::make_unique<Led>();
    l->att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, l->button);
    place (l->button, cx, cy, 36.f, 30.f);
    leds.push_back (std::move (l));
}

ui::HitButton& MBsonicEditor::addHit (float cx, float cy, float w, float h, std::function<void()> fn)
{
    auto b = std::make_unique<ui::HitButton>();
    b->onClick = std::move (fn);
    place (*b, cx, cy, w, h);
    hits.push_back (std::move (b));
    return *hits.back();
}

void MBsonicEditor::showPresetMenu()
{
    PopupMenu root;
    for (int c = 0; c < 8; ++c)
    {
        PopupMenu sub;
        for (int i = Presets::kCategoryStart[c]; i < Presets::kCategoryStart[c + 1]; ++i)
            sub.addItem (i + 1, String (i + 1).paddedLeft ('0', 3) + "  " + proc.getProgramName (i), true, i == proc.currentProgram);
        root.addSubMenu (Presets::kCategoryNames[c], sub);
    }
    root.showMenuAsync (PopupMenu::Options().withTargetComponent (&lcd),
                        [this] (int r) { if (r > 0) proc.selectProgramFromUI (r - 1); });
}

void MBsonicEditor::chooseFile (bool save, bool bank)
{
    const String pattern = bank ? "*.mbbank" : "*.mbpreset";
    chooser = std::make_unique<FileChooser> (save ? (bank ? "Banki kaydet" : "Preseti kaydet")
                                                  : (bank ? "Bank yukle" : "Preset yukle"),
                                             File::getSpecialLocation (File::userDocumentsDirectory), pattern);
    const int flags = FileBrowserComponent::canSelectFiles
                    | (save ? (FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting)
                            : FileBrowserComponent::openMode);
    chooser->launchAsync (flags, [this, save, bank] (const FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (f == File()) return;
        bool ok;
        if (save) ok = bank ? proc.saveBankFile (f) : proc.savePresetFile (f);
        else      ok = bank ? proc.loadBankFile (f) : proc.loadPresetFile (f);
        lcd.setTransient (ok ? (save ? "Saved" : "Loaded") : "File error");
    });
}
