#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
	const std::array<std::pair<const char*, const char*>, 13> kSliderSpecs{ {
		{ "delayTime",     "Delay Time (ms)" },
		{ "feedback",      "Feedback" },
		{ "warp",          "Warp Depth" },
		{ "warpRate",      "LFO Rate (Hz)" },
		{ "warmth",        "Warmth (Hz)" },
		{ "smear",         "Smear" },
		{ "grainSize",     "Grain Size (ms)" },
		{ "grainDensity",  "Density" },
		{ "timeRate",      "Time Flow" },
		{ "textureJitter", "Scatter" },
		{ "mix",           "Wet Mix" },
		{ "dryMix",        "Dry Level" },
		{ "pitchSteps",    "Pitch Shift" }
	} };

	const juce::Colour backgroundColour(0xff171326);
	const juce::Colour panelColour(0xff211b38);
	const juce::Colour accentColour(0xfff06ac8);
	const juce::Colour secondaryAccentColour(0xff65e6dc);
	const juce::Colour textColour(0xfff4eaff);
	const juce::Colour mutedTextColour(0xffc2b5d8);
}

VaporFolkDelayAudioProcessorEditor::VaporFolkDelayAudioProcessorEditor(VaporFolkDelayAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    for (size_t i = 0; i < controls.size(); ++i)
    {
        auto& ctrl = controls[i];
        const auto [paramId, displayName] = kSliderSpecs[i];

        ctrl.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        ctrl.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 18);
        ctrl.slider.setColour(juce::Slider::rotarySliderFillColourId, accentColour);
        ctrl.slider.setColour(juce::Slider::rotarySliderOutlineColourId, panelColour.brighter(0.6f));
        ctrl.slider.setColour(juce::Slider::thumbColourId, secondaryAccentColour);
        ctrl.slider.setColour(juce::Slider::textBoxTextColourId, textColour);
        ctrl.slider.setColour(juce::Slider::textBoxBackgroundColourId, backgroundColour.brighter(0.15f));
        ctrl.slider.setColour(juce::Slider::textBoxOutlineColourId, secondaryAccentColour.withAlpha(0.45f));
        addAndMakeVisible(ctrl.slider);

        ctrl.label.setText(displayName, juce::dontSendNotification);
        ctrl.label.setJustificationType(juce::Justification::centred);
        ctrl.label.setColour(juce::Label::textColourId, mutedTextColour);
        ctrl.label.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        addAndMakeVisible(ctrl.label);

        ctrl.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            audioProcessor.apvts, paramId, ctrl.slider);
    }

    const std::array<std::pair<juce::GroupComponent*, const char*>, 4> groups {{
        { &delayGroup, "DELAY / ECHO" },
        { &warpGroup, "TAPE WARP + TONE" },
        { &grainGroup, "GRANULAR TEXTURE" },
        { &outputGroup, "OUTPUT" }
    }};
    for (const auto& [group, title] : groups)
    {
        group->setText(title);
        group->setTextLabelPosition(juce::Justification::centredTop);
        group->setColour(juce::GroupComponent::outlineColourId, accentColour.withAlpha(0.8f));
        group->setColour(juce::GroupComponent::textColourId, secondaryAccentColour);
        addAndMakeVisible(*group);
        group->toBack();
    }

    stereoModeLabel.setText("Stereo Mode", juce::dontSendNotification);
    stereoModeLabel.setJustificationType(juce::Justification::centred);
    stereoModeLabel.setColour(juce::Label::textColourId, mutedTextColour);
    stereoModeLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    addAndMakeVisible(stereoModeLabel);
    stereoModeBox.addItem("Mono", 1);
    stereoModeBox.addItem("Stereo", 2);
    stereoModeBox.addItem("Ping-Pong", 3);
    addAndMakeVisible(stereoModeBox);
    stereoModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "stereoMode", stereoModeBox);

    warpLfoTypeLabel.setText("LFO Shape", juce::dontSendNotification);
    warpLfoTypeLabel.setJustificationType(juce::Justification::centred);
    warpLfoTypeLabel.setColour(juce::Label::textColourId, mutedTextColour);
    warpLfoTypeLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    addAndMakeVisible(warpLfoTypeLabel);
    warpLfoTypeBox.addItem("Triangle", 1);
    warpLfoTypeBox.addItem("Saw", 2);
    warpLfoTypeBox.addItem("Square", 3);
    warpLfoTypeBox.addItem("Random Sine", 4);
    warpLfoTypeBox.addItem("Random Square", 5);
    addAndMakeVisible(warpLfoTypeBox);
    warpLfoTypeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "warpLfoType", warpLfoTypeBox);

    for (auto* combo : { &stereoModeBox, &warpLfoTypeBox })
    {
        combo->setColour(juce::ComboBox::backgroundColourId, backgroundColour.brighter(0.15f));
        combo->setColour(juce::ComboBox::textColourId, textColour);
        combo->setColour(juce::ComboBox::outlineColourId, secondaryAccentColour.withAlpha(0.6f));
        combo->setColour(juce::ComboBox::arrowColourId, secondaryAccentColour);
    }

    setSize(980, 700);
}

VaporFolkDelayAudioProcessorEditor::~VaporFolkDelayAudioProcessorEditor() = default;

void VaporFolkDelayAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(backgroundColour);
    g.setColour(juce::Colour(0xff31244a));
    for (int x = 0; x < getWidth(); x += 28)
        g.drawVerticalLine(x, 58.0f, static_cast<float> (getHeight()));
    for (int y = 58; y < getHeight(); y += 28)
        g.drawHorizontalLine(y, 0.0f, static_cast<float> (getWidth()));

    g.setColour(textColour);
    g.setFont(juce::FontOptions(25.0f, juce::Font::bold));
    g.drawText("VAPOR / FOLK", 18, 8, getWidth() - 36, 32, juce::Justification::centred);
    g.setColour(accentColour);
    g.fillRect(getWidth() / 2 - 100, 44, 200, 2);
    g.setColour(mutedTextColour);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("TAPE ECHO  -  GRANULAR DREAM MACHINE", 18, 48, getWidth() - 36, 16, juce::Justification::centred);

    for (auto* group : { &delayGroup, &warpGroup, &grainGroup, &outputGroup })
    {
        g.setColour(panelColour.withAlpha(0.92f));
        g.fillRoundedRectangle(group->getBounds().toFloat().reduced(1.0f), 8.0f);
        g.setColour(accentColour.withAlpha(0.16f));
        g.drawRoundedRectangle(group->getBounds().toFloat().reduced(1.0f), 8.0f, 1.0f);
    }
}

void VaporFolkDelayAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(18);
    area.removeFromTop(68);
    constexpr int gap = 12;
    const int panelWidth = (area.getWidth() - gap) / 2;
    const int panelHeight = (area.getHeight() - gap) / 2;

    delayGroup.setBounds(area.getX(), area.getY(), panelWidth, panelHeight);
    warpGroup.setBounds(area.getX() + panelWidth + gap, area.getY(), panelWidth, panelHeight);
    grainGroup.setBounds(area.getX(), area.getY() + panelHeight + gap, panelWidth, panelHeight);
    outputGroup.setBounds(area.getX() + panelWidth + gap, area.getY() + panelHeight + gap, panelWidth, panelHeight);

    auto setControl = [this](size_t index, juce::Rectangle<int> cell)
    {
        controls[index].label.setBounds(cell.removeFromTop(19));
        controls[index].slider.setBounds(cell.reduced(2, 0));
    };
    auto threeColumnCell = [](juce::Rectangle<int> content, int index, int row, int rows)
    {
        const int colWidth = content.getWidth() / 3;
        const int rowHeight = content.getHeight() / rows;
        return juce::Rectangle<int>(content.getX() + index * colWidth, content.getY() + row * rowHeight,
                                    colWidth, rowHeight).reduced(3);
    };

    auto delayContent = delayGroup.getBounds().reduced(12, 30);
    const int delayColWidth = delayContent.getWidth() / 3;
    setControl(0, delayContent.removeFromLeft(delayColWidth).reduced(3));
    setControl(1, delayContent.removeFromLeft(delayColWidth).reduced(3));
    stereoModeLabel.setBounds(delayContent.removeFromTop(19).reduced(3, 0));
    stereoModeBox.setBounds(delayContent.reduced(5, 28));

    auto warpContent = warpGroup.getBounds().reduced(10, 30);
    const int warpColWidth = warpContent.getWidth() / 4;
    for (int i = 0; i < 3; ++i)
        setControl(static_cast<size_t> (2 + i), warpContent.removeFromLeft(warpColWidth).reduced(2));
    warpLfoTypeLabel.setBounds(warpContent.removeFromTop(19).reduced(2, 0));
    warpLfoTypeBox.setBounds(warpContent.reduced(4, 28));

    auto grainContent = grainGroup.getBounds().reduced(10, 30);
    for (int i = 0; i < 3; ++i)
        setControl(static_cast<size_t> (5 + i), threeColumnCell(grainContent, i, 0, 2));
    for (int i = 0; i < 2; ++i)
        setControl(static_cast<size_t> (8 + i), threeColumnCell(grainContent, i, 1, 2));

    auto outputContent = outputGroup.getBounds().reduced(10, 30);
    const int outputColWidth = outputContent.getWidth() / 3;
    for (int i = 0; i < 3; ++i)
        setControl(static_cast<size_t> (10 + i), outputContent.removeFromLeft(outputColWidth).reduced(3));
}