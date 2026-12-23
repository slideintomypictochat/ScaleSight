#include "SettingsPanel.h"
#include "../PluginProcessor.h"
#include "../Theme.h"

namespace
{
    using P = ScaleSightProcessor;
    using APVTS = juce::AudioProcessorValueTreeState;

    constexpr int rowHeight = 30, sectionHeight = 34, labelWidth = 128;

    /** A colour picker that reports every change. */
    class ColourPicker : public juce::ColourSelector,
                         private juce::ChangeListener
    {
    public:
        ColourPicker (juce::Colour start, std::function<void (juce::Colour)> cb)
            : juce::ColourSelector (juce::ColourSelector::showColourAtTop | juce::ColourSelector::showSliders
                                    | juce::ColourSelector::showColourspace),
              callback (std::move (cb))
        {
            setCurrentColour (start, juce::dontSendNotification);
            setColour (backgroundColourId, Theme::panel);
            setSize (280, 300);
            addChangeListener (this);
        }

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override  { callback (getCurrentColour()); }
        std::function<void (juce::Colour)> callback;
    };
}

class SettingsPanel::Content : public juce::Component
{
public:
    explicit Content (SettingsPanel& o) : owner (o), proc (o.proc)
    {
        section ("HIGHLIGHTS");
        slider (P::scaleStrengthId, "Scale strength", "%");
        slider (P::suggestStrengthId, "Suggestion strength", "%");
        for (int i = 0; i < P::numColours; ++i)
            if (i != P::scaleColour)   // the scale is shown by bright keys now, not a colour
                swatch (i);
        resetColours.setButtonText ("Reset colours");
        resetColours.onClick = [this]
        {
            proc.colours = P::defaultColours();
            owner.refreshSwatches();
            if (owner.onColoursChanged) owner.onColoursChanged();
        };
        addRow ({}, resetColours, 120);

        section ("KEYBOARD");
        octavesBox.addItemList ({ "1 octave", "2 octaves", "3 octaves", "4 octaves", "5 octaves", "6 octaves", "7 octaves" }, 1);
        octavesAttachment = std::make_unique<APVTS::ComboBoxAttachment> (proc.params, P::octavesId, octavesBox);
        addRow ("Keys", octavesBox);
        slider (P::keyHeightId, "Key height", " px");
        slider (P::blackKeyLenId, "Black keys", "%");
        labelsBox.addItemList ({ "Note names", "Scale degrees", "Only C" }, 1);
        labelsAttachment = std::make_unique<APVTS::ComboBoxAttachment> (proc.params, P::labelsId, labelsBox);
        addRow ("Labels", labelsBox);
        toggle (P::velocityId, "Velocity shading", "Softer notes light up darker.");

        section ("SUGGESTIONS");
        toggle (P::hideOnReleaseId, "Hide when you let go",
                "Clear the suggested notes when you let go of the keys (Freeze keeps them).");

        section ("SCALE FINDER");
        slider (P::memoryId, "Memory", " s", "How long the scale finder remembers what you played.");

        section ("MIDI");
        toggle (P::passThroughId, "MIDI thru",
                "Send the notes you play out of ScaleSight, so a synth set to ScaleSight's MIDI port can play them.");

        section ("WINDOW");
        auto& zoom = slider (P::zoomId, "Zoom", "%");
        zoom.setChangeNotificationOnlyOnRelease (true);   // resize once, when you let go
        toggle (P::compactId, "Compact mode", "Just the chord, next moves and the keyboard.");

        section ("DEFAULTS");
        saveDefault.setButtonText ("Save as my default");
        saveDefault.setTooltip ("New ScaleSight instances start with these settings (colours, size, labels, "
                                "MIDI thru...). Projects you saved keep their own.");
        saveDefault.onClick = [this]
        {
            status = proc.saveAsDefault() ? "Saved. New ScaleSight instances will start like this."
                                          : "Couldn't save the default settings.";
            repaint();
        };
        factory.setButtonText ("Reset to factory");
        factory.setTooltip ("Go back to ScaleSight's original settings and forget your saved default.");
        factory.onClick = [this]
        {
            auto options = juce::MessageBoxOptions()
                               .withIconType (juce::MessageBoxIconType::QuestionIcon)
                               .withTitle ("Reset to factory")
                               .withMessage ("Put every setting back to how ScaleSight came, and forget your saved default?")
                               .withButton ("Reset", 1)
                               .withButton ("Cancel", 0)
                               .withAssociatedComponent (this);
            juce::Component::SafePointer<Content> safe (this);
            juce::AlertWindow::showAsync (options, [safe] (int result)
            {
                if (safe == nullptr || result != 1)
                    return;
                safe->proc.resetToFactory();
                safe->owner.refreshSwatches();
                safe->status = "Back to the original settings.";
                safe->repaint();
                if (safe->owner.onColoursChanged) safe->owner.onColoursChanged();
            });
        };
        saveDefault.setBounds (0, y + 3, 146, rowHeight - 6);
        factory.setBounds (154, y + 3, 146, rowHeight - 6);
        addAndMakeVisible (saveDefault);
        addAndMakeVisible (factory);
        y += rowHeight;
        statusArea = { 0, y, 300, 34 };
        y += 34;
        status = P::hasSavedDefault() ? "You have a saved default." : "Using the original settings.";

        setSize (300, y + 10);
    }

    void refreshSwatches()
    {
        for (int i = 0; i < (int) swatches.size(); ++i)
        {
            swatches[(size_t) i]->setColour (juce::TextButton::buttonColourId, proc.colours[(size_t) i]);
            swatches[(size_t) i]->setColour (juce::TextButton::textColourOffId,
                                             proc.colours[(size_t) i].contrasting (0.8f));
        }
    }

    void paint (juce::Graphics& g) override
    {
        g.setFont (Theme::smallFont());
        for (auto& s : sections)
        {
            g.setColour (Theme::textDim);
            g.drawText (s.first, s.second, juce::Justification::bottomLeft);
            g.setColour (Theme::outline);
            g.fillRect (s.second.getX(), s.second.getBottom() + 3, s.second.getWidth(), 1);
        }
        for (auto& l : rowLabels)
        {
            g.setColour (Theme::text);
            g.drawText (l.first, l.second, juce::Justification::centredLeft, true);
        }
        g.setColour (Theme::textDim);
        g.drawFittedText (status, statusArea, juce::Justification::topLeft, 2);
    }

private:
    void section (const juce::String& title)
    {
        sections.push_back ({ title, juce::Rectangle<int> (0, y, 300, sectionHeight - 12) });
        y += sectionHeight;
    }

    void addRow (const juce::String& label, juce::Component& c, int controlWidth = 0)
    {
        if (label.isNotEmpty())
            rowLabels.push_back ({ label, juce::Rectangle<int> (0, y, labelWidth, rowHeight) });
        const int w = controlWidth > 0 ? controlWidth : 300 - labelWidth;
        c.setBounds (labelWidth, y + 3, w, rowHeight - 6);
        addAndMakeVisible (c);
        y += rowHeight;
    }

    juce::Slider& slider (const char* id, const juce::String& label, const juce::String& suffix,
                          const juce::String& tip = {})
    {
        auto s = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
        s->setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 20);
        s->setColour (juce::Slider::trackColourId, Theme::accent.withAlpha (0.6f));
        s->setColour (juce::Slider::backgroundColourId, Theme::outline);
        s->setColour (juce::Slider::thumbColourId, Theme::text);
        s->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s->setColour (juce::Slider::textBoxTextColourId, Theme::textDim);
        s->setTooltip (tip);
        sliderAttachments.push_back (std::make_unique<APVTS::SliderAttachment> (proc.params, id, *s));
        s->setTextValueSuffix (suffix);   // after the attachment, which sets the range
        addRow (label, *s);
        sliders.push_back (std::move (s));
        return *sliders.back();
    }

    void toggle (const char* id, const juce::String& label, const juce::String& tip)
    {
        auto t = std::make_unique<juce::ToggleButton> (label);
        t->setColour (juce::ToggleButton::textColourId, Theme::text);
        t->setColour (juce::ToggleButton::tickColourId, Theme::accent);
        t->setTooltip (tip);
        buttonAttachments.push_back (std::make_unique<APVTS::ButtonAttachment> (proc.params, id, *t));
        t->setBounds (0, y + 2, 300, rowHeight - 4);
        addAndMakeVisible (*t);
        y += rowHeight;
        toggles.push_back (std::move (t));
    }

    void swatch (int index)
    {
        static const char* names[] { "Scale colour", "Suggestion colour", "Playing colour", "Outside scale" };
        auto b = std::make_unique<juce::TextButton>();
        auto* button = b.get();
        b->setTooltip ("Click to pick a colour.");
        b->onClick = [this, index, button]
        {
            auto* top = getTopLevelComponent();
            auto picker = std::make_unique<ColourPicker> (proc.colours[(size_t) index], [this, index] (juce::Colour c)
            {
                proc.colours[(size_t) index] = c;
                refreshSwatches();
                if (owner.onColoursChanged) owner.onColoursChanged();
            });
            juce::CallOutBox::launchAsynchronously (std::move (picker),
                                                    top->getLocalArea (button, button->getLocalBounds()), top);
        };
        addRow (names[index], *b, 80);
        swatches.push_back (std::move (b));
        refreshSwatches();
    }

    SettingsPanel& owner;
    ScaleSightProcessor& proc;
    int y = 0;

    std::vector<std::pair<juce::String, juce::Rectangle<int>>> sections, rowLabels;
    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::ToggleButton>> toggles;
    std::vector<std::unique_ptr<juce::TextButton>> swatches;
    juce::TextButton resetColours, saveDefault, factory;
    juce::String status;
    juce::Rectangle<int> statusArea;
    juce::ComboBox labelsBox, octavesBox;
    std::vector<std::unique_ptr<APVTS::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> buttonAttachments;
    std::unique_ptr<APVTS::ComboBoxAttachment> labelsAttachment, octavesAttachment;
};

SettingsPanel::SettingsPanel (ScaleSightProcessor& p) : proc (p)
{
    content = std::make_unique<Content> (*this);
    viewport.setViewedComponent (content.get(), false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (8);
    addAndMakeVisible (viewport);

    closeButton.setColour (juce::TextButton::buttonColourId, Theme::panel);
    closeButton.setColour (juce::TextButton::textColourOffId, Theme::text);
    closeButton.setTooltip ("Close settings");
    closeButton.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (closeButton);
}

SettingsPanel::~SettingsPanel() = default;

void SettingsPanel::refreshSwatches()
{
    content->refreshSwatches();
}

void SettingsPanel::paint (juce::Graphics& g)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (getLocalBounds().removeFromLeft (6));   // a soft edge over the window
    auto area = getLocalBounds().withTrimmedLeft (6);
    g.setColour (Theme::panel);
    g.fillRect (area);
    g.setColour (Theme::outline);
    g.fillRect (area.removeFromLeft (1));

    g.setColour (Theme::text);
    g.setFont (Theme::boldFont (17.0f));
    g.drawText ("Settings", getLocalBounds().withTrimmedLeft (22).removeFromTop (48), juce::Justification::centredLeft);
}

void SettingsPanel::resized()
{
    auto area = getLocalBounds().withTrimmedLeft (6);
    auto top = area.removeFromTop (48);
    closeButton.setBounds (top.removeFromRight (44).reduced (8, 10));
    viewport.setBounds (area.reduced (16, 0).withTrimmedBottom (8));
}
