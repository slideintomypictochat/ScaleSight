#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

/** ScaleSight's colours and fonts, in one place. */
namespace Theme
{
    // slate studio-plugin look
    inline const juce::Colour background { 0xff2c3239 };   // window
    inline const juce::Colour header     { 0xff262b31 };
    inline const juce::Colour band       { 0xff1d2126 };   // behind the chord box
    inline const juce::Colour boxFill    { 0xff121518 };
    inline const juce::Colour boxEdge    { 0xffa9cdfa };
    inline const juce::Colour panel      { 0xff23282e };   // cards
    inline const juce::Colour panelHover { 0xff2f363e };
    inline const juce::Colour chip       { 0xff3b424a };   // buttons in the Next row
    inline const juce::Colour chipEdge   { 0xff4d5560 };
    inline const juce::Colour outline    { 0xff4a525b };
    inline const juce::Colour divider    { 0xff15181c };
    inline const juce::Colour text       { 0xffe6ebf2 };
    inline const juce::Colour textDim    { 0xff9aa3ad };
    inline const juce::Colour icon       { 0xff59616b };
    inline const juce::Colour iconOn     { 0xff7c8794 };
    inline const juce::Colour modeOn     { 0xff2a68d6 };
    inline const juce::Colour chordText  { 0xffcfe3ff };
    inline const juce::Colour accent     { 0xff4da3ff };   // held notes, active controls, match %
    inline const juce::Colour outOfScale { 0xffff7a59 };   // held notes outside the shown scale
    inline const juce::Colour scaleTint  { 0xff4fd1a0 };   // home, the shown scale in lists
    inline const juce::Colour sustain    { 0xffffc857 };
    inline const juce::Colour colourNote { 0xfff5c518 };   // outside the scale, but sounds good over the last chord
    inline const juce::Colour approach   { 0xffb48cff };   // the way back home

    // keyboard: scale keys bright, everything else dimmed
    inline const juce::Colour whiteKey   { 0xffeceef1 };   // in the scale (or no scale shown)
    inline const juce::Colour whiteKeyDim { 0xff686e75 };
    inline const juce::Colour blackKey   { 0xff17191c };   // in the scale
    inline const juce::Colour blackKeyDim { 0xff464c53 };
    inline const juce::Colour blackKeyEdge { 0xff0f1113 };
    inline const juce::Colour keyGap     { 0xff2a2e33 };
    inline const juce::Colour keyLabel   { 0xff2c3136 };

    inline juce::Font titleFont()  { return juce::Font (juce::FontOptions (22.0f, juce::Font::bold)); }
    inline juce::Font bodyFont()   { return juce::Font (juce::FontOptions (15.0f)); }
    inline juce::Font smallFont()  { return juce::Font (juce::FontOptions (13.0f)); }
    inline juce::Font boldFont (float height) { return juce::Font (juce::FontOptions (height, juce::Font::bold)); }
}
