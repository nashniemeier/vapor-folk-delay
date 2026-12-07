#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    const std::array<std::pair<const char*, const char*>, 10> kSliderSpecs{ {
        { "mix",       "Mix" },
        { "smear",     "Smear" },
        { "feedback",  "Feedback" },
        { "delayTime", "Delay (ms)" },
        { "warp",      "Warp" },
        { "warmth",    "Warmth (Hz)" },
		{ "paulStretch", "Paul Stretch"},
		{ "stretchMix", "Stretch Mix" },
		{ "pitchSteps", "Pitch Steps" },
		{ "dryMix", "Dry Mix"  }
    } };
}

VaporFolkDelayAudioProcessorEditor::VaporFolkDelayAudioProcessorEditor(VaporFolkDelayAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    for (size_t i = 0; i < controls.size(); ++i)
    {
        auto& ctrl = controls[i];
        const auto [paramId, displayName] = kSliderSpecs[i];

        ctrl.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        ctrl.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 20);
        addAndMakeVisible(ctrl.slider);

        ctrl.label.setText(displayName, juce::dontSendNotification);
        ctrl.label.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(ctrl.label);

        ctrl.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            audioProcessor.apvts, paramId, ctrl.slider);
    }

    stereoModeLabel.setText("Stereo Mode", juce::dontSendNotification);
    stereoModeLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(stereoModeLabel);

    stereoModeBox.addItem("Mono", 1);
    stereoModeBox.addItem("Ping-Pong", 2);
    addAndMakeVisible(stereoModeBox);

    stereoModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "stereoMode", stereoModeBox);

    setSize(860, 480);
}

VaporFolkDelayAudioProcessorEditor::~VaporFolkDelayAudioProcessorEditor() = default;

void VaporFolkDelayAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff18191e));

    g.setColour(juce::Colours::white.withAlpha(0.85f));
    g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
    g.drawText("VaporFolkDelay", getLocalBounds().removeFromTop(36), juce::Justification::centred, false);
}

void VaporFolkDelayAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16);
    area.removeFromTop(24); // Space below title

    auto footer = area.removeFromBottom(34);
    stereoModeLabel.setBounds(footer.removeFromLeft(110));
    stereoModeBox.setBounds(footer.removeFromLeft(150).reduced(4, 2));

    area.removeFromBottom(10);

    constexpr int numCols = 4;
    constexpr int numRows = 3;
    const int colWidth = area.getWidth() / numCols;
    const int rowHeight = area.getHeight() / numRows;

    for (size_t i = 0; i < controls.size(); ++i)
    {
        const int col = static_cast<int>(i) % numCols;
        const int row = static_cast<int>(i) / numCols;

        auto cell = juce::Rectangle<int>(
            area.getX() + col * colWidth,
            area.getY() + row * rowHeight,
            colWidth,
            rowHeight).reduced(8);

        auto labelArea = cell.removeFromTop(22);
        controls[i].label.setBounds(labelArea);
        controls[i].slider.setBounds(cell);
    }
}