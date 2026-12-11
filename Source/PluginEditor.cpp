#include "PluginEditor.h"
#include <ChordArtwork.h>
#include <array>
#include <functional>
#include <tuple>

namespace
{
const auto ivory = juce::Colour(0xfffff5dd);
const auto lime = juce::Colour(0xffc9ff00);
using Box = juce::Rectangle<float>;

void text(juce::Graphics& g, const juce::String& value, Box area, float size,
          juce::Colour colour = ivory, juce::Justification alignment = juce::Justification::centred,
          bool italic = true)
{
    g.setColour(colour);
    g.setFont(juce::Font(juce::FontOptions("Arial", size, (italic ? juce::Font::italic : 0) | juce::Font::bold)));
    g.drawFittedText(value, area.toNearestInt(), alignment, 1, 0.62f);
}

juce::Image image(const void* data, int length) { return juce::ImageCache::getFromMemory(data, length); }

std::unique_ptr<juce::Drawable> drawing(const void* data, int length)
{
    if (const auto xml = juce::parseXML(juce::String::fromUTF8(static_cast<const char*>(data), length)))
        return juce::Drawable::createFromSVG(*xml);
    return {};
}

void draw(juce::Graphics& g, const std::unique_ptr<juce::Drawable>& picture, Box box)
{
    if (picture)
        picture->drawWithin(g, box, juce::RectanglePlacement::stretchToFit, 1.0f);
}

juce::String durationLabel(int beats)
{
    if (beats % 4 == 0)
    {
        const int bars = beats / 4;
        return juce::String(bars) + (bars == 1 ? " bar" : " bars");
    }
    return juce::String(beats) + (beats == 1 ? " beat" : " beats");
}

class ArtworkButton final : public juce::Button
{
public:
    using Paint = std::function<void(juce::Graphics&, Box)>;
    ArtworkButton(const juce::String& name, Paint callback) : juce::Button(name), painter(std::move(callback))
    {
        setWantsKeyboardFocus(true);
    }

    void paintButton(juce::Graphics& g, bool hover, bool down) override
    {
        const auto bounds = getLocalBounds().toFloat();
        painter(g, bounds);
        if (hover || down)
        {
            g.setColour(down ? juce::Colours::black.withAlpha(0.23f) : juce::Colours::white.withAlpha(0.07f));
            g.fillRoundedRectangle(bounds.reduced(2.0f), 5.0f);
        }
        if (hasKeyboardFocus(false))
        {
            g.setColour(ivory);
            g.drawRoundedRectangle(bounds.reduced(1.0f), 6.0f, 1.4f);
        }
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (dragAction && !dragStarted && event.mouseWasDraggedSinceMouseDown())
        {
            dragStarted = true;
            dragAction();
        }
        if (!dragStarted) juce::Button::mouseDrag(event);
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        dragStarted = false;
        juce::Button::mouseDown(event);
    }

    std::function<void()> dragAction;

private:
    Paint painter;
    bool dragStarted = false;
};

class DialArt final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float proportion, float start, float end, juce::Slider& slider) override
    {
        const bool large = slider.getName() == "Mood";
        const auto& socket = large ? moodSocket : smallSocket;
        const auto& cap = large ? moodCap : smallCap;
        const auto& pointer = large ? moodPointer : smallPointer;
        const auto area = Box(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height));
        const auto center = area.getCentre();
        const auto face = area.reduced(large ? 12.0f : 11.0f);
        g.drawImage(socket, area);
        const int steps = large ? 12 : slider.getName() == "Length" ? 4 : 12;
        const float radius = area.getWidth() * 0.46f;
        for (int i = 0; i < steps; ++i)
        {
            const auto theta = start + (end - start) * static_cast<float>(i) / static_cast<float>(steps - 1);
            const auto direction = juce::Point<float>(std::sin(theta), -std::cos(theta));
            g.setColour(ivory.withAlpha(0.85f));
            g.drawLine({center + direction * radius, center + direction * (radius - 3.2f)}, 0.8f);
        }
        const auto angle = start + (end - start) * proportion;
        if (slider.getName() == "Complexity" && proportion > 0.0f)
        {
            juce::Path arc;
            arc.addCentredArc(center.x, center.y, radius - 4.0f, radius - 4.0f, 0.0f, start, angle, true);
            g.setColour(lime);
            g.strokePath(arc, juce::PathStrokeType(2.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.drawImage(cap, face);
        {
            juce::Graphics::ScopedSaveState save(g);
            g.addTransform(juce::AffineTransform::rotation(angle, center.x, center.y));
            g.drawImage(pointer, face);
        }
        if (slider.hasKeyboardFocus(false))
        {
            g.setColour(ivory);
            g.drawEllipse(area.reduced(1.0f), 1.0f);
        }
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height, float position,
                          float, float, juce::Slider::SliderStyle, juce::Slider& slider) override
    {
        const auto area = Box(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height));
        const auto middle = area.getCentreY();
        g.drawImage(track, area.withHeight(21.0f).withCentre(area.getCentre()));
        g.setColour(lime);
        g.fillRoundedRectangle(area.getX() + 6.0f, middle - 2.4f,
                               std::max(0.0f, position - area.getX() - 6.0f), 4.8f, 2.4f);
        g.drawImage(fader, {position - 11.5f, middle - 11.5f, 23.0f, 23.0f});
        if (slider.hasKeyboardFocus(false))
        {
            g.setColour(ivory);
            g.drawRoundedRectangle(area.reduced(1.0f), 6.0f, 1.0f);
        }
    }

private:
    const juce::Image moodCap = image(ChordArtwork::moodcap_png, ChordArtwork::moodcap_pngSize);
    const juce::Image moodSocket = image(ChordArtwork::moodsocket_png, ChordArtwork::moodsocket_pngSize);
    const juce::Image moodPointer = image(ChordArtwork::moodpointer_png, ChordArtwork::moodpointer_pngSize);
    const juce::Image smallCap = image(ChordArtwork::smallcap_png, ChordArtwork::smallcap_pngSize);
    const juce::Image smallSocket = image(ChordArtwork::smallsocket_png, ChordArtwork::smallsocket_pngSize);
    const juce::Image smallPointer = image(ChordArtwork::smallpointer_png, ChordArtwork::smallpointer_pngSize);
    const juce::Image track = image(ChordArtwork::fadertrack_png, ChordArtwork::fadertrack_pngSize);
    const juce::Image fader = image(ChordArtwork::fadercap_png, ChordArtwork::fadercap_pngSize);
};
}

class ChordArchitectEditor::Canvas final : public juce::Component
{
public:
    explicit Canvas(ChordArchitectProcessor& engine) : processor(engine)
    {
        setSize(768, 480);
        configureSlider(mood, "Mood", {31,136,128,128}, 11, &chord::Settings::mood);
        configureSlider(tension, "Tension", {20,294,152,25}, 100, &chord::Settings::tension, true);
        configureSlider(key, "Key", {203,306,70,70}, 11, &chord::Settings::key);
        configureSlider(length, "Length", {447,306,70,70}, 3, &chord::Settings::length);
        configureSlider(complexity, "Complexity", {551,306,70,70}, 100, &chord::Settings::complexity);
        const auto presetStyle = [this](juce::Graphics& g, Box b)
        {
            draw(g, selector, b);
            text(g, ChordArchitectProcessor::presetName(state.preset) + "  v", b.reduced(4, 0), 11.2f);
        };
        auto& presets = addButton("Presets", {548,29,181,31}, presetStyle, [this] { presetMenu(); });
        presetControl = &presets;
        addButton("Previous preset", {522,29,28,31}, basic("<"), [this] { changePreset(-1); });
        addButton("Next preset", {728,29,28,31}, basic(">"), [this] { changePreset(1); });
        auto& moodMenu = addButton("Mood choices", {32,97,135,27}, [this](juce::Graphics& g, Box b) {
            drawChoice(g, b, chord::moods[static_cast<std::size_t>(state.pending.mood)]);
        }, [this] { choose("Mood", chord::moods, &chord::Settings::mood, moodChoice); });
        moodChoice = &moodMenu;
        directionControl = &addButton("Direction", {23,351,148,34}, [this](juce::Graphics& g, Box b) {
            draw(g, selector, b);
            juce::Path curve;
            const int direction = state.pending.direction;
            const float top = 7.0f, bottom = b.getHeight() - 7.0f;
            const float leftY = direction == 2 ? top : bottom;
            const float rightY = direction == 1 || direction == 5 ? top : direction == 2 ? bottom : bottom - 2.0f;
            curve.startNewSubPath(12.0f, leftY);
            curve.cubicTo(48.0f, leftY, 62.0f, direction == 3 ? bottom : top, 82.0f, top);
            curve.cubicTo(102.0f, top, 111.0f, rightY, 135.0f, rightY);
            g.setColour(lime);
            g.strokePath(curve, juce::PathStrokeType(2.0f));
        }, [this] { choose("Direction", chord::directions, &chord::Settings::direction, directionControl); });
        scaleControl = &addButton("Scale", {295,326,125,31}, [this](juce::Graphics& g, Box b) {
            drawChoice(g,b,chord::modes[static_cast<std::size_t>(state.pending.scale)]);
        }, [this] { choose("Scale", chord::modes, &chord::Settings::scale, scaleControl); });
        voicingControl = &addButton("Voicing", {646,326,110,31}, [this](juce::Graphics& g, Box b) {
            drawChoice(g,b,chord::voicings[static_cast<std::size_t>(state.pending.voicing)]);
        }, [this] { choose("Voicing", chord::voicings, &chord::Settings::voicing, voicingControl); });
        addButton("Play", {20,418,34,37}, basic(">"), [this] { processor.play(); });
        addButton("Stop", {118,418,37,37}, basic("[]"), [this] { processor.stop(); });
        addButton("Undo", {173,420,38,34}, basic("UNDO", 8.5f), [this] { processor.undo(); });
        addButton("Redo", {215,420,38,34}, basic("REDO", 8.5f), [this] { processor.redo(); });
        addButton("Generate", {267,415,124,42}, [this](juce::Graphics& g, Box b) {
            g.drawImage(generateKey, b);
            text(g, "GENERATE", b, 13.7f, juce::Colour(0xff101500));
        }, [this] { runGeneration(false); });
        addButton("Regenerate selected", {399,417,113,38}, basic("REGENERATE SELECTED", 9.0f), [this] { runGeneration(true); });
        auto& drag = addButton("MIDI Drag", {525,420,101,34}, basic("MIDI DRAG", 10.1f), [this] {
            status = "Drag this handle or use Export MIDI";
            repaint();
        });
        drag.dragAction = [this, &drag] { startDrag(drag); };
        addButton("Export MIDI", {634,418,121,37}, basic("EXPORT MIDI", 10.8f, lime), [this] { exportMidi(); });
        for (int i = 0; i < 4; ++i)
        {
            cards[static_cast<std::size_t>(i)] = &addButton("Chord slot", {}, [this,i](juce::Graphics& g, Box b) { paintCard(g,b,i); },
                [this,i] {
                    if (state.selected == firstSlot + i) editMenu(i);
                    else processor.select(firstSlot + i);
                });
            lockButtons[static_cast<std::size_t>(i)] = &addButton("Toggle lock", {}, [this,i](juce::Graphics& g, Box b) {
                const int index = firstSlot + i;
                draw(g,state.progression.slots[static_cast<std::size_t>(index)].locked ? lockGlyph : unlockGlyph,b.reduced(3.0f));
            }, [this,i] { processor.toggleLock(firstSlot + i); });
        }
        previousPage = &addButton("Previous chord page", {664,268,28,16}, basic("<"), [this] { page(-1); });
        nextPage = &addButton("Next chord page", {724,268,28,16}, basic(">"), [this] { page(1); });
        refresh();
    }

    ~Canvas() override
    {
        for (auto* slider : {&mood,&tension,&key,&length,&complexity})
            slider->setLookAndFeel(nullptr);
    }

    void refresh()
    {
        state = processor.getSession();
        firstSlot = std::clamp(firstSlot, 0, std::max(0, state.progression.count - 4));
        const auto& p = state.pending;
        mood.setValue(p.mood, juce::dontSendNotification);
        tension.setValue(p.tension, juce::dontSendNotification);
        key.setValue(p.key, juce::dontSendNotification);
        length.setValue(p.length, juce::dontSendNotification);
        complexity.setValue(p.complexity, juce::dontSendNotification);
        mood.setTitle(juce::String("Mood: ") + chord::moods[static_cast<std::size_t>(p.mood)]);
        directionControl->setTitle(juce::String("Direction: ") + chord::directions[static_cast<std::size_t>(p.direction)]);
        scaleControl->setTitle(juce::String("Scale: ") + chord::modes[static_cast<std::size_t>(p.scale)]);
        voicingControl->setTitle(juce::String("Voicing: ") + chord::voicings[static_cast<std::size_t>(p.voicing)]);
        const int visible = std::min(state.progression.count, 4);
        for (int i = 0; i < 4; ++i)
        {
            auto* cardButton = cards[static_cast<std::size_t>(i)];
            auto* lockButton = lockButtons[static_cast<std::size_t>(i)];
            cardButton->setVisible(i < visible);
            lockButton->setVisible(i < visible);
            if (i >= visible) continue;
            const auto area = cardBounds(i);
            cardButton->setBounds(area);
            const auto& slot = state.progression.slots[static_cast<std::size_t>(firstSlot + i)];
            const auto name = juce::String(chord::symbol(slot,state.progression.context.key));
            cardButton->setTitle("Chord " + juce::String(firstSlot + i + 1) + " " + name
                + (state.selected == firstSlot + i ? ", selected" : "") + ", activate selected chord to edit");
            lockButton->setBounds(area.getRight()-30,area.getBottom()-43,25,27);
            lockButton->setTitle(juce::String(slot.locked ? "Unlock " : "Lock ") + name);
        }
        previousPage->setVisible(state.progression.count > 4);
        nextPage->setVisible(state.progression.count > 4);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        g.drawImage(panel, getLocalBounds().toFloat());
        juce::Path slash;
        slash.startNewSubPath(0.0f, 10.0f); slash.lineTo(9.0f, 0.0f);
        slash.lineTo(15.0f, 0.0f); slash.lineTo(6.0f, 10.0f); slash.closeSubPath();
        g.setColour(lime);
        for (int i = 0; i < 3; ++i)
            g.fillPath(slash,juce::AffineTransform::translation(23.0f + 9.0f * static_cast<float>(i), 10.0f));
        text(g,"D.A PRODUCTION",{58,4,162,20},13.8f,ivory,juce::Justification::centredLeft);
        text(g,"CHORD",{31,22,148,33},32.0f,ivory,juce::Justification::centredLeft);
        text(g,"ARCHITECT",{177,22,245,33},32.0f,lime,juce::Justification::centredLeft);
        text(g,"MOOD",{37,78,125,18},11.7f);
        text(g,"TENSION",{24,271,80,19},11.9f,ivory,juce::Justification::centredLeft);
        text(g,juce::String(state.pending.tension) + "%",{112,271,47,19},12.5f,lime,juce::Justification::centredRight);
        text(g,"DIRECTION",{24,329,88,18},11.5f,ivory,juce::Justification::centredLeft);
        text(g,chord::directions[static_cast<std::size_t>(state.pending.direction)],{108,329,59,18},11.0f,lime,juce::Justification::centredRight);
        text(g,"KEY",{197,290,82,17},11.7f); text(g,"SCALE",{299,290,115,17},11.7f);
        text(g,"LENGTH",{431,290,101,17},11.7f); text(g,"COMPLEXITY",{537,290,96,17},11.7f);
        text(g,"VOICING",{644,290,118,17},11.7f);
        text(g,chord::keys[static_cast<std::size_t>(state.pending.key)],{214,371,46,16},12.5f,lime);
        text(g,juce::String(chord::lengths[static_cast<std::size_t>(state.pending.length)]) + " chords",{433,371,95,16},12.4f,lime);
        text(g,juce::String(state.pending.complexity)+"%",{552,371,69,16},12.4f,lime);
        const int beats = chord::totalBeats(state.progression);
        text(g,"4/4   |   "+juce::String(beats % 4 == 0 ? beats / 4 : beats)
            +(beats % 4 == 0 ? " bars" : " beats"),{620,81,124,18},11.7f,ivory,juce::Justification::centredRight);
        paintGraph(g);
        if (state.progression.count > 4)
            text(g,juce::String(firstSlot+1) + "-" + juce::String(firstSlot+4)
                + " / " + juce::String(state.progression.count),{683,269,51,14},8.8f,lime);
        text(g,processor.isPlaying() ? "Playing" : "Stopped",{53,418,65,37},11.3f);
        const auto& p = state.pending;
        const auto& committed = state.progression.context;
        const bool pending = std::tie(p.mood,p.tension,p.direction,p.key,p.scale,p.length,p.complexity,p.voicing)
            != std::tie(committed.mood,committed.tension,committed.direction,committed.key,committed.scale,committed.length,committed.complexity,committed.voicing);
        const juce::String line = status.isNotEmpty() ? status : pending ? "Pending settings - press Generate to apply" : "";
        if (line.isNotEmpty())
            text(g,line,{200,390,550,19},10.8f,lime,juce::Justification::centredRight);
    }

private:
    template <std::size_t Size>
    void choose(const char*, const std::array<const char*,Size>& options, int chord::Settings::* member, juce::Component* target)
    {
        juce::PopupMenu menu;
        for (std::size_t i = 0; i < Size; ++i)
            menu.addItem(static_cast<int>(i)+1, options[i], true, static_cast<int>(i) == state.pending.*member);
        const juce::Component::SafePointer<Canvas> self(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target), [self,member](int result) {
            if (self && result > 0) self->change(member,result-1);
        });
    }

    void configureSlider(juce::Slider& slider, const char* name, juce::Rectangle<int> bounds,
                         int max, int chord::Settings::* member, bool linear = false)
    {
        slider.setName(name);
        slider.setSliderStyle(linear ? juce::Slider::LinearHorizontal : juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange(0.0, static_cast<double>(max), 1.0);
        slider.setRotaryParameters(juce::MathConstants<float>::pi * (2.0f - 132.0f/180.0f),
            juce::MathConstants<float>::pi * (2.0f + 132.0f/180.0f), true);
        slider.setLookAndFeel(&dialArt);
        slider.setBounds(bounds);
        slider.setWantsKeyboardFocus(true);
        slider.onValueChange = [this,&slider,member] { change(member, static_cast<int>(slider.getValue())); };
        addAndMakeVisible(slider);
    }

    void change(int chord::Settings::* member, int value)
    {
        auto pending = processor.getSession().pending;
        pending.*member = value;
        processor.setPending(pending);
        status.clear();
        refresh();
    }

    ArtworkButton& addButton(const juce::String& name, juce::Rectangle<int> bounds,
                             ArtworkButton::Paint painter, std::function<void()> click)
    {
        auto button = std::make_unique<ArtworkButton>(name,std::move(painter));
        auto& result = *button;
        result.setBounds(bounds);
        result.onClick = std::move(click);
        addAndMakeVisible(result);
        buttons.push_back(std::move(button));
        return result;
    }

    ArtworkButton::Paint basic(juce::String label, float size = 14.0f, juce::Colour colour = ivory)
    {
        return [this,label,size,colour](juce::Graphics& g, Box b) {
            draw(g,action,b);
            if (colour == lime)
            {
                g.setColour(lime);
                g.drawRoundedRectangle(b.reduced(1.0f), 8.0f, 1.1f);
            }
            text(g,label,b.reduced(5,0),size,colour);
        };
    }

    void drawChoice(juce::Graphics& g, Box b, const juce::String& choice)
    {
        draw(g,selector,b);
        text(g,choice + "  v",b.reduced(7,0),12.1f);
    }

    juce::Rectangle<int> cardBounds(int index) const
    {
        const int count = std::min(state.progression.count,4);
        int width = (574 - (count-1)*4) / count;
        return {181+index*(width+4),165,width,101};
    }

    void paintCard(juce::Graphics& g, Box b, int visibleIndex)
    {
        const int index = firstSlot + visibleIndex;
        const auto& slot = state.progression.slots[static_cast<std::size_t>(index)];
        draw(g,card,b);
        if (state.selected == index)
        {
            g.setColour(lime);
            g.drawRoundedRectangle(b.reduced(1.0f),9.0f,1.8f);
        }
        if (processor.getPlayingSlot() == index)
        {
            g.setColour(ivory);
            g.fillRect(b.getX()+5.0f,b.getY()+3.0f,b.getWidth()-10.0f,2.0f);
        }
        text(g,juce::String(index+1),{6,4,21,19},13.4f,ivory,juce::Justification::centred,false);
        const auto symbol = chord::symbol(slot,state.progression.context.key);
        text(g,juce::String(symbol),{28,8,b.getWidth()-38,32},25.1f,ivory,juce::Justification::centredLeft);
        constexpr const char* roman[] { "I","II","III","IV","V","VI","VII" };
        juce::String function(roman[slot.degree]);
        if (chord::hasInterval(slot,3)) function = function.toLowerCase();
        if (symbol.find("maj9") != std::string::npos) function += "maj9";
        else if (symbol.find("maj7") != std::string::npos) function += "maj7";
        else if (chord::hasInterval(slot,10)) function += chord::hasInterval(slot,2) ? "9" : "7";
        text(g,function,{34,35,b.getWidth()-44,23},12.4f,ivory,juce::Justification::centredLeft);
        g.setColour(ivory.withAlpha(0.38f));
        g.drawHorizontalLine(55,10.0f,b.getWidth()-10.0f);
        text(g,durationLabel(slot.beats),{13,57,b.getWidth()-45,18},11.5f,ivory,juce::Justification::centredLeft);
        text(g,chord::notesText(slot,state.progression.context.key),{13,76,b.getWidth()-42,20},10.4f,ivory,juce::Justification::centredLeft);
    }

    void paintGraph(juce::Graphics& g)
    {
        text(g,"Estimated tension",{208,93,164,18},11.0f,ivory,juce::Justification::centredLeft);
        const int visible = std::min(state.progression.count,4);
        juce::Path curve;
        juce::Point<float> previous;
        for (int i = 0; i < visible; ++i)
        {
            const auto x = static_cast<float>(cardBounds(i).getCentreX());
            const auto& slot = state.progression.slots[static_cast<std::size_t>(firstSlot+i)];
            const float y = 157.0f - 48.0f * chord::estimate(slot);
            if (i == 0) { curve.startNewSubPath(183.0f,y); curve.lineTo(x,y); }
            else
            {
                const float midpoint = (previous.x+x)*0.5f;
                curve.cubicTo(midpoint,previous.y,midpoint,y,x,y);
            }
            previous = {x,y};
        }
        curve.lineTo(754.0f,previous.y);
        g.setColour(lime.withAlpha(0.22f));
        g.strokePath(curve,juce::PathStrokeType(5.5f,juce::PathStrokeType::curved));
        g.setColour(lime);
        g.strokePath(curve,juce::PathStrokeType(1.45f,juce::PathStrokeType::curved));
    }

    void page(int direction)
    {
        firstSlot = std::clamp(firstSlot + direction * 4,0,std::max(0,state.progression.count-4));
        refresh();
    }

    void runGeneration(bool selectionOnly)
    {
        status = processor.generate(selectionOnly) ? "Progression ready" :
            "Protected chord - unlock it before replacing or removing it";
        refresh();
    }

    void editMenu(int visible)
    {
        const int index = firstSlot + visible;
        const bool locked = state.progression.slots[static_cast<std::size_t>(index)].locked;
        juce::PopupMenu menu;
        menu.addItem(1,"Audition chord");
        menu.addItem(2,"Next inversion",!locked);
        menu.addItem(3,"Duration - 1 beat",!locked);
        menu.addItem(4,"Duration - 2 beats",!locked);
        menu.addItem(5,"Duration - 1 bar",!locked);
        menu.addItem(6,"Duration - 2 bars",!locked);
        const juce::Component::SafePointer<Canvas> self(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(cards[static_cast<std::size_t>(visible)]), [self,index](int actionId) {
            if (!self || actionId == 0) return;
            if (actionId == 1) self->processor.play(index);
            else if (actionId == 2) self->processor.editSlot(index,true,0);
            else
            {
                constexpr int durations[]{1,2,4,8};
                self->processor.editSlot(index,false,durations[actionId-3]);
            }
            self->refresh();
        });
    }

    void changePreset(int change)
    {
        processor.setPreset((state.preset + change + ChordArchitectProcessor::presetCount()) % ChordArchitectProcessor::presetCount());
        status.clear();
        refresh();
    }

    void presetMenu()
    {
        juce::PopupMenu menu;
        for (int start = 0; start < ChordArchitectProcessor::presetCount(); start += 5)
        {
            juce::PopupMenu family;
            for (int i = start; i < start+5; ++i)
                family.addItem(i+1,ChordArchitectProcessor::presetName(i),true,i == state.preset);
            menu.addSubMenu(ChordArchitectProcessor::presetName(start),family);
        }
        menu.addSeparator();
        menu.addItem(101,"Save user preset...");
        menu.addItem(102,"Open user preset...");
        const juce::Component::SafePointer<Canvas> self(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presetControl),[self](int id) {
            if (!self || id == 0) return;
            if (id > 100) self->userPreset(id == 101);
            else { self->processor.setPreset(id-1); self->status.clear(); self->refresh(); }
        });
    }

    void userPreset(bool saveFile)
    {
        fileChooser = std::make_unique<juce::FileChooser>(saveFile ? "Save user preset" : "Open user preset",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("CHORD ARCHITECT.chordpreset"),
            "*.chordpreset");
        const auto flags = saveFile ?
            juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting :
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        const juce::Component::SafePointer<Canvas> self(this);
        fileChooser->launchAsync(flags,[self,saveFile](const juce::FileChooser& chooser) {
            if (!self || chooser.getResult() == juce::File()) return;
            const auto file = chooser.getResult().withFileExtension(".chordpreset");
            juce::MemoryBlock data;
            bool success = false;
            if (saveFile)
            {
                self->processor.getStateInformation(data);
                success = file.replaceWithData(data.getData(),data.getSize());
            }
            else if (file.getSize() > 0 && file.getSize() < 1024*1024 && file.loadFileAsData(data))
            {
                success = self->processor.restoreState(data.getData(),static_cast<int>(data.getSize()));
            }
            self->status = success ? (saveFile ? "User preset saved" : "User preset loaded") : "User preset file unavailable";
            self->refresh();
        });
    }

    void exportMidi()
    {
        const auto progression = state.progression;
        fileChooser = std::make_unique<juce::FileChooser>("Export MIDI",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("CHORD ARCHITECT.mid"), "*.mid");
        const juce::Component::SafePointer<Canvas> self(this);
        fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::warnAboutOverwriting,[self,progression](const juce::FileChooser& chooser) {
                if (!self || chooser.getResult() == juce::File()) return;
                self->status = ChordArchitectProcessor::exportMidi(chooser.getResult().withFileExtension(".mid"),progression)
                    ? "MIDI file exported" : "Export failed";
                self->repaint();
            });
    }

    void startDrag(ArtworkButton& source)
    {
        const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("D.A PRODUCTION MIDI");
        const auto file = dir.getNonexistentChildFile("Chord Architect", ".mid");
        if (dir.createDirectory().wasOk() && processor.exportMidi(file)
            && juce::DragAndDropContainer::performExternalDragDropOfFiles({file.getFullPathName()},false,&source))
            status = "MIDI drag started";
        else
            status = "Drag unavailable - use Export MIDI";
        repaint();
    }

    ChordArchitectProcessor& processor;
    ChordArchitectProcessor::Session state;
    DialArt dialArt;
    juce::Slider mood,tension,key,length,complexity;
    const juce::Image panel = image(ChordArtwork::panel_png,ChordArtwork::panel_pngSize);
    const juce::Image generateKey = image(ChordArtwork::generatekey_png,ChordArtwork::generatekey_pngSize);
    const std::unique_ptr<juce::Drawable> selector = drawing(ChordArtwork::selector_svg,ChordArtwork::selector_svgSize);
    const std::unique_ptr<juce::Drawable> card = drawing(ChordArtwork::card_svg,ChordArtwork::card_svgSize);
    const std::unique_ptr<juce::Drawable> action = drawing(ChordArtwork::action_svg,ChordArtwork::action_svgSize);
    const std::unique_ptr<juce::Drawable> lockGlyph = drawing(ChordArtwork::lock_svg,ChordArtwork::lock_svgSize);
    const std::unique_ptr<juce::Drawable> unlockGlyph = drawing(ChordArtwork::unlock_svg,ChordArtwork::unlock_svgSize);
    std::vector<std::unique_ptr<ArtworkButton>> buttons;
    std::array<ArtworkButton*,4> cards {},lockButtons {};
    ArtworkButton *presetControl = nullptr, *moodChoice = nullptr, *directionControl = nullptr,
        *scaleControl = nullptr, *voicingControl = nullptr, *previousPage = nullptr, *nextPage = nullptr;
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::String status;
    int firstSlot = 0;
};

ChordArchitectEditor::ChordArchitectEditor(ChordArchitectProcessor& engine)
    : AudioProcessorEditor(engine), processor(engine), canvas(std::make_unique<Canvas>(processor))
{
    addAndMakeVisible(*canvas);
    setResizable(true,true);
    setResizeLimits(640,400,1600,1000);
    if (auto* constrainer = getConstrainer()) constrainer->setFixedAspectRatio(1.6);
    setSize(960,600);
    startTimerHz(24);
}

ChordArchitectEditor::~ChordArchitectEditor() { stopTimer(); }

void ChordArchitectEditor::resized()
{
    const float scale = std::min(static_cast<float>(getWidth())/768.0f,static_cast<float>(getHeight())/480.0f);
    canvas->setTransform(juce::AffineTransform::scale(scale).translated(
        (static_cast<float>(getWidth())-768.0f*scale)*0.5f,
        (static_cast<float>(getHeight())-480.0f*scale)*0.5f));
}

void ChordArchitectEditor::timerCallback() { canvas->refresh(); }
