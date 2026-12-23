#include "PluginEditor.h"

using namespace juce;

// ------------------------------------------------------------------ look and feel
MSLookAndFeel::MSLookAndFeel()
{
    setColour (Slider::textBoxTextColourId, ui::text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::trackColourId, ui::line);
    setColour (Slider::backgroundColourId, Colour (0xff2c2c2c));
    setColour (Label::textColourId, ui::text);
    setColour (ComboBox::backgroundColourId, Colour (0xff1a1a1a));
    setColour (ComboBox::textColourId, ui::text);
    setColour (ComboBox::outlineColourId, Colour (0xff6a6a6a));
    setColour (PopupMenu::backgroundColourId, Colour (0xff181818));
    setColour (PopupMenu::textColourId, ui::text);
    setColour (TextButton::buttonColourId, Colour (0xff222222));
    setColour (TextButton::buttonOnColourId, ui::line);
    setColour (TextButton::textColourOffId, ui::text);
    setColour (TextButton::textColourOnId, Colours::black);
}

// Faders: slim recessed slot, slate-grey cap with a blue inset (as on the instrument). Wheels: cream ribbed wheel.
void MSLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                      Slider::SliderStyle style, Slider& s)
{
    if (style != Slider::LinearVertical) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s); return; }
    const float cx = (float) x + (float) w * 0.5f;
    if (s.getProperties()["wheel"])
    {
        const auto slot = Rectangle<float> (cx - 13.0f, (float) y, 26.0f, (float) h);
        g.setColour (Colour (0xff050505)); g.fillRoundedRectangle (slot, 6.0f);
        g.setColour (Colour (0xff5a5a5a)); g.drawRoundedRectangle (slot, 6.0f, 1.0f);
        const float ch = 58.0f;
        const auto cap = Rectangle<float> (cx - 11.0f, pos - ch * 0.5f, 22.0f, ch);
        g.setGradientFill (ColourGradient (Colour (0xffe9dfc6), cap.getX(), 0.0f, Colour (0xffbfb08c), cap.getRight(), 0.0f, false));
        g.fillRoundedRectangle (cap, 7.0f);
        g.setColour (Colour (0xff8f8260));
        for (float yy = cap.getY() + 6.0f; yy < cap.getBottom() - 4.0f; yy += 4.0f) g.drawLine (cap.getX() + 2.0f, yy, cap.getRight() - 2.0f, yy, 1.0f);
        g.setColour (Colour (0xff3a3426)); g.drawRoundedRectangle (cap, 7.0f, 1.0f);
        return;
    }
    g.setColour (Colour (0xff030303)); g.fillRoundedRectangle (cx - 3.0f, (float) y, 6.0f, (float) h, 3.0f);
    g.setColour (Colour (0xff6a6a6a)); g.drawRoundedRectangle (cx - 3.0f, (float) y, 6.0f, (float) h, 3.0f, 1.0f);
    const Rectangle<float> capR (cx - 13.0f, pos - 9.0f, 26.0f, 18.0f);
    g.setColour (Colour (0xff000000)); g.fillRoundedRectangle (capR.translated (1.5f, 2.0f), 3.0f);
    g.setGradientFill (ColourGradient (Colour (0xffa4a7ad), 0.0f, capR.getY(), Colour (0xff5d6066), 0.0f, capR.getBottom(), false));
    g.fillRoundedRectangle (capR, 3.0f);
    g.setColour (Colour (0xff2a2c30)); g.drawRoundedRectangle (capR, 3.0f, 1.0f);
    g.setColour (Colour (0xff4f86c6)); g.fillRoundedRectangle (cx - 6.0f, pos - 3.0f, 12.0f, 6.0f, 1.5f);
    g.setColour (Colour (0xff1a1a1a)); g.drawLine (capR.getX() + 2, pos, capR.getX() + 6, pos, 1.0f); g.drawLine (capR.getRight() - 6, pos, capR.getRight() - 2, pos, 1.0f);
}

// Black knurled skirt, chrome cap, white pointer, printed tick marks around.
void MSLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider&)
{
    const auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float half = jmin (b.getWidth(), b.getHeight()) * 0.5f, bodyR = half * 0.62f;
    const auto c = b.getCentre();
    g.setColour (ui::text);
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float) i / 10.0f, r0 = half * (i % 5 == 0 ? 0.76f : 0.80f), r1 = half * 0.93f;
        g.drawLine (c.x + std::sin (a) * r0, c.y - std::cos (a) * r0, c.x + std::sin (a) * r1, c.y - std::cos (a) * r1, i % 5 == 0 ? 1.6f : 1.0f);
    }
    g.setColour (Colour (0xff000000)); g.fillEllipse (c.x - bodyR + 1.5f, c.y - bodyR + 2.5f, bodyR * 2, bodyR * 2);
    g.setGradientFill (ColourGradient (Colour (0xff2b2b2b), c.x - bodyR, c.y - bodyR, Colour (0xff0b0b0b), c.x + bodyR, c.y + bodyR, false));
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2, bodyR * 2);
    g.setColour (Colour (0xff4a4a4a));
    for (int i = 0; i < 36; ++i)
    {
        const float a = kTwoPiF * (float) i / 36.0f;
        g.drawLine (c.x + std::sin (a) * bodyR * 0.92f, c.y - std::cos (a) * bodyR * 0.92f, c.x + std::sin (a) * bodyR, c.y - std::cos (a) * bodyR, 1.0f);
    }
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2, bodyR * 2, 1.0f);
    const float capR = bodyR * 0.62f;
    g.setGradientFill (ColourGradient (Colour (0xfff4f4f4), c.x - capR * 0.6f, c.y - capR * 0.7f, Colour (0xff6b6b6b), c.x + capR, c.y + capR, true));
    g.fillEllipse (c.x - capR, c.y - capR, capR * 2, capR * 2);
    g.setColour (Colour (0xff202020)); g.drawEllipse (c.x - capR, c.y - capR, capR * 2, capR * 2, 1.0f);
    const float a = start + pos * (end - start);
    g.setColour (Colours::white);
    g.drawLine (c.x + std::sin (a) * capR * 1.05f, c.y - std::cos (a) * capR * 1.05f, c.x + std::sin (a) * (bodyR - 2.0f), c.y - std::cos (a) * (bodyR - 2.0f), 3.0f);
}

// ------------------------------------------------------------------ switch (chrome toggle lever)
SwitchControl::SwitchControl (AudioProcessorValueTreeState& apvts, const String& id, int num, bool vert, bool rev)
    : param (apvts.getParameter (id)),
      attachment (*apvts.getParameter (id), [this] (float v) { index = (int) std::lround (v); repaint(); }),
      n (num), vertical (vert), reversed (rev)
{
    attachment.sendInitialUpdate();
}

int SwitchControl::positionOf (Point<float> p) const
{
    const float t = vertical ? p.y / (float) getHeight() : p.x / (float) getWidth();
    int slot = jlimit (0, n - 1, (int) (t * (float) n));
    return (vertical && reversed) ? (n - 1 - slot) : slot;
}

void SwitchControl::pick (int idx, bool begin)
{
    if (begin) attachment.beginGesture();
    attachment.setValueAsPartOfGesture ((float) idx);
}

void SwitchControl::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (Colour (0xff020202)); g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
    g.setColour (Colour (0xff8a8a8a)); g.drawRoundedRectangle (b, b.getHeight() * 0.5f, 1.2f);
    const auto c = b.getCentre();
    const int slot = (vertical && reversed) ? (n - 1 - index) : index;
    const float span = (vertical ? b.getHeight() : b.getWidth()) * 0.5f - 8.0f;
    const float off = n > 1 ? span * (2.0f * (float) slot / (float) (n - 1) - 1.0f) : 0.0f;
    const Point<float> tip = vertical ? Point<float> (c.x, c.y + off) : Point<float> (c.x + off, c.y);
    g.setColour (Colour (0xff3a3a3a)); g.fillEllipse (c.x - 6.0f, c.y - 6.0f, 12.0f, 12.0f);
    g.setColour (Colour (0xffb0b0b0)); g.drawEllipse (c.x - 6.0f, c.y - 6.0f, 12.0f, 12.0f, 1.0f);
    if (std::fabs (off) < 0.5f)   // centre position: lever points at the viewer
    {
        g.setGradientFill (ColourGradient (Colours::white, c.x - 3.0f, c.y - 3.0f, Colour (0xff808080), c.x + 5.0f, c.y + 5.0f, true));
        g.fillEllipse (c.x - 5.5f, c.y - 5.5f, 11.0f, 11.0f);
        return;
    }
    g.setColour (Colour (0xff000000)); g.drawLine (c.x + 1.0f, c.y + 1.5f, tip.x + 1.0f, tip.y + 1.5f, 5.5f);
    g.setColour (Colour (0xffd8d8d8)); g.drawLine (c.x, c.y, tip.x, tip.y, 4.0f);
    g.setColour (Colour (0xfff8f8f8)); g.drawLine (c.x, c.y - 1.0f, tip.x, tip.y - 1.0f, 1.2f);
    g.setGradientFill (ColourGradient (Colours::white, tip.x - 2.0f, tip.y - 2.0f, Colour (0xff7a7a7a), tip.x + 4.0f, tip.y + 4.0f, true));
    g.fillEllipse (tip.x - 4.5f, tip.y - 4.5f, 9.0f, 9.0f);
}

// ------------------------------------------------------------------ editor
static void drawWave (Graphics& g, Rectangle<float> r, int type)
{
    Path p; const float x0 = r.getX(), x1 = r.getRight(), y0 = r.getY(), y1 = r.getBottom(), xm = r.getCentreX();
    switch (type)
    {
        case 0: p.startNewSubPath (x0, y1); p.lineTo (xm, y0); p.lineTo (x1, y1); break;                        // triangle
        case 1: p.startNewSubPath (x0, y1); p.lineTo (x0, y0); p.lineTo (xm, y0); p.lineTo (xm, y1); p.lineTo (x1, y1); p.lineTo (x1, y0); break; // square
        case 2: p.startNewSubPath (x0, y1); p.lineTo (x0, y0); p.lineTo (x0 + 4, y0); p.lineTo (x0 + 4, y1); p.lineTo (x1, y1); break; // pulse
        case 3: p.startNewSubPath (x0, y1); p.lineTo (x1, y0); p.lineTo (x1, y1); break;                        // saw
        case 4: p.startNewSubPath (x0, y1); p.lineTo (x0, y0); p.lineTo (xm - 2, y0); p.lineTo (xm - 2, y1); p.lineTo (xm + 2, y1); p.lineTo (xm + 2, y0); p.lineTo (x1, y0); p.lineTo (x1, y1); break; // random
        default: break;
    }
    g.strokePath (p, PathStrokeType (1.3f));
}

void MonoShadyEditor::addCaption (const String& s, Rectangle<int> r, Colour c, float size, bool tab, Colour tabCol)
{
    captions.push_back ({ s, r, c, size, tab, tabCol });
}

Slider& MonoShadyEditor::addSlider (const String& id, Rectangle<int> r, Slider::SliderStyle st)
{
    auto* s = sliders.add (new Slider (st, Slider::NoTextBox));
    s->setBounds (r);
    s->setLookAndFeel (&lnf);
    s->setPopupDisplayEnabled (true, true, this);
    s->setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (s);
    sliderAtt.add (new AudioProcessorValueTreeState::SliderAttachment (proc.apvts, id, *s));
    return *s;
}

SwitchControl& MonoShadyEditor::addSwitch (const String& id, Rectangle<int> r, int n, bool vertical, bool reversed)
{
    auto* s = switches.add (new SwitchControl (proc.apvts, id, n, vertical, reversed));
    s->setBounds (r); addAndMakeVisible (s); return *s;
}

MonoShadyEditor::MonoShadyEditor (MonoShadyProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    setSize (kWidth, kBaseHeight);

    const int top = 52, H = 330;   // black faceplate under the preset bar
    // frames, left to right: Controllers | Modulation | Oscillators | Contour+Filter | Master+Mixer
    const Rectangle<int> fA { 12, top, 266, H }, fB { 288, top, 188, H }, fC { 486, top, 248, H }, fD { 744, top, 248, H }, fE { 1002, top, 186, H };
    boxes = { { fA, ui::line, "CONTROLLERS" }, { fB, ui::line, "MODULATION" }, { fC, ui::line, "OSCILLATORS" },
              { fD, ui::line, "FILTER" }, { fE, ui::line, "MIXER" } };
    dividers = { { fD.getX(), top + 152, fD.getWidth(), "CONTOUR GENERATOR" }, { fE.getX(), top + 152, fE.getWidth(), "" } };

    auto knob = [&] (const String& id, Rectangle<int> r, double dflt) { auto& s = addSlider (id, r, Slider::RotaryVerticalDrag);
        s.setRotaryParameters (-2.4f, 2.4f, true); s.setDoubleClickReturnValue (true, dflt); return &s; };
    auto fader = [&] (const String& id, int cx, int y, int h, const String& cap, int capY) { addSlider (id, { cx - 15, y, 30, h });
        addCaption (cap, { cx - 26, capY, 52, 12 }, ui::text, 8.5f); };
    auto scale = [&] (int xRight, int y, int h, bool full) { scales.push_back ({ xRight, y, h, full }); };

    // ---- controllers ----
    auto& pw = addSlider ("pitchWheel", { 34, top + 24, 34, 150 }); pw.getProperties().set ("wheel", true);
    pw.onDragEnd = [&pw] { pw.setValue (0.0, sendNotificationSync); }; pw.setDoubleClickReturnValue (true, 0.0);
    auto& mw = addSlider ("modWheel", { 92, top + 24, 34, 150 }); mw.getProperties().set ("wheel", true); mw.setDoubleClickReturnValue (true, 0.0);
    addCaption ("PITCH", { 26, top + 182, 50, 12 }, ui::text, 9); addCaption ("MOD", { 84, top + 182, 50, 12 }, ui::text, 9);
    knob ("tune", { 150, top + 8, 100, 100 }, 0.0);
    addCaption ("TUNE", { 175, top + 104, 50, 12 }, ui::text, 10);
    knob ("glide", { 150, top + 150, 100, 100 }, 0.0);
    addCaption ("GLIDE", { 175, top + 246, 50, 12 }, ui::text, 10);
    texts.push_back ({ "0", { 148, top + 8, 20, 12 }, 9 }); texts.push_back ({ "5", { 150 + 44, top + 150 - 2, 12, 12 }, 9 });
    addCaption ("MonoShady-1", { 20, top + 238, 126, 26 }, ui::text, 17);
    addCaption ("PLEXIS Labs", { 20, top + 264, 126, 12 }, ui::dim, 9);

    // ---- modulation ----
    knob ("lfoRate", { 322, top + 6, 120, 120 }, 5.0);
    addCaption ("RATE (Hz)", { 350, top + 118, 64, 12 }, ui::text, 9);
    texts.push_back ({ "3", { 376, top + 4, 12, 12 }, 9 }); texts.push_back ({ ".3", { 322, top + 94, 18, 12 }, 8 }); texts.push_back ({ "30", { 424, top + 94, 18, 12 }, 8 });
    ledRect = { 450, top + 14, 12, 12 };
    addCaption ("SHAPE", { 298, top + 150, 64, 12 }, ui::text, 8.5f);
    addSwitch ("lfoWave", { 298, top + 164, 66, 22 }, 3, false);
    icons.push_back ({ { 300, top + 190, 16, 11 }, 0 }); icons.push_back ({ { 322, top + 190, 16, 11 }, 1 }); icons.push_back ({ { 344, top + 190, 16, 11 }, 4 });
    addCaption ("OSC", { 396, top + 150, 60, 12 }, ui::text, 8.5f);
    addSwitch ("modOsc", { 396, top + 164, 50, 22 }, 2, false);
    addCaption ("OFF", { 388, top + 190, 28, 12 }, ui::text, 8); addCaption ("ON", { 432, top + 190, 28, 12 }, ui::text, 8);
    addCaption ("AUTO TRIG", { 298, top + 226, 66, 12 }, ui::text, 8.5f);
    addSwitch ("autoTrig", { 298, top + 240, 50, 22 }, 2, false);
    addCaption ("OFF", { 290, top + 266, 28, 12 }, ui::text, 8); addCaption ("ON", { 334, top + 266, 28, 12 }, ui::text, 8);
    addCaption ("VCF", { 396, top + 226, 60, 12 }, ui::text, 8.5f);
    addSwitch ("modVcf", { 396, top + 240, 50, 22 }, 2, false);
    addCaption ("OFF", { 388, top + 266, 28, 12 }, ui::text, 8); addCaption ("ON", { 432, top + 266, 28, 12 }, ui::text, 8);

    // ---- oscillators ----
    addCaption ("OSC 1", { 496, top + 10, 60, 14 }, ui::text, 11);
    addCaption ("OFF   ON   CONTOURED", { 548, top + 8, 160, 12 }, ui::text, 8);
    addSwitch ("sync", { 582, top + 24, 70, 22 }, 3, false);
    addCaption ("SYNC\nOSC 2 TO OSC 1", { 560, top + 50, 114, 24 }, ui::text, 8);
    addCaption ("OCTAVE", { 494, top + 98, 76, 12 }, ui::text, 8.5f);
    addCaption ("32'  16'  8'", { 494, top + 110, 76, 12 }, ui::text, 8);
    addSwitch ("octave", { 498, top + 124, 70, 22 }, 3, false);
    addCaption ("WAVEFORM", { 650, top + 98, 78, 12 }, ui::text, 8.5f);
    icons.push_back ({ { 658, top + 112, 14, 11 }, 3 }); icons.push_back ({ { 706, top + 112, 14, 11 }, 2 });
    addSwitch ("waveform", { 660, top + 124, 54, 22 }, 2, false);
    lines.push_back ({ 570, top + 135, 90 });
    addCaption ("OSC 2", { 496, top + 170, 60, 14 }, ui::text, 11);
    knob ("interval", { 552, top + 168, 130, 130 }, 1.6667);
    addCaption ("INTERVAL", { 585, top + 294, 64, 12 }, ui::text, 9);
    marks.push_back ({ 617.0f, top + 233.0f, 40.0f, 1.0f / 6.0f, "UNISON" }); marks.push_back ({ 617.0f, top + 233.0f, 40.0f, 5.0f / 6.0f, "OCTAVE" });

    // ---- contour ----
    addCaption ("ATTACK", { 748, top + 6, 56, 12 }, ui::dim, 8.5f); addCaption ("DECAY", { 928, top + 6, 56, 12 }, ui::dim, 8.5f);
    addSlider ("attack", { 776 - 15, top + 26, 30, 100 }); scale (746 + 28, top + 26, 100, false);
    addSlider ("decay", { 956 - 15, top + 26, 30, 100 }); scale (926 + 28 - 12, top + 26, 100, false);
    addCaption ("SUSTAIN", { 836, top + 10, 64, 12 }, ui::text, 8.5f);
    addSwitch ("sustain", { 842, top + 24, 50, 22 }, 2, false);
    addCaption ("OUT", { 820, top + 38, 24, 12 }, ui::text, 8); addCaption ("IN", { 892, top + 38, 24, 12 }, ui::text, 8);
    addCaption ("VCA MODE", { 836, top + 72, 64, 12 }, ui::text, 8.5f);
    addSwitch ("vcaMode", { 833, top + 86, 70, 22 }, 3, false);
    addCaption ("CONTOUR", { 808, top + 112, 48, 12 }, ui::text, 7.5f); addCaption ("KEYED", { 842, top + 124, 52, 12 }, ui::text, 7.5f); addCaption ("BYPASS", { 880, top + 112, 48, 12 }, ui::text, 7.5f);

    // ---- filter ----
    knob ("kbdTrack", { 750, top + 172, 96, 96 }, 0.0); addCaption ("KEYBOARD\nTRACK", { 758, top + 262, 80, 26 }, ui::text, 8.5f);
    texts.push_back ({ ".5", { 788, top + 160, 18, 12 }, 8 }); texts.push_back ({ "0", { 752, top + 240, 12, 12 }, 8 }); texts.push_back ({ "1", { 832, top + 240, 12, 12 }, 8 });
    addCaption ("CUTOFF", { 852, top + 160, 42, 12 }, ui::text, 7.5f); addCaption ("EMPHASIS", { 891, top + 160, 52, 12 }, ui::text, 7.5f); addCaption ("AMT", { 940, top + 160, 36, 12 }, ui::text, 7.5f);
    addSlider ("cutoff", { 872 - 15, top + 180, 30, 110 }); addSlider ("emphasis", { 916 - 15, top + 180, 30, 110 }); addSlider ("contourAmt", { 960 - 15, top + 180, 30, 110 });
    scale (984, top + 180, 110, true);

    // ---- master volume, power, mixer ----
    knob ("volume", { 1014, top + 6, 126, 126 }, 7.5);
    addCaption ("MASTER\nVOLUME", { 1018, top + 118, 118, 30 }, ui::text, 11.5f);
    texts.push_back ({ "5", { 1071, top + 4, 12, 12 }, 9 }); texts.push_back ({ "0", { 1018, top + 100, 12, 12 }, 8 }); texts.push_back ({ "10", { 1124, top + 100, 18, 12 }, 8 });
    powerLed = { 1152, top + 16, 12, 12 };
    addCaption ("ON", { 1142, top + 34, 32, 12 }, ui::text, 8.5f);
    rocker = { 1150, top + 50, 16, 34 };
    addCaption ("POWER", { 1138, top + 96, 46, 12 }, ui::text, 9);
    addCaption ("OSC 1", { 1008, top + 296, 44, 12 }, ui::text, 8); addCaption ("OSC 2", { 1056, top + 296, 44, 12 }, ui::text, 8); addCaption ("NOISE", { 1104, top + 296, 44, 12 }, ui::text, 8);
    overdriveBand = { 1012, top + 162, 130, 15 };
    addSlider ("mixOsc1", { 1030 - 15, top + 180, 30, 110 }); addSlider ("mixOsc2", { 1078 - 15, top + 180, 30, 110 }); addSlider ("mixNoise", { 1126 - 15, top + 180, 30, 110 });
    scale (1162, top + 180, 110, true);

    // ---- preset bar ----
    for (auto* b : { &prevBtn, &nextBtn, &saveBtn, &initBtn, &optionsBtn, &serviceBtn }) { addAndMakeVisible (b); b->setLookAndFeel (&lnf); }
    addAndMakeVisible (presetBox); presetBox.setLookAndFeel (&lnf); presetBox.setTextWhenNothingSelected ("Presets");
    prevBtn.setBounds (330, 8, 28, 26); presetBox.setBounds (362, 8, 300, 26); nextBtn.setBounds (666, 8, 28, 26);
    saveBtn.setBounds (704, 8, 60, 26); initBtn.setBounds (770, 8, 50, 26);
    optionsBtn.setBounds (1010, 8, 84, 26); serviceBtn.setBounds (1100, 8, 84, 26);
    optionsBtn.setClickingTogglesState (true); serviceBtn.setClickingTogglesState (true);
    prevBtn.onClick = [this] { stepPreset (-1); }; nextBtn.onClick = [this] { stepPreset (1); };
    saveBtn.onClick = [this] { promptSave(); };
    initBtn.onClick = [this] { proc.resetAllToDefault (false); proc.setCurrentPresetName ("Init"); refreshPresetMenu(); };
    presetBox.onChange = [this] { applyPreset (presetBox.getSelectedId()); };
    optionsBtn.onClick = [this] { setDrawer (optionsBtn.getToggleState(), showService); };
    serviceBtn.onClick = [this] { setDrawer (showOptions, serviceBtn.getToggleState()); };
    refreshPresetMenu();

    // ---- keyboard: F2..C5 (32 keys) ----
    keyboard.setLookAndFeel (&lnf);
    keyboard.setAvailableRange (ms::kLowNote, ms::kHighNote);
    keyboard.setOctaveForMiddleC (4);   // MIDI 41..72 = F2..C5
    keyboard.setKeyWidth (60.0f);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setLowestVisibleKey (ms::kLowNote);
    keyboard.setBounds (30, top + 424, 1140, 116);
    addAndMakeVisible (keyboard);

    // ---- keyboard: F2..C5 (32 keys) ----
    keyboard.setLookAndFeel (&lnf);
    keyboard.setAvailableRange (ms::kLowNote, ms::kHighNote);
    keyboard.setOctaveForMiddleC (4);   // MIDI 41..72 = F2..C5
    keyboard.setKeyWidth (60.0f);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setLowestVisibleKey (ms::kLowNote);
    keyboard.setBounds (30, top + 346, 1140, 116);
    addAndMakeVisible (keyboard);

    layoutDrawer();
    startTimerHz (20);
}

MonoShadyEditor::~MonoShadyEditor()
{
    setLookAndFeel (nullptr);
    for (auto* s : sliders) s->setLookAndFeel (nullptr);
    for (auto* c : { (Component*) &prevBtn, (Component*) &nextBtn, (Component*) &saveBtn, (Component*) &initBtn, (Component*) &optionsBtn, (Component*) &serviceBtn, (Component*) &presetBox, (Component*) &keyboard, (Component*) &resetBtn })
        c->setLookAndFeel (nullptr);
    for (auto* c : drawerControls) c->setLookAndFeel (nullptr);
    for (auto* c : drawerCombos) c->setLookAndFeel (nullptr);
}

void MonoShadyEditor::timerCallback()
{
    const bool l = proc.lfoLed.load();
    if (l != ledOn) { ledOn = l; repaint (ledRect.expanded (4)); }
    if (proc.currentPresetName() != presetBox.getText() && presetBox.getSelectedId() == 0) presetBox.setText (proc.currentPresetName(), dontSendNotification);
}

// ------------------------------------------------------------------ presets
void MonoShadyEditor::refreshPresetMenu()
{
    presetBox.clear (dontSendNotification);
    presetBox.addSectionHeading ("Factory");
    for (int i = 0; i < proc.numFactoryPresets(); ++i) presetBox.addItem (proc.factoryName (i), i + 1);
    const auto users = proc.userPresetNames();
    if (users.size() > 0) { presetBox.addSectionHeading ("User"); for (int i = 0; i < users.size(); ++i) presetBox.addItem (users[i], 1000 + i); }
    const auto cur = proc.currentPresetName();
    int id = 0;
    for (int i = 0; i < proc.numFactoryPresets(); ++i) if (proc.factoryName (i) == cur) id = i + 1;
    for (int i = 0; i < users.size(); ++i) if (users[i] == cur) id = 1000 + i;
    if (id != 0) presetBox.setSelectedId (id, dontSendNotification); else presetBox.setText (cur, dontSendNotification);
    lastPresetId = id;
}

void MonoShadyEditor::applyPreset (int id)
{
    if (id <= 0) return;
    if (id < 1000) proc.loadFactoryPreset (id - 1);
    else { const auto users = proc.userPresetNames(); if (id - 1000 < users.size()) proc.loadUserPreset (users[id - 1000]); }
    lastPresetId = id;
}

void MonoShadyEditor::stepPreset (int delta)
{
    const int n = proc.numFactoryPresets();
    int cur = (lastPresetId >= 1 && lastPresetId <= n) ? lastPresetId - 1 : -1;
    cur = (cur + delta + n) % n;
    presetBox.setSelectedId (cur + 1, sendNotification);
}

void MonoShadyEditor::promptSave()
{
    auto* aw = new AlertWindow ("Save preset", "Preset name:", MessageBoxIconType::NoIcon, this);
    aw->addTextEditor ("name", proc.currentPresetName() == "Init" ? String() : proc.currentPresetName());
    aw->addButton ("Save", 1, KeyPress (KeyPress::returnKey)); aw->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    aw->enterModalState (true, ModalCallbackFunction::create ([this, aw] (int r)
    {
        if (r == 1) { proc.saveUserPreset (aw->getTextEditorContents ("name")); refreshPresetMenu(); }
        delete aw;
    }), false);
}

// ------------------------------------------------------------------ drawer (options + service)
void MonoShadyEditor::setDrawer (bool options, bool service)
{
    showOptions = options; showService = service;
    optionsBtn.setToggleState (options, dontSendNotification); serviceBtn.setToggleState (service, dontSendNotification);
    setSize (kWidth, kBaseHeight + ((options || service) ? kDrawerHeight : 0));
    for (auto* c : drawerControls) c->setVisible (false);
    for (auto* l : drawerLabels) l->setVisible (false);
    for (auto* c : drawerCombos) c->setVisible (false);
    resetBtn.setVisible (service);
    // visibility by owner area
    for (auto* c : drawerControls) c->setVisible ((c->getProperties()["area"] == "options" && options) || (c->getProperties()["area"] == "service" && service));
    for (auto* l : drawerLabels)   l->setVisible ((l->getProperties()["area"] == "options" && options) || (l->getProperties()["area"] == "service" && service));
    for (auto* c : drawerCombos)   c->setVisible (options);
    repaint();
}

void MonoShadyEditor::layoutDrawer()
{
    const int y0 = kBaseHeight + 34;
    optionsArea = { 16, kBaseHeight + 4, 396, kDrawerHeight - 8 };
    serviceArea = { 424, kBaseHeight + 4, 760, kDrawerHeight - 8 };
    auto add = [&] (const char* id, int col, int row, int colW, int x0, const char* area)
    {
        const pid::Spec* spec = nullptr; for (auto& s : pid::all()) if (std::strcmp (s.id, id) == 0) spec = &s;
        auto* lab = drawerLabels.add (new Label ({}, spec->name));
        lab->setFont (FontOptions (11.0f)); lab->setColour (Label::textColourId, ui::text); lab->getProperties().set ("area", area);
        lab->setBounds (x0 + col * colW, y0 + row * 24, 162, 22); addAndMakeVisible (lab);
        if (spec->kind == pid::Kind::Choice)
        {
            auto* cb = drawerCombos.add (new ComboBox()); cb->setLookAndFeel (&lnf);
            int i = 1; for (auto& c : StringArray::fromTokens (spec->choices, "|", "")) cb->addItem (c, i++);
            cb->setBounds (x0 + col * colW + 166, y0 + row * 24, 150, 22); addAndMakeVisible (cb);
            comboAtt.add (new AudioProcessorValueTreeState::ComboBoxAttachment (proc.apvts, id, *cb));
            return;
        }
        auto* s = new Slider (Slider::LinearHorizontal, Slider::TextBoxRight);
        s->setLookAndFeel (&lnf); s->setTextBoxStyle (Slider::TextBoxRight, false, 64, 20);
        s->getProperties().set ("area", area);
        s->setBounds (x0 + col * colW + 166, y0 + row * 24, colW - 170, 22); addAndMakeVisible (s);
        drawerControls.add (s);
        sliderAtt.add (new AudioProcessorValueTreeState::SliderAttachment (proc.apvts, id, *s));
        s->setDoubleClickReturnValue (true, spec->def);
        s->setNumDecimalPlacesToDisplay (spec->step < 0.01f ? 4 : (spec->step < 1.0f ? 2 : 0));
    };
    int r = 0;
    for (const char* id : { "ageYear", "masterTune", "velocity", "outOfRange" }) add (id, 0, r++, 396, 16, "options");
    const char* sv[] = { "svRange1", "svScale1", "svHiEnd1", "svRange2", "svScale2", "svHiEnd2", "svOctave", "svKbdScale", "svVca" };
    r = 0; for (int i = 0; i < 9; ++i) { add (sv[i], i / 5, i % 5, 380, 424, "service"); }
    addAndMakeVisible (resetBtn); resetBtn.setLookAndFeel (&lnf);
    resetBtn.setBounds (serviceArea.getRight() - 150, kBaseHeight + 8, 146, 22);
    resetBtn.onClick = [this]
    {
        for (const auto& s : pid::all()) if (pid::isService (s.id))
            if (auto* p = proc.apvts.getParameter (s.id)) p->setValueNotifyingHost (p->convertTo0to1 (s.def));
    };
    setDrawer (false, false);
}

// ------------------------------------------------------------------ painting
void MonoShadyEditor::paint (Graphics& g)
{
    g.fillAll (ui::panel);
    g.setColour (Colour (0xff050505)); g.fillRect (0, 0, getWidth(), 42);
    g.setColour (ui::text); g.setFont (FontOptions (18.0f, Font::bold));
    g.drawText ("MonoShady-1", 16, 8, 170, 26, Justification::centredLeft);
    g.setColour (ui::dim); g.setFont (FontOptions (10.0f));
    g.drawText ("PLEXIS Labs", 16, 28, 120, 12, Justification::centredLeft);
    g.drawText ("PRESET", 292, 8, 36, 26, Justification::centredRight);

    // overdrive band (behind the faders)
    g.setColour (Colour (0xff000000)); g.fillRoundedRectangle (overdriveBand.toFloat(), 4.0f);
    g.setColour (ui::line); g.drawRoundedRectangle (overdriveBand.toFloat(), 4.0f, 1.0f);
    g.setFont (FontOptions (8.5f, Font::bold)); g.setColour (ui::text);
    g.drawText ("OVER DRIVE", overdriveBand, Justification::centred);

    // frames with their title on the lower edge
    for (auto& b : boxes)
    {
        g.setColour (ui::line); g.drawRoundedRectangle (b.r.toFloat().reduced (1.0f), 12.0f, 1.6f);
        g.setFont (FontOptions (11.0f, Font::bold));
        const int tw = (int) (GlyphArrangement::getStringWidth (g.getCurrentFont(), b.title)) + 26;
        const auto tr = Rectangle<int> (b.r.getCentreX() - tw / 2, b.r.getBottom() - 11, tw, 20);
        g.setColour (ui::panel); g.fillRect (tr);
        g.setColour (ui::text); g.drawText (b.title, tr, Justification::centred);
    }
    for (auto& d : dividers)
    {
        g.setColour (ui::line); g.drawLine ((float) d.x + 1, (float) d.y, (float) (d.x + d.w) - 1, (float) d.y, 1.6f);
        if (d.title.isNotEmpty())
        {
            g.setFont (FontOptions (11.0f, Font::bold));
            const int tw = (int) (GlyphArrangement::getStringWidth (g.getCurrentFont(), d.title)) + 26;
            const auto tr = Rectangle<int> (d.x + d.w / 2 - tw / 2, d.y - 10, tw, 20);
            g.setColour (ui::panel); g.fillRect (tr);
            g.setColour (ui::text); g.drawText (d.title, tr, Justification::centred);
        }
    }
    for (auto& l : lines) { g.setColour (ui::line); g.drawLine ((float) l.x, (float) l.y, (float) (l.x + l.w), (float) l.y, 1.4f); }

    // fader scales: ticks every graduation, numbers at 0 / 5 / 10 (0 / 10 only on the contour faders)
    g.setFont (FontOptions (9.0f)); g.setColour (ui::text);
    for (auto& s : scales)
        for (int i = 0; i <= 10; ++i)
        {
            const int yy = s.y + 9 + (int) ((float) (s.h - 18) * (float) (10 - i) / 10.0f);
            const bool major = i % 5 == 0;
            g.drawLine ((float) s.xRight + 2, (float) yy, (float) s.xRight + (major ? 8.0f : 5.0f), (float) yy, 1.0f);
            if (major && (s.full || i != 5)) g.drawText (String (i), s.xRight - 14, yy - 6, 14, 12, Justification::centredRight);
        }
    for (auto& t : texts) { g.setFont (FontOptions (t.size)); g.setColour (ui::text); g.drawText (t.s, t.r, Justification::centred); }
    // knob legends (UNISON / OCTAVE)
    for (auto& m : marks)
    {
        const float a = -2.4f + 4.8f * m.p;
        g.setColour (ui::text); g.setFont (FontOptions (8.5f));
        g.drawLine (m.cx + std::sin (a) * (m.r + 6), m.cy - std::cos (a) * (m.r + 6), m.cx + std::sin (a) * (m.r + 14), m.cy - std::cos (a) * (m.r + 14), 1.4f);
        const float tx = m.cx + std::sin (a) * (m.r + 18), ty = m.cy - std::cos (a) * (m.r + 18);
        const bool left = std::sin (a) < 0;
        g.drawText (m.text, Rectangle<float> (left ? tx - 46.0f : tx, ty - 6.0f, 46.0f, 12.0f), left ? Justification::centredRight : Justification::centredLeft);
    }
    g.setColour (ui::text);
    for (auto& ic : icons) drawWave (g, ic.r.toFloat(), ic.type);
    for (auto& c : captions)
    {
        g.setColour (c.c);
        g.setFont (FontOptions (c.size, c.size >= 11.0f ? Font::bold : Font::plain));
        g.drawFittedText (c.s, c.r, Justification::centred, 2, 1.0f);
    }
    // power LED + rocker (decorative: the plugin is always on)
    g.setColour (Colour (0xffff2a3a)); g.fillEllipse (powerLed.toFloat().expanded (2.0f)); g.setColour (Colour (0xffff7080)); g.fillEllipse (powerLed.toFloat().reduced (3.0f));
    g.setColour (Colour (0xff020202)); g.fillRoundedRectangle (rocker.toFloat(), 4.0f); g.setColour (Colour (0xff8a8a8a)); g.drawRoundedRectangle (rocker.toFloat(), 4.0f, 1.2f);
    g.setColour (Colour (0xffd9d9d9)); g.fillRoundedRectangle (rocker.toFloat().reduced (3.0f).withHeight (14.0f), 3.0f);
    // LFO LED
    g.setColour (ledOn ? Colour (0xffff4040) : Colour (0xff3a1a1a)); g.fillEllipse (ledRect.toFloat());
    g.setColour (ui::dim); g.drawEllipse (ledRect.toFloat(), 1.0f);

    // drawer
    if (showOptions || showService)
    {
        g.setColour (Colour (0xff101010)); g.fillRect (0, kBaseHeight - 4, getWidth(), kDrawerHeight + 4);
        g.setFont (FontOptions (12.0f, Font::bold));
        if (showOptions)
        {
            g.setColour (ui::line); g.drawRoundedRectangle (optionsArea.toFloat(), 6.0f, 1.5f);
            g.drawText ("OFF-FACEPLATE OPTIONS (not on the original)", optionsArea.getX() + 8, optionsArea.getY() + 6, 380, 18, Justification::centredLeft);
        }
        if (showService)
        {
            g.setColour (ui::line); g.drawRoundedRectangle (serviceArea.toFloat(), 6.0f, 1.5f);
            g.drawText ("SERVICE - trimmers (defaults = nominal values of the service manual)", serviceArea.getX() + 8, serviceArea.getY() + 6, 540, 18, Justification::centredLeft);
        }
    }
}
