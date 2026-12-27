#include "../components/vent_axia_set/engine.h"
#include <cstdio>
#include <random>
#include <map>
using namespace esphome::vent_axia_set;
std::mt19937 rng(1);
struct Mvhr { // behaves like the recorded unit
  std::vector<std::string> U={"Set Clock","Summer Bypass","Indoor Temp"},C={"Boost Supply","Boost Extract","Normal Supply","Normal Extract","Low Supply","Low Extract","Ckr Hood Supply","Ckr Hood Extract"};
  std::vector<std::string> O={"Off","Normal","Evening Purge","Night-time Purge"};
  std::map<std::string,int> v={{"Boost Supply",60},{"Boost Extract",60},{"Normal Supply",40},{"Normal Extract",35},{"Low Supply",20},{"Low Extract",18},{"Ckr Hood Supply",30},{"Ckr Hood Extract",100},{"Summer Bypass",1},{"Indoor Temp",22},{"Outdoor Temp",14}}; 
  std::map<std::string,int> start=v; int menu=0,at=0,edit=0,ev=0; bool move_on=false,no_menu=false,pin=false,refuse=false; double loss=0,slow=0;
  uint32_t lastpk=0,held=0,nextframe=0; int hk=0; bool counted=false,ignored=false; int blinkc=0; std::string idle="Normal Airflow"; int writes=0;
  bool sub=false,bypass_open=false;uint32_t clk=0;std::vector<std::string> um(){auto u=U;if(sub)u.push_back("Outdoor Temp");return u;}
  std::string name(){return menu==0?idle:menu==1?um()[at<(int)um().size()?at:um().size()-1]:C[at];}
  void step(int k){ auto M=menu==1?um():C; if(menu==0){if(k==1){menu=1;at=0;}return;}
    std::string n=name(); if(edit){ if(k==4){edit=0;if(!refuse){v[n]=ev;writes++;} if(n=="Indoor Temp"){sub=true;at=3;edit=1;ev=v["Outdoor Temp"];return;} if(n=="Outdoor Temp"){sub=false;at=2;return;} if(move_on&&at+1<(int)M.size())at++;return;}
      int d=k==2?1:k==1?-1:0,lo=n=="Summer Bypass"?0:n=="Indoor Temp"?16:n=="Outdoor Temp"?5:1,hi=n=="Summer Bypass"?3:n=="Indoor Temp"?40:n=="Outdoor Temp"?20:n=="Low Supply"?v["Normal Supply"]:n=="Low Extract"?v["Normal Extract"]:100;
      if(ev+d>=lo&&ev+d<=hi)ev+=d; return;}
    if(k==4){ if(n!="Set Clock"){edit=1;ev=v[n];} else edit=0; return;}
    if(k==1&&at+1<(int)M.size())at++; if(k==2){ if(at>0)at--; else if(menu==1)menu=0; } }
  void packet(int k,uint32_t t){ if(t-lastpk>120||k!=hk){held=t;hk=k;counted=false;ignored=std::uniform_real_distribution<>(0,1)(rng)<loss;} lastpk=t;
    if(k==7){ if(t-held>4600&&!counted&&!no_menu){menu=2;at=0;counted=true;held=t;} else if(counted&&t-held>1600){if(at==0)at=1;} return;}
    if(!counted&&!ignored){counted=true; if(!(k==2&&menu==2&&at==0))step(k);} 
    if(k==2&&menu==2&&at==0&&t-held>5000)menu=0; }
  void frame(std::string&a,std::string&b){ a=name(); clk++; if(pin&&menu==2){a="Enter PIN";b="0000";return;} int x=edit?ev:v.count(a)?v[a]:0;
    if(menu==0){b=idle=="Boost Airflow"?"60%       30m":"40%";if(bypass_open&&(clk/9)%2)a="Summer Bypass On";} else if(a=="Set Clock")b="Sun 18:28";
    else { bool blank=edit&&(blinkc++%2); if(a=="Summer Bypass")b=blank?"":O[x]; else if(a=="Indoor Temp"||a=="Outdoor Temp")b=blank?"C":std::to_string(x)+" C"; else b=blank?"%":std::to_string(x)+"%"; } }
};
struct Bus:Io{uint32_t now=0,next=0;int k=0,left=0;bool h=false;Mvhr*m;int presses=0;
  bool press(uint8_t key)override{if(left||h)return false;k=key;left=10;next=now;presses++;return true;}
  void hold(uint8_t key)override{h=true;k=key;next=now;left=0;} void release()override{h=false;} bool busy()override{return left||h;}
  void tick(){if((left||h)&&now>=next){m->packet(k,now);next=now+26;if(left)left--;}}};
int bad=0;
struct Run{std::string st;Mvhr m;uint32_t ms;bool act;int known[4];};
Run run(Mvhr m,std::vector<std::pair<int,int>> req,bool read=false,uint32_t panel=0,uint32_t cut=0){ Engine e;e.settings={{"Low Supply",true,{},10,35},{"Low Extract",true,{},10,35},{"Summer Bypass",false,m.O,0,3},{"Indoor Temp",false,{},16,30}};
  Bus b;b.m=&m;std::string a="",c="";uint32_t t=1000;m.frame(a,c);uint32_t end=0;uint32_t t0=0;
  for(;t<400000;t+=4){b.now=t;if(t==3000){for(auto&r:req)e.request(r.first,r.second);if(read)e.request_read();t0=t;}
    bool on=!(cut&&t>cut+3000); b.tick(); if(t>=m.nextframe){m.nextframe=t+333;if(on){m.frame(a,c);e.frame(t);}}
    View v{t,a,c,on||t<cut+33000,panel&&t>panel&&t<panel+600}; e.update(v,b);
    if(e.active())end=0; if(t0&&t>3100&&!e.active()&&!end)end=t; if(end&&t>end+3000)break;}
  Run r{e.status,m,end?end-t0:t,e.active(),{}};for(int i=0;i<4;i++)r.known[i]=e.settings[i].known;return r;}
void check(const char*n,Run r,std::map<std::string,int> want,int menu,const char*start){ auto w=r.m.start;for(auto&x:want)w[x.first]=x.second;bool ok=r.m.v==w&&r.m.menu==menu&&!r.act&&r.st.rfind(start,0)==0; if(menu==0)ok=ok&&!r.m.edit; if(!ok)bad++;
  printf("%s %-34s %5.1fs  %s\n",ok?"ok  ":"FAIL",n,r.ms/1000.0,r.st.c_str()); if(!ok){printf("     menu %d at %s edit %d",r.m.menu,r.m.name().c_str(),r.m.edit);for(auto&x:r.m.v)if(x.second!=w[x.first])printf("  %s=%d want %d",x.first.c_str(),x.second,w[x.first]);puts("");}}
int main(){Mvhr d;
 check("Low Extract 16",run(d,{{1,16}}),{{"Low Extract",16}},0,"Done");
 check("Low Supply 24",run(d,{{0,24}}),{{"Low Supply",24}},0,"Done");
 check("both Low in one visit",run(d,{{0,22},{1,15}}),{{"Low Supply",22},{"Low Extract",15}},0,"Done");
 check("bypass Off",run(d,{{2,0}}),{{"Summer Bypass",0}},0,"Done");
 check("bypass Night, temp 25",run(d,{{2,3},{3,25}}),{{"Summer Bypass",3},{"Indoor Temp",25}},0,"Done");
 check("all four",run(d,{{0,18},{1,14},{2,2},{3,19}}),{{"Low Supply",18},{"Low Extract",14},{"Summer Bypass",2},{"Indoor Temp",19}},0,"Done");
 {Mvhr m=d;m.v["Summer Bypass"]=m.start["Summer Bypass"]=2;check("Indoor with purge",run(m,{{3,23}}),{{"Indoor Temp",23}},0,"Done");check("read all with purge",run(m,{},true),{},0,"Read");}
 check("bypass Evening + Indoor",run(d,{{2,2},{3,23}}),{{"Summer Bypass",2},{"Indoor Temp",23}},0,"Done");
 {Mvhr m=d;m.bypass_open=true;check("bypass open, notice on display",run(m,{{3,23},{1,17}}),{{"Indoor Temp",23},{"Low Extract",17}},0,"Done");m.clk=9;check("same, notice showing first",run(m,{{2,0}}),{{"Summer Bypass",0}},0,"Done");}
 check("already right",run(d,{{1,18}}),{},0,"Done");
 {auto r=run(d,{},true);check("read all",r,{},0,"Read");if(r.known[0]!=20||r.known[1]!=18||r.known[2]!=1||r.known[3]!=22){bad++;puts("FAIL read values");}}
 {Mvhr m=d;m.idle="Low Airflow";check("at night (Low)",run(m,{{1,16}}),{{"Low Extract",16}},0,"Done");}
 {Mvhr m=d;m.idle="Boost Airflow";check("refused during Boost",run(m,{{1,16}}),{},0,"Not done");}
 {Mvhr m=d;m.move_on=true;check("moves on after saving",run(m,{{1,16}}),{{"Low Extract",16}},0,"Done");check("same, user menu",run(m,{{2,0}}),{{"Summer Bypass",0}},0,"Done");}
 {Mvhr m=d;m.v["Normal Extract"]=m.start["Normal Extract"]=25;check("above the unit's limit",run(m,{{1,30}}),{},0,"Failed");}
 {Mvhr m=d;m.refuse=true;check("unit does not keep it",run(m,{{1,16}}),{},0,"Failed");}
 {Mvhr m=d;m.no_menu=true;check("menu does not open",run(m,{{1,16}}),{},0,"Failed");}
 {Run r=run(d,{{1,12}},false,14000);printf("%s panel used mid-way: %s, saved %d\n",r.m.writes==0&&!r.act&&r.st.find("panel")!=std::string::npos?"ok  ":(bad++,"FAIL"),r.st.c_str(),r.m.writes);}
 {Run r=run(d,{{1,12}},false,0,9000);printf("%s data lost mid-way: %s, saved %d\n",r.m.writes==0&&!r.act?"ok  ":(bad++,"FAIL"),r.st.c_str(),r.m.writes);}
 {Mvhr m=d;m.pin=true;Run r=run(m,{{1,12}});printf("%s PIN screen: %s, saved %d\n",r.m.writes==0&&!r.act?"ok  ":(bad++,"FAIL"),r.st.c_str(),r.m.writes);}
 for(double l:{0.0,0.1,0.25}){int good=0,wrong=0,open=0,n=4000;double tot=0;for(int i=0;i<n;i++){Mvhr m=d;m.loss=l;m.nextframe=rng()%333;if(i%2)m.v["Summer Bypass"]=m.start["Summer Bypass"]=2+rng()%2;m.bypass_open=i%3==0;m.clk=rng()%18;int s=rng()%4;int g=s<2?10+rng()%25:s==2?rng()%4:16+rng()%15;Run r=run(m,{{s,g}});const char*nm[]={"Low Supply","Low Extract","Summer Bypass","Indoor Temp"};auto w=m.start;bool done=r.st.rfind("Done",0)==0;auto x=r.m.v;bool others=true;for(auto&q:w)if(q.first!=nm[s]&&x[q.first]!=q.second)others=false;if(done&&x[nm[s]]==g&&others&&r.m.menu==0)good++;else if((done&&x[nm[s]]!=g)||!others||(x[nm[s]]!=g&&x[nm[s]]!=w[nm[s]]))wrong++;else open++;tot+=r.ms;}
  printf("%s %d random changes, %.0f%% of presses lost: %d right, %d failed and said so, %d wrong, mean %.0f s\n",wrong?(bad++,"FAIL"):"ok  ",n,l*100,good,open,wrong,tot/n/1000);}
 printf("%d problems\n",bad);return bad;}
