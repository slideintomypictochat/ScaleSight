#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

/** ScaleSight's colours and fonts, in one place. */
namespace Theme
{
    inline const juce::Colour background { 0xff0e131c };
    inline const juce::Colour panel      { 0xff161d29 };
    inline const juce::Colour panelHover { 0xff1d2635 };
    inline const juce::Colour outline    { 0xff263042 };
    inline const juce::Colour text       { 0xffe6ebf2 };
    inline const juce::Colour textDim    { 0xff8a96a8 };
    inline const juce::Colour accent     { 0xff4fb3ff };   // held notes, active controls
    inline const juce::Colour outOfScale { 0xffff7a59 };   // held notes outside the shown scale
    inline const juce::Colour scaleTint  { 0xff3ccf91 };   // keys in the shown scale
    inline const juce::Colour sustain    { 0xffffc857 };
    inline const juce::Colour colourNote { 0xfff5c518 };   // outside the scale, but sounds good over the last chord
    inline const juce::Colour approach   { 0xffb48cff };   // leads into the last chord (its secondary dominant)

    // keyboard (plain grey, Scaler-style)
    inline const juce::Colour whiteKey   { 0xffd6d6d6 };
    inline const juce::Colour blackKey   { 0xff3b3b3b };
    inline const juce::Colour blackKeyEdge { 0xff1e1e1e };
    inline const juce::Colour keyGap     { 0xff262626 };
    inline const juce::Colour keyLabel   { 0xff8c8c8c };

    inline juce::Font titleFont()  { return juce::Font (juce::FontOptions (22.0f, juce::Font::bold)); }
    inline juce::Font bodyFont()   { return juce::Font (juce::FontOptions (15.0f)); }
    inline juce::Font smallFont()  { return juce::Font (juce::FontOptions (13.0f)); }
    inline juce::Font boldFont (float height) { return juce::Font (juce::FontOptions (height, juce::Font::bold)); }
}
