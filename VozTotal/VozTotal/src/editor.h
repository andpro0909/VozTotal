struct Look : LookAndFeel_V4 {
    Look(){ setColour(ComboBox::backgroundColourId,Colour(0xff222633)); setColour(PopupMenu::backgroundColourId,Colour(0xff222633));
        setColour(TextButton::buttonColourId,Colour(0xff6c4cff)); setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
        setColour(TextEditor::backgroundColourId,Colour(0xff222633)); }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float a0,float a1,Slider& s) override {
        auto c=Rectangle<float>((float)x,(float)y,(float)w,(float)h).getCentre(); float r=jmin(w,h)*0.5f-4, a=a0+pos*(a1-a0);
        g.setGradientFill(ColourGradient(Colour(0xff454b60),c.x,c.y-r,Colour(0xff14161f),c.x,c.y+r,false)); g.fillEllipse(c.x-r+5,c.y-r+5,2*r-10,2*r-10);
        Path bg,fg; bg.addCentredArc(c.x,c.y,r,r,0,a0,a1,true); fg.addCentredArc(c.x,c.y,r,r,0,a0,a,true);
        g.setColour(Colour(0xff2c3040)); g.strokePath(bg,PathStrokeType(4));
        g.setColour(s.findColour(Slider::rotarySliderFillColourId)); g.strokePath(fg,PathStrokeType(4));
        g.setColour(Colours::white); g.drawLine(c.x,c.y,c.x+std::sin(a)*(r-7),c.y-std::cos(a)*(r-7),2.5f); }
};

struct Panel { const char* title; int on; Rectangle<int> r; uint32 col; };
static const Panel panels[]={
 {"TUNE",TUNE_ON,{10,90,300,540},0xff00e0c6},
 {"ECUALIZADOR",EQ1_ON,{320,90,470,250},0xff4da3ff},
 {"SUAVIZADOR",SOOTHE_ON,{800,90,310,250},0xffff6ad5},
 {"DE-ESSER",DS_ON,{320,350,110,135},0xffffb347},
 {"COMPRESOR",COMP_ON,{440,350,340,135},0xffff5c5c},
 {"SATURACION",SAT_ON,{790,350,100,135},0xffff8c42},
 {"BRILLO",BRI_ON,{900,350,100,135},0xfffff275},
 {"STEREO",ST_ON,{1010,350,100,135},0xff8be04e},
 {"EQ COLOR",EQ2_ON,{320,495,340,135},0xffb18cff},
 {"SALIDA",-1,{670,495,440,135},0xffcfd6e6}};
struct Knob { P id; const char* name; int panel,x,y; };
static const Knob knobList[]={ {SPEED,"Velocidad",0,40,450},{TUNE_AMT,"Correccion",0,180,450},
 {LOWCUT,"Corte",1,370,245},{MUD,"Barro",1,510,245},{PRES,"Presencia",1,650,245},
 {SOOTHE_AMT,"Cantidad",2,910,245},{DS_AMT,"Cantidad",3,330,380},
 {THRESH,"Umbral",4,460,380},{RATIO,"Ratio",4,565,380},{MAKEUP,"Ganancia",4,670,380},
 {DRIVE,"Drive",5,795,380},{BRIGHT,"Brillo",6,905,380},{WIDTH,"Anchura",7,1015,380},
 {BODY,"Cuerpo",8,340,525},{MID,"Medios",8,445,525},{AIR,"Aire",8,550,525},{OUT,"Volumen",9,690,525}};

struct Editor : AudioProcessorEditor, Timer {
    Proc& proc; Look look; ComboBox style,key,scale; TextButton ai{"IA: MEJORAR MI VOZ"},send{"PEDIR"};
    TextEditor box; Label msg; OwnedArray<Slider> knobs; OwnedArray<ToggleButton> toggles;
    OwnedArray<AudioProcessorValueTreeState::SliderAttachment> sa; OwnedArray<AudioProcessorValueTreeState::ButtonAttachment> ba;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> ka,ca; bool waiting=false; int ticks=0;

    Editor(Proc& p):AudioProcessorEditor(p),proc(p){
        setLookAndFeel(&look);
        for(auto* c:std::initializer_list<Component*>{&style,&key,&scale,&ai,&send,&box,&msg}) addAndMakeVisible(c);
        style.setBounds(200,16,260,32); ai.setBounds(470,16,180,32); box.setBounds(662,16,336,32); send.setBounds(1008,16,100,32);
        msg.setBounds(200,54,900,24); key.setBounds(30,390,125,30); scale.setBounds(165,390,125,30);
        box.setTextToShowWhenEmpty("Pide: mas brillo, menos graves...",Colours::grey);
        style.setTextWhenNothingSelected("Estilo de artista...");
        for(int i=0;i<(int)styles.size();i++) style.addItem(styles[i].name,i+1);
        style.onChange=[this]{ int i=style.getSelectedId()-1; if(i>=0) for(auto& v:styles[i].v) proc.set(v.first,v.second); };
        key.addItemList({"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"},1);
        scale.addItemList({"Cromatica","Mayor","Menor"},1);
        ka=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,"key",key);
        ca=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,"scale",scale);
        for(auto& k:knobList){ auto* s=knobs.add(new Slider(Slider::RotaryHorizontalVerticalDrag,Slider::TextBoxBelow));
            s->setColour(Slider::rotarySliderFillColourId,Colour(panels[k.panel].col)); s->setTextBoxStyle(Slider::TextBoxBelow,false,70,16);
            addAndMakeVisible(s); s->setBounds(k.x,k.y+12,90,k.panel==0?100:82);
            sa.add(new AudioProcessorValueTreeState::SliderAttachment(proc.state,defs[k.id].id,*s)); }
        for(auto& q:panels) if(q.on>=0){ auto* t=toggles.add(new ToggleButton()); addAndMakeVisible(t);
            t->setColour(ToggleButton::tickColourId,Colour(q.col)); t->setBounds(q.r.getRight()-30,q.r.getY()+4,28,24);
            ba.add(new AudioProcessorValueTreeState::ButtonAttachment(proc.state,defs[q.on].id,*t)); }
        ai.onClick=[this]{ proc.listen(); waiting=true; ticks=0; };
        send.onClick=[this]{ msg.setText(proc.ask(box.getText()),dontSendNotification); };
        box.onReturnKey=send.onClick;
        startTimerHz(24); setSize(1120,640); }
    ~Editor() override { setLookAndFeel(nullptr); }

    void timerCallback() override {
        if(waiting){ ticks++;
            int pct=jlimit(0,100,(int)(100*proc.heard/(proc.getSampleRate()*5)));
            msg.setText("Escuchando tu voz... "+String(pct)+"%  (dale a play y canta)",dontSendNotification);
            if(proc.left<=0 || ticks>24*20){ proc.left=0; waiting=false; msg.setText(proc.apply(),dontSendNotification); } }
        repaint(); }

    void paint(Graphics& g) override {
        g.fillAll(Colour(0xff0d0f16));
        g.setColour(Colours::white); g.setFont(Font(30.0f,Font::bold)); g.drawText("VozTotal",16,12,180,40,Justification::left);
        for(auto& q:panels){ auto r=q.r.toFloat();
            g.setGradientFill(ColourGradient(Colour(0xff1d2130),0,r.getY(),Colour(0xff12141d),0,r.getBottom(),false)); g.fillRoundedRectangle(r,10);
            g.setColour(Colour(q.col).withAlpha(0.5f)); g.drawRoundedRectangle(r,10,1.2f);
            g.setColour(Colour(q.col)); g.setFont(Font(14.0f,Font::bold)); g.drawText(q.title,q.r.getX()+10,q.r.getY()+6,160,18,Justification::left); }
        g.setColour(Colours::lightgrey); g.setFont(12.0f);
        for(auto& k:knobList) g.drawText(k.name,k.x,k.y-2,90,14,Justification::centred);
        // afinador: rueda de nota
        static const char* names[]={"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
        float f=proc.chain.f0, cx=160, cy=245; String note="--"; float cents=0;
        if(f>0){ float m=69+12*std::log2(f/440); int n=roundToInt(m); note=names[((n%12)+12)%12]; cents=(m-n)*100; }
        for(int i=0;i<41;i++){ float a=(i-20)*0.11f; bool lit=f>0 && std::abs((i-20)*2.5f-cents)<2.6f;
            g.setColour(lit?Colour(0xff00e0c6):Colour(0xff343a4d));
            g.drawLine(cx+std::sin(a)*105,cy-std::cos(a)*105,cx+std::sin(a)*(lit?128:118),cy-std::cos(a)*(lit?128:118),lit?5.f:2.f); }
        g.setColour(Colour(0xff0a0c12)); g.fillEllipse(cx-85,cy-85,170,170); g.setColour(Colour(0xff00e0c6)); g.drawEllipse(cx-85,cy-85,170,170,3);
        g.setColour(Colours::white); g.setFont(Font(58.0f,Font::bold)); g.drawText(note,(int)cx-80,(int)cy-40,160,60,Justification::centred);
        g.setFont(14.0f); g.drawText(String(roundToInt(cents))+" cents",(int)cx-60,(int)cy+28,120,18,Justification::centred);
        // curva del EQ
        double sr=proc.getSampleRate()>0?proc.getSampleRate():48000; Biquad b[3];
        b[0].design(0,sr,proc.get(LOWCUT),0); b[1].design(1,sr,300,proc.get(MUD)); b[2].design(1,sr,3500,proc.get(PRES));
        Path curve; for(int i=0;i<=440;i++){ double hz=20*std::pow(1000.0,i/440.0); float db=0; if(proc.get(EQ1_ON)>0.5f) for(auto& q:b) db+=q.mag(hz,sr);
            float y=jlimit(120.f,235.f,175-db*4); if(i==0) curve.startNewSubPath(335,y); else curve.lineTo(335.f+i,y); }
        g.setColour(Colour(0xff2c3040)); g.drawHorizontalLine(175,335,775); g.setColour(Colour(0xff4da3ff)); g.strokePath(curve,PathStrokeType(2.5f));
        // reduccion del suavizador
        bool soo=proc.get(SOOTHE_ON)>0.5f;
        for(int i=0;i<Smoother::B;i++){ float v=soo?proc.chain.sm.red[i]:0;
            g.setColour(Colour(0xff2c3040)); g.fillRect(818+i*11,125,8,2);
            g.setColour(Colour(0xffff6ad5)); g.fillRect(818.f+i*11,127.f,8.f,v*110); }
        // medidor
        float db=Decibels::gainToDecibels(proc.chain.level,-60.f), w=jlimit(0.f,1.f,(db+60)/60)*290;
        g.setColour(Colour(0xff2c3040)); g.fillRoundedRectangle(800,560,290,16,5);
        g.setColour(db>-1?Colours::red:Colour(0xff8be04e)); g.fillRoundedRectangle(800,560,w,16,5); }
};
