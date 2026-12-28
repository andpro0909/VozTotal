#pragma once
#include <cmath>
#include <vector>
#include <algorithm>

enum P { TUNE_ON,KEY,SCALE,SPEED, DS_ON,DS_AMT, EQ1_ON,LOWCUT,MUD,PRES, COMP_ON,THRESH,RATIO,MAKEUP,
         SAT_ON,DRIVE, BRI_ON,BRIGHT, EQ2_ON,BODY,MID,AIR, ST_ON,WIDTH, OUT, SOOTHE_ON,SOOTHE_AMT,TUNE_AMT, NUM };

struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    float run(float x){ double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return (float)y; }
    void set(double B0,double B1,double B2,double A0,double A1,double A2){b0=B0/A0;b1=B1/A0;b2=B2/A0;a1=A1/A0;a2=A2/A0;}
    float mag(double f,double sr) const { double w=6.283185307*f/sr,c1=cos(w),c2=cos(2*w),s1=sin(w),s2=sin(2*w);
        return (float)(10*log10((pow(b0+b1*c1+b2*c2,2)+pow(b1*s1+b2*s2,2))/(pow(1+a1*c1+a2*c2,2)+pow(a1*s1+a2*s2,2))+1e-12)); }
    // type: 0 highpass, 1 peak, 2 highshelf, 3 lowshelf
    void design(int type,double sr,double f,double db,double q=0.8){
        double w=6.283185307*std::min(f,sr*0.45)/sr,c=cos(w),al=sin(w)/(2*q),A=pow(10,db/40),s=2*sqrt(A)*al;
        if(type==0) set((1+c)/2,-(1+c),(1+c)/2,1+al,-2*c,1-al);
        else if(type==1) set(1+al*A,-2*c,1-al*A,1+al/A,-2*c,1-al/A);
        else { double k=type==2?1:-1;
            set(A*((A+1)+k*(A-1)*c+s),-2*k*A*((A-1)+k*(A+1)*c),A*((A+1)+k*(A-1)*c-s),
                (A+1)-k*(A-1)*c+s,2*k*((A-1)-k*(A+1)*c),(A+1)-k*(A-1)*c-s); }
    }
};

struct Smoother { // suavizador dinamico de resonancias
    static const int B=24; Biquad bp[B]; float env[B]={},g[B]={},red[B]={}; int c=0;
    void prepare(double sr){ for(int i=0;i<B;i++){ double f=200*pow(60.0,i/23.0),w=6.283185307*std::min(f,sr*0.45)/sr,al=sin(w)/12;
        bp[i]=Biquad(); bp[i].set(al,0,-al,1+al,-2*cos(w),1-al); env[i]=g[i]=red[i]=0; } }
    float run(float x,float amt){ for(int i=0;i<B;i++){ float y=bp[i].run(x); env[i]+=(fabsf(y)-env[i])*0.005f; x-=y*g[i]; }
        if(++c>=32){ c=0; for(int i=0;i<B;i++){ float s=0; int n=0; for(int j=std::max(0,i-3);j<=std::min(B-1,i+3);j++) if(j!=i){s+=env[j];n++;}
            float r=env[i]/(s/n+1e-6f), want=(r>1.3f&&env[i]>0.002f)?amt*std::min(0.85f,(1-1.3f/r)*1.6f):0;
            g[i]+=(want-g[i])*0.2f; red[i]=g[i]; } }
        return x; }
};

struct Chain {
    Smoother sm; float level=0;
    double sr=48000; float p[NUM]={};
    Biquad hp,mud,pres,sib,bri,body,mid,air;
    std::vector<float> in,dl,wide; int w=0,ww=0,count=0;
    float f0=0,ratio=1,phase=0,env=0,senv=0;

    void prepare(double s){ sr=s; in.assign(2048,0); dl.assign((size_t)(sr*0.1),0); wide.assign((size_t)(sr*0.03),0);
        for(auto* b:{&hp,&mud,&pres,&sib,&bri,&body,&mid,&air}) *b=Biquad(); w=ww=count=0; f0=env=senv=phase=0; ratio=1; sm.prepare(s); }

    void update(){ hp.design(0,sr,p[LOWCUT],0); mud.design(1,sr,300,p[MUD]); pres.design(1,sr,3500,p[PRES]);
        sib.design(0,sr,5500,0); bri.design(2,sr,8000,p[BRIGHT]); body.design(3,sr,180,p[BODY]);
        mid.design(1,sr,1200,p[MID]); air.design(2,sr,12000,p[AIR]); }

    void detect(){ // YIN
        const int N=1024; int lo=(int)(sr/800), hi=std::min((int)(sr/80),2047-N); double sum=0; f0=0; float prev=1; bool dip=false;
        static thread_local std::vector<float> x; x.resize(2048);
        for(int i=0;i<2048;i++) x[i]=in[(count+i)&2047];
        for(int t=1;t<=hi;t++){ double d=0; for(int i=0;i<N;i++){ float e=x[2047-i]-x[2047-i-t]; d+=e*e; }
            sum+=d; float n=sum>1e-9?(float)(d*t/sum):1;
            if(dip && n>prev){ f0=(float)(sr/(t-1)); return; }
            dip = t>lo && n<0.15f; prev=n; }
    }

    float target(float f){ static const int sc[3]={0xFFF,0xAB5,0x5AD};
        float note=69+12*log2f(f/440); int best=0; float bd=99;
        for(int n=(int)note-2;n<=(int)note+2;n++){ int deg=((n-(int)p[KEY])%12+12)%12;
            if((sc[(int)p[SCALE]]>>deg&1) && fabsf(n-note)<bd){bd=fabsf(n-note);best=n;} }
        return 440*powf(2,(best-69)/12.f); }

    float tap(float d){ int n=(int)dl.size(); float r=w-d; while(r<0) r+=n; int i=(int)r; float f=r-i;
        return dl[i%n]*(1-f)+dl[(i+1)%n]*f; }

    float tune(float x){
        in[count&2047]=x; dl[w]=x; count=(count+1)&0xFFFFFF;
        if((count&511)==0) detect();
        float goal=f0>0?powf(target(f0)/f0,p[TUNE_AMT]):1;
        float k=1-expf(-1.f/(float)(sr*(0.001+p[SPEED]*0.001)));
        ratio+=(goal-ratio)*k;
        float W=(float)sr*0.03f; phase+=(1-ratio)/W; phase-=floorf(phase);
        float ph2=phase+0.5f; ph2-=floorf(ph2);
        float g=sinf(3.14159265f*phase); g*=g;
        float y=tap(2+phase*W)*g+tap(2+ph2*W)*(1-g);
        w=(w+1)%(int)dl.size(); return y; }

    void process(float* L,float* R,int n){
        update();
        float att=expf(-1.f/(float)(sr*0.005)), rel=expf(-1.f/(float)(sr*0.12));
        for(int i=0;i<n;i++){
            float x=R?0.5f*(L[i]+R[i]):L[i];
            if(p[TUNE_ON]>0.5f) x=tune(x);
            if(p[EQ1_ON]>0.5f) x=pres.run(mud.run(hp.run(x)));
            if(p[SOOTHE_ON]>0.5f) x=sm.run(x,p[SOOTHE_AMT]);
            if(p[DS_ON]>0.5f){ float h=sib.run(x), a=fabsf(h); senv=a>senv?a:senv*rel;
                float over=senv>0.05f?1-0.05f/senv:0; x-=h*over*p[DS_AMT]; }
            if(p[COMP_ON]>0.5f){ float a=fabsf(x); float c=a>env?att:rel; env=a+(env-a)*c;
                float over=20*log10f(env+1e-9f)-p[THRESH]; float gr=over>0?over*(1-1/p[RATIO]):0;
                x*=powf(10,(p[MAKEUP]-gr)/20); }
            if(p[SAT_ON]>0.5f){ float d=1+p[DRIVE]*6; x=tanhf(x*d)/tanhf(d)*(1-0.3f*p[DRIVE]); }
            if(p[BRI_ON]>0.5f) x=bri.run(x);
            if(p[EQ2_ON]>0.5f) x=air.run(mid.run(body.run(x)));
            x*=powf(10,p[OUT]/20);
            wide[ww]=x; int N=(int)wide.size(); float d=wide[(ww+N-(int)(sr*0.012))%N]; ww=(ww+1)%N;
            float s=(R&&p[ST_ON]>0.5f)?d*p[WIDTH]*0.5f:0;
            level=std::max(fabsf(x),level*0.9997f); L[i]=x+s; if(R) R[i]=x-s;
        }
    }
};
