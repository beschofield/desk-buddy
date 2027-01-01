// Pretend chips. Physical glass is portrait: col 0-171, row 0-319, sitting at column 34 of a 240x320 memory.
#include "fake.h"
#include <algorithm>
#include <condition_variable>
#include <cstring>
#include <map>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
void real_board_draw(int,int,int,int,const uint16_t*); extern "C" void app_main();
bool imuMissing=false; int fails=0; long frames=0;
void bad(const std::string&s){ if(fails++<10)printf("FAIL %s\n",s.c_str()); }
// time and turns: one thread runs at a time, always the one due next
std::mutex mu; std::condition_variable cv; long nowMs=0,due[2]={0,-1}; int turn=0; thread_local int me=0;
void vTaskDelay(TickType_t t){ std::unique_lock<std::mutex> l(mu); due[me]=nowMs+t; turn=(due[1]>=0&&due[1]<=due[0])?1:0; nowMs=due[turn]; cv.notify_all(); cv.wait(l,[]{return turn==me;}); }
BaseType_t xTaskCreate(TaskFunction_t f,const char*,uint32_t,void*a,UBaseType_t,TaskHandle_t*){ due[1]=nowMs; std::thread([=]{me=1;{std::unique_lock<std::mutex>l(mu);cv.wait(l,[]{return turn==1;});}f(a);}).detach(); return 1; }
int64_t esp_timer_get_time(){return nowMs*1000;}
uint32_t esp_random(){static uint32_t s=7;s^=s<<13;s^=s>>17;s^=s<<5;return s;}
// screen
uint16_t glass[320][240]; int cas[2],ras[2],madctl=-1,colmod=-1; bool inverted,awake,on,reset22,reset20; uint32_t light; int maxBytes;
const uint16_t* inflight; std::vector<uint8_t> inflightCopy;
void finish(){ if(inflight){ if(memcmp(inflight,inflightCopy.data(),inflightCopy.size()))bad("stripe changed while being sent"); inflight=nullptr; } }
int gpio_config(const gpio_config_t*){return 0;} int gpio_set_level(gpio_num_t p,uint32_t v){ if(p==22)reset22=v; if(p==20)reset20=v; return 0;}
int ledc_set_duty(ledc_mode_t,ledc_channel_t,uint32_t d){ if(d&&!on)bad("light on before the screen is ready"); light=d; return 0;}
int spi_bus_initialize(spi_host_device_t,const spi_bus_config_t*c,int){maxBytes=c->max_transfer_sz;return 0;}
int esp_lcd_new_panel_io_spi(int,const esp_lcd_panel_io_spi_config_t*,void**h){*h=&glass;return 0;}
int esp_lcd_panel_io_tx_param(void*,int c,const void*p,size_t n){ finish(); auto d=(const uint8_t*)p;
  if(!reset22)bad("command during reset"); if(c==0x11)awake=true; else if(!awake)bad("command while asleep");
  if(c==0x2A){cas[0]=d[0]<<8|d[1];cas[1]=d[2]<<8|d[3];} if(c==0x2B){ras[0]=d[0]<<8|d[1];ras[1]=d[2]<<8|d[3];}
  if(c==0x36)madctl=d[0]; if(c==0x3A)colmod=d[0]; if(c==0x21)inverted=true; if(c==0x29)on=true; return 0; }
int esp_lcd_panel_io_tx_color(void*,int c,const void*p,size_t n){ finish(); if(c!=0x2C)bad("wrong draw command"); if((int)n>maxBytes)bad("stripe too big");
  if(!inverted||(colmod&7)!=5||!(madctl&0x20))bad("screen settings"); auto b=(const uint8_t*)p;
  if((size_t)((cas[1]-cas[0]+1)*(ras[1]-ras[0]+1)*2)!=n)bad("window doesn't match pixels");
  for(int r=ras[0];r<=ras[1];r++)for(int x=cas[0];x<=cas[1];x++){ int col=madctl&0x40?239-r:r,row=madctl&0x80?319-x:x; if(col<0||col>239||row<0||row>319){bad("off the memory");return 0;} glass[row][col]=b[0]<<8|b[1]; b+=2; }
  inflight=(const uint16_t*)p; inflightCopy.assign((const uint8_t*)p,(const uint8_t*)p+n); return 0; }
// what a person sees holding it sideways, and where their finger lands on the sensor
bool flip(){return madctl&0x80;}
uint16_t seen(int x,int y){ return flip()?glass[319-x][34+y]:glass[x][205-y]; }
bool fDown; int fx,fy; float jolt=1; long i2cReads=0; uint8_t reg[256]; int imuCtrl[16];
int i2c_master_probe(i2c_master_bus_handle_t,uint16_t a,int){return a==0x63&&reset20?0:-1;}
int pointer=-1;
int i2c_master_transmit(i2c_master_dev_handle_t d,const uint8_t*b,size_t n,int){ if(d->addr==0x63){pointer=b[0];return 0;} if(d->addr==0x6B&&n==2&&b[0]<16)imuCtrl[b[0]]=b[1]; return 0;}
int i2c_master_receive(i2c_master_dev_handle_t,uint8_t*b,size_t n,int){ i2cReads++; memset(b,0,n); if(pointer!=1)bad("touch register"); if(i2cReads%7==0)return -1; if(i2cReads%11==0)return 0;  // dropped and empty readings
  if(!fDown)return 0; int col=flip()?34+fy:205-fy,row=flip()?319-fx:fx; int across=171-(col-34); b[1]=1; b[2]=0x80|across>>8; b[3]=across; b[4]=row>>8; b[5]=row; return 0; }
int i2c_master_transmit_receive(i2c_master_dev_handle_t d,const uint8_t*r,size_t,uint8_t*b,size_t n,int){ if(d->addr!=0x6B||imuMissing)return -1; if(r[0]==0){b[0]=5;return 0;} if(r[0]!=0x35)bad("motion register");
  if(imuCtrl[2]!=0x40||imuCtrl[3]!=0x15||imuCtrl[8]!=1)bad("motion settings"); int16_t v[3]={0,0,(int16_t)(-jolt*8192)}; memcpy(b,v,6); return 0; }
std::map<std::string,std::string> flash;
int nvs_get_blob(int,const char*k,void*o,size_t*n){ if(strlen(k)>15)bad("key too long"); auto i=flash.find(k); if(i==flash.end()||i->second.size()>*n)return -1; memcpy(o,i->second.data(),*n=i->second.size()); return 0;}
int nvs_set_blob(int,const char*k,const void*v,size_t n){flash[k]=std::string((const char*)v,n);return 0;}
std::vector<std::string> logs; void logLine(const char*s){logs.push_back(s);}
std::vector<std::string> take(){auto l=logs;logs.clear();std::vector<std::string> o;for(auto&s:l)if(s.find("pictures a second")==std::string::npos)o.push_back(s);return o;}
std::string typed,said;
// the chip's 64-byte buffer
extern "C" ssize_t fake_read(int,void*d,size_t n){n=std::min({n,typed.size(),size_t(64)});memcpy(d,typed.data(),n);typed.erase(0,n);return n;}
extern "C" int fake_puts(const char*s,FILE*){said+=s;return 0;}
// script
struct Step{long at;std::function<void()> go;}; std::vector<Step> steps; size_t stepAt=0; long t0=-1;
void expect(const char*what,std::vector<std::string> want){ auto got=take(); if(got!=want){std::string g;for(auto&s:got)g+="["+s+"]";bad(std::string(what)+": "+g);} else printf("ok   %s\n",what); }
void board_draw(int x,int y,int w,int h,const uint16_t*p){
  static std::vector<uint16_t> want; want.assign(p,p+w*h); real_board_draw(x,y,w,h,p); frames++;
  for(int j=0;j<h;j++)for(int i=0;i<w;i++)if(seen(x+i,y+j)!=want[j*w+i]){bad("picture differs at "+std::to_string(x+i)+","+std::to_string(y+j));goto out;} out:
  if(t0<0)t0=nowMs;
  for(int k=0;k<30;k++){ // a frame takes 30 ms, and the script runs inside it
    while(stepAt<steps.size()&&nowMs-t0>=steps[stepAt].at)steps[stepAt++].go(); vTaskDelay(1);} 
}
int main(int c,char**v){ imuMissing=c>1; long t=500;
  auto at=[&](long d,std::function<void()> f){steps.push_back({t,f});t+=d;};
  auto press=[&](int x,int y,long d){at(d,[=]{fDown=true;fx=x;fy=y;});}; auto lift=[&](long d){at(d,[]{fDown=false;});};
  if(imuMissing)at(1,[]{expect("says the motion chip is missing",{"The motion chip isn't answering, so shaking won't do anything"});}); else at(1,[]{expect("starts cleanly",{});});
  press(160,80,25);lift(500);at(4000,[]{expect("a 25 ms tap",{"Hello"});});
  for(int i=0;i<5;i++){press(150,90,40);lift(110);} at(5000,[]{auto l=take();if(l.empty()||l.back()!="Dizzy")bad("five taps");else puts("ok   five fast taps");});
  for(int i=0;i<=12;i++)press(260-i*15,80,15); lift(1500);at(4000,[]{expect("swipe left",{"Now showing: Simon"});});
  press(100,80,2500);lift(500);at(3000,[]{expect("a long hold, through dropped readings",{"Rain on","Rain off"});});
  for(int i=0;i<=8;i++)press(160,20+i*13,15); lift(800);at(1500,[]{expect("swipe down does nothing",{});});
  at(1500,[]{typed+="\nhello\n";});at(500,[]{int n=0;for(size_t p=0;(p=said.find("@buddy\t",p))!=std::string::npos;p++)n++;if(n!=35||said.find("@ready\n")==std::string::npos)bad("hello: "+std::to_string(n));else puts("ok   answers hello");said.clear();take();typed+="names\tMoth\tSir Flap\nawake\tFrog\tMoth\tSeal\nshow\tMoth\n";});
  at(500,[]{if(said!="@ok\n@ok\n@showing\tFrog\n@ok\n@showing\tMoth\n")bad("changes over the cable: "+said);else puts("ok   changes over the cable");said.clear();expect("shows the new name",{"Now showing: Fanny","Now showing: Sir Flap"});});
  at(3000,[]{typed+="awake\tMoth"+std::string(3000,'x')+"\n";});at(1,[]{if(said!="@no\tThat was too long\n")bad("too long: "+said);else puts("ok   a line that is too long");});
  at(15,[]{jolt=3.2;});at(1500,[]{jolt=1;});at(3500,[]{expect("a 15 ms jolt",imuMissing?std::vector<std::string>{}:std::vector<std::string>{"Shaken"});});
  at(12000,[]{}); at(1,[]{ if(flash["buddy"]!="Moth"||flash["names"].find("Sir Flap")==std::string::npos)bad("remembers"); else puts("ok   remembered"); printf("%ld pictures checked, light %u, upside down %d, %s\n",frames,light,flip(),fails?"FAILED":"all passed"); for(auto&s:logs)puts(s.c_str()); fflush(stdout); _Exit(fails!=0);});
  app_main(); }
