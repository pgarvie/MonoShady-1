#include "PluginEditor.h"

using namespace juce;

// ------------------------------------------------------------------ look and feel
MSLookAndFeel::MSLookAndFeel()
{
    setColour (Slider::textBoxTextColourId, ui::text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::trackColourId, ui::beige);
    setColour (Slider::backgroundColourId, Colour (0xff2c2c2c));
    setColour (Label::textColourId, ui::text);
    setColour (ComboBox::backgroundColourId, Colour (0xff262626));
    setColour (ComboBox::textColourId, ui::text);
    setColour (ComboBox::outlineColourId, Colour (0xff5a5a5a));
    setColour (PopupMenu::backgroundColourId, Colour (0xff202020));
    setColour (PopupMenu::textColourId, ui::text);
    setColour (TextButton::buttonColourId, Colour (0xff2a2a2a));
    setColour (TextButton::buttonOnColourId, ui::red);
    setColour (TextButton::textColourOffId, ui::text);
    setColour (TextButton::textColourOnId, Colours::black);
}

void MSLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                       Slider::SliderStyle style, Slider& s)
{
    if (style != Slider::LinearVertical) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s); return; }
    const float cx = (float) x + (float) w * 0.5f;
    g.setColour (Colour (0xff050505)); g.fillRoundedRectangle (cx - 3.0f, (float) y, 6.0f, (float) h, 3.0f);
    g.setColour (ui::dim); g.drawLine (cx, (float) y + 2, cx, (float) (y + h) - 2, 1.0f);
    const Rectangle<float> capR (cx - 12.0f, pos - 8.0f, 24.0f, 16.0f);
    g.setColour (Colour (0xff111111)); g.fillRoundedRectangle (capR.translated (1.5f, 1.5f), 3.0f);
    g.setColour (ui::cap);            g.fillRoundedRectangle (capR, 3.0f);
    g.setColour (Colour (0xff222222)); g.drawLine (capR.getX() + 3, pos, capR.getRight() - 3, pos, 1.5f);
}

void MSLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider&)
{
    const auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    g.setColour (Colour (0xff060606)); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (ui::dim); g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.5f);
    const float a = start + pos * (end - start);
    g.setColour (ui::cap);
    g.drawLine (c.x, c.y, c.x + std::sin (a) * (r - 3), c.y - std::cos (a) * (r - 3), 3.0f);
}

// ------------------------------------------------------------------ switch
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
    g.setColour (Colour (0xff050505)); g.fillRoundedRectangle (b, 5.0f);
    g.setColour (ui::dim); g.drawRoundedRectangle (b, 5.0f, 1.0f);
    const int slot = (vertical && reversed) ? (n - 1 - index) : index;
    const float cell = (vertical ? b.getHeight() : b.getWidth()) / (float) n;
    Rectangle<float> c = vertical ? Rectangle<float> (b.getX() + 2, b.getY() + cell * (float) slot + 2, b.getWidth() - 4, cell - 4)
                                  : Rectangle<float> (b.getX() + cell * (float) slot + 2, b.getY() + 2, cell - 4, b.getHeight() - 4);
    g.setColour (ui::cap); g.fillRoundedRectangle (c, 4.0f);
    g.setColour (Colour (0xff222222)); g.drawRoundedRectangle (c, 4.0f, 1.0f);
}

// ------------------------------------------------------------------ editor
static void drawWave (Graphics& g, Rectangle<float> r, int type)
{
    Path p; const float x0 = r.getX(), x1 = r.getRight(), y0 = r.getY(), y1 = r.getBottom(), xm = r.getCentreX();
    switch (type)
    {
        case 0: p.startNewSubPath (x0, y1); p.lineTo (xm, y0); p.lineTo (x1, y1); break;                        // triangle
        case 1: p.startNewSubPath (x0, y1); p.lineTo (x0, y0); p.lineTo (xm, y0); p.lineTo (xm, y1); p.lineTo (x1, y1); p.lineTo (x1, y0); break; // square
        case 2: p.startNewSubPath (x0, y1); p.lineTo (x0, y0); p.lineTo (x0 + 3, y0); p.lineTo (x0 + 3, y1); p.lineTo (x1, y1); break; // pulse
        case 3: p.startNewSubPath (x0, y1); p.lineTo (x1, y0); p.lineTo (x1, y1); break;                        // saw (falling in the original: drawn as ramp)
        case 4: p.startNewSubPath (x0, y1); p.lineTo (x0, y0); p.lineTo (xm - 2, y0); p.lineTo (xm - 2, y1); p.lineTo (xm + 2, y1); p.lineTo (xm + 2, y0); p.lineTo (x1, y0); p.lineTo (x1, y1); break; // random
        case 5: p.startNewSubPath (x0, y1); p.lineTo (xm, y0); p.lineTo (x1, y0); break;                       // contour: rise and fall
        case 6: p.startNewSubPath (x0, y1); p.lineTo (x0 + 5, y0); p.lineTo (x1 - 5, y0); p.lineTo (x1, y1); break; // sustain
        default: break;
    }
    g.strokePath (p, PathStrokeType (1.4f));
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

    const int top = 52;   // faceplate starts under the preset bar
    const int sy = top + 212, sh = 118;   // slider rows of the lower boxes
    const Rectangle<int> rCtl { 16, top + 4, 300, 176 }, rMod { 326, top + 4, 300, 176 }, rOsc { 636, top + 4, 548, 176 },
                         rCon { 16, top + 192, 300, 216 }, rFil { 326, top + 192, 300, 216 }, rMix { 636, top + 192, 548, 216 };
    boxes = { { rCtl, ui::beige, "CONTROLLERS" }, { rMod, ui::beige, "MODULATION" }, { rOsc, ui::red, "OSCILLATORS" },
              { rCon, ui::beige, "CONTOUR" }, { rFil, ui::blue, "FILTER" }, { rMix, ui::beige, "MIXER" } };

    auto knob = [&] (const String& id, Rectangle<int> r, double dflt) { auto& s = addSlider (id, r, Slider::RotaryVerticalDrag);
        s.setRotaryParameters (-2.4f, 2.4f, true); s.setDoubleClickReturnValue (true, dflt); return &s; };
    auto sliderCol = [&] (const String& id, int cx, const String& cap, Colour tab = {})
    {
        addSlider (id, { cx - 14, sy, 28, sh });
        scales.push_back ({ cx + 28, sy, sh });
        addCaption (cap, { cx - 30, sy + sh + 8, 60, 28 }, tab != Colour() ? Colours::white : ui::text, 9, tab != Colour(), tab);
    };

    // ---- controllers ----
    knob ("tune", { 34, top + 24, 68, 68 }, 0.0);   addCaption ("TUNE", { 34, top + 96, 68, 14 }, ui::text, 10);
    marks.push_back ({ 68.0f, top + 58.0f, 34.0f, 0.5f, "" });
    addCaption ("-", { 26, top + 84, 14, 14 }, ui::dim, 11); addCaption ("+", { 96, top + 84, 14, 14 }, ui::dim, 11);
    knob ("glide", { 120, top + 24, 68, 68 }, 0.0); addCaption ("GLIDE", { 120, top + 96, 68, 14 }, ui::text, 10);
    addCaption ("0", { 112, top + 84, 14, 14 }, ui::dim, 9); addCaption ("10", { 184, top + 84, 20, 14 }, ui::dim, 9);
    auto& pw = addSlider ("pitchWheel", { 222, top + 18, 28, 112 });
    pw.onDragEnd = [&pw] { pw.setValue (0.0, sendNotificationSync); };
    pw.setDoubleClickReturnValue (true, 0.0);
    auto& mw = addSlider ("modWheel", { 272, top + 18, 28, 112 }); mw.setDoubleClickReturnValue (true, 0.0);
    addCaption ("PITCH", { 212, top + 134, 48, 14 }, ui::text, 10); addCaption ("MOD", { 262, top + 134, 48, 14 }, ui::text, 10);

    // ---- modulation ----
    knob ("lfoRate", { 340, top + 24, 68, 68 }, 5.0); addCaption ("RATE", { 340, top + 96, 68, 14 }, ui::text, 10);
    addCaption ("SLOW", { 332, top + 112, 40, 12 }, ui::dim, 8); addCaption ("FAST", { 378, top + 112, 40, 12 }, ui::dim, 8);
    ledRect = { 366, top + 130, 16, 16 };
    addSwitch ("lfoWave", { 440, top + 20, 26, 78 }, 3, true);
    icons.push_back ({ { 472, top + 27, 26, 12 }, 0 }); icons.push_back ({ { 472, top + 53, 26, 12 }, 1 }); icons.push_back ({ { 472, top + 79, 26, 12 }, 4 });
    addCaption ("SHAPE", { 432, top + 104, 74, 14 }, ui::text, 10);
    const struct { const char* id; const char* cap; int y; } mt[] = { { "modOsc", "OSCILLATORS", 18 }, { "modVcf", "FILTER", 64 }, { "autoTrig", "AUTO TRIG", 110 } };
    for (auto& m : mt)
    {
        addCaption (m.cap, { 520, top + m.y, 100, 12 }, ui::text, 9);
        addSwitch (m.id, { 540, top + m.y + 14, 56, 20 }, 2, false);
        addCaption ("OFF", { 506, top + m.y + 17, 32, 14 }, ui::dim, 8); addCaption ("ON", { 598, top + m.y + 17, 26, 14 }, ui::dim, 8);
    }

    // ---- oscillators ----
    addSwitch ("sync", { 660, top + 22, 26, 78 }, 3, true);
    addCaption ("OFF", { 690, top + 29, 80, 12 }, ui::text, 9); addCaption ("ON", { 690, top + 55, 80, 12 }, ui::text, 9); addCaption ("CONTOURED", { 690, top + 81, 80, 12 }, ui::text, 9);
    addCaption ("SYNC", { 660, top + 108, 100, 14 }, ui::text, 10);
    addSwitch ("octave", { 790, top + 22, 26, 78 }, 3, true);
    addCaption ("32'", { 820, top + 29, 34, 12 }, ui::text, 10); addCaption ("16'", { 820, top + 55, 34, 12 }, ui::text, 10); addCaption ("8'", { 820, top + 81, 34, 12 }, ui::text, 10);
    addCaption ("OCTAVE", { 782, top + 108, 76, 14 }, ui::text, 10);
    addSwitch ("waveform", { 886, top + 22, 26, 78 }, 2, true);
    icons.push_back ({ { 920, top + 30, 18, 12 }, 3 }); icons.push_back ({ { 920, top + 69, 18, 12 }, 2 });
    addCaption ("SAW", { 940, top + 29, 36, 12 }, ui::text, 9); addCaption ("PULSE", { 940, top + 68, 44, 12 }, ui::text, 9);
    addCaption ("WAVEFORM", { 880, top + 108, 100, 14 }, ui::text, 10);
    knob ("interval", { 1040, top + 26, 80, 80 }, 1.6667); addCaption ("INTERVAL", { 1020, top + 126, 120, 14 }, ui::text, 10);
    marks.push_back ({ 1080.0f, top + 66.0f, 40.0f, 1.0f / 6.0f, "UNISON" }); marks.push_back ({ 1080.0f, top + 66.0f, 40.0f, 5.0f / 6.0f, "OCTAVE" });
    addCaption ("OSC 2", { 1000, top + 142, 160, 12 }, ui::dim, 8);

    // ---- contour ----
    sliderCol ("attack", 52, "ATTACK"); sliderCol ("decay", 122, "DECAY");
    addCaption ("SUSTAIN", { 166, sy, 100, 14 }, ui::text, 10);
    addSwitch ("sustain", { 190, sy + 16, 56, 22 }, 2, false);
    addCaption ("OUT", { 158, sy + 42, 40, 12 }, ui::text, 9); addCaption ("IN", { 240, sy + 42, 30, 12 }, ui::text, 9);
    addCaption ("VCA MODE", { 166, sy + 70, 100, 14 }, ui::text, 10);
    addSwitch ("vcaMode", { 168, sy + 88, 132, 22 }, 3, false);
    addCaption ("CONTOUR", { 160, sy + 114, 48, 12 }, ui::text, 8); addCaption ("KEYED", { 210, sy + 114, 44, 12 }, ui::text, 8); addCaption ("BYPASS", { 256, sy + 114, 48, 12 }, ui::text, 8);

    // ---- filter ----
    knob ("kbdTrack", { 340, sy + 8, 68, 68 }, 0.0); addCaption ("KEYBOARD\nTRACK", { 334, sy + 82, 80, 28 }, ui::text, 9);
    addCaption ("0", { 332, sy + 66, 14, 12 }, ui::dim, 8); addCaption ("10", { 402, sy + 66, 20, 12 }, ui::dim, 8);
    sliderCol ("cutoff", 462, "CUTOFF"); sliderCol ("emphasis", 520, "EMPHASIS"); sliderCol ("contourAmt", 578, "AMT", ui::blue);

    // ---- mixer ----
    sliderCol ("mixOsc1", 676, "OSC 1", ui::red); sliderCol ("mixOsc2", 740, "OSC 2", ui::red); sliderCol ("mixNoise", 804, "NOISE");
    overdriveBand = { 662, sy, 190, sh / 2 };
    knob ("volume", { 960, sy + 4, 100, 100 }, 7.5);
    addCaption ("MASTER VOLUME", { 940, sy + 112, 140, 16 }, ui::text, 11);
    addCaption ("MIN", { 944, sy + 96, 34, 12 }, ui::dim, 8); addCaption ("MAX", { 1042, sy + 96, 34, 12 }, ui::dim, 8);
    addCaption ("MonoShady-1", { 1096, sy + 4, 84, 24 }, ui::text, 14);
    addCaption ("PLEXIS Labs", { 1096, sy + 28, 84, 12 }, ui::dim, 9);
    powerLed = { 1130, sy + 70, 16, 16 }; addCaption ("POWER", { 1108, sy + 90, 60, 12 }, ui::dim, 8);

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
    g.setColour (Colour (0xff0d0d0d)); g.fillRect (0, 0, getWidth(), 42);
    g.setColour (ui::text); g.setFont (FontOptions (18.0f, Font::bold));
    g.drawText ("MonoShady-1", 16, 8, 170, 26, Justification::centredLeft);
    g.setColour (ui::dim); g.setFont (FontOptions (10.0f));
    g.drawText ("PLEXIS Labs", 16, 28, 120, 12, Justification::centredLeft);
    g.drawText ("PRESET", 292, 8, 36, 26, Justification::centredRight);

    // frame around the faceplate
    g.setColour (Colour (0xff3a3a3a)); g.drawRect (Rectangle<int> (8, 46, kWidth - 16, 584), 1);

    for (auto& b : boxes)
    {
        g.setColour (b.c); g.drawRoundedRectangle (b.r.toFloat(), 8.0f, 2.0f);
        if (b.title.isNotEmpty())
        {
            const auto bar = Rectangle<int> (b.r.getX() + 2, b.r.getBottom() - 20, b.r.getWidth() - 4, 18);
            g.setColour (b.c); g.fillRoundedRectangle (bar.toFloat(), 4.0f);
            g.setColour (Colours::black); g.setFont (FontOptions (11.5f, Font::bold));
            g.drawText (b.title, bar, Justification::centred);
        }
    }
    // scales (0..10) and knob legends
    g.setFont (FontOptions (9.0f));
    g.setColour (ui::dim);
    for (auto& s : scales)
        for (int i = 0; i <= 5; ++i)
        {
            const int yy = s.y + s.h - (int) ((float) s.h * (float) i / 5.0f);
            g.drawText (String (i * 2), s.xRight - 14, yy - 6, 14, 12, Justification::centredRight);
            g.drawLine ((float) s.xRight + 2, (float) yy, (float) s.xRight + 7, (float) yy, 1.0f);
        }
    for (auto& m : marks)
    {
        const float a = -2.4f + 4.8f * m.p, x = m.cx + std::sin (a) * (m.r + 6), y = m.cy - std::cos (a) * (m.r + 6);
        g.drawLine (m.cx + std::sin (a) * (m.r - 2), m.cy - std::cos (a) * (m.r - 2), x, y, 1.2f);
        if (m.text.isNotEmpty())
        {
            const float tx = m.cx + std::sin (a) * (m.r + 10), ty = m.cy - std::cos (a) * (m.r + 10);
            const bool left = std::sin (a) < 0;
            g.drawText (m.text, Rectangle<float> (left ? tx - 46.0f : tx, ty - 6.0f, 46.0f, 12.0f), left ? Justification::centredRight : Justification::centredLeft);
        }
    }
    // overdrive band: the upper half of the mixer sliders
    g.setColour (ui::red.withAlpha (0.12f)); g.fillRoundedRectangle (overdriveBand.toFloat(), 4.0f);
    g.setColour (ui::red); g.drawRoundedRectangle (overdriveBand.toFloat(), 4.0f, 1.0f);
    g.setFont (FontOptions (9.0f, Font::bold));
    g.drawText ("OVERDRIVE", overdriveBand.getRight() + 4, overdriveBand.getY() + 2, 70, 12, Justification::centredLeft);
    // icons
    g.setColour (ui::text);
    for (auto& ic : icons) drawWave (g, ic.r.toFloat(), ic.type);
    // captions
    for (auto& c : captions)
    {
        if (c.tab) { g.setColour (c.tabCol); g.fillRoundedRectangle (c.r.toFloat(), 3.0f); }
        g.setColour (c.c);
        g.setFont (FontOptions (c.size, c.size >= 18.0f ? Font::bold : Font::plain));
        g.drawFittedText (c.s, c.r, Justification::centred, 2, 1.0f);
    }
    g.setColour (Colour (0xffff3030)); g.fillEllipse (powerLed.toFloat()); g.setColour (ui::dim); g.drawEllipse (powerLed.toFloat(), 1.0f);
    // LFO led
    g.setColour (ledOn ? Colour (0xffff4040) : Colour (0xff3a1a1a)); g.fillEllipse (ledRect.toFloat());
    g.setColour (ui::dim); g.drawEllipse (ledRect.toFloat(), 1.0f);

    // drawer
    if (showOptions || showService)
    {
        g.setColour (Colour (0xff101010)); g.fillRect (0, kBaseHeight - 4, getWidth(), kDrawerHeight + 4);
        g.setFont (FontOptions (12.0f, Font::bold));
        if (showOptions)
        {
            g.setColour (ui::beige); g.drawRoundedRectangle (optionsArea.toFloat(), 6.0f, 1.5f);
            g.drawText ("OFF-FACEPLATE OPTIONS (not on the original)", optionsArea.getX() + 8, optionsArea.getY() + 6, 380, 18, Justification::centredLeft);
        }
        if (showService)
        {
            g.setColour (ui::blue); g.drawRoundedRectangle (serviceArea.toFloat(), 6.0f, 1.5f);
            g.drawText ("SERVICE - trimmers (defaults = nominal values of the service manual)", serviceArea.getX() + 8, serviceArea.getY() + 6, 540, 18, Justification::centredLeft);
        }
    }
}
