#include "ui/AmpArt.h"
#include "ui/RmTheme.h"

namespace ga::art
{
namespace
{
using C = juce::Colour;

// Grundfarben
const C blackTolex (0xff141414), orangeTolex (0xffd8641c), tweedCloth (0xffc9a66b), creamTolex (0xffd9cfb6);
const C silverGrill (0xff9a9a96), oxblood (0xff5a2a24), saltPepper (0xff6f6a60), blackMesh (0xff1c1c1c),
        voxDiamond (0xff6b4a30), wheat (0xffb59a6a), beigeWeave (0xffa58e64), darkGrey (0xff2b2b2b);
const C goldPanel (0xffc9a24a), blackPanel (0xff151515), chromePanel (0xffb9bcc0), copperPanel (0xffa0663a),
        silverPanel (0xff9fa3a8), creamPanel (0xffe6dcc2);
const C white (0xffeeeeee), creamPiping (0xffd9cdb0), goldPiping (0xffc9a24a), silverTrim (0xffb0b0b0);

AmpLook head (C tolex, C panel, C panelText, C grill, Grill pat, C knob, int knobs, C piping, float w = 74.0f, float h = 28.0f)
{
    return { Layout::Head, w, h, tolex, false, panel, panelText, grill, pat, knob, knobs, piping };
}
} // namespace

AmpLook ampLookFor (const juce::String& key)
{
    // --- mitgelieferte NAM-Captures ------------------------------------------
    if (key == "us-twin" || key == "dsp:US Clean")
        return { Layout::Combo, 66.0f, 50.0f, blackTolex, false, blackPanel, white, silverGrill, Grill::Sparkle,
                 C (0xff111111), 6, silverTrim };
    if (key == "ac15" || key == "dsp:Brit Chime")
        return { Layout::TopPanelCombo, 61.0f, 52.0f, blackTolex, false, copperPanel, C (0xff1a1a1a), voxDiamond,
                 Grill::Diamond, C (0xff1e1e1e), 6, creamPiping };
    if (key == "minicat")
        return { Layout::Combo, 48.0f, 42.0f, blackTolex, false, creamPanel, C (0xff222222), wheat, Grill::Wheat,
                 C (0xff1a1a1a), 5, creamPiping };
    if (key == "dsp:Tweed Breakup")
        return { Layout::Combo, 52.0f, 44.0f, tweedCloth, true, C (0xff8a6e44), C (0xff1a1a1a), oxblood, Grill::Plain,
                 C (0xff3a2a1a), 4, C (0xff3a2a1a) };
    if (key == "jmp-crunch" || key == "jmp-lead" || key == "dsp:Brit Crunch")
        return head (blackTolex, goldPanel, C (0xff111111), saltPepper, Grill::Basketweave, C (0xff1a1a1a), 6, white);
    if (key == "jcm2k-crunch" || key == "jcm2k-lead" || key == "dsp:Brit Hi-Gain")
        return head (blackTolex, goldPanel, C (0xff111111), blackMesh, Grill::Mesh, C (0xff1a1a1a), 8, white);
    if (key == "od120")
        return head (orangeTolex, creamPanel, C (0xff222222), beigeWeave, Grill::Basketweave, C (0xff1a1a1a), 6,
                     C (0xff2a2a2a), 70.0f, 30.0f);
    if (key == "markiv")
        return head (blackTolex, blackPanel, white, C (0xff20201e), Grill::Wheat, C (0xff0e0e0e), 10, silverTrim, 66.0f, 25.0f);
    if (key == "5150" || key == "5152-clean" || key == "dsp:US Hi-Gain")
        return head (blackTolex, silverPanel, C (0xff111111), darkGrey, Grill::Bars, C (0xff111111), 9, silverTrim);
    if (key == "slo-clean" || key == "slo-lead")
        return head (blackTolex, chromePanel, C (0xff111111), blackMesh, Grill::Mesh, C (0xff0e0e0e), 8, silverTrim);
    if (key == "texas")
        return head (blackTolex, silverPanel, C (0xff111111), C (0xff3b2a22), Grill::Plain, C (0xff2a2a2a), 7, silverTrim,
                     64.0f, 26.0f);
    if (key == "herbert")
        return head (blackTolex, chromePanel, C (0xff102030), blackMesh, Grill::Mesh, C (0xff0e0e0e), 10, C (0xff5a8fbf),
                     76.0f, 30.0f);

    // eigenes Capture oder unbekannt: schlichter schwarzer Kopf im René-Modular-Rot
    return head (blackTolex, C (0xff1a0c0a), rm::gold, C (0xff1a0c0a), Grill::Mesh, C (0xff111111), 6, rm::red);
}

CabLook cabLookFor (const juce::String& key)
{
    if (key == "1x12-bp" || key == "dsp:1x12 Open Back")
        return { 1, 52.0f, 46.0f, blackTolex, false, silverGrill, Grill::Sparkle, silverTrim };
    if (key == "2x12-bp")
        return { 2, 70.0f, 50.0f, blackTolex, false, silverGrill, Grill::Sparkle, silverTrim };
    if (key == "1x12-ac15")
        return { 1, 55.0f, 48.0f, blackTolex, false, voxDiamond, Grill::Diamond, creamPiping };
    if (key == "2x12-aln" || key == "dsp:2x12 Open Back (Alnico)")
        return { 2, 70.0f, 52.0f, blackTolex, false, voxDiamond, Grill::Diamond, creamPiping };
    if (key == "4x12-cl" || key == "dsp:4x12 Closed (Vintage)")
        return { 4, 76.0f, 76.0f, blackTolex, false, saltPepper, Grill::Basketweave, white };
    if (key == "4x12-gb")
        return { 4, 76.0f, 76.0f, blackTolex, false, beigeWeave, Grill::Basketweave, white };
    if (key == "4x12-v30" || key == "dsp:4x12 Closed (Modern)")
        return { 4, 76.0f, 76.0f, blackTolex, false, blackMesh, Grill::Mesh, silverTrim };
    if (key == "dsp:2x10 Open Back (Tweed)")
        return { 2, 58.0f, 46.0f, tweedCloth, true, oxblood, Grill::Plain, C (0xff3a2a1a) };

    return { 2, 70.0f, 50.0f, blackTolex, false, C (0xff1a0c0a), Grill::Mesh, rm::red };
}

juce::String photoBaseName (const juce::String& key, bool isCab)
{
    juce::String s;
    for (auto ch : key.toLowerCase())
        s << (juce::CharacterFunctions::isLetterOrDigit (ch) ? juce::String::charToString (ch) : juce::String ("-"));
    while (s.contains ("--"))
        s = s.replace ("--", "-");
    s = s.trimCharactersAtStart ("-").trimCharactersAtEnd ("-");
    return isCab ? "box-" + s : s;
}

// ============================================================================
// Zeichnen
// ============================================================================
namespace
{
void drawGrill (juce::Graphics& g, juce::Rectangle<float> r, C base, Grill pat)
{
    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (r.toNearestInt());
    g.setColour (base);
    g.fillRect (r);

    const float s = juce::jmax (3.0f, r.getHeight() / 40.0f);
    switch (pat)
    {
        case Grill::Sparkle:
        {
            juce::Random rnd (42);
            const int n = (int) (r.getWidth() * r.getHeight() / 18.0f);
            for (int i = 0; i < n; ++i)
            {
                g.setColour ((rnd.nextBool() ? C (0xffffffff) : C (0xff303030)).withAlpha (0.25f + 0.3f * rnd.nextFloat()));
                g.fillRect (r.getX() + rnd.nextFloat() * r.getWidth(), r.getY() + rnd.nextFloat() * r.getHeight(), 1.2f, 1.2f);
            }
            break;
        }
        case Grill::Basketweave:
        {
            const float cell = s * 1.6f;
            for (float y = r.getY(); y < r.getBottom(); y += cell)
                for (float x = r.getX(); x < r.getRight(); x += cell)
                {
                    const bool h = ((int) ((x - r.getX()) / cell) + (int) ((y - r.getY()) / cell)) % 2 == 0;
                    g.setColour (base.brighter (0.25f).withAlpha (0.55f));
                    for (int k = 0; k < 3; ++k)
                    {
                        const float o = cell * (0.2f + 0.3f * (float) k);
                        if (h)
                            g.drawLine (x, y + o, x + cell * 0.95f, y + o, 0.8f);
                        else
                            g.drawLine (x + o, y, x + o, y + cell * 0.95f, 0.8f);
                    }
                }
            break;
        }
        case Grill::Diamond:
        {
            const float d = s * 2.4f;
            g.setColour (base.darker (0.5f).withAlpha (0.7f));
            for (float o = -r.getHeight(); o < r.getWidth(); o += d)
            {
                g.drawLine (r.getX() + o, r.getBottom(), r.getX() + o + r.getHeight(), r.getY(), 1.0f);
                g.drawLine (r.getX() + o, r.getY(), r.getX() + o + r.getHeight(), r.getBottom(), 1.0f);
            }
            g.setColour (base.brighter (0.3f).withAlpha (0.25f));
            for (float o = -r.getHeight() + d * 0.5f; o < r.getWidth(); o += d)
                g.drawLine (r.getX() + o, r.getBottom(), r.getX() + o + r.getHeight(), r.getY(), 0.6f);
            break;
        }
        case Grill::Mesh:
        {
            g.setColour (C (0xff000000).withAlpha (0.55f));
            for (float x = r.getX(); x < r.getRight(); x += 2.5f)
                g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
            g.setColour (C (0xffffffff).withAlpha (0.05f));
            for (float y = r.getY(); y < r.getBottom(); y += 2.5f)
                g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
            break;
        }
        case Grill::Wheat:
        {
            for (float y = r.getY(); y < r.getBottom(); y += s * 0.9f)
            {
                g.setColour (base.brighter (0.3f).withAlpha (0.35f));
                g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
                g.setColour (base.darker (0.4f).withAlpha (0.4f));
                g.drawHorizontalLine ((int) (y + s * 0.45f), r.getX(), r.getRight());
            }
            break;
        }
        case Grill::Bars:
        {
            const float bw = juce::jmax (3.0f, r.getWidth() / 60.0f);
            for (float x = r.getX() + bw; x < r.getRight() - bw; x += bw * 2.2f)
            {
                g.setGradientFill (juce::ColourGradient (C (0xff8a8a8a), x, 0, C (0xff2a2a2a), x + bw, 0, false));
                g.fillRect (x, r.getY(), bw, r.getHeight());
            }
            break;
        }
        case Grill::Plain:
        default:
        {
            juce::Random rnd (7);
            g.setColour (base.darker (0.3f).withAlpha (0.3f));
            for (float y = r.getY(); y < r.getBottom(); y += 2.0f)
                g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
            break;
        }
    }

    // Schattierung zum Rand hin
    juce::ColourGradient vg (C (0x00000000), r.getCentreX(), r.getCentreY(), C (0x99000000), r.getX(), r.getY(), true);
    g.setGradientFill (vg);
    g.fillRect (r);
}

void drawTolexBox (juce::Graphics& g, juce::Rectangle<float> r, C tolex, bool tweed, float corner)
{
    g.setGradientFill (juce::ColourGradient (tolex.brighter (0.15f), r.getX(), r.getY(), tolex.darker (0.5f), r.getX(),
                                             r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);

    juce::Graphics::ScopedSaveState save (g);
    juce::Path clip;
    clip.addRoundedRectangle (r, corner);
    g.reduceClipRegion (clip);
    if (tweed)
    {
        // diagonale Tweed-Streifen
        for (float o = -r.getHeight(); o < r.getWidth(); o += 4.0f)
        {
            g.setColour (C (0xff6b4a22).withAlpha (0.35f));
            g.drawLine (r.getX() + o, r.getBottom(), r.getX() + o + r.getHeight(), r.getY(), 1.2f);
        }
    }
    else
    {
        // Narbung des Kunstleders
        juce::Random rnd (3);
        const int n = (int) (r.getWidth() * r.getHeight() / 30.0f);
        for (int i = 0; i < n; ++i)
        {
            g.setColour ((rnd.nextBool() ? C (0xffffffff) : C (0xff000000)).withAlpha (0.05f));
            g.fillRect (r.getX() + rnd.nextFloat() * r.getWidth(), r.getY() + rnd.nextFloat() * r.getHeight(), 1.5f, 1.5f);
        }
    }
    g.setColour (C (0xffffffff).withAlpha (0.08f));
    g.drawRoundedRectangle (r.reduced (1.0f), corner, 1.0f);
}

void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const AmpLook& look)
{
    g.setGradientFill (juce::ColourGradient (look.panel.brighter (0.25f), r.getX(), r.getY(), look.panel.darker (0.3f), r.getX(),
                                             r.getBottom(), false));
    g.fillRect (r);
    // gebuerstetes Metall
    g.setColour (C (0xffffffff).withAlpha (0.04f));
    for (float y = r.getY(); y < r.getBottom(); y += 2.0f)
        g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
    g.setColour (look.piping);
    g.drawRect (r, 1.0f);

    // Knoepfe
    const int n = juce::jmax (1, look.knobs);
    auto row = r.reduced (r.getWidth() * 0.06f, 0.0f);
    row.removeFromLeft (row.getWidth() * 0.08f);   // Eingangsbuchsen
    auto light = row.removeFromRight (row.getWidth() * 0.1f);
    const float kd = juce::jmin (r.getHeight() * 0.42f, row.getWidth() / (float) n * 0.7f);
    for (int i = 0; i < n; ++i)
    {
        const float cx = row.getX() + row.getWidth() * ((float) i + 0.5f) / (float) n;
        const float cy = r.getCentreY() + r.getHeight() * 0.05f;
        auto k = juce::Rectangle<float> (kd, kd).withCentre ({ cx, cy });
        g.setColour (C (0x66000000));
        g.fillEllipse (k.translated (0.0f, kd * 0.08f));
        g.setGradientFill (juce::ColourGradient (look.knob.brighter (0.5f), k.getX(), k.getY(), look.knob, k.getRight(),
                                                 k.getBottom(), false));
        g.fillEllipse (k);
        g.setColour (look.knob.contrasting (0.6f).withAlpha (0.8f));
        const float a = -2.2f + 0.63f * (float) ((i * 5) % 8);
        g.drawLine ({ k.getCentre(), k.getCentre().getPointOnCircumference (kd * 0.45f, a) }, juce::jmax (1.0f, kd * 0.08f));
        // Beschriftungsstrich
        g.setColour (look.panelText.withAlpha (0.5f));
        g.fillRect (juce::Rectangle<float> (kd * 0.7f, juce::jmax (1.0f, kd * 0.08f)).withCentre ({ cx, k.getY() - kd * 0.25f }));
    }
    // Eingangsbuchsen
    for (int i = 0; i < 2; ++i)
    {
        auto j = juce::Rectangle<float> (kd * 0.45f, kd * 0.45f)
                     .withCentre ({ r.getX() + r.getWidth() * (0.04f + 0.035f * (float) i), r.getCentreY() });
        g.setColour (C (0xff9a9a9a));
        g.fillEllipse (j);
        g.setColour (C (0xff050505));
        g.fillEllipse (j.reduced (j.getWidth() * 0.25f));
    }
    // Netzlampe (Juwel) und Schalter
    auto jewel = juce::Rectangle<float> (kd * 0.55f, kd * 0.55f).withCentre ({ light.getCentreX() + kd * 0.4f, r.getCentreY() });
    g.setColour (rm::redHot.withAlpha (0.35f));
    g.fillEllipse (jewel.expanded (kd * 0.25f));
    g.setColour (rm::red);
    g.fillEllipse (jewel);
    g.setColour (C (0xffffffff).withAlpha (0.6f));
    g.fillEllipse (jewel.reduced (jewel.getWidth() * 0.3f).translated (-jewel.getWidth() * 0.12f, -jewel.getWidth() * 0.12f));
    auto sw = juce::Rectangle<float> (kd * 0.18f, kd * 0.55f).withCentre ({ light.getCentreX() - kd * 0.35f, r.getCentreY() });
    g.setColour (C (0xffc0c0c0));
    g.fillRoundedRectangle (sw, 1.5f);
}

void drawNameplate (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& text, C colour, float height)
{
    if (text.isEmpty())
        return;
    g.setFont (rm::fraktur (height));
    g.setColour (C (0xaa000000));
    g.drawFittedText (text, area.translated (1.0f, 1.5f).toNearestInt(), juce::Justification::centred, 1, 0.4f);
    g.setColour (colour);
    g.drawFittedText (text, area.toNearestInt(), juce::Justification::centred, 1, 0.4f);
}

void drawHandle (juce::Graphics& g, juce::Rectangle<float> box)
{
    auto h = juce::Rectangle<float> (box.getWidth() * 0.28f, juce::jmax (3.0f, box.getHeight() * 0.05f))
                 .withCentre ({ box.getCentreX(), box.getY() - juce::jmax (1.5f, box.getHeight() * 0.02f) });
    g.setColour (C (0xff3a3a3a));
    g.fillRoundedRectangle (h, h.getHeight() * 0.5f);
    g.setColour (C (0xff8a8a8a));
    const float cap = h.getHeight() * 1.2f;
    g.fillRoundedRectangle (h.withWidth (cap).translated (-cap * 0.4f, 0.0f), 1.5f);
    g.fillRoundedRectangle (h.withX (h.getRight() - cap * 0.6f).withWidth (cap), 1.5f);
}

void drawCorners (juce::Graphics& g, juce::Rectangle<float> r)
{
    const float c = juce::jmin (r.getWidth(), r.getHeight()) * 0.09f;
    g.setColour (C (0xffb8b8b8));
    for (auto p : { r.getTopLeft(), r.getTopRight().translated (-c, 0.0f), r.getBottomLeft().translated (0.0f, -c),
                    r.getBottomRight().translated (-c, -c) })
    {
        g.fillRoundedRectangle ({ p.x, p.y, c, c }, c * 0.25f);
    }
    g.setColour (C (0x55000000));
    for (auto p : { r.getTopLeft(), r.getTopRight().translated (-c, 0.0f), r.getBottomLeft().translated (0.0f, -c),
                    r.getBottomRight().translated (-c, -c) })
        g.fillEllipse (juce::Rectangle<float> (c * 0.25f, c * 0.25f).withCentre ({ p.x + c * 0.5f, p.y + c * 0.5f }));
}
} // namespace

void drawAmp (juce::Graphics& g, juce::Rectangle<float> r, const AmpLook& look, const juce::String& plate)
{
    const float border = juce::jmax (3.0f, r.getHeight() * 0.06f);
    drawHandle (g, r);
    drawTolexBox (g, r, look.tolex, look.tweed, border * 0.8f);
    auto front = r.reduced (border);

    if (look.layout == Layout::Head)
    {
        auto upper = front.removeFromTop (front.getHeight() * 0.56f);
        drawGrill (g, upper, look.grill, look.pattern);
        g.setColour (look.piping);
        g.drawRect (upper, 1.2f);
        auto plateBack = upper.reduced (upper.getWidth() * 0.22f, upper.getHeight() * 0.18f);
        g.setColour (C (0x99000000));
        g.fillRoundedRectangle (plateBack, plateBack.getHeight() * 0.2f);
        drawNameplate (g, plateBack.reduced (plateBack.getWidth() * 0.04f, 0.0f), plate,
                       C (0xfff0e8d8),
                       plateBack.getHeight() * 0.8f);
        front.removeFromTop (border * 0.3f);
        drawPanel (g, front, look);
    }
    else if (look.layout == Layout::Combo)
    {
        auto panel = front.removeFromTop (front.getHeight() * 0.2f);
        drawPanel (g, panel, look);
        front.removeFromTop (border * 0.3f);
        drawGrill (g, front, look.grill, look.pattern);
        g.setColour (look.piping);
        g.drawRect (front, 1.2f);
        auto plateArea = front.removeFromTop (front.getHeight() * 0.22f).withTrimmedLeft (front.getWidth() * 0.05f)
                             .withWidth (front.getWidth() * 0.5f);
        drawNameplate (g, plateArea, plate, C (0xffeeeeee), plateArea.getHeight() * 0.8f);
    }
    else // TopPanelCombo: Bedienfeld oben auf dem Gehaeuse, vorne nur Bespannung
    {
        auto top = r.withHeight (border * 1.6f).translated (0.0f, -border * 1.2f).reduced (r.getWidth() * 0.06f, 0.0f);
        AmpLook strip = look;
        drawPanel (g, top, strip);
        drawGrill (g, front, look.grill, look.pattern);
        g.setColour (look.piping);
        g.drawRect (front, 1.4f);
        auto plateArea = front.removeFromTop (front.getHeight() * 0.25f).reduced (front.getWidth() * 0.25f, 0.0f);
        g.setColour (C (0xff111111));
        g.fillRoundedRectangle (plateArea.reduced (0.0f, plateArea.getHeight() * 0.15f), 3.0f);
        drawNameplate (g, plateArea, plate, rm::gold, plateArea.getHeight() * 0.6f);
    }
}

void drawCab (juce::Graphics& g, juce::Rectangle<float> r, const CabLook& look)
{
    const float border = juce::jmax (3.0f, r.getHeight() * 0.05f);
    drawTolexBox (g, r, look.tolex, look.tweed, border * 0.6f);
    auto front = r.reduced (border);
    drawGrill (g, front, look.grill, look.pattern);

    // Lautsprecher schimmern leicht durch die Bespannung
    const int cols = look.speakers >= 2 ? 2 : 1;
    const int rows = look.speakers >= 4 ? 2 : 1;
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols; ++x)
        {
            const float cw = front.getWidth() / (float) cols, ch = front.getHeight() / (float) rows;
            const float d = juce::jmin (cw, ch) * 0.78f;
            auto sp = juce::Rectangle<float> (d, d).withCentre ({ front.getX() + cw * ((float) x + 0.5f),
                                                                 front.getY() + ch * ((float) y + 0.5f) });
            g.setColour (C (0x22000000));
            g.fillEllipse (sp);
            g.setColour (C (0x18ffffff));
            g.drawEllipse (sp, 1.0f);
        }

    g.setColour (look.piping);
    g.drawRect (front, 1.2f);
    if (! look.tweed)
        drawCorners (g, r);
}

// ============================================================================
// Buehne
// ============================================================================
void AmpStage::setSelection (const juce::String& newAmpKey, const juce::String& newAmpName, const juce::String& newCabKey,
                             const juce::String& newCabName, bool newCabOn, const juce::File& newAmpPhoto,
                             const juce::File& newCabPhoto)
{
    if (newAmpPhoto != ampPhotoFile)
    {
        ampPhotoFile = newAmpPhoto;
        ampPhoto = ampPhotoFile.existsAsFile() ? juce::ImageFileFormat::loadFrom (ampPhotoFile) : juce::Image();
    }
    if (newCabPhoto != cabPhotoFile)
    {
        cabPhotoFile = newCabPhoto;
        cabPhoto = cabPhotoFile.existsAsFile() ? juce::ImageFileFormat::loadFrom (cabPhotoFile) : juce::Image();
    }
    ampKey = newAmpKey;
    ampName = newAmpName;
    cabKey = newCabKey;
    cabName = newCabName;
    cabOn = newCabOn;
    repaint();
}

void AmpStage::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    // Buehne: Scheinwerfer von oben in René-Modular-Rot
    g.setGradientFill (juce::ColourGradient (rm::redDark.withAlpha (0.55f), area.getCentreX(), area.getY(),
                                             C (0x00000000), area.getCentreX(), area.getBottom() * 0.95f, true));
    g.fillRect (area);

    auto caption = area.removeFromBottom (juce::jmin (64.0f, area.getHeight() * 0.22f));
    auto stage = area.reduced (16.0f, 14.0f);

    const auto amp = ampLookFor (ampKey);
    const auto cab = cabLookFor (cabKey);
    const bool showCab = cabOn;

    // Boden
    auto floor = juce::Rectangle<float> (stage.getWidth() * 0.8f, 18.0f).withCentre ({ stage.getCentreX(), stage.getBottom() });
    g.setGradientFill (juce::ColourGradient (C (0xcc000000), floor.getCentreX(), floor.getCentreY(), C (0x00000000),
                                             floor.getRight(), floor.getCentreY(), true));
    g.fillEllipse (floor);

    const auto fitImage = [&g] (const juce::Image& img, juce::Rectangle<float> r)
    {
        g.drawImage (img, r, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    };

    if (ampPhoto.isValid())
    {
        // eigenes Foto ersetzt die Zeichnung (bei Kopf + Box nebeneinander)
        if (showCab && cabPhoto.isValid())
        {
            auto left = stage.removeFromLeft (stage.getWidth() * 0.5f);
            fitImage (ampPhoto, left.reduced (6.0f));
            fitImage (cabPhoto, stage.reduced (6.0f));
        }
        else
            fitImage (ampPhoto, stage);
    }
    else
    {
        const bool stack = amp.layout == Layout::Head && showCab && ! cabPhoto.isValid();
        float totalW, totalH;
        if (stack)
        {
            totalW = juce::jmax (amp.widthCm, cab.widthCm);
            totalH = amp.heightCm + cab.heightCm + 3.0f;
        }
        else
        {
            totalW = amp.widthCm + (showCab ? cab.widthCm + 10.0f : 0.0f);
            totalH = juce::jmax (amp.heightCm, showCab ? cab.heightCm : 0.0f) + 3.0f;
        }
        // einzelne Geraete nicht riesig aufblasen
        totalW = juce::jmax (totalW, 100.0f);
        totalH = juce::jmax (totalH, 70.0f);
        const float scale = juce::jmin (stage.getWidth() / totalW, stage.getHeight() / totalH);
        const float usedW = stack ? 0.0f : (amp.widthCm + (showCab ? cab.widthCm + 10.0f : 0.0f)) * scale;
        const float x0 = stage.getCentreX() - usedW * 0.5f;
        const float bottom = stage.getBottom() - 4.0f;

        if (stack)
        {
            auto cabR = juce::Rectangle<float> (cab.widthCm * scale, cab.heightCm * scale)
                            .withCentre ({ stage.getCentreX(), 0.0f }).withBottomY (bottom);
            auto ampR = juce::Rectangle<float> (amp.widthCm * scale, amp.heightCm * scale)
                            .withCentre ({ stage.getCentreX(), 0.0f }).withBottomY (cabR.getY() - 1.0f);
            drawCab (g, cabR, cab);
            drawAmp (g, ampR, amp, ampName);
        }
        else
        {
            auto ampR = juce::Rectangle<float> (x0, 0.0f, amp.widthCm * scale, amp.heightCm * scale).withBottomY (bottom);
            drawAmp (g, ampR, amp, ampName);
            if (showCab)
            {
                auto cabR = juce::Rectangle<float> (ampR.getRight() + 10.0f * scale, 0.0f, cab.widthCm * scale, cab.heightCm * scale)
                                .withBottomY (bottom);
                if (cabPhoto.isValid())
                    fitImage (cabPhoto, cabR);
                else
                    drawCab (g, cabR, cab);
            }
        }
    }

    // Beschriftung im Stil des Logos
    auto title = caption.removeFromTop (caption.getHeight() * 0.62f);
    g.setFont (rm::fraktur (title.getHeight() * 0.95f));
    g.setColour (rm::redHot.withAlpha (0.25f));
    for (auto d : { juce::Point<float> (-1.5f, 0.0f), { 1.5f, 0.0f }, { 0.0f, -1.5f }, { 0.0f, 1.5f } })
        g.drawFittedText (ampName, title.translated (d.x, d.y).toNearestInt(), juce::Justification::centred, 1);
    g.setColour (C (0xff000000));
    g.drawFittedText (ampName, title.translated (2.0f, 2.0f).toNearestInt(), juce::Justification::centred, 1);
    g.setColour (rm::red);
    g.drawFittedText (ampName, title.toNearestInt(), juce::Justification::centred, 1);

    g.setFont (juce::FontOptions (13.0f));
    g.setColour (rm::gold);
    g.drawFittedText (showCab ? "mit " + cabName : juce::String ("Box im Capture enthalten bzw. aus"), caption.toNearestInt(),
                      juce::Justification::centredTop, 1);
}
} // namespace ga::art
