#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

/** ScaleSight's colours and fonts, in one place. */
namespace Theme
{
    inline const juce::Colour background { 0xff0e131c };
    inline const juce::Colour panel      { 0xff161d29 };
    inline const juce::Colour outline    { 0xff263042 };
    inline const juce::Colour text       { 0xffe6ebf2 };
    inline const juce::Colour textDim    { 0xff8a96a8 };
    inline const juce::Colour accent     { 0xff4fb3ff };   // held notes, active controls
    inline const juce::Colour inScale    { 0xff2f6f5a };   // stage 4: notes in the locked scale
    inline const juce::Colour outOfScale { 0xffff7a59 };   // stage 4: held notes outside it

    inline juce::Font titleFont()  { return juce::Font (juce::FontOptions (22.0f, juce::Font::bold)); }
    inline juce::Font bodyFont()   { return juce::Font (juce::FontOptions (15.0f)); }
    inline juce::Font smallFont()  { return juce::Font (juce::FontOptions (13.0f)); }
}
