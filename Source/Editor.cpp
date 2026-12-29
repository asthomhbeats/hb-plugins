// Pantalla comun, horizontal y plana: logo, bloques separados por lineas y caja de ayuda.
#include "Plugin.h"
#include "Times.h"

namespace hb
{
namespace
{
const juce::Colour beige (0xfff3e8d0), beigeDark (0xffcdb993), ink (0xff2a1c14);

// Texto de la caja de ayuda
juce::String helpFor (const juce::String& id)
{
    static const std::pair<const char*, const char*> texts[] = {
        { "amount",   "Cantidad de chorus que se mezcla con tu sonido." },
        { "one",      "Modo I: movimiento lento y suave. Con II a la vez: vibracion rapida." },
        { "two",      "Modo II: mas rapido que el I. Con I a la vez: vibracion rapida." },
        { "output",   "Volumen de salida." },
        { "mix",      "Seco y efecto. Al medio suenan los dos; al maximo, solo el efecto." },
        { "predelay", "Espera antes de que empiece la reverb." },
        { "decay",    "Cuanto dura la cola." },
        { "size",     "Tamano del espacio." },
        { "damping",  "Cuanto antes se apagan los agudos de la cola." },
        { "mod",      "Movimiento en la cola, para que no suene metalica." },
        { "lowcut",   "Quita graves al efecto." },
        { "highcut",  "Quita agudos al efecto." },
        { "mode",     "Tipo de espacio: cuarto, placa o sala." },
        { "colour",   "Color de la reverb: brillante, oscuro o vintage." },
        { "time",     "Tiempo entre repeticiones. Con Sync sigue el tempo." },
        { "feedback", "Cuantas veces se repite." },
        { "wow",      "Ondulacion de afinacion, como una cinta." },
        { "sync",     "Figura musical de las repeticiones, o libre." },
        { "style",    "Limpio, cinta o analogico." },
        { "pingpong", "Las repeticiones saltan de un lado al otro." } };
    for (const auto& t : texts)
        if (id == t.first)
            return t.second;
    return {};
}

juce::Font logoFont (float height)
{
   #if HB_HAS_LOGO_FONT
    static const auto face = juce::Typeface::createSystemTypefaceFor (BinaryData::logo_ttf, BinaryData::logo_ttfSize);
    return juce::Font (juce::FontOptions (face).withHeight (height));
   #else
    // Sin fonts/logo.ttf
    return juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), height,
                                          juce::Font::bold | juce::Font::italic));
   #endif
}

struct Look : juce::LookAndFeel_V4
{
    juce::Colour accent;

    explicit Look (juce::Colour a) : accent (a)
    {
        setColour (juce::Label::textColourId, beige);
        setColour (juce::Slider::textBoxTextColourId, beige);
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
            g.strokePath (p, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        arc (from, to, juce::Colours::black.withAlpha (0.3f));
        arc (from, angle, beige);

        const float body = r - 6.0f;
        g.setColour (beige);
        g.fillEllipse (c.x - body, c.y - body, 2.0f * body, 2.0f * body);
        g.setColour (ink);
        g.drawLine ({ c.getPointOnCircumference (body * 0.35f, angle),
                      c.getPointOnCircumference (body * 0.92f, angle) }, 4.0f);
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
    static constexpr int margin = 16, header = 96, heading = 26, footer = 96;

    explicit View (Processor& p) : processor (p), look (juce::Colour (spec().accent))
    {
        setLookAndFeel (&look);
        const auto& s = spec();

        for (const auto& k : s.knobs)
        {
            auto slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag,
                                                          juce::Slider::TextBoxBelow);
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 100, 18);
            slider->setDoubleClickReturnValue (true, k.def);
            slider->setComponentID (k.id);
            auto label = std::make_unique<juce::Label> (juce::String(), k.name);
            label->setJustificationType (juce::Justification::centred);
            label->setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
            label->setComponentID (k.id);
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
            box->setComponentID (m.id);
            addAndMakeVisible (*box);
            menuAttachments.push_back (std::make_unique<MenuAttachment> (p.apvts, m.id, *box));
            menus.push_back (std::move (box));
        }
        for (const auto& t : s.toggles)
        {
            auto button = std::make_unique<juce::ToggleButton> (t.name);
            button->setComponentID (t.id);
            addAndMakeVisible (*button);
            buttonAttachments.push_back (std::make_unique<ButtonAttachment> (p.apvts, t.id, *button));
            buttons.push_back (std::move (button));
        }

        // Delay al tempo: la perilla Time muestra la figura
        for (size_t i = 0; i < s.knobs.size(); ++i)
            if (juce::String (s.knobs[i].id) == "time")
                timeKnob = static_cast<int> (i);

        setSize (contentWidth(), header + heading + rowHeight() + footer);
        addMouseListener (this, true);
        sendLookAndFeelChange();   // los cuadros de valor se crean con los colores propios
        startTimerHz (20);
        timerCallback();
    }

    ~View() override
    {
        removeMouseListener (this);
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        const juce::Colour back (spec().background);
        g.fillAll (back);
        paintTitle (g);

        g.setColour (beige.withAlpha (0.85f));
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText ("By AsthomHB", 0, header - 22, getWidth(), 16, juce::Justification::centred);

        // Lineas finas: bloques lado a lado y franja inferior
        auto heading_ = [&] (const char* title, int x, int y, int w)
        {
            g.setColour (beige);
            g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
            g.drawText (title, x, y + 7, w, 16, juce::Justification::centred);
        };
        const int bottom = header + heading + rowHeight();
        g.setColour (beige.withAlpha (0.55f));
        g.fillRect (margin, header + 2, getWidth() - 2 * margin, 1);
        g.fillRect (margin, bottom + 4, getWidth() - 2 * margin, 1);

        int x = sectionsStart();
        for (size_t i = 0; i < spec().sections.size(); ++i)
        {
            const auto& section = spec().sections[i];
            const int w = static_cast<int> (section.knobs.size()) * cellWidth();
            if (i > 0)
            {
                g.setColour (beige.withAlpha (0.3f));
                g.fillRect (x, header + 12, 1, heading + rowHeight() - 16);
            }
            heading_ (section.title, x, header, w);
            x += w;
        }
        heading_ (spec().switches, margin, bottom + 4, switchesWidth());

        const auto box = juce::Rectangle<int> (margin + switchesWidth() + 12, bottom + 14,
                                               getWidth() - 2 * margin - switchesWidth() - 12, footer - 28).toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.fillRoundedRectangle (box, 6.0f);
        g.setColour (beige);
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        g.drawFittedText (help.isEmpty() ? juce::String ("Pasa el raton por un control para ver que hace.") : help,
                          box.toNearestInt().reduced (10, 4), juce::Justification::centred, 4, 1.0f);
    }

    void resized() override
    {
        const int cell = cellWidth();
        int x = sectionsStart();
        for (const auto& section : spec().sections)
            for (const auto* id : section.knobs)
            {
                const auto index = indexOf (id);
                labels[index]->setBounds (x, header + heading, cell, 18);
                sliders[index]->setBounds (x + 4, header + heading + 18, cell - 8, rowHeight() - 18);
                x += cell;
            }

        std::vector<juce::Component*> strip;
        for (auto& m : menus)   strip.push_back (m.get());
        for (auto& b : buttons) strip.push_back (b.get());
        const int y = header + heading + rowHeight() + 4 + heading + 6;
        const int w = switchesWidth() / juce::jmax (1, static_cast<int> (strip.size()));
        for (size_t i = 0; i < strip.size(); ++i)
            strip[i]->setBounds (margin + static_cast<int> (i) * w + 3, y, w - 6, 34);
    }

    void mouseEnter (const juce::MouseEvent& e) override
    {
        for (auto* c = e.eventComponent; c != nullptr && c != this; c = c->getParentComponent())
            if (c->getComponentID().isNotEmpty())
            {
                help = helpFor (c->getComponentID());
                repaint();
                return;
            }
    }

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using MenuAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    static int knobCount()   { return static_cast<int> (spec().knobs.size()); }
    // Con una o dos perillas (chorus) se muestran grandes
    static int cellWidth()   { return knobCount() <= 2 ? 170 : 88; }
    static int rowHeight()   { return knobCount() <= 2 ? 176 : 118; }
    static int contentWidth() { return juce::jmax (540, 2 * margin + knobCount() * cellWidth()); }
    int sectionsStart() const { return (getWidth() - knobCount() * cellWidth()) / 2; }

    static int switchesWidth()
    {
        const int count = static_cast<int> (spec().menus.size() + spec().toggles.size());
        return count * (spec().menus.empty() ? 70 : 112);
    }

    static size_t indexOf (const char* id)
    {
        const auto& knobs = spec().knobs;
        for (size_t i = 0; i < knobs.size(); ++i)
            if (juce::String (knobs[i].id) == id)
                return i;
        jassertfalse;
        return 0;
    }

    // Nombre en una linea, sin recortar
    void paintTitle (juce::Graphics& g)
    {
        const juce::String title (spec().title);
        const float room = static_cast<float> (getWidth() - 2 * margin - 16);
        auto font = logoFont (50.0f);
        const float wide = juce::GlyphArrangement::getStringWidth (font, title);
        if (wide > room)
            font = logoFont (50.0f * room / wide);
        g.setFont (font);
        g.setColour (juce::Colour (spec().accent));
        g.drawText (title, 3, 17, getWidth(), 58, juce::Justification::centred, false);
        g.setColour (beige);
        g.drawText (title, 0, 14, getWidth(), 58, juce::Justification::centred, false);
    }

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
    juce::String help;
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
