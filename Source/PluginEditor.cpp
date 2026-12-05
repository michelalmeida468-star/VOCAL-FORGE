#include "PluginEditor.h"

using namespace juce;

namespace
{
    const Colour kBg      (0xff0e0e10);
    const Colour kPanel   (0xff17171a);
    const Colour kPanelHi (0xff222226);
    const Colour kRed     (0xffd01626);
    const Colour kRedDark (0xff7d0b16);
    const Colour kText    (0xffd9d9dc);
    const Colour kDim     (0xff8a8a90);
    const Colour kPurple  (0xff9a3cff);
    const Colour kCyan    (0xff3cd2ff);

    Font mkFont (float h, bool bold = false) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }
}

//==============================================================================
ForgeLookAndFeel::ForgeLookAndFeel()
{
    setColour (Slider::textBoxTextColourId, kText);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, kDim);
}

void ForgeLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, Slider&)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
    const float d = jmin (b.getWidth(), b.getHeight());
    auto c = b.getCentre();
    const float r = d * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    // tick ring
    g.setColour (Colour (0xff3a3a40));
    for (int i = 0; i <= 20; ++i)
    {
        const float a = startAngle + (float) i / 20.f * (endAngle - startAngle);
        const float r1 = r, r2 = r - (i % 5 == 0 ? 5.f : 3.f);
        g.drawLine (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a),
                    c.x + r2 * std::sin (a), c.y - r2 * std::cos (a), 1.f);
    }

    // value arc
    const float ar = r - 2.f;
    Path arc;
    arc.addCentredArc (c.x, c.y, ar, ar, 0.f, startAngle, angle, true);
    g.setColour (kRed);
    g.strokePath (arc, PathStrokeType (2.2f));

    // body
    const float br = r * 0.78f;
    g.setGradientFill (ColourGradient (Colour (0xff4a4a50), c.x - br, c.y - br,
                                       Colour (0xff0c0c0e), c.x + br, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2.f, br * 2.f);
    g.setColour (Colour (0xff050506));
    g.fillEllipse (c.x - br * 0.82f, c.y - br * 0.82f, br * 1.64f, br * 1.64f);
    g.setGradientFill (ColourGradient (Colour (0xff2c2c31), c.x, c.y - br * 0.8f,
                                       Colour (0xff111114), c.x, c.y + br * 0.8f, false));
    g.fillEllipse (c.x - br * 0.72f, c.y - br * 0.72f, br * 1.44f, br * 1.44f);

    // pointer
    Path p;
    p.addRoundedRectangle (-1.6f, -br * 0.78f, 3.2f, br * 0.42f, 1.f);
    g.setColour (kRed);
    g.fillPath (p, AffineTransform::rotation (angle).translated (c.x, c.y));
}

void ForgeLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float, float, Slider::SliderStyle, Slider&)
{
    const float cy = (float) y + (float) h * 0.5f;
    g.setColour (Colour (0xff050506));
    g.fillRoundedRectangle ((float) x, cy - 2.f, (float) w, 4.f, 2.f);
    g.setColour (kRed);
    g.fillRoundedRectangle ((float) x, cy - 2.f, pos - (float) x, 4.f, 2.f);
    g.setGradientFill (ColourGradient (Colour (0xffb8b8be), pos, cy - 7.f, Colour (0xff4a4a50), pos, cy + 7.f, false));
    g.fillRoundedRectangle (pos - 5.f, cy - 7.f, 10.f, 14.f, 3.f);
}

void ForgeLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    const bool on = b.getToggleState();
    Colour top = on ? kRed : kPanelHi, bot = on ? kRedDark : Colour (0xff131316);
    if (over && ! on) top = top.brighter (0.15f);
    g.setGradientFill (ColourGradient (top, 0.f, r.getY(), bot, 0.f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 3.f);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (r, 3.f, 1.f);
}

//==============================================================================
void VuMeter::setLevelDb (float dbfs)
{
    const float vu = jlimit (-20.f, 3.f, dbfs + 18.f);
    needle += (vu - needle) * (vu > needle ? 0.35f : 0.12f);   // fast attack, slower fall
    repaint();
}

void VuMeter::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.f);
    g.setColour (Colour (0xff060607));
    g.fillRoundedRectangle (b, 8.f);
    g.setColour (Colour (0xff3a3a40));
    g.drawRoundedRectangle (b, 8.f, 2.f);

    auto face = b.reduced (7.f);
    g.setGradientFill (ColourGradient (Colour (0xffffe08a), face.getCentreX(), face.getBottom(),
                                       Colour (0xffc7801a), face.getCentreX(), face.getY(), false));
    g.fillRoundedRectangle (face, 5.f);

    Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (face.toNearestInt());

    const Point<float> pivot (face.getCentreX(), face.getBottom() + face.getHeight() * 0.35f);
    const float R = face.getHeight() * 0.95f;
    auto angleFor = [] (float vu) { return jmap (vu, -20.f, 3.f, -0.80f, 0.80f); };
    auto pt = [&] (float a, float rad) { return Point<float> (pivot.x + rad * std::sin (a), pivot.y - rad * std::cos (a)); };

    // red zone arc (0..+3)
    Path red;
    red.addCentredArc (pivot.x, pivot.y, R, R, 0.f, angleFor (0.f), angleFor (3.f), true);
    g.setColour (Colour (0xffb01818));
    g.strokePath (red, PathStrokeType (3.f));
    Path blk;
    blk.addCentredArc (pivot.x, pivot.y, R, R, 0.f, angleFor (-20.f), angleFor (0.f), true);
    g.setColour (Colour (0xff2a1a05));
    g.strokePath (blk, PathStrokeType (1.2f));

    g.setFont (mkFont (9.f, true));
    const int ticks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
    for (int t : ticks)
    {
        const float a = angleFor ((float) t);
        g.setColour (t > 0 ? Colour (0xffb01818) : Colour (0xff2a1a05));
        g.drawLine ({ pt (a, R), pt (a, R + 6.f) }, 1.2f);
        auto lp = pt (a, R - 11.f);
        g.drawText (String (t), Rectangle<float> (24.f, 12.f).withCentre (lp), Justification::centred);
    }

    g.setColour (Colour (0xff2a1a05));
    g.setFont (mkFont (11.f, true));
    g.drawText (title, face.withTrimmedTop (face.getHeight() * 0.55f), Justification::centredTop);

    // needle
    const float a = angleFor (needle);
    g.setColour (Colours::black.withAlpha (0.25f));
    g.drawLine ({ pt (a, 0.f).translated (2.f, 2.f), pt (a, R + 4.f).translated (2.f, 2.f) }, 1.6f);
    g.setColour (Colour (0xff0a0a0a));
    g.drawLine ({ pt (a, 0.f), pt (a, R + 4.f) }, 1.6f);
    g.fillEllipse (face.getCentreX() - 6.f, face.getBottom() - 6.f, 12.f, 12.f);
}

//==============================================================================
VocalForgeEditor::VocalForgeEditor (VocalForgeProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    // ----- main page -----
    addCtl ("turbo",      "TURBO",      Main, false, " %", 0);
    addCtl ("body",       "BODY",       Main, false, " dB", 1);
    addCtl ("presence",   "PRESENCE",   Main, false, " dB", 1);
    addCtl ("weight",     "WEIGHT",     Main, false, " %", 0);
    addCtl ("deesser",    "DE-ESSER",   Main, false, " %", 0);
    addCtl ("saturation", "SATURATION", Main, false, " %", 0);
    addCtl ("noise",      "NOISE GATE", Main, false, " %", 0);
    addCtl ("input",      "INPUT",      Main, true,  " dB", 1);
    addCtl ("lowcut",     "LOW CUT",    Main, true,  " Hz", 0);
    addCtl ("outdrive",   "OUTPUT DRIVE", Main, true, " dB", 1);
    addCtl ("ceiling",    "CEILING",    Main, true,  " dBFS", 1);
    addCtl ("width",      "STEREO WIDTH", Main, true, " %", 0);

    // ----- advanced page -----
    for (int i = 1; i <= VocalForgeProcessor::numBands; ++i)
    {
        auto n = String (i);
        addCtl ("eqg" + n, "GAIN " + n, Advanced, false, " dB", 2);
        addCtl ("eqf" + n, "FREQ " + n, Advanced, false, " Hz", 0);
        addCtl ("eqq" + n, "Q " + n,    Advanced, false, "", 2);
    }
    addCtl ("thresh",  "THRESH",  Advanced, false, " dB", 1);
    addCtl ("ratio",   "RATIO",   Advanced, false, " :1", 1);
    addCtl ("attack",  "ATTACK",  Advanced, false, " ms", 0);
    addCtl ("release", "RELEASE", Advanced, false, " ms", 0);
    addCtl ("limrel",  "LIM REL", Advanced, false, " ms", 0);

    addAndMakeVisible (vuIn);
    addAndMakeVisible (vuOut);

    // ----- tabs -----
    for (int i = 0; i < 7; ++i)
    {
        auto* t = tabs.add (new TextButton (i < 5 ? String (VocalForgeProcessor::presetName (i))
                                                  : (i == 5 ? "AVANCADO" : "MAGIC AUDIO")));
        t->setClickingTogglesState (true);
        t->setRadioGroupId (1);
        t->setColour (TextButton::textColourOffId, kText);
        t->setColour (TextButton::textColourOnId, Colours::white);
        addAndMakeVisible (t);
        t->onClick = [this, i]
        {
            if (i < 5) { proc.applyPreset (i); page = Main; }
            else       { page = (i == 5 ? Advanced : Magic); }
            updateVisibility();
            repaint();
        };
    }
    tabs[(size_t) jlimit (0, 4, proc.currentPreset)]->setToggleState (true, dontSendNotification);

    bypassBtn.setClickingTogglesState (true);
    bypassAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bypass", bypassBtn);
    bypassBtn.setColour (ToggleButton::textColourId, kText);
    bypassBtn.setColour (ToggleButton::tickColourId, kRed);
    addAndMakeVisible (bypassBtn);

    for (auto* b : { &saveBtn, &loadBtn })
    {
        b->setColour (TextButton::textColourOffId, kText);
        addAndMakeVisible (b);
    }
    saveBtn.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Salvar preset", File::getSpecialLocation (File::userDocumentsDirectory), "*.vfpreset");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting,
            [this] (const FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f == File()) return;
                if (auto xml = proc.apvts.copyState().createXml())
                    xml->writeTo (f.withFileExtension ("vfpreset"));
            });
    };
    loadBtn.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Carregar preset", File::getSpecialLocation (File::userDocumentsDirectory), "*.vfpreset");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
            [this] (const FileChooser& fc)
            {
                auto f = fc.getResult();
                if (! f.existsAsFile()) return;
                if (auto xml = parseXML (f))
                    if (xml->hasTagName (proc.apvts.state.getType()))
                        proc.apvts.replaceState (ValueTree::fromXml (*xml));
            });
    };

    magicBtn.setColour (TextButton::buttonColourId, kCyan.darker (0.4f));
    magicBtn.setColour (TextButton::textColourOffId, Colours::white);
    magicBtn.onClick = [this]
    {
        if (proc.magicState.load() == 1) proc.cancelMagic();
        else proc.startMagic();
    };
    addAndMakeVisible (magicBtn);

    updateVisibility();
    startTimerHz (30);
    setSize (920, 660);   // por ultimo: resized() precisa dos controles ja criados
}

VocalForgeEditor::~VocalForgeEditor() { stopTimer(); setLookAndFeel (nullptr); }

void VocalForgeEditor::addCtl (const String& id, const String& text, int pg, bool linear,
                               const String& suffix, int decimals)
{
    auto c = std::make_unique<Ctl>();
    c->page = pg;
    c->linear = linear;
    c->s.setSliderStyle (linear ? Slider::LinearHorizontal : Slider::RotaryHorizontalVerticalDrag);
    c->s.setTextBoxStyle (linear ? Slider::TextBoxRight : Slider::TextBoxBelow, false, linear ? 74 : 70, 16);
    c->s.setTextValueSuffix (suffix);
    c->s.setNumDecimalPlacesToDisplay (decimals);
    c->s.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    c->l.setText (text, dontSendNotification);
    c->l.setFont (mkFont (10.f, true));
    c->l.setJustificationType (linear ? Justification::centredLeft : Justification::centred);
    c->a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, c->s);
    addChildComponent (c->s);
    addChildComponent (c->l);
    ctls[id] = std::move (c);
}

void VocalForgeEditor::place (const String& id, Rectangle<int> r)
{
    auto& c = *ctls[id];
    c.l.setBounds (r.removeFromTop (14));
    c.s.setBounds (r);
}

void VocalForgeEditor::updateVisibility()
{
    for (auto& kv : ctls)
    {
        const bool v = kv.second->page == page;
        kv.second->s.setVisible (v);
        kv.second->l.setVisible (v);
    }
    vuIn.setVisible (page == Main);
    vuOut.setVisible (page == Main);
    magicBtn.setVisible (page == Magic);
}

void VocalForgeEditor::resized()
{
    if (ctls.empty() || tabs.size() < 7) return;

    // header buttons
    saveBtn.setBounds (700, 22, 100, 24);
    loadBtn.setBounds (806, 22, 100, 24);

    // tab row: 7 buttons
    auto row = Rectangle<int> (14, 100, getWidth() - 28 - 110, 30);
    const int tw = row.getWidth() / 7;
    for (auto* t : tabs) t->setBounds (row.removeFromLeft (tw).reduced (2, 0));
    bypassBtn.setBounds (getWidth() - 124, 100, 110, 30);

    // main page
    place ("turbo", { 24, 144, 200, 220 });
    vuIn.setBounds  (236, 150, 330, 200);
    vuOut.setBounds (574, 150, 330, 200);

    const char* knobs[6] = { "body", "presence", "weight", "deesser", "saturation", "noise" };
    for (int i = 0; i < 6; ++i)
        place (knobs[i], { 20 + i * 148, 440, 140, 104 });

    const char* lin[5] = { "input", "lowcut", "outdrive", "ceiling", "width" };
    for (int i = 0; i < 5; ++i)
    {
        auto r = Rectangle<int> (22 + i * 176, 560, 168, 54);
        auto& c = *ctls[lin[i]];
        c.l.setBounds (r.removeFromTop (14));
        c.s.setBounds (r.removeFromTop (28));
    }

    // advanced page: 6 bands x (gain, freq, Q) + dynamics row
    for (int b = 0; b < 6; ++b)
    {
        const int x = 20 + b * 148;
        auto n = String (b + 1);
        place ("eqg" + n, { x, 250, 140, 96 });
        place ("eqf" + n, { x, 348, 140, 96 });
        place ("eqq" + n, { x, 446, 140, 96 });
    }
    const char* dyn[5] = { "thresh", "ratio", "attack", "release", "limrel" };
    for (int i = 0; i < 5; ++i)
        place (dyn[i], { 20 + i * 148, 548, 140, 96 });

    magicBtn.setBounds (520, 540, 380, 44);
}

//==============================================================================
void VocalForgeEditor::timerCallback()
{
    vuIn.setLevelDb  (proc.inputDb.load());
    vuOut.setLevelDb (proc.outputDb.load());

    history.push_back (jlimit (0.f, 1.f, (proc.outputDb.load() + 60.f) / 60.f));
    if (history.size() > 260) history.erase (history.begin());

    tubeGlow += (jlimit (0.f, 1.f, (proc.outputDb.load() + 50.f) / 40.f) - tubeGlow) * 0.15f;

    if (proc.magicState.load() == 2)
    {
        proc.applyMagicResults();
    }
    magicBtn.setButtonText (proc.magicState.load() == 1 ? "CANCELAR ANALISE" : "ANALISAR MINHA VOZ");
    repaint();
}

void VocalForgeEditor::drawEqCurve (Graphics& g, Rectangle<float> r)
{
    g.setColour (Colour (0xff09090b));
    g.fillRoundedRectangle (r, 6.f);
    g.setColour (Colour (0xff26262b));
    for (float f : { 100.f, 1000.f, 10000.f })
    {
        const float x = r.getX() + r.getWidth() * (std::log10 (f / 20.f) / 3.f);
        g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
    }
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight());

    Path curve;
    for (int i = 0; i <= 160; ++i)
    {
        const float f  = 20.f * std::pow (1000.f, (float) i / 160.f);
        const float db = jlimit (-12.f, 12.f, proc.getEqResponseDb (f));
        const float x  = r.getX() + r.getWidth() * (float) i / 160.f;
        const float y  = r.getCentreY() - db / 12.f * (r.getHeight() * 0.5f - 4.f);
        if (i == 0) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
    }
    Path fill (curve);
    fill.lineTo (r.getRight(), r.getCentreY());
    fill.lineTo (r.getX(), r.getCentreY());
    fill.closeSubPath();
    g.setColour (kPurple.withAlpha (0.25f));
    g.fillPath (fill);
    g.setColour (kRed);
    g.strokePath (curve, PathStrokeType (2.f));

    g.setColour (kDim);
    g.setFont (mkFont (10.f));
    g.drawText ("EQ  20 Hz - 20 kHz   (+/-12 dB)", r.reduced (8.f, 4.f), Justification::topLeft);
}

void VocalForgeEditor::drawMagic (Graphics& g)
{
    auto area = Rectangle<float> (20.f, 144.f, getWidth() - 40.f, 400.f);
    g.setColour (kPanel);
    g.fillRoundedRectangle (area, 8.f);

    g.setColour (kText);
    g.setFont (mkFont (26.f, true));
    g.drawText ("MAGIC", Rectangle<float> (44.f, 156.f, 120.f, 34.f), Justification::centredLeft);
    g.setColour (kCyan);
    g.drawText ("AUDIO", Rectangle<float> (150.f, 156.f, 120.f, 34.f), Justification::centredLeft);
    g.setColour (kDim);
    g.setFont (mkFont (11.f));
    g.drawText ("SUA VOZ TRATADA SEM AJUSTES MANUAIS", Rectangle<float> (44.f, 192.f, 400.f, 16.f), Justification::centredLeft);

    const auto state = proc.magicState.load();
    const float prog = proc.magicProgress.load();
    const Point<float> c (260.f, 370.f);

    g.setColour (Colour (0xff0a1a26));
    g.fillEllipse (c.x - 110.f, c.y - 110.f, 220.f, 220.f);
    g.setColour (kCyan.withAlpha (0.25f));
    g.drawEllipse (c.x - 140.f, c.y - 140.f, 280.f, 280.f, 1.f);
    Path arc;
    arc.addCentredArc (c.x, c.y, 140.f, 140.f, 0.f, 0.f, MathConstants<float>::twoPi * (state == 3 ? 1.f : prog), true);
    g.setColour (kCyan);
    g.strokePath (arc, PathStrokeType (4.f));

    g.setColour (kText);
    g.setFont (mkFont (34.f, true));
    String centre = state == 1 ? String ((int) (prog * 100.f)) + "%" : (state == 3 ? "PRONTO" : "AGUARDANDO");
    g.drawText (centre, Rectangle<float> (c.x - 100.f, c.y - 24.f, 200.f, 48.f), Justification::centred);

    g.setColour (kDim);
    g.setFont (mkFont (12.f));
    g.drawText ("1  Coloque a voz na pista, sem musica.\n2  Clique em ANALISAR e fale normalmente por ~6 s.\n3  Aguarde o aviso PRONTO.",
                Rectangle<float> (44.f, 515.f, 420.f, 16.f), Justification::topLeft);

    // right column
    auto col = Rectangle<float> (500.f, 160.f, 400.f, 330.f);
    g.setColour (kPanelHi);
    g.fillRoundedRectangle (col, 6.f);
    g.setColour (kText);
    g.setFont (mkFont (12.f, true));
    g.drawText ("SEU ENGENHEIRO AUTOMATICO", col.reduced (14.f, 10.f).removeFromTop (18.f), Justification::centredLeft);
    const char* items[4][2] = {
        { "NIVEL DE ENTRADA",       "Ajusta o ganho para um nivel de trabalho ideal." },
        { "CORPO E PRESENCA",       "Equilibra graves e brilho conforme o seu timbre." },
        { "DE-ESSER",               "Mede a sibilancia e define a intensidade." },
        { "GATE E LOW CUT",         "Detecta o ruido de fundo e corta rumble." } };
    for (int i = 0; i < 4; ++i)
    {
        auto it = col.reduced (14.f, 0.f).withTop (col.getY() + 44.f + (float) i * 66.f).withHeight (58.f);
        g.setColour (kCyan);
        g.fillEllipse (it.getX(), it.getY() + 6.f, 8.f, 8.f);
        g.setColour (kText);
        g.setFont (mkFont (12.f, true));
        g.drawText (items[i][0], it.withTrimmedLeft (20.f).removeFromTop (20.f), Justification::centredLeft);
        g.setColour (kDim);
        g.setFont (mkFont (11.f));
        g.drawText (items[i][1], it.withTrimmedLeft (20.f).withTrimmedTop (20.f), Justification::topLeft);
    }
}

void VocalForgeEditor::paint (Graphics& g)
{
    g.fillAll (kBg);
    g.setGradientFill (ColourGradient (Colour (0xff1c1c20), 0.f, 0.f, Colour (0xff0b0b0d), 0.f, (float) getHeight(), false));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (3.f), 10.f);
    g.setColour (Colour (0xff35353b));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (3.f), 10.f, 2.f);

    // logo
    Path v;
    v.addTriangle (22.f, 24.f, 62.f, 24.f, 42.f, 62.f);
    g.setColour (kRed);
    g.fillPath (v);
    g.setColour (kText);
    g.setFont (mkFont (26.f, true));
    g.drawText ("VOCAL", Rectangle<float> (74.f, 20.f, 120.f, 30.f), Justification::centredLeft);
    g.setColour (kRed);
    g.drawText ("FORGE", Rectangle<float> (170.f, 20.f, 120.f, 30.f), Justification::centredLeft);
    g.setColour (kDim);
    g.setFont (mkFont (10.f));
    g.drawText ("VOICE & MASTER PROCESSOR", Rectangle<float> (76.f, 52.f, 220.f, 14.f), Justification::centredLeft);

    // tubes
    auto tubeBox = Rectangle<float> (360.f, 14.f, 200.f, 70.f);
    g.setColour (Colour (0xff050506));
    g.fillRoundedRectangle (tubeBox, 10.f);
    g.setColour (Colour (0xff4a3a22));
    g.drawRoundedRectangle (tubeBox, 10.f, 2.f);
    for (int i = 0; i < 2; ++i)
    {
        auto t = Rectangle<float> (tubeBox.getX() + 40.f + (float) i * 70.f, tubeBox.getY() + 8.f, 40.f, 54.f);
        const float glow = 0.35f + 0.65f * tubeGlow;
        g.setGradientFill (ColourGradient (Colour (0xffff9a2a).withAlpha (glow), t.getCentreX(), t.getBottom(),
                                           Colour (0xff3a1a05), t.getCentreX(), t.getY(), false));
        g.fillRoundedRectangle (t, 18.f);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (t, 18.f, 1.5f);
    }

    g.setColour (kDim);
    g.setFont (mkFont (10.f));
    g.drawText ("seu nome / sua marca", Rectangle<float> (580.f, 54.f, 200.f, 14.f), Justification::centredLeft);

    // page bodies
    if (page == Main)
    {
        g.setColour (kPanel);
        g.fillRoundedRectangle (Rectangle<float> (18.f, 142.f, getWidth() - 36.f, 214.f), 8.f);

        g.setColour (kDim);
        g.setFont (mkFont (11.f));
        g.drawText ("GAIN REDUCTION  " + String (proc.gainReductionDb.load(), 1) + " dB",
                    Rectangle<float> (236.f, 350.f, 330.f, 14.f), Justification::centred);

        // activity strip
        auto strip = Rectangle<float> (18.f, 372.f, getWidth() - 36.f, 56.f);
        g.setColour (Colour (0xff09090b));
        g.fillRoundedRectangle (strip, 6.f);
        Path wave;
        const float mid = strip.getCentreY();
        const float sx = strip.getWidth() / 260.f;
        for (size_t i = 0; i < history.size(); ++i)
        {
            const float x = strip.getX() + (float) i * sx;
            const float a = history[i] * (strip.getHeight() * 0.45f);
            wave.startNewSubPath (x, mid - a);
            wave.lineTo (x, mid + a);
        }
        g.setColour (kPurple);
        g.strokePath (wave, PathStrokeType (1.5f));
        g.setColour (kDim);
        g.setFont (mkFont (9.f));
        g.drawText ("ACTIVITY", strip.reduced (8.f, 3.f), Justification::topLeft);

        g.setColour (kPanel);
        g.fillRoundedRectangle (Rectangle<float> (18.f, 434.f, getWidth() - 36.f, 118.f), 8.f);
        g.fillRoundedRectangle (Rectangle<float> (18.f, 554.f, getWidth() - 36.f, 66.f), 8.f);
    }
    else if (page == Advanced)
    {
        drawEqCurve (g, { 20.f, 142.f, (float) getWidth() - 40.f, 102.f });
        g.setColour (kPanel);
        g.fillRoundedRectangle (Rectangle<float> (18.f, 247.f, getWidth() - 36.f, 296.f), 8.f);
        g.fillRoundedRectangle (Rectangle<float> (18.f, 546.f, 760.f, 100.f), 8.f);
        g.setColour (kDim);
        g.setFont (mkFont (10.f, true));
        g.drawText ("COMPRESSOR / LIMITER", Rectangle<float> (772.f, 560.f, 140.f, 40.f), Justification::centred);
    }
    else
    {
        drawMagic (g);
    }

    g.setColour (kDim);
    g.setFont (mkFont (10.f));
    g.drawText ("VOCALFORGE 0.1.0   VU REF: 0 VU = -18 dBFS", Rectangle<float> (24.f, getHeight() - 16.f, 400.f, 12.f),
                Justification::centredLeft);
}
