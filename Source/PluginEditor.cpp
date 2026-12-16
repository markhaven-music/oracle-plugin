#include "PluginEditor.h"
#include <cmath>

using namespace juce;
using namespace OracleColours;

static FontOptions uiFont(float height,int flags=Font::plain)
{
   #if JUCE_MAC
    return FontOptions("Avenir Next", flags==Font::bold ? "Demi Bold" : "Medium",height*1.13f);
   #elif JUCE_WINDOWS
    return FontOptions(flags==Font::bold ? "Segoe UI Semibold" : "Segoe UI",height,Font::plain);
   #else
    return FontOptions(height,flags);
   #endif
}

// ───────────────────────────── look ─────────────────────────────
OracleLookAndFeel::OracleLookAndFeel()
{
    setColourScheme ({ bg, panel, panel, line, text, gold, Colours::black, panel, text });
    setColour (TextButton::buttonColourId, panel);
    setColour (TextButton::buttonOnColourId, gold);
    setColour (TextButton::textColourOffId, text);
    setColour (TextButton::textColourOnId, Colour(0xfff8e7b2));
    setColour (ComboBox::backgroundColourId, panel);
    setColour (ComboBox::outlineColourId, line);
    setColour (ComboBox::textColourId, text);
    setColour (ComboBox::arrowColourId, dim);
    setColour (PopupMenu::backgroundColourId, panel);
    setColour (PopupMenu::highlightedBackgroundColourId, gold);
    setColour (PopupMenu::highlightedTextColourId, Colours::black);
    setColour (PopupMenu::headerTextColourId, dim);
    setColour (TextEditor::backgroundColourId, panel);
    setColour (TextEditor::outlineColourId, line);
    setColour (TextEditor::focusedOutlineColourId, gold);
    setColour (TextEditor::textColourId, text);
    setColour (CaretComponent::caretColourId, gold);
    setColour (Slider::thumbColourId, gold);
    setColour (Slider::trackColourId, gold.withAlpha (0.55f));
    setColour (Slider::backgroundColourId, line);
    setColour (Slider::textBoxTextColourId, text);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (ListBox::backgroundColourId, Colours::transparentBlack);
    setColour (ScrollBar::thumbColourId, line.brighter (0.3f));
    setColour (Label::textColourId, text);
}

namespace
{
    bool isTab(const Button& b)
    {
        const auto& id=b.getComponentID();
        return id=="midiDeck" || id=="kitDeck" || id=="syncDaw" || id=="original" || id=="gm" || id=="sections" || id=="stems" || b.getProperties().contains("feeling");
    }

    // Only the transport and kit stepper have raised surfaces.
    void keycap(Graphics& g,Rectangle<float> r,bool hot,bool down,bool gilded)
    {
        const auto radius=r.getHeight()/2.f;
        g.setColour(Colours::black.withAlpha(.74f));
        g.fillRoundedRectangle(r.translated(0,1.3f),radius);
        r=r.withTrimmedBottom(2.f).translated(0,down?2.f:0.f);
        auto hi=gilded?Colour(0xfffbeebf):Colour(0xff443e36);
        auto lo=gilded?Colour(0xffb48537):Colour(0xff211e1a);
        if(hot){hi=hi.brighter(.11f);lo=lo.brighter(.13f);}
        if(down)std::swap(hi,lo);
        ColourGradient finish(hi,0,r.getY(),lo,0,r.getBottom(),false);
        if(gilded && !down)finish.addColour(.46,Colour(0xffe2bd70));
        g.setGradientFill(finish);
        g.fillRoundedRectangle(r,r.getHeight()/2.f);
        g.setColour(Colours::white.withAlpha(down?.05f:.17f));
        g.drawRoundedRectangle(r.reduced(.5f),r.getHeight()/2.f,1.f);
    }
}

void OracleLookAndFeel::drawButtonBackground(Graphics& g, Button& b,const Colour&,bool over,bool down)
{
    auto r=b.getLocalBounds().toFloat();
    auto id=b.getComponentID();
    const bool hot=over||b.hasKeyboardFocus(false);
    const bool on=b.getToggleState();
    if(isTab(b)){
        if(hot || on){
            const auto ink=on?gold:dim;
            const float dx=r.getWidth()*.1f;
            g.setGradientFill(ColourGradient(ink.withAlpha(0.f),0,0,ink.withAlpha(down?.24f:.09f),0,r.getBottom(),false));
            g.fillRect(r.reduced(dx,0));
            if(on) { g.setColour(ink);g.fillRect(dx,r.getBottom()-2.f,r.getWidth()-2*dx,2.f); }
        }
    } else if(id=="transport" || id=="shuffle" || id=="step"){
        g.setOpacity(b.isEnabled()?1.f:.46f);
        keycap(g,r.reduced(1.f,1.5f),hot,down,id!="step");
    } else if(id=="mode"){
        g.setColour(on?gold:hot?text:line.brighter(.25f));
        auto led=r.withSizeKeepingCentre(6,6).withX(5.f);
        g.fillEllipse(led);
        if(on){g.setColour(gold.withAlpha(.13f));g.fillEllipse(led.expanded(3.f));}
    }
    if(b.hasKeyboardFocus(false)){
        g.setColour(gold);g.drawRoundedRectangle(r.reduced(.8f),4.f,1.3f);
    }
}

void OracleLookAndFeel::drawButtonText(Graphics& g,TextButton& b,bool over,bool down)
{
    const auto id=b.getComponentID();
    const bool on=b.getToggleState();
    const bool lit=over||down||b.hasKeyboardFocus(false);
    auto ink=(id=="transport"||id=="shuffle")?Colour(0xff211508):on?Colour(0xfff8e7b2):lit?text:isTab(b)?Colour(0xffd6cbb7):text;
    if(!b.isEnabled())ink=ink.withAlpha(.43f);
    g.setColour(ink);
    auto r=b.getLocalBounds().translated(0,down?1:id=="transport"||id=="shuffle"||id=="step"?-1:0);
    if(id=="step"){
        const float x=r.getCentreX(),y=r.getCentreY(),d=b.getButtonText()=="<"?-1.f:1.f;
        Path p;p.startNewSubPath(x-2.5f*d,y-5);p.lineTo(x+2.5f*d,y);p.lineTo(x-2.5f*d,y+5);
        g.strokePath(p,PathStrokeType(1.9f,PathStrokeType::curved,PathStrokeType::rounded));
        return;
    }
    if(id=="mode")r.removeFromLeft(12);
    const auto font=getTextButtonFont(b,b.getHeight());
    g.setFont(font);
    if(id=="folder"||id=="saved"||id=="listen"||id=="reset"||id=="shuffle"){
        const auto label=b.getButtonText();
        const int space=jmax(0,(r.getWidth()-roundToInt(GlyphArrangement::getStringWidth(font,label))-21)/2);
        r.removeFromLeft(space);
        const float x=r.getX()+7.f,y=(float)r.getCentreY();
        Path p;
        if(id=="folder"){
            p.startNewSubPath(x-7,y+5);p.lineTo(x-7,y-5);p.lineTo(x-1,y-5);p.lineTo(x+1,y-3);p.lineTo(x+7,y-3);
            p.lineTo(x+7,y+5);p.closeSubPath();p.startNewSubPath(x-7,y-1);p.lineTo(x+7,y-1);
        } else if(id=="saved"){
            p.addStar({x,y},5,3.8f,7.5f);if(on)g.fillPath(p);
        } else if(id=="listen"){
            if(label.startsWith("Stop"))p.addRectangle(x-4.5f,y-4.5f,9.f,9.f);
            else p.addTriangle(x-4,y-5,x-4,y+5,x+5,y);
            g.fillPath(p);
        } else if(id=="shuffle"){
            for(float sign:{-1.f,1.f}){
                p.startNewSubPath(x-7,y+4*sign);p.cubicTo(x,y+4*sign,x,y-4*sign,x+6,y-4*sign);
                p.startNewSubPath(x+4,y-4*sign-2);p.lineTo(x+6,y-4*sign);p.lineTo(x+4,y-4*sign+2);
            }
        } else {
            p.addCentredArc(x,y,5.4f,5.4f,0,-1.3f,4.0f,true);
            p.startNewSubPath(x-5.7f,y-5);p.lineTo(x-5.7f,y-.8f);p.lineTo(x-1.6f,y-.8f);
        }
        if(id!="listen")g.strokePath(p,PathStrokeType(1.45f,PathStrokeType::curved,PathStrokeType::rounded));
        r.removeFromLeft(21);
        g.drawFittedText(label,r,Justification::centredLeft,1,.80f);
        return;
    }
    g.drawFittedText(b.getButtonText(),r,Justification::centred,1,.8f);
}

void OracleLookAndFeel::drawComboBox(Graphics& g,int width,int height,bool pressed,int,int,int,int,ComboBox& box)
{
    const bool hot=pressed||box.isMouseOver(true)||box.hasKeyboardFocus(true);
    g.setColour(hot?gold:line);
    g.drawHorizontalLine(height-1,0,(float)width);
    const float x=width-13.f,y=height*.5f;
    g.setColour(hot?gold:dim);
    Path p;p.startNewSubPath(x-4,y-2);p.lineTo(x,y+2);p.lineTo(x+4,y-2);
    g.strokePath(p,PathStrokeType(1.7f,PathStrokeType::curved,PathStrokeType::rounded));
}

Font OracleLookAndFeel::getTextButtonFont (TextButton& b, int h)
{
    if(buttonFace && (b.getComponentID()=="shuffle" || b.getComponentID()=="transport"))
        return FontOptions(buttonFace).withHeight(jmin(16.5f,h*.58f));
    return uiFont(jmin (13.8f, h * 0.5f), Font::bold);
}

// ───────────────────────────── rows ─────────────────────────────
namespace
{
    String feelingsText (int mask)
    {
        StringArray s;
        for (auto f : Feeling::all) if (mask & f) s.add (Feeling::name (f));
        return s.joinIntoString (" · ");
    }

    void drawPlay (Graphics& g, Rectangle<float> r, bool playing, Colour c)
    {
        g.setColour (c);
        if (playing) { g.fillRect (r.withSizeKeepingCentre (9, 9)); return; }
        Path p;
        auto cx = r.getCentreX(), cy = r.getCentreY();
        p.addTriangle (cx - 4, cy - 6, cx - 4, cy + 6, cx + 6, cy);
        g.fillPath (p);
    }
}

struct BeatRow : Component
{
    BeatRow (OracleEditor& e) : ed (e) {}
    OracleEditor& ed;
    int row = -1;
    bool selected = false;

    void paint (Graphics& g) override
    {
        if (row < 0 || row >= (int) ed.results().size()) return;
        auto& b = ed.results()[(size_t) row];
        auto r = getLocalBounds().toFloat();
        if (selected) {
            g.setGradientFill(ColourGradient(gold.withAlpha(.18f),0,0,gold.withAlpha(0.f),r.getRight(),0,false));g.fillRect(r);
            g.setColour(gold);g.fillRect(r.getX(),r.getY()+6,2.7f,r.getHeight()-12);
        }
        else if (isMouseOver()) { g.setColour (panel.brighter (0.05f)); g.fillRect (r); }

        auto* p = ed.getAudioProcessor();
        bool playing = false;
        if (auto* op = dynamic_cast<OracleProcessor*> (p))
            playing = op->isPreviewing() && op->currentPreview() == b.mp3;
        auto ib = getLocalBounds().removeFromLeft(42).toFloat();
        bool saved=ed.isSaved(b.base);
        const auto lit=selected||playing||isMouseOver();
        if(lit)keycap(g,ib.withSizeKeepingCentre(27,29),isMouseOver(),isMouseButtonDown(),true);
        drawPlay(g,ib.translated(0,lit?-1.f:0.f),playing,lit?Colour(0xff211508):dim);
        auto starArea=getLocalBounds().removeFromRight(35).toFloat();
        Path star;
        star.addStar(starArea.getCentre(),5,4.6f,8.5f);
        g.setColour(saved?gold:Colour(0xff928879));
        if(saved)g.fillPath(star);else g.strokePath(star,PathStrokeType(1.2f));
        auto area=getLocalBounds().withTrimmedLeft(42).withTrimmedRight(35).reduced(0,6);
        auto tag=area.removeFromRight(51);
        g.setFont(uiFont(14.f,Font::bold));g.setColour(selected?gold:text);
        g.drawText(String(b.bpm),tag.withHeight(tag.getHeight()/2),Justification::centredRight);
        g.setFont(uiFont(10.5f,Font::bold).withKerningFactor(.06f));g.setColour(dim);
        g.drawText("BPM",tag.withTrimmedTop(tag.getHeight()/2),Justification::centredRight);
        auto top=area.removeFromTop(area.getHeight()/2);
        g.setColour(selected?Colour(0xfff8e7b2):text);
        g.setFont(uiFont(15.7f,Font::bold));
        g.drawFittedText(b.style+" "+String(b.number).paddedLeft('0',2),top,Justification::centredLeft,1,.76f);
        g.setColour(dim);g.setFont(uiFont(12.6f));
        g.drawText(feelingsText(b.feelings),area,Justification::centredLeft);
    }

    void mouseEnter (const MouseEvent&) override { repaint(); }
    void mouseExit (const MouseEvent&) override { repaint(); }

    void mouseDown (const MouseEvent& e) override
    {
        dragging = false;
        if(e.x>=getWidth()-35) {ed.toggleSaved(row);return;}
        if (e.x < 42) ed.togglePreview (row);
        else ed.selectBeat (row);
    }

    void mouseDoubleClick (const MouseEvent& e) override
    {
        if (e.x >= 42 && e.x<getWidth()-35) ed.togglePreview (row);
    }

    void mouseDrag (const MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6 || row < 0 || row >= (int)ed.results().size() || e.getMouseDownX() >= getWidth()-35) return;
        dragging = true;
        // a whole beat dragged out = its full song
        for (auto& f : BeatLibrary::filesOf (ed.results()[(size_t) row]))
            if (f.group == BeatFile::WholeSong) { ed.dragOut (f.file, this); return; }
    }
    bool dragging = false;
};

struct FileRow : Component
{
    FileRow (OracleEditor& e) : ed (e) { setMouseCursor (MouseCursor::DraggingHandCursor); }
    OracleEditor& ed;
    int row = -1;

    void paint (Graphics& g) override
    {
        if (row < 0 || row >= (int) ed.fileRows().size()) return;
        auto& d = ed.fileRows()[(size_t) row];
        auto r = getLocalBounds();
        if (d.header)
        {
            g.setColour (gold);
            g.setFont (uiFont(11.5f, Font::bold));
            g.drawText (d.title, r.reduced (12, 0).withTrimmedTop (8), Justification::centredLeft);
            return;
        }
        auto box = r.toFloat().reduced (6, 2);
        if(isMouseOver()){g.setColour(panel);g.fillRect(r);}
        g.setColour(line.withAlpha(.52f));g.drawHorizontalLine(r.getBottom()-1,box.getX(),box.getRight());

        // grip dots: this line can be dragged
        g.setColour (isMouseOver() ? gold : dim.withAlpha (0.6f));
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 2; ++j)
                g.fillEllipse (box.getX() + 12 + j * 5, box.getCentreY() - 6 + i * 5, 2.4f, 2.4f);

        auto a = r.reduced (6, 0).withTrimmedLeft (30);
        const bool full=d.file.group==BeatFile::WholeSong || d.file.order<0;
        auto icon=a.removeFromLeft(24).toFloat();
        g.setColour(full?gold:Colour(0xffb6a58d));
        for (int j=0;j<3;++j) {
            g.fillRoundedRectangle(icon.getX()+(j==1?5.f:0.f),icon.getCentreY()-6.f+4.4f*j,j==0?10.f:j==1?8.f:6.f,2.4f,.8f);
        }
        g.setColour (dim);
        g.setFont (uiFont(12.5f));
        if (d.file.detail.isNotEmpty())
            g.drawFittedText(d.file.detail,a.removeFromRight(jmin(108,a.getWidth()*2/5)).withTrimmedRight(9),Justification::centredRight,1,.75f);
        g.setColour (text);
        g.setFont (uiFont(14.5f, Font::bold));
        g.drawFittedText (d.file.label, a, Justification::centredLeft,1,.75f);
    }

    void mouseEnter (const MouseEvent&) override { repaint(); }
    void mouseExit (const MouseEvent&) override { repaint(); }
    void mouseDown (const MouseEvent&) override { dragging = false; }
    void mouseDrag (const MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 5) return;
        if (row < 0 || row >= (int) ed.fileRows().size() || ed.fileRows()[(size_t) row].header) return;
        dragging = true;
        ed.dragOut (ed.fileRows()[(size_t) row].file.file, this);
    }
    bool dragging = false;
};

struct OracleEditor::BeatsModel : ListBoxModel
{
    BeatsModel (OracleEditor& e) : ed (e) {}
    OracleEditor& ed;
    int getNumRows() override { return (int) ed.results().size(); }
    void paintListBoxItem (int, Graphics&, int, int, bool) override {}
    Component* refreshComponentForRowWithSelection (int row, bool, Component* existing)
    {
        auto* r = dynamic_cast<BeatRow*> (existing);
        if (r == nullptr) { delete existing; r = new BeatRow (ed); }
        r->row = row;
        r->selected = row == ed.selectedBeat();
        r->repaint();
        return r;
    }
    Component* refreshComponentForRow (int row, bool sel, Component* existing) override
    {
        return refreshComponentForRowWithSelection (row, sel, existing);
    }
};

struct OracleEditor::FilesModel : ListBoxModel
{
    FilesModel (OracleEditor& e) : ed (e) {}
    OracleEditor& ed;
    int getNumRows() override { return (int) ed.fileRows().size(); }
    void paintListBoxItem (int, Graphics&, int, int, bool) override {}
    Component* refreshComponentForRow (int row, bool, Component* existing) override
    {
        auto* r = dynamic_cast<FileRow*> (existing);
        if (r == nullptr) { delete existing; r = new FileRow (ed); }
        r->row = row;
        r->repaint();
        return r;
    }
};

// ───────────────────────────── editor ─────────────────────────────
namespace
{
    constexpr auto centre=Justification::centred;
    void type(Graphics& g, Colour c, float size, float space=0.f, bool bold=true)
    {
        g.setColour(c);
        g.setFont(uiFont(size,bold?Font::bold:Font::plain).withKerningFactor(space));
    }
    void arrow(Graphics& g, float x, float y, float d, Colour colour)
    {
        g.setColour(colour);
        Path path;
        path.startNewSubPath(x-d,y-3.1f); path.lineTo(x+d,y); path.lineTo(x-d,y+3.1f);
        g.strokePath(path,PathStrokeType(1.45f,PathStrokeType::curved,PathStrokeType::rounded));
    }
}

// One gesture per intent. Click to toggle the transport, drag to switch kits.
struct OracleEditor::Orbit : Button
{
    explicit Orbit(OracleEditor& ed) : Button("Play MIDI"), owner(ed) {
        setComponentID("orbit");
        setMouseCursor(MouseCursor::PointingHandCursor);
        setTooltip("Click to play or stop. Drag up or down to switch kits.");
        onClick=[this]{
            if (moved) {moved=false;return;}
            auto& p=owner.proc;
            if(p.isPreviewing()||p.sampler.playing){p.stopPreview();p.sampler.stop();}
            else if(owner.all.empty())owner.chooseFolder();
            else if(!p.sampler.ready)owner.pickBank();
            else owner.startMidi();
        };
    }
    OracleEditor& owner;
    float energy=0, sweep=0, pulse=0;
    bool moved=false;
    int startKit=0;
    bool hitTest(int x,int y) override {
        return getLocalBounds().getCentre().getDistanceFrom(Point<int>(x,y))<getWidth()/2;
    }
    void mouseDown(const MouseEvent& e) override {
        startKit=owner.proc.sampler.kit.load();moved=false;
        Button::mouseDown(e);
    }
    void mouseDrag(const MouseEvent& e) override {
        Button::mouseDrag(e);
        int delta=e.getDistanceFromDragStartX()-e.getDistanceFromDragStartY();
        if(std::abs(delta)>6 && owner.proc.sampler.ready) moved=true;
        if(moved) {
            auto k=jlimit(0,9,startKit+roundToInt(delta/23.f));
            owner.kitBox.setSelectedId(k+1,sendNotificationSync);
        }
    }
    void mouseUp(const MouseEvent& e) override { Button::mouseUp(e);moved=false; }
    void paintButton(Graphics& g,bool over,bool pressed) override
    {
        auto& p=owner.proc;
        auto& s=p.sampler;
        float x=getWidth()*.5f, y=getHeight()*.5f,r=x*.80f;
        const bool running=s.playing.load()||p.isPreviewing();
        const float pi=MathConstants<float>::pi;
        float a=pi*(1.12f+.098f*s.kit.load());
        const float glow=jmin(1.f,energy+(over?.17f:0.f));
        // Calibrated ticks and the active kit index are always visible.
        auto radial=[&](float theta,float radius){return Point<float>(x+radius*std::sin(theta),y-radius*std::cos(theta));};
        auto ring=[&](float radius,float thickness,Colour colour) {
            g.setColour(colour);g.drawEllipse(x-radius,y-radius,2*radius,2*radius,thickness);
        };
        if(!owner.art.isValid()) {
            ring(r-1,8,gold.withAlpha(.08f));ring(r,2,gold);
        }
        if(pulse>0){
            ring(r*(1.015f+.21f*(1.f-pulse)),1.6f,Colour(0xfff8e7b2).withAlpha(.94f*pulse));
            ring(r*(1.f+.17f*(1.f-pulse)),4.f,gold.withAlpha(.51f*pulse));
        }
        ring(r*1.061f,1,Colour(0xffe2bd70).withAlpha(.22f+.4f*glow));
        ring(r*1.16f,1,Colours::white.withAlpha(.1f));
        for(int i=0;i<180;++i) {
            auto angle=pi*i/90.f;
            const auto peak=glow*(.5f+.5f*std::sin(angle*13+sweep*4))*std::abs(std::cos(angle*7-sweep));
            auto c=(i%5==0?Colour(0xfffbeebf):Colour(0xffb68c46));
            g.setColour(c.withAlpha(jmin(1.f,(i%5==0?.7f:.34f)+peak)));
            g.drawLine(Line<float>(radial(angle,r*1.08f),radial(angle,r*(1.08f+peak*.098f)+(i%5==0?6.f:2.6f))),i%5==0?1.5f:1.f);
        }
        auto dot=radial(s.playing ? sweep:a,r*1.16f);
        g.setColour(gold.withAlpha(.23f));g.fillEllipse(dot.x-7,dot.y-7,14,14);
        g.setColour(Colour(0xfffff0c7));g.fillEllipse(dot.x-3,dot.y-3,6,6);
        ring(r*(.947f+glow*.043f),1.2f+glow*3.f,gold.withAlpha(.12f+.63f*glow));
        float d=r*(pressed?.768f:.81f);
        ColourGradient surface(Colour(0xff2c2720),x,y-d,Colour(0xff090705),x,y+d,false);
        surface.addColour(.53,Colour(0xff120f0c));
        g.setGradientFill(surface);g.fillEllipse(x-d,y-d,d*2,d*2);
        ring(d,1.2f,over?gold:Colour(0xff59504c));
        for (int j=0;j<7;++j)ring(d-3.f-1.6f*j,.45f,Colours::black.withAlpha(.54f));
        const auto mid=roundToInt(y);
        const auto loaded=s.ready.load();
        const String label=running?"STOP":owner.all.empty()?"SET PACK":!loaded?"LOAD KITS":owner.selected<0?"NO MATCH":"PLAY MIDI";
        float w=jlimit(8.f,16.f,.157f*r);
        g.setColour(over||running?gold:OracleColours::text);
        if(running)g.fillRoundedRectangle(x-w*.86f,y-w*1.49f,w*1.72f,w*1.72f,2.4f);
        else {
            Path play;play.addTriangle(x-w*.68f,y-w*1.7f,x-w*.68f,y+w*.42f,x+w*1.07f,y-w*.64f);
            g.fillPath(play.createPathWithRoundedCorners(2.f));
        }
        type(g,OracleColours::text,jlimit(10.f,14.f,r*.144f),.1f);
        if(owner.lnf.buttonFace)
            g.setFont(FontOptions(owner.lnf.buttonFace).withHeight(jlimit(12.f,17.f,r*.16f)).withKerningFactor(.06f));
        g.drawText(label,0,mid+roundToInt(w*.75f),getWidth(),17,centre);
        if(s.playing&&r>74) {
            type(g,gold,11,.05f);
            g.drawText(s.phase==OracleSampler::Phase::waiting?"NEXT BAR":s.phase==OracleSampler::Phase::paused?"PAUSED":"BAR "+String(s.bar.load()),0,mid+30,getWidth(),15,centre);
        }
    }
};

// The waveform is a peak envelope of the actual selected WAV, computed on import.
struct OracleEditor::Pad : Button
{
    Pad(OracleEditor& e,int i) : Button(OracleSampler::names[i]), owner(e), index(i) {
        setComponentID("pad"+String(i));
        setMouseCursor(MouseCursor::PointingHandCursor);
        onClick=[this]{fire();};
        setTooltip("Tap the waveform to play. Use the arrows to change this sound.");
    }
    OracleEditor& owner;
    int index;
    float glow=0;
    int voice() const {
        auto& s=owner.proc.sampler;
        return jlimit(0,s.layers.load()-1,s.sound[(size_t)index].load());
    }
    void fire() {owner.proc.sampler.pads.fetch_or(1u<<index);glow=1;repaint();}
    void change(int v) {owner.proc.sampler.sound[(size_t)index]=v;fire();}
    void mouseDown(const MouseEvent& e) override
    {
        if(!isEnabled())return;
        int n=owner.proc.sampler.layers.load();
        if(e.y<getHeight()-29 || n==1) {fire();return;}
        if(e.x<21||e.x>getWidth()-21) {change((voice()+n+(e.x<21?-1:1))%n);return;}
        PopupMenu m;
        for(int j=0;j<n;++j)m.addItem(1+j,OracleSampler::voicesByName[j],true,j==voice());
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(this).withParentComponent(&owner),
          [safe=Component::SafePointer<Pad>(this)](int result){if(safe&&result>0)safe->change(result-1);});
    }
    void mouseUp(const MouseEvent&) override {}
    void paintButton(Graphics& g,bool over,bool) override
    {
        auto bounds=getLocalBounds().toFloat();
        auto& s=owner.proc.sampler;
        auto lit=glow;
        auto tint=index==12?Colour(0xffe2bd70):gold;
        auto w=getWidth(), h=getHeight();
        const float energy=jmax(over?.12f:0.f,lit);
        if(energy>0){
            g.setGradientFill(ColourGradient(tint.withAlpha(energy*.32f),0,0,tint.withAlpha(0.f),0,(float)h,false));
            g.fillRect(bounds);
            g.setColour(tint.withAlpha(jmax(.65f,lit)));g.fillRect(6,0,w-12,2);
        }
        if(index>0){g.setColour(line);g.drawVerticalLine(0,6.f,(float)h-6);}
        type(g,isEnabled()?OracleColours::text:dim,14);
        g.drawText(getName(),0,7,w,17,centre);
        auto wave=s.overview(index);
        float spacing=(w-20.f)/wave.size(),y=(h-5)*.5f;
        for(size_t j=0;j<wave.size();++j) {
            auto height=1.f+wave[j]*(h-60)*.47f;
            g.setColour(tint.interpolatedWith(Colours::white,lit*.82f).withAlpha(.62f+.37f*wave[j]));
            g.fillRoundedRectangle(10+j*spacing,y-height,jmax(.8f,spacing*.71f),height*2,.53f);
        }
        g.setColour(Colour(0xff393228));g.drawHorizontalLine(h-29,6.f,w-6.f);
        if(s.layers>1){
            arrow(g,10,h-15,-1.7f,over?gold:dim);arrow(g,w-10.f,h-15,1.7f,over?gold:dim);
        }
        type(g,voice()?gold:dim,12.4f,0,true);
        g.drawFittedText(!s.ready?"--":OracleSampler::voicesByName[voice()],14,h-28,w-28,26,centre,1,.77f);
    }
};

// The visualisation is built from the GM file selected by Play MIDI. No disk
// reads in the paint callback or the audio callback.
struct OracleEditor::Roll final : Component
{
    struct Hit {float at,span,velocity;int lane,pitch;};
    std::vector<Hit> notes;
    int page=0, bars=0;
    float playhead=-1;
    static constexpr int pageBars=8;
    static constexpr int laneCount=7;
    static constexpr const char* labels[]={"Kick","Snare","Clap","Closed hat","Open hat","Perc / tom","808"};

    void load(const File& file)
    {
        notes.clear();bars=0;page=0;playhead=-1;
        repaint();
        if(!file.existsAsFile()||file.getSize()>4000000)return;
        FileInputStream stream(file);
        MidiFile midi;
        if(!stream.openedOk()||!midi.readFrom(stream)||midi.getTimeFormat()<=0)return;
        const double ticks=midi.getTimeFormat()*4.0;
        bars=jmax(1,(int)std::ceil(midi.getLastTimestamp()/ticks));
        for(int i=0;i<midi.getNumTracks();++i)
            for(auto* ev:*midi.getTrack(i))
            {
                const auto& m=ev->message;
                if(!m.isNoteOn())continue;
                int pitch=m.getNoteNumber();
                int lane=m.getChannel()!=10?6:pitch==36?0:pitch==38?1:pitch==39?2:pitch==42?3:pitch==46?4:5;
                const double end=ev->noteOffObject ? ev->noteOffObject->message.getTimeStamp() : m.getTimeStamp()+ticks/32.;
                notes.push_back({float(m.getTimeStamp()/ticks),float((end-m.getTimeStamp())/ticks),
                                 m.getFloatVelocity(),lane,pitch});
            }
        std::stable_sort(notes.begin(),notes.end(),[](auto& a,auto& b){return a.at<b.at;});
    }
    void advance(int increment)
    {
        page=jlimit(0,jmax(0,(bars-1)/pageBars),page+increment);
        repaint();
    }
    void follow(float time)
    {
        if(time==playhead)return;
        playhead=time;
        if(time>=0 && bars>0)page=jlimit(0,(bars-1)/pageBars,(int)time/pageBars);
        repaint();
    }
    void paint(Graphics& g) override
    {
        using namespace OracleColours;
        const float h=(float)getHeight(),w=(float)getWidth();
        if(notes.empty()){
            type(g,dim,14);g.drawText("Choose a beat to see its MIDI.",getLocalBounds(),centre);
            return;
        }
        const float left=102,top=18;
        const float width=(w-left-3)/pageBars;
        const float row=(h-top-3)/laneCount;
        int start=page*pageBars;
        for(int i=0;i<laneCount;++i)
        {
            float y=top+row*i;
            if((i%2)==0){g.setColour(Colours::white.withAlpha(.025f));g.fillRect(left,y,w-left,row);}
            type(g,Colour(0xffd7ccb7),jlimit(11.5f,14.f,row*.92f),0,false);
            g.drawText(labels[i],5,roundToInt(y),89,roundToInt(row),Justification::centredLeft);
        }
        for(int i=0;i<pageBars;++i) {
            float x=left+width*i;
            if(start+i>=bars)break;
            if(playhead>=start+i && playhead<start+i+1) {
                g.setColour(gold.withAlpha(.065f));g.fillRect(x,0.f,width,h);
            }
            type(g,Colour(0xffc2b69f),12.f,.025f);
            g.drawText(String(start+i+1),roundToInt(x)+4,0,60,roundToInt(top),Justification::centredLeft);
            for(int j=0;j<16;++j){
                g.setColour(Colours::white.withAlpha(j==0?.23f:j%4==0?.105f:.035f));
                g.drawVerticalLine(roundToInt(x+j*width/16),top,h-3);
            }
        }
        for(const auto& hit:notes){
            float beat=hit.at-start;
            if(beat>=pageBars)break;
            if(beat+hit.span<=0.f)continue;
            float x=left+width*jmax(0.f,beat);
            float len=jmin(w-x-2,jmax(2.1f,width*jmin(hit.span,hit.span+beat)-.6f));
            const bool bass=hit.lane==6;
            float blockH=bass?row*.38f:row*.57f;
            float y=top+(hit.lane+.5f)*row-blockH*.5f;
            if(bass)y+=row*jlimit(-.24f,.24f,(55-hit.pitch)*.023f);
            const bool struck=playhead>=hit.at && playhead-hit.at<.044f;
            auto col=bass?Colour(0xfffbeebf):hit.lane==3||hit.lane==4?Colour(0xffe6c88b):gold;
            g.setColour(struck?Colours::white:col.withAlpha(.15f+.85f*hit.velocity));
            g.fillRoundedRectangle(x,y,len,blockH,1.1f);
        }
        if(playhead>=0){
            float x=left+(playhead-start)*width;
            g.setColour(Colour(0xfffbeebf));g.fillRect(x-1,0.f,1.6f,h);
            Path triangle;triangle.addTriangle(x-4,0,x+4,0,x,6);g.fillPath(triangle);
        }
    }
};

// Curves and moving grains are generated on the message thread, behind the dial.
// A continuous idle phase keeps the motion gentle when the host jumps or stops.
static void drawCurrent(Graphics& g,Rectangle<int> r,Point<float> centrePoint,float radius,
                        float phase,float energy,float kick)
{
    const float w=(float)r.getWidth(),x0=(float)r.getX(),mid=centrePoint.y;
    const auto position=[&](float x,float z) {
        float t=phase*1.38f;
        float anim=std::sin(t-x*5.f+z*2.5f)+.53f*std::sin(x*14.f-1.6f*t+z);
        return mid+radius*((.5f-x)*1.12f+.21f*std::sin(x*7.f+z*2.7f-.35f*t)
                     +(.1f+kick*.105f+energy*.16f)*anim+z*.44f);
    };
    for(int k=0;k<19;++k) {
        float z=(k-9)/9.f;
        Path wave;
        for(int j=0;j<=82;++j) {
            float u=j/82.f;
            const float x=x0+w*u, y=position(u,z);
            if(!j)wave.startNewSubPath(x,y);else wave.lineTo(x,y);
        }
        const float glow=.24f+.1f*std::sin(phase*3+z*5)+.2f*energy;
        g.setColour(Colour(k%4?0xffd7a24f:0xffe34b3c).withAlpha(glow));
        g.strokePath(wave,PathStrokeType(k%5?.7f:1.15f));
    }
    for(int k=1;k<=55;++k){
        float u=std::fmod(k*.618034f+phase*(.06f+.014f*(k%6)),1.f);
        float y=position(u,std::sin(k*3.48f));
        float a=.33f+.28f*std::sin(phase*3.f+k*7.1f)+.32f*energy;
        float size=1.f+(k%4)*.37f+kick*.8f;
        g.setColour(Colour(0xffffde8c).withAlpha(a));g.fillEllipse(x0+u*w,y,size,size);
    }
}

void OracleEditor::changeDeck(bool kit)
{
    showKit=kit;
    proc.ui.setProperty("kitView",kit,nullptr);
    kitTab.setToggleState(kit,dontSendNotification);
    midiTab.setToggleState(!kit,dontSendNotification);
    roll->setVisible(!kit);
    backPage.setVisible(!kit);
    forwardPage.setVisible(!kit);
    pageStatus.setVisible(!kit);
    for(auto* pad:triggers)pad->setVisible(kit);
    reset.setVisible(kit);
    input.setVisible(kit);
    updateDeck();
    repaint();
}

void OracleEditor::updateDeck()
{
    auto& sampler=proc.sampler;
    using Phase=OracleSampler::Phase;
    const auto hostTempo=proc.getHostBpm();
    const bool hostAvailable=hostTempo>0;
    const bool lostClock=sampler.playing && sampler.phase==Phase::paused && !hostAvailable;
    const bool sync=(hostAvailable || lostClock) && sampler.followHost.load();
    const auto state=sampler.phase.load();
    const bool playing=sampler.playing.load();
    const bool moving=playing && state!=Phase::waiting && state!=Phase::paused;
    roll->follow(moving ? (float)sampler.position.load() : -1.f);
    const int pageStart=roll->page*Roll::pageBars;
    pageStatus.setText(roll->bars>0 ? "Bars "+String(pageStart+1)+" - "+String(jmin(roll->bars,pageStart+Roll::pageBars))+" / "+String(roll->bars):String(),dontSendNotification);
    backPage.setEnabled(!playing&&pageStart>0);
    forwardPage.setEnabled(!playing&&pageStart+Roll::pageBars<roll->bars);
    syncButton.setEnabled(hostAvailable);
    syncButton.setToggleState(sync,dontSendNotification);
    originalButton.setToggleState(!sync,dontSendNotification);
    String message;
    if(proc.isPreviewing())message="MP3  ·  Original tempo";
    else if(sync && lostClock)message="Waiting for DAW";
    else if(sync){
        message="DAW "+String(hostTempo, std::abs(hostTempo-std::round(hostTempo))<.001?0:2)+" BPM";
        if(playing && state==Phase::waiting)message+="  ·  Next bar";
        else if(playing && state==Phase::paused)message+="  ·  Waiting for DAW";
        else if(!proc.hasGrid)message+="  ·  Tempo only";
        else if(proc.hostRolling)message+=playing?"  ·  Synced":"  ·  Next bar";
        else message+="  ·  DAW stopped";
    } else if(selected>=0 && selected<(int)shown.size()){
        message=String(shown[(size_t)selected].bpm)+" BPM  ·  File";
    }
    clockStatus.setText(message,dontSendNotification);
}

OracleEditor::OracleEditor (OracleProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    beatsModel = std::make_unique<BeatsModel> (*this);
    filesModel = std::make_unique<FilesModel> (*this);

    auto& ui = proc.ui;
    favourites=StringArray::fromLines(proc.library->settings().getValue("favourites"));
    favourites.removeEmptyStrings();
    group=jlimit(0,2,(int)ui.getProperty("fileView",0));
    gmTab.setComponentID("gm");
    partsTab.setComponentID("sections");
    stemsTab.setComponentID("stems");
    saved.setComponentID("saved");
    for(auto* b:{&folderButton,&bankButton})b->setComponentID("folder");
    for(auto* b:{&previous,&next})b->setComponentID("step");
    for(auto* b:{&anySpeed,&halfDouble})b->setComponentID("mode");
    for(auto* b:{&reset,&clear})b->setComponentID("reset");
    listen.setComponentID("listen");
    ask.setComponentID("shuffle");
    findButton.setComponentID("transport");
    kitBox.setJustificationType(Justification::centred);

    saved.setClickingTogglesState(true);
    saved.onClick=[this]{refilter();};
    saved.setTooltip("Only the beats you starred on this computer");
    clear.onClick=[this]{
        saved.setToggleState(false,dontSendNotification);
        anySpeed.setToggleState(true,dontSendNotification);
        for(auto* b:feelings)b->setToggleState(false,dontSendNotification);
        styleChoice={};styleBox.setSelectedId(1,dontSendNotification);
        search.setText({},false);
        refilter();
    };
    clear.setTooltip("Clear tempo, mood, style, text and saved-only filters");
    gmTab.onClick=[this]{chooseGroup(0);};
    partsTab.onClick=[this]{chooseGroup(1);};
    stemsTab.onClick=[this]{chooseGroup(2);};
    for(auto* b:{&saved,&clear,&gmTab,&partsTab,&stemsTab})addAndMakeVisible(b);
    styleChoice = ui.getProperty ("style", "").toString();

    for (auto* l : { &speedLabel, &feelLabel, &styleLabel })
    {
        l->setFont (uiFont(11.5f, Font::bold));
        l->setColour (Label::textColourId, dim);
        addAndMakeVisible (l);
    }

    for (auto* slider : {&bpm, &volume})
    {
        slider->setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        slider->setColour(Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    }
    bpm.setSliderStyle (Slider::LinearHorizontal);
    bpm.setRange (60, 200, 1);
    bpm.setTextBoxStyle (Slider::TextBoxLeft, false, 64, 30);
    bpm.setTextValueSuffix (" BPM");
    bpm.setValue ((double) ui.getProperty ("bpm", 140), dontSendNotification);
    bpm.onValueChange = [this] { anySpeed.setToggleState (false, dontSendNotification); refilter(); };
    addAndMakeVisible (bpm);

    anySpeed.setClickingTogglesState (true);
    anySpeed.setToggleState ((bool) ui.getProperty ("anySpeed", true), dontSendNotification);
    anySpeed.onClick = [this] { refilter(); };
    addAndMakeVisible (anySpeed);

    songTempo.onClick = [this]
    {
        auto t = proc.getHostBpm();
        if (t > 0) { bpm.setValue (std::round (t), dontSendNotification); anySpeed.setToggleState (false, dontSendNotification); refilter(); }
    };
    addAndMakeVisible (songTempo);

    halfDouble.setClickingTogglesState (true);
    halfDouble.setToggleState ((bool) ui.getProperty ("halfDouble", true), dontSendNotification);
    halfDouble.onClick = [this] { refilter(); };
    addAndMakeVisible (halfDouble);

    int mask = ui.getProperty ("feelings", 0);
    for (auto f : Feeling::all)
    {
        auto* b = feelings.add (new TextButton (Feeling::name (f)));
        b->setClickingTogglesState (true);
        b->setToggleState ((mask & f) != 0, dontSendNotification);
        b->getProperties().set ("feeling", f);
        b->onClick = [this] { refilter(); };
        addAndMakeVisible (b);
    }

    styleBox.onChange = [this]
    {
        auto id = styleBox.getSelectedId();
        styleChoice = id <= 1 ? String() : styleBox.getItemText (styleBox.indexOfItemId (id));
        if (id >= 100 && id < 1000) styleChoice = "family:" + styleChoice.fromFirstOccurrenceOf ("All ", false, false);
        refilter();
    };
    addAndMakeVisible (styleBox);

    search.setTextToShowWhenEmpty ("Style, mood or beat #", dim);
    search.setColour(TextEditor::outlineColourId,Colours::transparentBlack);
    search.setColour(TextEditor::backgroundColourId,Colours::transparentBlack);
    search.setColour(TextEditor::focusedOutlineColourId,Colours::transparentBlack);
    search.setText (ui.getProperty ("search", "").toString(), false);
    search.onTextChange = [this] { refilter(); };
    search.setFont (uiFont(14.5f));
    search.setJustification (Justification::centredLeft);
    search.setIndents (34, 0);
    addAndMakeVisible (search);

    ask.onClick = [this]
    {
        if (shown.empty()) return;
        auto pick = rng.nextInt ((int) jmin<size_t> (shown.size(), 12));   // one of the closest fits
        selectBeat (pick);
        beatsList.scrollToEnsureRowIsOnscreen (pick);
        togglePreview (pick);
    };
    ask.setToggleState (true, dontSendNotification);
    addAndMakeVisible (ask);

    folderButton.onClick = [this] { chooseFolder(); };
    addAndMakeVisible (folderButton);
    findButton.onClick = [this] { chooseFolder(); };
    findButton.setToggleState (true, dontSendNotification);
    addChildComponent (findButton);

    beatsList.setModel (beatsModel.get());
    beatsList.setRowHeight (52);
    beatsList.setOutlineThickness (0);
    addAndMakeVisible (beatsList);

    filesList.setModel (filesModel.get());
    filesList.setRowHeight (36);
    addAndMakeVisible (filesList);

    beatTitle.setFont (uiFont(27.5f, Font::bold).withKerningFactor(-.014f));
    beatTitle.setJustificationType(centre);
    beatInfo.setJustificationType(centre);
    beatInfo.setFont (uiFont(13.5f));
    beatInfo.setColour (Label::textColourId, dim);
    countLabel.setFont (uiFont(13.0f, Font::bold));
    countLabel.setColour (Label::textColourId, dim);
    hint.setFont (uiFont(13.0f));
    hint.setColour (Label::textColourId, dim);
    hint.setText ("Click the ring to play MIDI. Drag up or down to switch kits. Drag a file into your DAW.", dontSendNotification);
    for (auto* l : { &beatTitle, &beatInfo, &countLabel, &hint }) addAndMakeVisible (l);

    ask.setTooltip("Pick a matching beat and preview it.");
    halfDouble.setTooltip("Include half-time and double-time matches.");
    songTempo.setTooltip("Set the search filter to the current project tempo. For playback, use Sync DAW below.");
    listen.setTooltip("Play the reference MP3 with its original sounds.");
    listen.onClick = [this] { if(proc.isPreviewing())proc.stopPreview();else togglePreview (selected); };
    addAndMakeVisible (listen);

    int kitId=1;
    for (auto name : OracleSampler::styles) kitBox.addItem(name,kitId++);
    kitBox.setSelectedId(proc.sampler.kit.load()+1,dontSendNotification);
    kitBox.onChange=[this]{
        proc.sampler.kit=jlimit(0,9,kitBox.getSelectedId()-1);
        orbit->repaint();
        for(auto* b:triggers)b->repaint();
    };
    addAndMakeVisible(kitBox);
    input.addItem("Drums only",1);
    input.addItem("808 only",2);
    input.addItem("Drums 10 + Bass 1",3);
    input.setSelectedId(proc.sampler.mode.load()+1,dontSendNotification);
    input.onChange=[this]{ proc.sampler.mode=input.getSelectedId()-1; };
    addAndMakeVisible(input);
    volume.setRange(0,100,1);
    volume.setSliderStyle(Slider::LinearHorizontal);
    volume.setTextBoxStyle(Slider::TextBoxRight,false,48,25);
    volume.setValue(proc.sampler.level.load()*100,dontSendNotification);
    volume.setTextValueSuffix("%");
    volume.setName("Sampler volume");
    volume.onValueChange=[this]{ proc.sampler.level=(float)volume.getValue()*.01f; };
    addAndMakeVisible(volume);
    bankButton.onClick=[this]{pickBank();};
    orbit=std::make_unique<Orbit>(*this);
    addAndMakeVisible(orbit.get());
    reset.onClick=[this]{
        for(auto& choice:proc.sampler.sound)choice=0;
        for(auto* b:triggers)b->repaint();
    };
    previous.setTooltip("Previous kit");
    next.setTooltip("Next kit");
    previous.onClick=[this]{kitBox.setSelectedId((proc.sampler.kit+9)%10+1,sendNotificationSync);};
    next.onClick=[this]{kitBox.setSelectedId((proc.sampler.kit+1)%10+1,sendNotificationSync);};
    for(auto* b:{&bankButton,&reset,&previous,&next})addAndMakeVisible(b);
    for(int i=0;i<13;++i)addAndMakeVisible(triggers.add(new Pad(*this,i)));

    roll=std::make_unique<Roll>();
    roll->setComponentID("roll");
    addAndMakeVisible(roll.get());
    midiTab.setComponentID("midiDeck");
    kitTab.setComponentID("kitDeck");
    syncButton.setComponentID("syncDaw");
    originalButton.setComponentID("original");
    for(auto* b:{&backPage,&forwardPage})b->setComponentID("step");
    for(auto* b:{&midiTab,&kitTab,&syncButton,&originalButton,&backPage,&forwardPage})
        addAndMakeVisible(b);
    for(auto* l:{&pageStatus,&clockStatus}){
        l->setFont(uiFont(14.f,Font::bold));
        l->setColour(Label::textColourId,dim);
        addAndMakeVisible(l);
    }
    clockStatus.setJustificationType(Justification::centredRight);
    pageStatus.setJustificationType(centre);
    midiTab.onClick=[this]{changeDeck(false);};
    kitTab.onClick=[this]{changeDeck(true);};
    backPage.onClick=[this]{roll->advance(-1);updateDeck();};
    forwardPage.onClick=[this]{roll->advance(1);updateDeck();};
    originalButton.onClick=[this]{proc.sampler.followHost=false;updateDeck();};
    syncButton.onClick=[this]{proc.sampler.followHost=true;updateDeck();};
    syncButton.setTooltip("Play MIDI at the DAW tempo. When the transport is running, start on the next bar.");
    originalButton.setTooltip("Play MIDI at the file tempo, independent of the DAW.");
    midiTab.setTooltip("Show the full song MIDI. Brighter notes have higher velocity.");
    kitTab.setTooltip("Play the pads or pick different drum sounds.");
    changeDeck((bool)ui.getProperty("kitView",false));

    proc.library->addListener (this, [this] { all = proc.library->getBeats(); fillStyleBox(); refilter (true); });
    all = proc.library->getBeats();
    fillStyleBox();
    refilter (true);

    setResizable (true, true);
    setResizeLimits (1000, 700, 1820, 1220);
    setSize (jmax(1000,(int) ui.getProperty ("w", 1190)), jmax(700,(int) ui.getProperty ("h", 844)));
    timerCallback();
    if(selected<=0)beatsList.setVerticalPosition(0);
    else beatsList.scrollToEnsureRowIsOnscreen(selected);
    startTimerHz (36);
}

OracleEditor::~OracleEditor()
{
    save();
    proc.library->removeListener (this);
    beatsList.setModel (nullptr);
    filesList.setModel (nullptr);
    setLookAndFeel (nullptr);
}

void OracleEditor::save()
{
    auto& ui = proc.ui;
    ui.setProperty("fileView",group,nullptr);
    ui.setProperty ("bpm", bpm.getValue(), nullptr);
    ui.setProperty ("anySpeed", anySpeed.getToggleState(), nullptr);
    ui.setProperty ("halfDouble", halfDouble.getToggleState(), nullptr);
    int mask = 0;
    for (auto* b : feelings) if (b->getToggleState()) mask |= (int) b->getProperties()["feeling"];
    ui.setProperty ("feelings", mask, nullptr);
    ui.setProperty ("style", styleChoice, nullptr);
    ui.setProperty ("search", search.getText(), nullptr);
    ui.setProperty ("beat", selected >= 0 && selected < (int) shown.size() ? shown[(size_t) selected].base : String(), nullptr);
    if (getWidth() > 0) ui.setProperty ("w", getWidth(), nullptr);
    if (getHeight() > 0) ui.setProperty ("h", getHeight(), nullptr);
}

void OracleEditor::fillStyleBox()
{
    styleBox.clear (dontSendNotification);
    styleBox.addItem ("All styles", 1);
    StringArray families, styles;
    for (auto& b : all) { families.addIfNotAlreadyThere (b.family); styles.addIfNotAlreadyThere (b.style); }
    int fid = 100, sid = 1000;
    int pick = 1;
    for (auto& fam : families)
    {
        styleBox.addSectionHeading (fam.toUpperCase());
        if (styleChoice == "family:" + fam) pick = fid;
        styleBox.addItem ("All " + fam, fid++);
        for (auto& s : styles)
        {
            bool inFam = false;
            for (auto& b : all) if (b.style == s) { inFam = b.family == fam; break; }
            if (! inFam) continue;
            if (styleChoice == s) pick = sid;
            styleBox.addItem (s, sid++);
        }
    }
    styleBox.setSelectedId (pick, dontSendNotification);
}

bool OracleEditor::matchesSpeed (int b, double& distance) const
{
    distance = 0;
    if (anySpeed.getToggleState()) return true;
    double t = bpm.getValue();
    double d = std::abs (b - t) / t;
    if (halfDouble.getToggleState())
        d = jmin (d, std::abs (b - 2 * t) / (2 * t), std::abs (b - t / 2) / (t / 2));
    distance = d;
    return d <= 0.035;     // about 5 BPM at 140
}

void OracleEditor::refilter (bool keepSelection)
{
    String keep = keepSelection && selected >= 0 && selected < (int) shown.size() ? shown[(size_t) selected].base
                                                                                    : proc.ui.getProperty ("beat", "").toString();
    if (! keepSelection) keep = {};

    int mask = 0;
    for (auto* b : feelings) if (b->getToggleState()) mask |= (int) b->getProperties()["feeling"];
    auto q = search.getText().trim();

    struct Hit { const Beat* b; double d; int f; };
    std::vector<Hit> hits;
    for (auto& b : all)
    {
        if(saved.getToggleState()&&!favourites.contains(b.base))continue;
        if (mask != 0 && (b.feelings & mask) == 0) continue;
        if (styleChoice.startsWith ("family:") && b.family != styleChoice.substring (7)) continue;
        if (styleChoice.isNotEmpty() && ! styleChoice.startsWith ("family:") && b.style != styleChoice) continue;
        if (q.isNotEmpty())
        {
            auto hay = b.style + " beat " + String (b.number) + " " + String (b.number).paddedLeft ('0', 2) + " " + b.family + " " + feelingsText (b.feelings);
            bool ok = true;
            for (auto& w : StringArray::fromTokens (q, " ", {}))
                if (! hay.containsIgnoreCase (w)) { ok = false; break; }
            if (! ok) continue;
        }
        double d;
        if (! matchesSpeed (b.bpm, d)) continue;
        int f = 0;
        for (auto x : Feeling::all) if ((mask & x) && (b.feelings & x)) ++f;
        hits.push_back ({ &b, d, f });
    }
    std::stable_sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b)
    {
        if (a.f != b.f) return a.f > b.f;            // the beats that share more of your feelings first
        if (std::abs (a.d - b.d) > 1e-9) return a.d < b.d;   // then the closest speed
        return false;
    });

    shown.clear();
    for (auto& h : hits) shown.push_back (*h.b);

    selected = -1;
    for (size_t i = 0; i < shown.size(); ++i)
        if (shown[i].base == keep) selected = (int) i;
    if (selected < 0 && ! shown.empty()) selected = 0;

    auto n = (int) shown.size();
    saved.setButtonText("Saved "+String(favourites.size()));
    countLabel.setText (all.empty() ? String() : (n == 0 ? String ("0 results")
                                                          : String(n)), dontSendNotification);
    beatsList.updateContent();
    if(selected<=0)beatsList.setVerticalPosition(0);
    else if(beatsList.getHeight()>0)beatsList.scrollToEnsureRowIsOnscreen(selected);
    beatsList.repaint();
    showFiles();
    save();
    repaint();
}

void OracleEditor::toggleSaved(int row)
{
    if(row<0||row>=(int)shown.size())return;
    auto id=shown[(size_t)row].base;
    if(favourites.contains(id)) favourites.removeString(id);else favourites.add(id);
    proc.library->settings().setValue("favourites",favourites.joinIntoString("\n"));
    saved.setButtonText("Saved "+String(favourites.size()));
    if(saved.getToggleState())refilter();else beatsList.repaint();
}

void OracleEditor::selectBeat (int row)
{
    if (row < 0 || row >= (int) shown.size() || selected==row) return;
    if(proc.isPreviewing()&&proc.currentPreview()!=shown[(size_t)row].mp3)proc.stopPreview();
    selected = row;
    beatsList.updateContent();
    beatsList.repaint();
    showFiles();
    save();
}

void OracleEditor::showFiles()
{
    if (proc.sampler.playing) proc.sampler.stop();
    if (proc.isPreviewing() && (selected<0 || proc.currentPreview()!=shown[(size_t)selected].mp3)) proc.stopPreview();
    files.clear();
    if (selected >= 0 && selected < (int) shown.size())
    {
        auto& b = shown[(size_t) selected];
        beatTitle.setText (b.style + "  Beat " + String (b.number).paddedLeft ('0', 2), dontSendNotification);
        beatInfo.setText ("File " + String (b.bpm) + " BPM  ·  " + feelingsText (b.feelings) + "  ·  " + b.family, dontSendNotification);
        available=BeatLibrary::filesOf(b);
        fullRack=File();
        for(auto& f:available) {
            if(f.group!=BeatFile::OneTrack)continue;
            if(f.order==-100)fullRack=f.file;
            for(const auto& part:available) {
                if(part.group==BeatFile::OneTrack||part.group==BeatFile::DrumsAlone)continue;
                if(part.label==f.label && part.detail.containsIgnoreCase("bar")) {f.detail=part.detail;break;}
            }
        }
        listen.setEnabled (b.mp3.existsAsFile());
    }
    else
    {
        available.clear();fullRack=File();
        beatTitle.setText ({}, dontSendNotification);
        beatInfo.setText ({}, dontSendNotification);
        listen.setEnabled (false);
    }
    roll->load(fullRack);
    updateDeck();
    orbit->repaint();
    chooseGroup(group);
}

void OracleEditor::chooseGroup(int index)
{
    group=index;
    gmTab.setToggleState(group==0,dontSendNotification);
    partsTab.setToggleState(group==1,dontSendNotification);
    stemsTab.setToggleState(group==2,dontSendNotification);
    files.clear();
    int last=-1;
    for(const auto& f:available){
        auto tab=f.group==BeatFile::OneTrack?0:f.group==BeatFile::DrumsAlone?2:1;
        if(tab!=group)continue;
        if(last!=(int)f.group){
            const auto title=f.group==BeatFile::OneTrack?String("DRUMS + BASS"):BeatFile::groupName(f.group);
            files.push_back({true,title,{}});
            last=(int)f.group;
        }
        files.push_back({false,{},f});
    }
    proc.ui.setProperty("fileView",group,nullptr);
    filesList.setVerticalPosition(0);
    filesList.updateContent();
    filesList.repaint();
}

void OracleEditor::togglePreview (int row)
{
    if (row < 0 || row >= (int) shown.size()) return;
    auto& b = shown[(size_t) row];
    if (!b.mp3.existsAsFile()) {selectBeat(row); startMidi(); return;}
    if (proc.isPreviewing() && proc.currentPreview() == b.mp3) proc.stopPreview();
    else proc.playPreview (b.mp3);
    if (row != selected) selectBeat (row);
    beatsList.repaint();
}

void OracleEditor::dragOut (const File& f, Component* from)
{
    if (! f.existsAsFile()) return;
    hint.setText ("Dropped: " + f.getFileName(), dontSendNotification);
    DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, from);
}

void OracleEditor::chooseFolder()
{
    chooser = std::make_unique<FileChooser> ("Where is your MIDI DRUMS BIBLE folder?",
                                             proc.library->getRoot().exists() ? proc.library->getRoot()
                                                                              : File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Downloads"));
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                          [this] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f.isDirectory())
                              {
                                  proc.library->setRoot (f);
                                  if (f.getChildFile("ORACLE Kits").isDirectory()) proc.loadKits(f);
                              }
                              repaint();
                          });
}

File OracleEditor::gmFile() const
{
    return fullRack;
}

void OracleEditor::startMidi()
{
    if(!proc.sampler.ready) { pickBank(); return; }
    if(selected<0 || selected>=(int)shown.size()) return;
    proc.stopPreview();
    const auto& beat=shown[(size_t)selected];
    if(proc.sampler.audition(gmFile(),beat.bpm))
        hint.setText("Play MIDI uses the loaded kit. Listen plays the reference MP3 at its original tempo.",dontSendNotification);
    else hint.setText("Couldn't open the full GM song. Check the pack folder.",dontSendNotification);
}

void OracleEditor::pickBank()
{
    chooser=std::make_unique<FileChooser>("Choose ORACLE Kits or its parent folder",proc.library->getRoot());
    chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectDirectories,
        [this](const FileChooser& fc)
        {
            auto f=fc.getResult();
            if(f.isDirectory())
                hint.setText(proc.loadKits(f)?"Ten kits loaded. Click the ring or tap a pad.":"Choose the complete ORACLE Kits folder. Check all 10 kits.",dontSendNotification);
        });
}

void OracleEditor::timerCallback()
{
    auto t = proc.getHostBpm();
    if (!kitBox.isPopupActive()) kitBox.setSelectedId(proc.sampler.kit.load()+1,dontSendNotification);
    if (!input.isPopupActive()) input.setSelectedId(proc.sampler.mode.load()+1,dontSendNotification);
    if (!volume.isMouseButtonDown()) volume.setValue(proc.sampler.level.load()*100,dontSendNotification);
    songTempo.setButtonText("Use DAW");
    bpm.setAlpha(anySpeed.getToggleState()&&!bpm.isMouseOverOrDragging(true)?.48f:1.f);
    songTempo.setEnabled(t>0);
    const bool reference=proc.isPreviewing();
    const bool empty=all.empty();
    auto& sampler=proc.sampler;
    const bool loaded=sampler.ready.load();
    if(sampler.ready && sampler.artwork()!=artPath){
        artPath=sampler.artwork();
        // Render the original eclipse through a warm two-tone palette once per load.
        // Never change a shared ImageCache entry or do image work on the audio thread.
        art=ImageCache::getFromFile(artPath).createCopy();
        if(art.isValid()){
            Image::BitmapData pixels(art,Image::BitmapData::readWrite);
            Colour tones[256];
            for(int j=0;j<256;++j)
                tones[j]=j<120?Colour(0xff060504).interpolatedWith(Colour(0xff934923),j/120.f)
                       :j<210?Colour(0xff934923).interpolatedWith(Colour(0xffe6b353),(j-120)/90.f)
                             :Colour(0xffe6b353).interpolatedWith(Colour(0xfffff1bf),(j-210)/45.f);
            for(int v=0;v<pixels.height;++v)
                for(int u=0;u<pixels.width;++u){
                    auto c=pixels.getPixelColour(u,v);
                    int intensity=(c.getRed()*3+c.getGreen())/4;
                    pixels.setPixelColour(u,v,tones[intensity].withAlpha(c.getAlpha()));
                }
        }
        auto loadFace=[&](const String& name)->Typeface::Ptr {
            MemoryBlock data;
            auto file=artPath.getSiblingFile("Typography").getChildFile(name+".ttf");
            if(file.getSize()>0 && file.getSize()<1000000 && file.loadFileAsData(data))
                return Typeface::createSystemTypefaceFor(data.getData(),data.getSize());
            return {};
        };
        wordFace=loadFace("pirataone");
        titleFace=loadFace("cinzel");
        lnf.buttonFace=loadFace("poppins");
        beatTitle.setFont(titleFace?FontOptions(titleFace).withHeight(30.f).withKerningFactor(.015f)
                                  :uiFont(27.5f,Font::bold));
        brand=ImageCache::getFromFile(artPath.getSiblingFile("Grind Studio.png"));
        repaint();
    }
    const bool selectedNow=selected>=0 && selected<(int)shown.size();
    orbit->setTitle((sampler.playing||reference)?"Stop":empty?"Choose pack":loaded?"Play MIDI":"Choose WAV kits");
    listen.setButtonText(reference?"Stop MP3":"Listen");
    listen.setEnabled(reference||(selectedNow && shown[(size_t)selected].mp3!=File()));
    listen.setVisible(!empty);
    beatsList.setVisible(!empty);
    filesList.setVisible(!empty);
    findButton.setVisible(empty&&!proc.library->isScanning());
    kitBox.setEnabled(loaded);
    previous.setEnabled(loaded);next.setEnabled(loaded);
    bankButton.setButtonText(loaded?"Kits folder":"Load kits");
    bankButton.setToggleState(!loaded,dontSendNotification);
    const bool running=sampler.playing.load()||reference;
    const unsigned mask=sampler.meters.exchange(0);
    float peak=sampler.peak.exchange(0.f);
    bool changed=previousKit!=sampler.kit.load();
    previousKit=sampler.kit.load();
    const auto old=orbit->energy;
    orbit->energy=jmax(jmin(1.f,peak*1.7f),old*.84f);
    if(orbit->energy<.004f)orbit->energy=0;
    orbit->pulse=mask&1u ? 1.f:jmax(0.f,orbit->pulse-.066f);
    orbit->sweep=(float)(sampler.position.load()*MathConstants<double>::twoPi);
    if(running||old>0||orbit->pulse>0||orbit->energy>0||changed||wasPlaying!=running) orbit->repaint();
    if(wasPlaying!=running){beatsList.repaint();wasPlaying=running;}
    bool custom=false;
    for(int i=0;i<triggers.size();++i)
    {
        auto* pad=triggers[i];
        pad->setEnabled(loaded);
        custom|=pad->voice()!=0;
        if(pad->glow>0 || (mask&(1u<<i)) || changed){
            pad->glow=mask&(1u<<i)?1.f:jmax(0.f,pad->glow-.095f);
            pad->repaint();
        }
    }
    reset.setEnabled(custom);
    updateDeck();
   #if defined(ORACLE_TEST)
    const bool visible=isVisible();
   #else
    const bool visible=isShowing();
   #endif
    if(visible && (running || (++motionFrame%2)==0)){
        const float delta=running?1.f/36:1.f/18;
        flow+=delta*(.70f+orbit->energy*1.3f+(running?.23f:0.f));
        repaint(stage);
    }
    if(empty&&proc.library->isScanning()) repaint();
}

void OracleEditor::paint(Graphics& g)
{
    g.fillAll(bg);
    const int w=getWidth(), h=getHeight();
    g.setColour(Colour(0xff13100d));g.fillRect(0,0,w,59);
    g.setColour(line);g.drawHorizontalLine(59,0.f,(float)w);
    // The eye and faceted diamond from the ORACLE cover.
    ColourGradient foil(Colour(0xfffbeebf),0,11,Colour(0xffe9c983),0,48,false);
    foil.addColour(.38,Colour(0xffe2bd70));
    foil.addColour(.72,Colour(0xffaf843c));
    g.setGradientFill(foil);
    for(int i=0;i<36;++i){
        float theta=MathConstants<float>::twoPi*i/36.f;
        float dx=std::cos(theta),dy=std::sin(theta);
        float len=i%2?21.f:24.f;
        g.drawLine(41+dx*21.f,29.5f+dy*13.f,41+dx*len*1.17f,29.5f+dy*len*.93f,.9f);
    }
    Path eye;
    eye.startNewSubPath(22,29.5f);
    eye.quadraticTo(41,10,60,29.5f);eye.quadraticTo(41,49,22,29.5f);
    eye.closeSubPath();
    g.strokePath(eye,PathStrokeType(1.45f));
    g.drawEllipse(32.5f,21,17,17,1.1f);
    Path gem;
    gem.startNewSubPath(35,28);gem.lineTo(37.8f,25);gem.lineTo(44.2f,25);
    gem.lineTo(47,28);gem.lineTo(41,35.8f);gem.closeSubPath();g.fillPath(gem);
    if(wordFace)g.setFont(FontOptions(wordFace).withHeight(46.f).withKerningFactor(.048f));
    else g.setFont(uiFont(23.f,Font::bold).withKerningFactor(.11f));
    g.drawText("ORACLE",80,0,120,58,Justification::centredLeft);
    g.setColour(line);g.drawVerticalLine(207,16,43);
    if(brand.isValid()) {
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.drawImageWithin(brand,226,18,161,23,RectanglePlacement::centred);
    } else {
        type(g,dim,11.8f,.14f);g.drawText("GRIND STUDIO",226,12,161,36,Justification::centredLeft);
    }
    auto field=search.getBounds().toFloat();
    g.setColour(search.hasKeyboardFocus(false)?gold:line);g.drawHorizontalLine(search.getBottom()-1,field.getX(),field.getRight());
    auto sx=field.getX()+16,sy=field.getCentreY()-1;
    g.setColour(dim);g.drawEllipse(sx-5,sy-5,10,10,1.6f);g.drawLine(sx+3.8f,sy+3.8f,sx+8,sy+8,1.6f);
    type(g,dim,11.5f,.09f);g.drawText("OUTPUT",volume.getX()-69,12,65,35,Justification::centredRight);
    for(auto box:{left,right}) {
        auto b=box.toFloat();
        g.setColour(line);
        g.drawHorizontalLine(box.getY()+45,b.getX(),b.getRight());
        g.drawVerticalLine(box==left?box.getRight():box.getX(),b.getY(),b.getBottom());
    }
    type(g,text,12.7f,.13f);
    if(titleFace)g.setFont(FontOptions(titleFace).withHeight(15.f).withKerningFactor(.055f));
    g.drawText("LIBRARY",left.getX()+14,left.getY(),85,44,Justification::centredLeft);
    g.drawText("MIDI FILES",right.getX()+15,right.getY(),110,44,Justification::centredLeft);
    if(!all.empty() && shown.empty()){
        type(g,dim,15,0,false);
        g.drawFittedText(saved.getToggleState()&&favourites.isEmpty()?"Star a beat to save it here.":"No matches. Try Clear to see all beats.",left.reduced(24,60),centre,3);
    }
    if(all.empty()) {
        type(g,dim,15,0,false);
        g.drawFittedText(proc.library->isScanning()?"Reading your beats...":"Extract MIDI DRUMS BIBLE and select its main folder.",left.reduced(19,0).translated(0,-29),centre,3);
        g.drawFittedText("Full songs, sections and individual parts appear here.",right.reduced(24,0),centre,3);
    }
    {
        Graphics::ScopedSaveState saveState(g);
        g.reduceClipRegion(stage);
        g.setColour(Colour(0xff060504));g.fillRect(stage);
        auto mid=orbit->getBounds().getCentre().toFloat();
        float radius=orbit->getWidth()*.40f;
        if(art.isValid()){
            const float scale=radius/239.f;
            const auto location=AffineTransform::scale(scale).translated(mid.x-1566*scale,mid.y-356*scale);
            g.drawImageTransformed(art,location);
        }
        drawCurrent(g,stage,mid,radius,flow,orbit->energy,orbit->pulse);
        auto fog=bg;
        auto shade=ColourGradient(fog,0,(float)stage.getY(),fog,0,(float)stage.getBottom(),false);
        shade.addColour(.16,fog.withAlpha(.78f));
        shade.addColour(.31,fog.withAlpha(0.f));
        shade.addColour(.68,fog.withAlpha(0.f));
        shade.addColour(.84,fog.withAlpha(.83f));
        g.setGradientFill(shade);g.fillRect(stage);
        auto sides=ColourGradient(bg,(float)stage.getX(),0,bg,(float)stage.getRight(),0,false);
        sides.addColour(.13,bg.withAlpha(0.f));sides.addColour(.87,bg.withAlpha(0.f));
        g.setGradientFill(sides);g.fillRect(stage);
    }
    auto deck=h-deckHeight();
    g.setColour(line);g.drawHorizontalLine(deck,18.f,(float)w-18);
    g.setGradientFill(ColourGradient(Colour(0xff1b1712),0,(float)deck+44,Colour(0xff100e0b),0,(float)h-33,false));
    g.fillRect(0,deck+44,w,h-deck-77);
    g.setColour(line);g.drawHorizontalLine(deck+44,0.f,(float)w);g.drawHorizontalLine(h-33,0.f,(float)w);
    if(showKit){
        type(g,dim,11.6f,.06f);g.drawText("INPUT",input.getX()-58,deck+1,51,42,Justification::centredRight);
    }
    type(g,dim,11.4f,.10f);g.drawText("MIDI DRUMS BIBLE     /     1.3.0",w-247,h-30,226,29,Justification::centredRight);
}

void OracleEditor::resized()
{
    const int w=getWidth(), h=getHeight();
    auto head=Rectangle<int>(18,14,w-36,31);
    volume.setBounds(head.removeFromRight(165));
    head.removeFromRight(93);
    bankButton.setBounds(head.removeFromRight(100));
    head.removeFromRight(7);
    folderButton.setBounds(head.removeFromRight(103));
    auto row=Rectangle<int>(18,73,w-36,32);
    speedLabel.setBounds(row.removeFromLeft(62));
    anySpeed.setBounds(row.removeFromLeft(75));row.removeFromLeft(6);
    bpm.setBounds(row.removeFromLeft(jlimit(154,270,w/6)));row.removeFromLeft(4);
    songTempo.setBounds(row.removeFromLeft(90));row.removeFromLeft(6);
    halfDouble.setBounds(row.removeFromLeft(110));row.removeFromLeft(16);
    styleLabel.setBounds(row.removeFromLeft(54));
    styleBox.setBounds(row.removeFromLeft(row.getWidth()/2));row.removeFromLeft(7);
    search.setBounds(row);
    auto mood=Rectangle<int>(18,113,w-36,29);
    feelLabel.setBounds(mood.removeFromLeft(60));
    for(int i=0;i<feelings.size();++i)
        feelings[i]->setBounds(mood.removeFromLeft(mood.getWidth()/(feelings.size()-i)).reduced(3,0));
    stage=Rectangle<int>(18,156,w-36,h-deckHeight()-169);
    int column=roundToInt(stage.getWidth()*.268f);
    left=stage.removeFromLeft(column);stage.removeFromLeft(7);
    right=stage.removeFromRight(column);stage.removeFromRight(7);
    countLabel.setBounds(left.getX()+78,left.getY()+7,54,31);
    saved.setBounds(left.getRight()-105,left.getY()+8,94,29);
    countLabel.setJustificationType(Justification::centredRight);
    beatsList.setBounds(left.reduced(3,0).withTrimmedTop(50).withTrimmedBottom(45));
    auto foot=left.reduced(10,0).withY(left.getBottom()-40).withHeight(35);
    clear.setBounds(foot.removeFromLeft(foot.getWidth()/3));
    ask.setBounds(foot.withTrimmedLeft(6));
    auto tabs=right.reduced(8,0).withY(right.getY()+52).withHeight(27);
    gmTab.setBounds(tabs.removeFromLeft(tabs.getWidth()/3).reduced(2,0));
    partsTab.setBounds(tabs.removeFromLeft(tabs.getWidth()/2).reduced(2,0));
    stemsTab.setBounds(tabs.reduced(2,0));
    listen.setBounds(right.getRight()-93,right.getY()+8,82,29);
    filesList.setBounds(right.reduced(3,0).withTrimmedTop(80).withTrimmedBottom(6));
    auto lower=stage.getBottom();
    int diameter=jmin(stage.getHeight()-148,stage.getWidth()-30);
    orbit->setBounds(stage.withSizeKeepingCentre(diameter,diameter).translated(0,4));
    beatTitle.setBounds(stage.withY(stage.getY()+9).withHeight(33));
    beatInfo.setBounds(stage.reduced(7,0).withY(stage.getY()+41).withHeight(21));
    auto kits=stage.withSizeKeepingCentre(266,37).withY(lower-52);
    previous.setBounds(kits.removeFromLeft(35));
    next.setBounds(kits.removeFromRight(35));
    kitBox.setBounds(kits.reduced(7,0));
    findButton.setBounds(left.withSizeKeepingCentre(left.getWidth()-34,36).translated(0,39));
    const int top=h-deckHeight();
    midiTab.setBounds(18,top+3,67,39);
    kitTab.setBounds(85,top+3,60,39);
    backPage.setBounds(166,top+7,31,31);
    pageStatus.setBounds(199,top+5,146,34);
    forwardPage.setBounds(347,top+7,31,31);
    input.setBounds(218,top+6,176,31);
    reset.setBounds(402,top+6,110,31);
    clockStatus.setBounds(w-455,top+4,225,36);
    syncButton.setBounds(w-218,top+3,100,39);
    originalButton.setBounds(w-118,top+3,100,39);
    roll->setBounds(18,top+45,w-36,h-top-79);
    auto padsRow=Rectangle<int>(15,top+44,w-30,h-top-77);
    for(int i=0;i<triggers.size();++i)
        triggers[i]->setBounds(padsRow.removeFromLeft(padsRow.getWidth()/(triggers.size()-i)));
    hint.setBounds(16,h-30,w-190,29);
}
