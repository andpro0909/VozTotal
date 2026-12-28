// VozTotal - interfaz. El color indica la etapa: afinar, limpiar, dar caracter, abrir el espacio.
namespace ui {
const Colour bg(0xff141024), card(0xff1f1a35), well(0xff120e22), line(0xff342c55),
             ink(0xfff4f0ff), dim(0xff9d94bd),
             tune(0xff4ff2c2), clean(0xff62b6ff), tone(0xffff7d66), space(0xffc59bff), master(0xffffe3a8);
inline String tr(const char* s){ return String::fromUTF8(s); }
inline Font font(float h,bool bold=false){ return Font(h,bold?Font::bold:Font::plain); }
}

struct Look : LookAndFeel_V4 {
    Look(){ using namespace ui;
        setColour(ComboBox::textColourId,ink); setColour(ComboBox::backgroundColourId,well);
        setColour(PopupMenu::backgroundColourId,card); setColour(PopupMenu::textColourId,ink);
        setColour(PopupMenu::highlightedBackgroundColourId,line); setColour(PopupMenu::highlightedTextColourId,ink);
        setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack); setColour(Slider::textBoxTextColourId,ink);
        setColour(Slider::textBoxHighlightColourId,space.withAlpha(0.4f));
        setColour(TextEditor::backgroundColourId,Colours::transparentBlack); setColour(TextEditor::textColourId,ink);
        setColour(TextEditor::outlineColourId,Colours::transparentBlack); setColour(TextEditor::focusedOutlineColourId,Colours::transparentBlack);
        setColour(CaretComponent::caretColourId,ink); setColour(Label::textColourId,dim); }

    Font getComboBoxFont(ComboBox&) override { return ui::font(15); }
    Font getPopupMenuFont() override { return ui::font(15); }
    Font getTextButtonFont(TextButton&,int) override { return ui::font(15,true); }

    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float a0,float a1,Slider& s) override {
        auto c=Rectangle<float>((float)x,(float)y,(float)w,(float)h).getCentre();
        float r=jmin(w,h)*0.5f-4, a=a0+pos*(a1-a0), th=jmax(3.5f,r*0.13f);
        auto col=s.findColour(Slider::rotarySliderFillColourId);
        // los controles de ganancia +/- se dibujan desde el cero
        float from=a0; if(s.getMinimum()<0 && s.getMaximum()>0) from=a0+(float)s.valueToProportionOfLength(0.0)*(a1-a0);
        Path track,val; track.addCentredArc(c.x,c.y,r,r,0,a0,a1,true); val.addCentredArc(c.x,c.y,r,r,0,jmin(from,a),jmax(from,a),true);
        PathStrokeType st(th,PathStrokeType::curved,PathStrokeType::rounded);
        g.setColour(ui::well); g.strokePath(track,st);
        g.setColour(col.withAlpha(0.18f)); g.strokePath(val,PathStrokeType(th+6,PathStrokeType::curved,PathStrokeType::rounded));
        g.setColour(col); g.strokePath(val,st);
        float k=r-th-3;
        g.setColour(Colours::black.withAlpha(0.30f)); g.fillEllipse(c.x-k,c.y-k+3,2*k,2*k);
        g.setGradientFill(ColourGradient(Colour(0xff4a416f),c.x,c.y-k,Colour(0xff221c3a),c.x,c.y+k,false)); g.fillEllipse(c.x-k,c.y-k,2*k,2*k);
        g.setColour(Colours::white.withAlpha(s.isMouseOverOrDragging()?0.35f:0.10f)); g.drawEllipse(c.x-k,c.y-k,2*k,2*k,1.2f);
        g.setColour(ui::ink);
        g.drawLine(c.x+std::sin(a)*k*0.42f,c.y-std::cos(a)*k*0.42f,c.x+std::sin(a)*k*0.84f,c.y-std::cos(a)*k*0.84f,jmax(2.5f,k*0.12f)); }

    // interruptor tipo pastilla para encender cada modulo
    void drawToggleButton(Graphics& g,ToggleButton& b,bool over,bool) override {
        auto r=b.getLocalBounds().toFloat().withSizeKeepingCentre(32,18); bool on=b.getToggleState();
        auto col=b.findColour(ToggleButton::tickColourId);
        g.setColour(on?col:ui::well); g.fillRoundedRectangle(r,9);
        g.setColour(on?col:ui::line.brighter(over?0.5f:0.2f)); g.drawRoundedRectangle(r,9,1.2f);
        g.setColour(on?ui::bg:ui::dim); g.fillEllipse(on?r.getRight()-16:r.getX()+2,r.getY()+2,14,14);
        if(b.hasKeyboardFocus(false)){ g.setColour(ui::ink); g.drawRoundedRectangle(r.expanded(2),11,1); } }

    void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool over,bool down) override {
        auto r=b.getLocalBounds().toFloat().reduced(1);
        bool primary=b.getComponentID()=="primary";
        if(primary) g.setGradientFill(ColourGradient(ui::space,r.getX(),0,ui::tone,r.getRight(),0,false));
        else g.setColour(ui::line);
        g.fillRoundedRectangle(r,r.getHeight()*0.5f);
        if(over||down){ g.setColour(Colours::white.withAlpha(down?0.25f:0.12f)); g.fillRoundedRectangle(r,r.getHeight()*0.5f); }
        if(b.hasKeyboardFocus(false)){ g.setColour(ui::ink); g.drawRoundedRectangle(r,r.getHeight()*0.5f,1.5f); } }
    void drawButtonText(Graphics& g,TextButton& b,bool,bool) override {
        g.setColour(b.getComponentID()=="primary"?ui::bg:ui::ink); g.setFont(getTextButtonFont(b,b.getHeight()));
        g.drawText(b.getButtonText(),b.getLocalBounds(),Justification::centred); }

    void drawComboBox(Graphics& g,int w,int h,bool,int,int,int,int,ComboBox& b) override {
        Rectangle<float> r(0.5f,0.5f,w-1.f,h-1.f);
        g.setColour(ui::well); g.fillRoundedRectangle(r,8);
        g.setColour(b.hasKeyboardFocus(true)?ui::space:ui::line); g.drawRoundedRectangle(r,8,1);
        Path p; float cx=w-17.f, cy=h*0.5f; p.startNewSubPath(cx-4,cy-2); p.lineTo(cx,cy+2); p.lineTo(cx+4,cy-2);
        g.setColour(ui::dim); g.strokePath(p,PathStrokeType(1.8f)); }
};

struct Panel { const char* title; int on; Rectangle<int> r; Colour col; };
static const Panel panels[]={
 {"Afinador",TUNE_ON,{16,104,312,560},ui::tune},
 {"Ecualizador",EQ1_ON,{340,104,500,258},ui::clean},
 {"Suavizador",SOOTHE_ON,{852,104,252,258},ui::clean},
 {"De-esser",DS_ON,{340,372,120,140},ui::clean},
 {"Compresor",COMP_ON,{468,372,278,140},ui::tone},
 {u8"Saturaci\u00f3n",SAT_ON,{754,372,136,140},ui::tone},
 {"Brillo",BRI_ON,{898,372,98,140},ui::tone},
 {u8"Est\u00e9reo",ST_ON,{1004,372,100,140},ui::space},
 {"Color",EQ2_ON,{340,522,372,142},ui::space},
 {"Salida",-1,{724,522,380,142},ui::master}};

// x,y = esquina; w = ancho; h = alto de rueda + valor
struct Knob { P id; const char* name; int panel,x,y,w,h; };
static const Knob knobList[]={
 {SPEED,"Velocidad",0,44,530,112,112},{TUNE_AMT,u8"Correcci\u00f3n",0,188,530,112,112},
 {LOWCUT,"Corte",1,386,266,96,86},{MUD,"Barro",1,542,266,96,86},{PRES,"Presencia",1,698,266,96,86},
 {SOOTHE_AMT,"Cantidad",2,930,266,96,86},
 {DS_AMT,"Cantidad",3,354,421,92,84},
 {THRESH,"Umbral",4,475,421,88,84},{RATIO,"Ratio",4,563,421,88,84},{MAKEUP,"Ganancia",4,651,421,88,84},
 {DRIVE,"Drive",5,776,421,92,84},{BRIGHT,"Nivel",6,903,421,88,84},{WIDTH,"Anchura",7,1010,421,88,84},
 {BODY,"Cuerpo",8,368,570,88,88},{MID,"Medios",8,482,570,88,88},{AIR,"Aire",8,596,570,88,88},
 {OUT,"Volumen",9,736,570,88,88}};

// Todo se dibuja en un lienzo fijo de 1120x680; el editor lo escala al tamano de la ventana
struct Panelboard : Component {
    static const int W=1120, H=680;
    Proc& proc; ComboBox style,key,scale; TextButton ai{"IA: mejorar mi voz"},send{"Pedir"};
    TextEditor box; Label msg; OwnedArray<Slider> knobs; OwnedArray<ToggleButton> toggles;
    OwnedArray<AudioProcessorValueTreeState::SliderAttachment> sa; OwnedArray<AudioProcessorValueTreeState::ButtonAttachment> ba;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> ka,ca; bool waiting=false; int ticks=0;
    float shownCents=0, meterDb=-60, holdDb=-60; int holdTicks=0;

    Panelboard(Proc& p):proc(p){
        for(auto* c:std::initializer_list<Component*>{&style,&key,&scale,&ai,&send,&box,&msg}) addAndMakeVisible(c);
        style.setBounds(196,20,268,36); ai.setBounds(476,20,184,36); box.setBounds(674,21,338,34); send.setBounds(1016,21,86,34);
        msg.setBounds(476,62,628,24); msg.setFont(ui::font(14)); ai.setComponentID("primary");
        key.setBounds(32,478,108,34); scale.setBounds(148,478,164,34);
        box.setFont(ui::font(15)); box.setIndents(14,8);
        box.setTextToShowWhenEmpty(ui::tr(u8"Pide: m\u00e1s brillo, menos graves..."),ui::dim);
        style.setTextWhenNothingSelected("Estilo de artista...");
        for(int i=0;i<(int)styles.size();i++) style.addItem(styles[i].name,i+1);
        style.onChange=[this]{ int i=style.getSelectedId()-1; if(i>=0) for(auto& v:styles[i].v) proc.set(v.first,v.second); };
        key.addItemList({"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"},1);
        scale.addItemList({ui::tr(u8"Crom\u00e1tica"),"Mayor","Menor"},1);
        ka=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,"key",key);
        ca=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,"scale",scale);
        for(auto& k:knobList){ auto* s=knobs.add(new Slider(Slider::RotaryHorizontalVerticalDrag,Slider::TextBoxBelow));
            s->setColour(Slider::rotarySliderFillColourId,panels[k.panel].col); s->setTextBoxStyle(Slider::TextBoxBelow,false,k.w,18);
            s->setTitle(ui::tr(k.name)); addAndMakeVisible(s); s->setBounds(k.x,k.y,k.w,k.h);
            sa.add(new AudioProcessorValueTreeState::SliderAttachment(proc.state,defs[k.id].id,*s));
            setUnits(*s,k.id); }
        for(auto& q:panels) if(q.on>=0){ auto* t=toggles.add(new ToggleButton()); addAndMakeVisible(t);
            t->setColour(ToggleButton::tickColourId,q.col); t->setTitle(ui::tr(q.title)); t->setBounds(q.r.getX()+8,q.r.getY()+7,34,22);
            ba.add(new AudioProcessorValueTreeState::ButtonAttachment(proc.state,defs[q.on].id,*t)); }
        ai.onClick=[this]{ proc.listen(); waiting=true; ticks=0; };
        send.onClick=[this]{ msg.setText(proc.ask(box.getText()),dontSendNotification); };
        box.onReturnKey=send.onClick;
        setSize(W,H); refreshDimming(); }

    // al heredar el Look del editor, rehace las cajas de valor con sus colores
    void parentHierarchyChanged() override { for(auto* s:knobs) s->sendLookAndFeelChange(); }

    // valores con unidades (despues del attachment, que pone su propio formato)
    static void setUnits(Slider& s,P id){
        s.textFromValueFunction=[id](double v)->String{
            auto db=[](double x){ return (x>0.04?"+":"")+String(std::abs(x)<0.05?0.0:x,1)+" dB"; };
            switch(id){
                case SPEED: return String(roundToInt(v))+" ms";
                case LOWCUT: return String(roundToInt(v))+" Hz";
                case RATIO: return String(v,1)+":1";
                case MUD: case PRES: case THRESH: case MAKEUP: case BRIGHT: case BODY: case MID: case AIR: case OUT: return db(v);
                default: return String(roundToInt(v*100))+"%"; } };
        s.valueFromTextFunction=[id](const String& t){ double v=t.getDoubleValue();
            return (id==SOOTHE_AMT||id==TUNE_AMT||id==DS_AMT||id==DRIVE||id==WIDTH)?v/100.0:v; };
        s.updateText(); }

    void refreshDimming(){
        for(int i=0;i<knobs.size();i++){ int on=panels[knobList[i].panel].on;
            knobs[i]->setAlpha(on<0||proc.get((P)on)>0.5f?1.f:0.35f); } }

    void tick(){
        if(waiting){ ticks++;
            int pct=jlimit(0,100,(int)(100*proc.heard/(proc.getSampleRate()*5)));
            msg.setText("Escuchando tu voz... "+String(pct)+"%  (dale a play y canta)",dontSendNotification);
            if(proc.left<=0 || ticks>24*20){ proc.left=0; waiting=false; msg.setText(proc.apply(),dontSendNotification); } }
        float db=Decibels::gainToDecibels(proc.chain.level,-60.f); meterDb=db;
        if(db>=holdDb){ holdDb=db; holdTicks=36; } else if(--holdTicks<0) holdDb=jmax(db,holdDb-1.0f);
        refreshDimming(); repaint(); }

    void paint(Graphics& g) override {
        using namespace ui;
        g.fillAll(bg);
        g.setGradientFill(ColourGradient(space.withAlpha(0.16f),170,0,space.withAlpha(0.f),170,300,true)); g.fillRect(0,0,W,320);
        g.setColour(well); g.fillRoundedRectangle(box.getBounds().toFloat(),17); g.setColour(line); g.drawRoundedRectangle(box.getBounds().toFloat(),17,1);
        drawLogo(g);
        for(auto& q:panels){ auto r=q.r.toFloat(); bool on=q.on<0||proc.get((P)q.on)>0.5f;
            g.setColour(card); g.fillRoundedRectangle(r,14);
            g.setGradientFill(ColourGradient(q.col.withAlpha(on?0.11f:0.f),0,r.getY(),q.col.withAlpha(0.f),0,r.getY()+70,false)); g.fillRoundedRectangle(r,14);
            g.setColour(Colours::white.withAlpha(0.07f)); g.drawRoundedRectangle(r.reduced(0.5f),14,1);
            bool big=q.r.getWidth()>200;
            g.setColour(on?ink:dim); g.setFont(font(big?17.f:14.f,true));
            g.drawText(tr(q.title),q.r.getX()+(q.on<0?16:48),q.r.getY()+9,160,18,Justification::left); }
        g.setColour(dim); g.setFont(font(13));
        for(auto& k:knobList) g.drawText(tr(k.name),k.x-8,k.y-15,k.w+16,14,Justification::centred);
        drawTuner(g); drawEq(g); drawSoothe(g); drawMeter(g); }

    void drawLogo(Graphics& g){
        static const float hs[]={10,22,34,18,28,12};
        for(int i=0;i<6;i++){ g.setColour(ui::tune.interpolatedWith(ui::tone,i/5.f));
            g.fillRoundedRectangle(20+i*7.f,38-hs[i]*0.5f,4,hs[i],2); }
        g.setColour(ui::ink); g.setFont(ui::font(28,true)); g.drawText("VozTotal",70,20,124,36,Justification::left); }

    void drawTuner(Graphics& g){
        using namespace ui;
        static const char* names[]={"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
        float f=proc.chain.f0, cx=172, cy=288; bool on=proc.get(TUNE_ON)>0.5f, has=on&&f>0;
        String note="--"; float cents=0;
        if(has){ float m=69+12*std::log2(f/440); int n=roundToInt(m); note=names[((n%12)+12)%12]; cents=(m-n)*100; }
        shownCents+=(cents-shownCents)*0.35f; bool inTune=has&&std::abs(shownCents)<8;
        Colour c=inTune?tune:master;
        g.setGradientFill(ColourGradient(c.withAlpha(has?0.22f:0.05f),cx,cy,c.withAlpha(0.f),cx,cy+140,true)); g.fillEllipse(cx-140,cy-140,280,280);
        for(int i=0;i<41;i++){ float a=(i-20)*0.11f, d=std::abs((i-20)*2.5f-shownCents); bool lit=has&&d<3.8f, mid=i==20;
            float r0=116, r1=lit?142.f:(mid?138.f:128.f);
            g.setColour(lit?c:(mid?dim:line));
            g.drawLine(cx+std::sin(a)*r0,cy-std::cos(a)*r0,cx+std::sin(a)*r1,cy-std::cos(a)*r1,lit?5.f:2.5f); }
        g.setColour(well); g.fillEllipse(cx-100,cy-100,200,200);
        g.setColour(has?c:line); g.drawEllipse(cx-100,cy-100,200,200,2.5f);
        g.setColour(has?ink:dim); g.setFont(font(76,true)); g.drawText(note,(int)cx-95,(int)cy-52,190,80,Justification::centred);
        int ct=roundToInt(shownCents);
        String t=!on?String("apagado"):!has?String("canta algo"):inTune?String("afinado"):(ct>0?"+":"")+String(ct)+" cents";
        g.setColour(has?c:dim); g.setFont(font(16,true)); g.drawText(t,(int)cx-70,(int)cy+38,140,22,Justification::centred);
        g.setColour(dim); g.setFont(font(13));
        g.drawText("bajo",40,372,60,16,Justification::centred); g.drawText("alto",244,372,60,16,Justification::centred);
        g.drawText("Tono",32,458,100,16,Justification::left); g.drawText("Escala",148,458,100,16,Justification::left); }

    void drawEq(Graphics& g){
        using namespace ui;
        const float x0=356, wd=468, y0=144, ht=96, zero=y0+46;
        g.setColour(well); g.fillRoundedRectangle(x0,y0,wd,ht,8);
        auto xOf=[&](double hz){ return x0+(float)(std::log(hz/20)/std::log(1000.0))*wd; };
        g.setFont(font(11));
        const std::pair<double,const char*> marks[]={{100,"100"},{1000,"1k"},{10000,"10k"}};
        for(auto& m:marks){ float x=xOf(m.first); g.setColour(line.withAlpha(0.6f)); g.fillRect(x,y0+4,1.f,ht-8);
            g.setColour(dim.withAlpha(0.8f)); g.drawText(m.second,(int)x+4,(int)(y0+ht-16),30,12,Justification::left); }
        g.setColour(line); g.fillRect(x0+4,zero,wd-8,1.f);
        double sr=proc.getSampleRate()>0?proc.getSampleRate():48000; Biquad b[3];
        b[0].design(0,sr,proc.get(LOWCUT),0); b[1].design(1,sr,300,proc.get(MUD)); b[2].design(1,sr,3500,proc.get(PRES));
        bool on=proc.get(EQ1_ON)>0.5f;
        auto yAt=[&](double hz){ float db=0; if(on) for(auto& q:b) db+=q.mag(hz,sr); return jlimit(y0+4,y0+ht-4,zero-db*4); };
        Path curve; const int N=234;
        for(int i=0;i<=N;i++){ float x=x0+wd*i/N, y=yAt(20*std::pow(1000.0,i/(double)N)); if(i==0) curve.startNewSubPath(x,y); else curve.lineTo(x,y); }
        Path fill(curve); fill.lineTo(x0+wd,zero); fill.lineTo(x0,zero); fill.closeSubPath();
        g.setColour(clean.withAlpha(0.18f)); g.fillPath(fill);
        g.setColour(on?clean:dim); g.strokePath(curve,PathStrokeType(2.5f,PathStrokeType::curved,PathStrokeType::rounded));
        if(on) for(double hz:{(double)proc.get(LOWCUT),300.0,3500.0}){ float x=xOf(hz), y=yAt(hz);
            g.setColour(well); g.fillEllipse(x-5,y-5,10,10); g.setColour(ink); g.drawEllipse(x-4,y-4,8,8,1.8f); } }

    void drawSoothe(Graphics& g){
        using namespace ui;
        g.setColour(well); g.fillRoundedRectangle(868,144,220,96,8);
        bool on=proc.get(SOOTHE_ON)>0.5f;
        for(int i=0;i<Smoother::B;i++){ float v=on?proc.chain.sm.red[i]:0, x=875.f+i*8.6f;
            g.setColour(line); g.fillRoundedRectangle(x,152,6,3,1.5f);
            if(v>0.005f){ g.setColour(clean); g.fillRoundedRectangle(x,152,6,jmax(3.f,jmin(1.f,v)*70),3); } }
        g.setColour(dim.withAlpha(0.8f)); g.setFont(font(11));
        g.drawText("200 Hz",875,224,60,12,Justification::left); g.drawText("12 kHz",1021,224,60,12,Justification::right); }

    void drawMeter(Graphics& g){
        using namespace ui;
        const float x0=842, y0=584; const int N=32; const float seg=7.6f;
        auto norm=[](float db){ return jlimit(0.f,1.f,(db+60)/60); };
        int lit=roundToInt(norm(meterDb)*N), hold=roundToInt(norm(holdDb)*N)-1;
        for(int i=0;i<N;i++){ float db=-60+60.f*(i+1)/N;
            Colour c=db>-3?Colour(0xffff4d5e):db>-12?master:tune;
            g.setColour(i<lit||(i==hold&&holdDb>-59)?c:well); g.fillRoundedRectangle(x0+i*seg,y0,5.4f,22,1.5f); }
        g.setColour(dim); g.setFont(font(11));
        for(int db:{-48,-36,-24,-12,0}){ float x=x0+norm((float)db)*N*seg;
            g.drawText(String(db),(int)x-18,(int)y0+28,32,12,Justification::centred); }
        g.setFont(font(13)); g.drawText("Nivel de salida",(int)x0,(int)y0-20,160,16,Justification::left);
        g.setColour(meterDb>-1?Colour(0xffff4d5e):ink); g.setFont(font(13,true));
        g.drawText(holdDb>-59?String(holdDb,1)+" dB":String("sin sonido"),(int)x0+130,(int)y0-20,113,16,Justification::right); }
};

struct Editor : AudioProcessorEditor, Timer {
    Look look; Panelboard board;
    Editor(Proc& p):AudioProcessorEditor(p),board(p){
        setLookAndFeel(&look); addAndMakeVisible(board);
        // ventana redimensionable manteniendo la proporcion
        setResizable(true,true); setResizeLimits(840,510,1680,1020);
        getConstrainer()->setFixedAspectRatio((double)Panelboard::W/Panelboard::H);
        setSize(Panelboard::W,Panelboard::H); startTimerHz(24); }
    ~Editor() override { setLookAndFeel(nullptr); }
    void resized() override { board.setTransform(AffineTransform::scale(getWidth()/(float)Panelboard::W)); }
    void paint(Graphics& g) override { g.fillAll(ui::bg); }
    void timerCallback() override { board.tick(); }
};
