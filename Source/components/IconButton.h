#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

/** A small header button drawn as an icon (Freeze snowflake, Settings cog). Blue when on. */
class IconButton : public juce::Button
{
public:
    enum class Icon { freeze, settings };

    IconButton (const juce::String& name, Icon i) : juce::Button (name), icon (i) {}

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto c = getToggleState() ? juce::Colour (0xff4da3ff) : juce::Colour (0xff8fa0b4);
        if (over || down)
            c = c.brighter (0.25f);
        const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (20.0f, 20.0f);

        juce::Path p;
        if (icon == Icon::freeze)
        {
            const auto ctr = r.getCentre();
            for (int i = 0; i < 3; ++i)
            {
                const float a = juce::MathConstants<float>::pi * (float) i / 3.0f;
                const juce::Point<float> d (std::sin (a) * 9.0f, -std::cos (a) * 9.0f);
                p.startNewSubPath (ctr - d);
                p.lineTo (ctr + d);
            }
            g.setColour (c);
            g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else
        {
            const auto ctr = r.getCentre();
            constexpr int teeth = 8;
            for (int i = 0; i < teeth * 2; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * ((float) i + 0.5f) / (float) (teeth * 2);
                const float rad = (i % 2 == 0) ? 9.5f : 7.0f;
                const float a0 = a - 0.18f, a1 = a + 0.18f;
                const juce::Point<float> p0 (ctr.x + std::sin (a0) * rad, ctr.y - std::cos (a0) * rad);
                const juce::Point<float> p1 (ctr.x + std::sin (a1) * rad, ctr.y - std::cos (a1) * rad);
                if (i == 0) p.startNewSubPath (p0); else p.lineTo (p0);
                p.lineTo (p1);
            }
            p.closeSubPath();
            p.addEllipse (ctr.x - 3.2f, ctr.y - 3.2f, 6.4f, 6.4f);
            p.setUsingNonZeroWinding (false);
            g.setColour (c);
            g.fillPath (p);
        }
    }

private:
    Icon icon;
};
