#pragma once
#include "PluginProcessor.h"

class ChordArchitectEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ChordArchitectEditor(ChordArchitectProcessor&);
    ~ChordArchitectEditor() override;
    void resized() override;

private:
    class Canvas;
    void timerCallback() override;
    ChordArchitectProcessor& processor;
    std::unique_ptr<Canvas> canvas;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordArchitectEditor)
};
