#pragma once
#include "Composition.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <mutex>
#include <vector>

class ChordArchitectProcessor final : public juce::AudioProcessor
{
public:
    struct Session
    {
        chord::Progression progression = chord::initial();
        chord::Settings pending;
        int selected = 1;
        int preset = 0;
    };

    ChordArchitectProcessor();
    const juce::String getName() const override { return "CHORD ARCHITECT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return JucePlugin_IsMidiEffect != 0; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    bool restoreState(const void*, int);

    Session getSession() const;
    void setPending(chord::Settings);
    void select(int slot);
    bool generate(bool selectedOnly);
    void toggleLock(int slot);
    void editSlot(int slot, bool inversion, int beats);
    void undo();
    void redo();
    void setPreset(int index);
    static int presetCount() { return 50; }
    static juce::String presetName(int index);
    void play(int slot = -1);
    void stop();
    int getPlayingSlot() const { return playingSlot.load(); }
    bool isPlaying() const { return playRequest.load() != 0; }
    bool exportMidi(const juce::File&) const;
    static bool exportMidi(const juce::File&, const chord::Progression&);

private:
    using PackedSlots = std::array<std::uint64_t, chord::maxSlots>;
    void publish();
    void remember();
    void changeNoteState(int, juce::MidiBuffer&, int);
    void renderAudition(juce::AudioBuffer<float>&, int, int);
    bool readSnapshot();
    static juce::ValueTree encodeSettings(const juce::Identifier&, const chord::Settings&);
    static chord::Settings decodeSettings(const juce::ValueTree&);

    mutable std::mutex sessionMutex;
    Session session;
    std::vector<Session> undoStack, redoStack;
    std::array<std::atomic<std::uint64_t>, chord::maxSlots> publishedSlots {};
    std::atomic<unsigned> publishedSequence { 0 };
    std::atomic<int> publishedCount { 0 };
    std::atomic<int> playRequest { 0 }, playingSlot { -1 };
    std::atomic<unsigned> transportSequence { 0 };
    PackedSlots audioSlots {};
    unsigned audioRevision = 0, audioTransport = 0;
    int audioCount = 0, activeSlot = -1;
    std::array<int, chord::maxNotes> sounding {};
    std::array<double, chord::maxNotes> phases {}, phaseSteps {};
    int soundingCount = 0;
    double sampleRateHz = 44100.0, localBeat = 0.0, envelope = 0.0;
    bool followedHost = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordArchitectProcessor)
};
