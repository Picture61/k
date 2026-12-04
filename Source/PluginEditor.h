#pragma once
#include "Common.h"
#include "PluginProcessor.h"

namespace ui
{
using namespace juce;
constexpr float kW = 1683.f, kH = 935.f;       // arka plan resminin boyutu

// -------------------------------------------------- knob gorunumu
class MBLook : public LookAndFeel_V4
{
public:
    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) override
    {
        const float r = jmin (w, h) * 0.5f - 0.5f;
        const float cx = x + w * 0.5f, cy = y + h * 0.5f;

        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - r, cy - r + 2.f, 2 * r, 2 * r);

        g.setGradientFill (ColourGradient (Colour (0xff5a5a5a), cx - r * .5f, cy - r * .7f, Colour (0xff0a0a0a), cx + r * .6f, cy + r * .9f, true));
        g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);

        // tirtik (knurl) halkasi
        g.setColour (Colours::black.withAlpha (0.65f));
        for (int i = 0; i < 28; ++i)
        {
            const float a = i * MathConstants<float>::twoPi / 28.f;
            g.drawLine (cx + std::sin (a) * r * .86f, cy - std::cos (a) * r * .86f,
                        cx + std::sin (a) * r * .99f, cy - std::cos (a) * r * .99f, 1.2f);
        }

        const float rc = r * 0.76f;
        g.setGradientFill (ColourGradient (Colour (0xff6d6d6d), cx - rc * .5f, cy - rc * .6f, Colour (0xff151515), cx + rc * .6f, cy + rc * .8f, true));
        g.fillEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc);
        g.setColour (Colours::white.withAlpha (0.22f));
        g.drawEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc, 1.f);

        const float ang = a0 + pos * (a1 - a0);
        g.setColour (Colour (0xfff2f2f2));
        g.drawLine (cx + std::sin (ang) * rc * .25f, cy - std::cos (ang) * rc * .25f,
                    cx + std::sin (ang) * rc * .92f, cy - std::cos (ang) * rc * .92f, jmax (1.6f, r * .09f));
    }
};

// -------------------------------------------------- mavi kutu (secim / sayi kutusu)
class BlueBox : public Component
{
public:
    BlueBox (AudioProcessorValueTreeState& apvts, const String& id, bool showArrow)
        : param (*apvts.getParameter (id)), arrow (showArrow),
          att (param, [this] (float v) { value = v; repaint(); })
    { att.sendInitialUpdate(); }

    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.5f);
        g.setGradientFill (ColourGradient (Colour (0xff35a6ff), 0, b.getY(), Colour (0xff0450d6), 0, b.getBottom(), false));
        g.fillRoundedRectangle (b, 4.f);
        g.setColour (Colour (0xff8fd2ff));
        g.drawRoundedRectangle (b.reduced (.5f), 4.f, 1.5f);
        g.setColour (Colours::white.withAlpha (0.16f));
        g.fillRoundedRectangle (b.reduced (3.f, 2.f).removeFromTop (b.getHeight() * .4f), 3.f);

        auto area = getLocalBounds().reduced (6, 2);
        if (arrow)
        {
            auto a = area.removeFromRight (16).toFloat();
            Path p; p.addTriangle (a.getX() + 2, a.getCentreY() - 3, a.getRight() - 2, a.getCentreY() - 3, a.getCentreX(), a.getCentreY() + 4);
            g.setColour (Colours::white); g.fillPath (p);
        }
        g.setColour (Colours::white);
        g.setFont (Font (FontOptions (getHeight() * .46f, Font::bold)));
        g.drawFittedText (textFor (index()), area, Justification::centred, 1, 0.55f);
    }

    void mouseDown (const MouseEvent&) override
    {
        PopupMenu m;
        const int cur = index();
        for (int i = 0; i < numSteps(); ++i) m.addItem (i + 1, textFor (i), true, i == cur);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this),
                         [safe = SafePointer<BlueBox> (this)] (int r) { if (safe != nullptr && r > 0) safe->setIndex (r - 1); });
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override
    { setIndex (index() + (d.deltaY > 0 ? 1 : -1)); }

private:
    RangedAudioParameter& param;
    bool arrow;
    float value = 0.f;
    ParameterAttachment att;

    int numSteps() const { return jmax (2, param.getNumSteps()); }
    int index() const { return roundToInt (param.convertTo0to1 (value) * (float) (numSteps() - 1)); }
    String textFor (int i) const { return param.getText ((float) i / (float) (numSteps() - 1), 32); }
    void setIndex (int i)
    {
        i = jlimit (0, numSteps() - 1, i);
        att.setValueAsCompleteGesture (param.convertFrom0to1 ((float) i / (float) (numSteps() - 1)));
    }
};

// -------------------------------------------------- yesil LED dugme
class LedButton : public Button
{
public:
    LedButton() : Button ("led") { setClickingTogglesState (true); }
    void paintButton (Graphics& g, bool over, bool) override
    {
        auto b = getLocalBounds().toFloat().reduced (2.f);
        const bool on = getToggleState();
        if (on)
        {
            g.setColour (Colour (0xff3dff3d).withAlpha (0.25f));
            g.fillRoundedRectangle (b.expanded (2.f), 5.f);
        }
        g.setColour (Colour (0xff101010));
        g.fillRoundedRectangle (b, 4.f);
        auto in = b.reduced (2.5f);
        g.setGradientFill (on ? ColourGradient (Colour (0xff9dffa0), 0, in.getY(), Colour (0xff08a80c), 0, in.getBottom(), false)
                              : ColourGradient (Colour (0xff3a5a3c), 0, in.getY(), Colour (0xff14241a), 0, in.getBottom(), false));
        g.fillRoundedRectangle (in, 3.f);
        if (over) { g.setColour (Colours::white.withAlpha (0.1f)); g.fillRoundedRectangle (in, 3.f); }
    }
};

// -------------------------------------------------- gorunmez tikla dugmesi
class HitButton : public Button
{
public:
    HitButton() : Button ("hit") {}
    void paintButton (Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced (2.f);
        if (down)      { g.setColour (Colours::black.withAlpha (0.38f)); g.fillRoundedRectangle (b, 4.f); }
        else if (over) { g.setColour (Colours::white.withAlpha (0.12f)); g.fillRoundedRectangle (b, 4.f); }
    }
};

// -------------------------------------------------- LCD ekran
class LcdDisplay : public Component
{
public:
    explicit LcdDisplay (MBsonicProcessor& p) : proc (p) {}
    std::function<void()> onClick;

    void setTransient (const String& s) { transient = s; until = Time::getMillisecondCounter() + 1400; repaint(); }

    void paint (Graphics& g) override
    {
        g.addTransform (AffineTransform::scale (getWidth() / 332.f));
        auto r = Rectangle<float> (0, 0, 332, 78).reduced (1.f);
        g.setGradientFill (ColourGradient (Colour (0xff27abff), 0, 0, Colour (0xff0a86f4), 0, 78, false));
        g.fillRoundedRectangle (r, 4.f);
        g.setColour (Colour (0xff0b5cc0));
        g.drawRoundedRectangle (r, 4.f, 1.5f);

        const Colour txt (0xff0a2c92);
        g.setColour (txt);
        Path tri; tri.addTriangle (9, 14, 9, 30, 20, 22); g.fillPath (tri);

        const int idx = proc.currentProgram;
        g.setFont (Font (FontOptions (29.f, Font::bold)));
        g.drawFittedText (proc.getProgramName (idx), 26, 6, 190, 34, Justification::centredLeft, 1, 0.6f);
        g.drawText (String (idx + 1).paddedLeft ('0', 3), 218, 6, 100, 34, Justification::centredRight);

        g.setFont (Font (FontOptions (24.f, Font::bold)));
        if (Time::getMillisecondCounter() < until)
        {
            g.drawFittedText (transient, 14, 42, 306, 32, Justification::centredLeft, 1, 0.6f);
            return;
        }
        const double ppq = jmax (0.0, proc.dispPpq.load());
        const int num = proc.dispNum.load(), den = proc.dispDen.load();
        const double total = ppq * den / 4.0;
        const int bar = (int) std::floor (total / num) + 1;
        const double inBar = std::fmod (total, (double) num);
        const int beat = (int) inBar + 1, ticks = (int) ((inBar - std::floor (inBar)) * 1000.0);
        g.drawText (String::formatted ("%.2f", proc.dispBpm.load()), 24, 42, 100, 32, Justification::centredLeft);
        g.drawText (String (num) + " / " + String (den), 132, 42, 70, 32, Justification::centredLeft);
        g.drawText (String::formatted ("%d.%d.%03d", bar, beat, ticks), 195, 42, 130, 32, Justification::centredLeft);
    }
    void mouseDown (const MouseEvent&) override { if (onClick) onClick(); }

private:
    MBsonicProcessor& proc;
    String transient;
    uint32 until = 0;
};

// -------------------------------------------------- spektrum analizoru
class SpectrumComp : public Component
{
public:
    static constexpr int kN = 4096, kBands = 96;
    static constexpr float kDecades = 3.09f;      // 20 Hz -> ~24.6 kHz (resimdeki eksen)

    explicit SpectrumComp (MBsonicProcessor& p)
        : proc (p), fft (12), window (kN, dsp::WindowingFunction<float>::hann, false)
    { setOpaque (true); lvl.fill (-90.f); }

    void update()
    {
        proc.copyScope (timeBuf.data(), kN);
        fftBuf.fill (0.f);
        std::copy (timeBuf.begin(), timeBuf.end(), fftBuf.begin());
        window.multiplyWithWindowingTable (fftBuf.data(), kN);
        fft.performFrequencyOnlyForwardTransform (fftBuf.data());

        const float sr = (float) jmax (8000.0, proc.getSampleRate());
        const float binHz = sr / (float) kN;
        for (int k = 0; k < kBands; ++k)
        {
            const float f0 = 20.f * std::pow (10.f, kDecades * (float) k / kBands);
            const float f1 = 20.f * std::pow (10.f, kDecades * (float) (k + 1) / kBands);
            float db = -90.f;
            if (f0 < sr * 0.49f)
            {
                const float b0 = f0 / binHz, b1 = f1 / binHz;
                float mag = 0.f;
                if (b1 - b0 < 1.f)
                {
                    const float c = 0.5f * (b0 + b1);
                    const int i = jlimit (0, kN / 2 - 2, (int) c);
                    const float fr = c - (float) i;
                    mag = fftBuf[(size_t) i] * (1.f - fr) + fftBuf[(size_t) i + 1] * fr;
                }
                else
                {
                    const int i0 = jlimit (0, kN / 2 - 1, (int) b0), i1 = jlimit (i0, kN / 2 - 1, (int) b1);
                    for (int i = i0; i <= i1; ++i) mag = jmax (mag, fftBuf[(size_t) i]);
                }
                const float centre = std::sqrt (f0 * f1);
                db = 20.f * std::log10 (mag / (kN * 0.25f) + 1e-9f) + 4.5f * std::log2 (centre / 1000.f) + 6.f;
            }
            if (db > lvl[(size_t) k]) lvl[(size_t) k] += (db - lvl[(size_t) k]) * 0.7f;
            else                      lvl[(size_t) k] = jmax (db, lvl[(size_t) k] - 2.5f);
        }
    }

    // yerel koordinat: resimdeki (594,170) noktasi = (0,0), olcek 580x398
    void paint (Graphics& g) override
    {
        g.addTransform (AffineTransform::scale (getWidth() / 580.f));
        g.setGradientFill (ColourGradient (Colour (0xff0d405a), 0, 0, Colour (0xff062b40), 0, 398, false));
        g.fillAll();

        const float x0 = 6.f, x1 = 574.f, yT = 8.f, yB = 392.f, y0dB = 45.f, ppdB = 7.0208f;
        auto fx = [] (float f) { return 6.f + 183.7f * std::log10 (f / 20.f); };
        const Colour grid (0xff2aa7c9);

        for (float base : { 10.f, 100.f, 1000.f, 10000.f })
            for (int m = 1; m <= 9; ++m)
            {
                const float f = (float) m * base;
                if (f < 20.f || f > 24000.f) continue;
                const bool major = (m == 1 || m == 2 || m == 5);
                g.setColour (grid.withAlpha (major ? 0.38f : 0.14f));
                const float x = fx (f); g.drawLine (x, yT, x, yB, 1.f);
            }
        for (int db = 0; db >= -48; db -= 3)
        {
            const float y = y0dB - (float) db * ppdB;
            g.setColour (grid.withAlpha ((db % 6 == 0) ? 0.38f : 0.13f));
            g.drawLine (x0, y, x1, y, 1.f);
        }
        g.setColour (grid.withAlpha (0.55f));
        g.drawRect (x0, yT, x1 - x0, yB - yT, 1.f);

        const float bw = (x1 - x0) / (float) kBands;
        g.setGradientFill (ColourGradient (Colour (0xffb4f6ff), 0, yT, Colour (0xff0a7ccf), 0, yB, false));
        Path line; bool first = true;
        for (int k = 0; k < kBands; ++k)
        {
            const float db = lvl[(size_t) k];
            const float y = jlimit (yT, yB, y0dB - db * ppdB);
            const float x = x0 + (float) k * bw;
            if (yB - y > 1.f) g.fillRect (x + 0.4f, y, bw - 1.4f, yB - y);
            if (first) { line.startNewSubPath (x + bw * .5f, y); first = false; } else line.lineTo (x + bw * .5f, y);
        }
        g.setColour (Colour (0xccc2f7ff));
        g.strokePath (line, PathStrokeType (1.4f));
    }

private:
    MBsonicProcessor& proc;
    dsp::FFT fft;
    dsp::WindowingFunction<float> window;
    std::array<float, kN> timeBuf {};
    std::array<float, 2 * kN> fftBuf {};
    std::array<float, kBands> lvl {};
};
} // namespace ui

// ====================================================================================
class MBsonicEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MBsonicEditor (MBsonicProcessor&);
    ~MBsonicEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob  { juce::Slider slider; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att; };
    struct Led   { ui::LedButton button; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att; };
    struct Place { juce::Component* c; float x, y, w, h; };

    void timerCallback() override;
    void place (juce::Component& c, float cx, float cy, float w, float h);
    void addKnob (const juce::String& id, float cx, float cy, float r);
    void addBox (const juce::String& id, float cx, float cy, float w, float h, bool arrow);
    void addLed (const juce::String& id, float cx, float cy);
    ui::HitButton& addHit (float cx, float cy, float w, float h, std::function<void()> fn);
    void showParam (const juce::String& id);
    void showPresetMenu();
    void chooseFile (bool save, bool bank);

    MBsonicProcessor& proc;
    ui::MBLook laf;
    juce::Image bg;
    ui::LcdDisplay lcd;
    ui::SpectrumComp spec;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<ui::BlueBox>> boxes;
    std::vector<std::unique_ptr<Led>> leds;
    std::vector<std::unique_ptr<ui::HitButton>> hits;
    std::vector<Place> places;
    std::unique_ptr<juce::FileChooser> chooser;
    int tick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MBsonicEditor)
};
