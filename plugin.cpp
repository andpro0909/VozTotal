#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp.h"
using namespace juce;

struct Def { const char* id; const char* name; float lo,hi,def; int type; }; // 0 knob,1 on/off,2 key,3 scale
static const Def defs[NUM]={
 {"tune_on","1 Tune ON",0,1,1,1},{"key","1 Tune: tono",0,11,0,2},{"scale","1 Tune: escala",0,2,0,3},{"speed","1 Tune: suavidad (ms)",0,200,30,0},
 {"ds_on","3 De-esser ON",0,1,1,1},{"ds","3 De-esser: cantidad",0,1,0.5f,0},
 {"eq1_on","2 EQ limpieza ON",0,1,1,1},{"lowcut","2 Corte de graves (Hz)",20,250,90,0},{"mud","2 Barro 300 Hz (dB)",-12,12,-2,0},{"pres","2 Presencia 3.5k (dB)",-12,12,2,0},
 {"comp_on","4 Compresor ON",0,1,1,1},{"thr","4 Umbral (dB)",-48,0,-20,0},{"ratio","4 Ratio",1,12,3,0},{"makeup","4 Ganancia (dB)",0,18,4,0},
 {"sat_on","5 Saturacion ON",0,1,1,1},{"drive","5 Saturacion: cantidad",0,1,0.15f,0},
 {"bri_on","6 Brillo ON",0,1,1,1},{"bright","6 Brillo (dB)",0,12,3,0},
 {"eq2_on","7 EQ color ON",0,1,1,1},{"body","7 Cuerpo (dB)",-12,12,0,0},{"mid","7 Medios (dB)",-12,12,0,0},{"air","7 Aire (dB)",-12,12,1,0},
 {"st_on","8 Stereo ON",0,1,1,1},{"width","8 Anchura",0,1,0.25f,0},
 {"out","9 Volumen salida (dB)",-18,12,0,0},
 {"soo_on","Suavizador ON",0,1,1,1},{"soo","Suavizador",0,1,0.4f,0},{"tune_amt","Tune: correccion",0,1,1,0}};

struct Style { const char* name; std::vector<std::pair<P,float>> v; };
static const std::vector<Style> styles={
 {"Tipo Saiko (melodico urbano)",{{SPEED,5},{TUNE_AMT,1},{MUD,-3},{PRES,2.5f},{THRESH,-25},{RATIO,4.5f},{DRIVE,.2f},{BRIGHT,4},{BODY,1.5f},{AIR,3},{WIDTH,.45f},{SOOTHE_AMT,.55f},{DS_AMT,.6f}}},
 {"Voz limpia pop",{{SPEED,40},{MUD,-3},{PRES,2},{THRESH,-20},{RATIO,3},{DRIVE,.1f},{BRIGHT,3},{BODY,0},{AIR,2},{WIDTH,.2f}}},
 {"Tipo Travis Scott (autotune duro)",{{SPEED,0},{MUD,-3},{PRES,3},{THRESH,-26},{RATIO,6},{DRIVE,.35f},{BRIGHT,4},{BODY,1},{AIR,2},{WIDTH,.5f}}},
 {"Tipo Bad Bunny (urbano)",{{SPEED,10},{MUD,-2},{PRES,2},{THRESH,-24},{RATIO,4},{DRIVE,.25f},{BRIGHT,3},{BODY,3},{AIR,1},{WIDTH,.3f}}},
 {"Tipo Billie Eilish (suave, cercana)",{{SPEED,80},{MUD,-1},{PRES,0},{THRESH,-30},{RATIO,4},{DRIVE,.08f},{BRIGHT,2},{BODY,3},{AIR,5},{WIDTH,.45f}}},
 {"Tipo Rosalia (brillante)",{{SPEED,25},{MUD,-4},{PRES,3},{THRESH,-22},{RATIO,3.5f},{DRIVE,.15f},{BRIGHT,5},{BODY,-1},{AIR,3},{WIDTH,.35f}}}};

class Proc : public AudioProcessor {
public:
    AudioProcessorValueTreeState state;
    Chain chain;
    // analisis para el asistente
    std::atomic<int> left{0};
    double eAll=0,eLow=0,eSib=0,eAir=0,peak=0; long long n=0; std::atomic<int> heard{0}; Biquad fl,fs,fa;

    static AudioProcessorValueTreeState::ParameterLayout layout(){
        AudioProcessorValueTreeState::ParameterLayout l;
        for(auto& d:defs){ ParameterID id{d.id,1};
            if(d.type==1) l.add(std::make_unique<AudioParameterBool>(id,d.name,d.def>0.5f));
            else if(d.type==2) l.add(std::make_unique<AudioParameterChoice>(id,d.name,StringArray{"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"},0));
            else if(d.type==3) l.add(std::make_unique<AudioParameterChoice>(id,d.name,StringArray{"Cromatica","Mayor","Menor"},0));
            else l.add(std::make_unique<AudioParameterFloat>(id,d.name,NormalisableRange<float>(d.lo,d.hi,0.01f),d.def)); }
        return l; }

    Proc():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true).withOutput("Out",AudioChannelSet::stereo(),true)),
           state(*this,nullptr,"VozTotal",layout()){}

    void set(P i,float v){ auto* q=state.getParameter(defs[i].id); q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(v)); q->endChangeGesture(); }

    void prepareToPlay(double sr,int) override { chain.prepare(sr); fl.design(0,sr,150,0); fs.design(0,sr,5500,0); fa.design(0,sr,11000,0); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        auto o=b.getMainOutputChannelSet(); return (o==AudioChannelSet::mono()||o==AudioChannelSet::stereo()) && b.getMainInputChannelSet()==o; }

    void processBlock(AudioBuffer<float>& buf,MidiBuffer&) override {
        ScopedNoDenormals nd;
        for(int i=0;i<NUM;i++) chain.p[i]=state.getRawParameterValue(defs[i].id)->load();
        auto* L=buf.getWritePointer(0); auto* R=buf.getNumChannels()>1?buf.getWritePointer(1):nullptr;
        if(left>0) for(int i=0;i<buf.getNumSamples();i++){ float x=L[i];
            if(std::abs(x)<0.003f) continue; // ignora silencios
            float lo=x-fl.run(x), s=fs.run(x), a=fa.run(x);
            eAll+=x*x; eLow+=lo*lo; eSib+=s*s; eAir+=a*a; peak=std::max(peak,(double)std::abs(x)); n++; heard++; if(--left<=0) break; }
        chain.process(L,R,buf.getNumSamples()); }

    void listen(){ eAll=eLow=eSib=eAir=peak=0; n=0; heard=0; left=(int)(getSampleRate()*5); }

    String apply(){
        if(n<1000 || eAll<=0) return "No he oido voz. Dale a play y vuelve a probar.";
        float rms=(float)(10*log10(eAll/n)), low=(float)(eLow/eAll), sib=(float)(eSib/eAll), air=(float)(eAir/eAll);
        for(auto i:{DS_ON,EQ1_ON,COMP_ON,BRI_ON,EQ2_ON}) set(i,1);
        set(THRESH,jlimit(-40.f,-8.f,rms+2)); set(RATIO,3.5f); set(MAKEUP,jlimit(0.f,12.f,-18-rms+3));
        set(LOWCUT,low>0.2f?120.f:80.f); set(MUD,low>0.2f?-4.f:-2.f);
        set(SOOTHE_ON,1); set(SOOTHE_AMT,0.5f); set(DS_AMT,sib>0.08f?0.8f:0.4f); set(BRIGHT,air<0.005f?5.f:2.f);
        return "Listo: nivel "+String(rms,0)+" dB, "+(low>0.2f?"quito graves, ":"graves bien, ")+(sib>0.08f?"controlo eses, ":"eses bien, ")+(air<0.005f?"subo brillo":"brillo suave")+(peak>0.98?" (ojo: la grabacion satura)":""); }

    float get(P i){ return state.getRawParameterValue(defs[i].id)->load(); }
    String ask(String t){
        t=t.toLowerCase().replace(" y ",",").replace(" pero ",",");
        StringArray parts, done; parts.addTokens(t,",.;","");
        for(auto& s:parts){ float k=(s.contains("menos")||s.contains("quita")||s.contains("baja"))?-1.f:1.f;
            auto has=[&](const char* w){ return s.contains(w); };
            auto move=[&](P i,float d,const char* what){ set(i,jlimit(defs[i].lo,defs[i].hi,get(i)+d*k)); done.add(what); };
            if(has("brill")||has("claridad")||has("agud")){ set(BRI_ON,1); move(BRIGHT,2,"brillo"); }
            if(has("grave")||has("cuerpo")){ set(EQ2_ON,1); move(BODY,2.5f,"cuerpo"); }
            if(has("tune")||has("afina")){ set(TUNE_ON,1); move(SPEED,-25,"autotune"); }
            if(has("compr")||has("fuerte")||has("pegada")){ set(COMP_ON,1); move(THRESH,-5,"compresion"); }
            if(has("ancha")||has("ancho")||has("stereo")||has("estereo")){ set(ST_ON,1); move(WIDTH,.2f,"anchura"); }
            if(has("satur")||has("calid")||has("sucia")){ set(SAT_ON,1); move(DRIVE,.15f,"saturacion"); }
            if(has("presen")||has("delante")){ set(EQ1_ON,1); move(PRES,2,"presencia"); }
            if(has("volumen")) move(OUT,3,"volumen");
            if(has("molest")||has("chilla")||has("estrid")){ set(SOOTHE_ON,1); k=1; move(SOOTHE_AMT,.2f,"suavizado"); }
            if(has(" eses")||has("siseo")){ set(DS_ON,1); k=1; move(DS_AMT,.2f,"de-esser"); } }
        return done.isEmpty()?String("Prueba: mas brillo, menos graves, mas autotune"):"Cambiado: "+done.joinIntoString(", "); }
    AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const String getName() const override { return "VozTotal"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int,const String&) override {}
    void getStateInformation(MemoryBlock& m) override { if(auto x=state.copyState().createXml()) copyXmlToBinary(*x,m); }
    void setStateInformation(const void* d,int s) override { if(auto x=getXmlFromBinary(d,s)) state.replaceState(ValueTree::fromXml(*x)); }
};

#include "editor.h"
AudioProcessorEditor* Proc::createEditor(){ return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new Proc(); }
