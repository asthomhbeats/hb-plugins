// Pantalla comun: logo, perillas y botones beige sobre el color de cada plugin.
#include "Plugin.h"
#include "Times.h"

namespace hb
{
namespace
{
const juce::Colour beige (0xfff3e8d0), beigeDark (0xffcdb993), ink (0xff33241b);

juce::Font logoFont (float height)
{
   #if HB_HAS_LOGO_FONT
    static const auto face = juce::Typeface::createSystemTypefaceFor (BinaryData::logo_ttf, BinaryData::logo_ttfSize);
    return juce::Font (juce::FontOptions (face).withHeight (height));
   #else
    // Provisional hasta tener el archivo de Early Quake
    return juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), height,
                                          juce::Font::bold | juce::Font::italic));
   #endif
}

struct Look : juce::LookAndFeel_V4
{
    juce::Colour accent;

    explicit Look (juce::Colour a) : accent (a)
    {
        setColour (juce::Label::textColourId, ink);
        setColour (juce::Slider::textBoxTextColourId, ink);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::ComboBox::backgroundColourId, beige);
        setColour (juce::ComboBox::textColourId, ink);
        setColour (juce::ComboBox::arrowColourId, ink);
        setColour (juce::ComboBox::outlineColourId, beigeDark);
        setColour (juce::PopupMenu::backgroundColourId, beige);
        setColour (juce::PopupMenu::textColourId, ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, beigeDark);
        setColour (juce::PopupMenu::highlightedTextColourId, ink);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float from, float to, juce::Slider&) override
    {
        const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
        const auto c = area.getCentre();
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.0f;
        const float angle = from + pos * (to - from);

        auto arc = [&] (float a, float b, juce::Colour colour)
        {
            juce::Path p;
            p.addCentredArc (c.x, c.y, r, r, 0.0f, a, b, true);
            g.setColour (colour);
            g.strokePath (p, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        arc (from, to, ink.withAlpha (0.2f));
        arc (from, angle, beige);

        const float body = r - 8.0f;
        g.setColour (beige);
        g.fillEllipse (c.x - body, c.y - body, 2.0f * body, 2.0f * body);
        g.setColour (ink.withAlpha (0.55f));
        g.drawEllipse (c.x - body, c.y - body, 2.0f * body, 2.0f * body, 1.5f);
        g.setColour (ink);
        g.drawLine ({ c.getPointOnCircumference (body * 0.35f, angle),
                      c.getPointOnCircumference (body * 0.9f, angle) }, 3.0f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        const auto area = b.getLocalBounds().toFloat().reduced (1.5f);
        const bool on = b.getToggleState();
        g.setColour (on ? ink : beige);
        g.fillRoundedRectangle (area, 6.0f);
        g.setColour (on ? ink : beigeDark);
        g.drawRoundedRectangle (area, 6.0f, 1.5f);
        g.setColour (on ? beige : ink);
        g.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }
};

// Contenido a tamano de diseno; la ventana lo escala entero
class View : public juce::Component, private juce::Timer
{
public:
    static constexpr int cell = 108, row = 126, top = 96, margin = 20;

    explicit View (Processor& p) : processor (p), look (juce::Colour (spec().accent))
    {
        setLookAndFeel (&look);
        const auto& s = spec();

        for (const auto& k : s.knobs)
        {
            auto slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag,
                                                          juce::Slider::TextBoxBelow);
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 100, 20);
            slider->setDoubleClickReturnValue (true, k.def);
            auto label = std::make_unique<juce::Label> (juce::String(), k.name);
            label->setJustificationType (juce::Justification::centred);
            label->setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
            addAndMakeVisible (*slider);
            addAndMakeVisible (*label);
            sliderAttachments.push_back (std::make_unique<SliderAttachment> (p.apvts, k.id, *slider));
            sliders.push_back (std::move (slider));
            labels.push_back (std::move (label));
        }
        for (const auto& m : s.menus)
        {
            auto box = std::make_unique<juce::ComboBox>();
            box->addItemList (m.items, 1);
            addAndMakeVisible (*box);
            menuAttachments.push_back (std::make_unique<MenuAttachment> (p.apvts, m.id, *box));
            menus.push_back (std::move (box));
        }
        for (const auto& t : s.toggles)
        {
            auto button = std::make_unique<juce::ToggleButton> (t.name);
            addAndMakeVisible (*button);
            buttonAttachments.push_back (std::make_unique<ButtonAttachment> (p.apvts, t.id, *button));
            buttons.push_back (std::move (button));
        }

        // Delay al tempo: la perilla Time muestra la figura
        for (size_t i = 0; i < s.knobs.size(); ++i)
            if (juce::String (s.knobs[i].id) == "time")
                timeKnob = static_cast<int> (i);

        const int rows = (static_cast<int> (s.knobs.size()) + s.columns - 1) / s.columns;
        const int controls = static_cast<int> (s.menus.size() + s.toggles.size());
        setSize (juce::jmax (420, 2 * margin + s.columns * cell), top + rows * row + (controls > 0 ? 62 : 0) + 8);
        sendLookAndFeelChange();   // los cuadros de valor se crean con los colores propios
        startTimerHz (20);
        timerCallback();
    }

    ~View() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (spec().background));
        g.setColour (beige);
        auto font = logoFont (46.0f);
        const float wide = juce::GlyphArrangement::getStringWidth (font, spec().title);
        const float room = static_cast<float> (getWidth() - 2 * margin - 8);
        if (wide > room)   // nombres largos: letra mas pequena, sin recortar
            font = logoFont (46.0f * room / wide);
        g.setFont (font);
        g.drawFittedText (spec().title, margin, 8, getWidth() - 2 * margin, 52, juce::Justification::centred, 1, 1.0f);
        g.setColour (ink);
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText ("By AsthomHB", margin, 60, getWidth() - 2 * margin, 18, juce::Justification::centred);
    }

    void resized() override
    {
        const int columns = spec().columns, total = static_cast<int> (sliders.size());
        for (int i = 0; i < total; ++i)
        {
            const int r = i / columns;
            const int inRow = juce::jmin (columns, total - r * columns);   // la ultima fila va centrada
            const int x = (getWidth() - inRow * cell) / 2 + (i % columns) * cell;
            labels[static_cast<size_t> (i)]->setBounds (x, top + r * row, cell, 20);
            sliders[static_cast<size_t> (i)]->setBounds (x + 4, top + r * row + 20, cell - 8, 104);
        }

        std::vector<juce::Component*> strip;
        for (auto& m : menus)   strip.push_back (m.get());
        for (auto& b : buttons) strip.push_back (b.get());
        const int count = static_cast<int> (strip.size());
        if (count == 0)
            return;
        const int width = juce::jmin (132, (getWidth() - 2 * margin) / count);
        int x = (getWidth() - count * width) / 2;
        for (auto* c : strip)
        {
            c->setBounds (x + 4, getHeight() - 52, width - 8, 34);
            x += width;
        }
    }

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using MenuAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override
    {
        if (timeKnob < 0 || menus.empty())
            return;
        const int sync = menus[0]->getSelectedItemIndex();   // el primer menu del delay es Sync
        if (sync == shownSync)
            return;
        shownSync = sync;
        auto& slider = *sliders[static_cast<size_t> (timeKnob)];
        const auto unsynced = processor.apvts.getParameter ("time");
        slider.setEnabled (sync <= 0);
        slider.textFromValueFunction = [sync, unsynced] (double v)
        {
            return sync > 0 ? delayNames()[sync]
                            : unsynced->getText (unsynced->convertTo0to1 (static_cast<float> (v)), 16);
        };
        slider.updateText();
    }

    Processor& processor;
    Look look;
    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<std::unique_ptr<juce::ComboBox>> menus;
    std::vector<std::unique_ptr<juce::ToggleButton>> buttons;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<MenuAttachment>> menuAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    int timeKnob = -1, shownSync = -1;
};

class Editor final : public juce::AudioProcessorEditor
{
public:
    explicit Editor (Processor& p) : AudioProcessorEditor (p), view (p)
    {
        addAndMakeVisible (view);
        const int w = view.getWidth(), h = view.getHeight();
        setResizable (true, true);
        setResizeLimits (w / 2, h / 2, w * 2, h * 2);
        getConstrainer()->setFixedAspectRatio (static_cast<double> (w) / h);
        setSize (w, h);
    }

    void resized() override
    {
        view.setTransform (juce::AffineTransform::scale (static_cast<float> (getWidth()) / static_cast<float> (view.getWidth())));
    }

private:
    View view;
};
} // namespace

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace hb

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new hb::Processor(); }
