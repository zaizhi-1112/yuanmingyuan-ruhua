#pragma once
namespace ru {
static constexpr V2 dialCentre{356,481};
static V2 dialAxis(float t){
   float phase=t*(PI/720);
   return {-sinf(phase),cosf(phase)};
}
inline void UI::turnDial(V2 point,int side,Response& out,bool start){
   V2 q=point-dialCentre;
   auto& h=v.book.gardenTime;
   if(start&&q.len()<122.f){
      h.speed(h.rate?0:h.resumeRate);v.book.dirty=needSync=true;return;
   }
   if(q.len()<96||q.len()>(start?324:452))return;
   if(start&&v.hands[side].held(Select))dialOwner=side;
   float t=atan2f(-q.x,q.y)*(720/PI);
   if(t<0)t+=1440;
   float error=fabsf(t-h.minute());
   if(!start&&lo(error,1440-error)<3.7f)return;
   int next=GardenTime::wrapMinute(5*int(roundf(t/5)));
   if(!start&&GardenTime::branch(next)!=h.branch())out.tick(side,.212f,24);
   h.set(next);v.book.dirty=needSync=true;
}
inline bool UI::dialInput(const Input& in,Response& out){
   auto& p=v.hands[dialOwner];
   bool back=in.back||v.hands[0].hit(Second)||v.hands[1].hit(Second);
   if(mode!=Sundial||back||in.reset||!p.tracked||!p.held(Select)){
      dialOwner=-1;return !back;
   }
   hand=dialOwner;
   V2 uv;float d;
   if(plane.aim(p.aim,uv,d,true))turnDial({uv.x*panelW,uv.y*panelH},hand,out,false);
   if(needSync)setupPage();
   return true;
}
inline void UI::dialPage(){
 auto& h=v.book.gardenTime;
 auto m=h.minute();
 auto a=h.branch();
 char buf[512];
 headerText("园中时辰",v.ring>=0?"离开环景后看天色变化":physical.natural?"捏住时盘转动":"按住扳机转动时盘");
 auto q=dialCentre;
 bool hot=zone({q.x-315,q.y-315,630,630},{DialTime});
 page.disk(q.x,q.y,311,hot||dialOwner>=0?water:border);
 page.disk(q.x,q.y,307,ink);
 auto arrow=dialAxis(h.minutes);
 page.rect({q.x-289,q.y-289,578,578},snow,289,1,0,{0,0,1,1},-2-float(h.minutes/1440.));
 for(int k=0;k<96;k++){
    auto radial=dialAxis(k*15.f);
    float length=k%8==0?23:k%4?7:15;
    page.line(q+radial*(301-length),q+radial*301,k%8?3.f:5.f,k%8?skyblue:bright);
 }
 for(int k=0;k<12;k++){
    auto radial=dialAxis(k*120.f);
    auto p=q+radial*235;
    page.text(zodiac[k],p.x,p.y-14,34,k==a?gold:snow,.5f,103);
    phrase(buf,sizeof(buf),"%02d",k*2);
    page.text(buf,p.x,p.y+18,24,k==a?bright:skyblue,.5f);
 }
 auto tip=q+arrow*290;
 page.disk(tip.x,tip.y,17,ink);
 page.disk(tip.x,tip.y,12,gold);
 page.line(q+arrow*145,q+arrow*177,6,gold);
 page.disk(q.x,q.y,153,border);
 page.disk(q.x,q.y,150,ink);
 page.text(h.face()==noon?"十二齐喷":zodiac[a],q.x,q.y-75,38,gold,.5f,240);
 phrase(buf,sizeof(buf),"%02d:%02d",m/60,m%60);
 page.text(buf,q.x,q.y-3,78,snow,.5f,260);
 page.text(h.rate?"点此停住":"点此走时",q.x,q.y+74,30,water,.5f,237);
 page.text("沿圈拨到想看的时刻，松开停住",q.x,849,31,skyblue,.5f,622);
 const int moments[]={360,540,720,900,1120,1275};
 const char* names[]={"清晨","上午","正午","下午","黄昏","夜游"};
 for(int j=0;j<6;j++){
    int t=moments[j];
    phrase(buf,sizeof(buf),"%s %02d:%02d",names[j],t/60,t%60);
    buttonAt({698.f+236*(j%3),166.f+98*(j/3),223,84},buf,{TimeSet,t},m==t?Chosen:Plain,31);
 }
 page.text("时间流速",698,402,33,skyblue);
 const char* rates[]={"停住","正常","24 分一天","6 分一天"};
 for(int j=0;j<4;j++){
    float x=698+138*lo(j,2)+218*hi(j-2,0);
    buttonAt({x,443,j<2?126.f:205.f,81},rates[j],{TimeRate,j},h.rate==j?Chosen:Plain,30);
 }
 page.rect({698,558,695,2},border);
 page.text("海晏堂水钟",698,608,36,gold,0,201);
 page.text("正午十二齐喷",918,609,28,skyblue,0,253);
 page.text(fountain?h.sign():"暂歇",1393,608,35,water,1,198);
 int next=GardenTime::wrapMinute(60+120*a);
 const char* coming=zodiac[(a+1)%12];
 if(m>=660&&m<720){next=720;coming="十二齐喷";}
 if(h.face()==noon){next=732;coming=zodiac[6];}
 phrase(buf,sizeof(buf),"下次换喷　%02d:%02d　%s",next/60,next%60,coming);
 page.text(fountain?buf:"开启水法后随时辰轮换",700,663,31,skyblue,0,683);
 buttonAt({698,710,333,78},fountain?"暂停喷水":"开启喷水",{Water},Plain,32);
 buttonAt({1045,710,348,78},h.carry?"随身照明　开":"随身照明　关",{CarryLamp},h.carry?Chosen:Plain,32);
 buttonAt({698,801,695,82},"去海晏堂看喷水",{PlayClock,noon+1},Accent,35);
}
} // namespace ru
