#pragma once
namespace ru {
inline void UI::deck(){
 char txt[512];auto& s=places[chosen];
 phrase(txt,sizeof(txt),"已到 %d / 72 处",v.book.total());headerText("游园册",pad.inBook?"手柄练习　8 / 15":nullptr);
 if(pad.inBook){
    page.photo({43,166,488,287},siteArt(chosen),20);
    page.rect({43,372,488,82},ink,12,.88f);
    page.text(v.label(),69,413,42,snow,0,434);
    page.text(s.region,51,511,34,skyblue,0,467);
    page.text("游园册已打开",51,593,46,water,0,467);
    page.paragraph("游园时在这里选景点、找船、看地图，也能改键。",51,670,464,33,3,snow,1.4f);
    page.rect({564,165,831,704},dusk,30);
    page.text("第 8 步　收起游园册",980,227,49,bright,.5f,774);
    page.text("按右手 B 或左手 Y，选上面的字母键",980,304,35,snow,.5f,774);
    padPair(980,365,1.024f,-1,3);
    buttonAt({632,749,694,92},"收起，继续练习",{GoOn},Accent,37);
    return;
 }

    buttonAt({309,31,299,81},"游园存档",{Open,Saves},Plain,32);
    languageButton({938,31,280,81});
    auto& h=v.book.gardenTime;
    phrase(txt,sizeof(txt),"园中时辰　%02d:%02d",h.minute()/60,h.minute()%60);
    buttonAt({620,31,305,81},txt,{Open,Sundial},Chosen,31);
 Rect tile{43,166,492,289};
 page.photo(tile,siteArt(chosen),20);
 if(zone(tile,{About,chosen}))page.rect({tile.x,tile.y,tile.w,8},water,5);
 page.rect({43,380,492,75},ink,10,.87f);
 page.text(v.label(),66,418,41,bright,0,446);
    buttonAt({43,470,234,85},"望远镜",{Telescope},Chosen,33);
    buttonAt({290,470,245,85},"舟马出行",{Open,Outing},Chosen,33);

 auto note=v.ring>=0?panoramas[v.ring].hint:v.onCourse()?"点「＋ 游园册」再开一窗。拖动底栏摆放，点叉单独关闭。":
    v.challenge()?"在两侧花墙之间，找通往石亭的路。":*s.hint?s.hint:*s.heading?s.heading:"走到园中，指向水面、人物或器物。";
 page.paragraph(note,49,584,480,30,2,skyblue,1.27f);
 buttonAt({43,666,234,91},"此处景记",{About,chosen});
 if(v.ring>=0)buttonAt({290,666,245,91},"离开环景",{Leave},Accent);
 else if(v.mounted()||v.sitting())buttonAt({290,666,245,91},v.sitting()?"起身":v.mount.horse()?"下马":"下轿",{Stand},Accent);
 else if(v.challenge())buttonAt({290,666,245,91},"寻亭引路",{Open,Labyrinth},Accent);
 else if(v.touring())buttonAt({290,666,245,91},"当前行程",{Open,Trips},Accent);
 else if(v.trail>=0)buttonAt({290,666,245,91},"路线下一景",{NextStop,1},Accent);
 else buttonAt({290,666,245,91},v.flying()?"返回地面":"升空俯瞰",{Ascend},Accent);
 if(clip.active()){
    buttonAt({43,778,234,95},"继续录像",{Close},Plain,32);
    buttonAt({290,778,245,95},"结束录像",{StopShoot},Warn,32);
 }else{
    buttonAt({43,778,234,95},v.previous.at.p.z>0?"回上一处":"回入园处",{Recall},Quiet,32);
    buttonAt({290,778,245,95},"离园",{Open,Finish},Quiet,32);
 }
 const char* titles[]={"十三景","三园名录","全园地图","园中雅趣","泛舟漫步","黄花阵","十一环景","诸景图册","看短片","换装留影","游览路线","我的游印","怎么操作","游园设置","手柄与键位"};
 Page dest[]={Scenery,Catalog,Chart,Fun,Trips,Labyrinth,Spheres,Gallery,Watch,Portrait,Trails,Stamps,Help,Settings,Controls};
 for(int n=0;n<15;n++){
    auto a=n==8?Action{Play,0}:Action{Open,dest[n]};
    Rect r{572.f+(n%3)*279.f,166.f+(n/3)*145.f,264,128};
    buttonAt(r,titles[n],a,n==0||n==3||n==4?Chosen:Plain,36);
 }
}
inline void UI::details(){
 auto& s=places[chosen];
 headerText(s.name,s.type==2?"主景":s.type==1?"附景":"据园图推演的轮廓");
 auto pic=siteArt(chosen);
 page.photo({43,170,672,475},pic,21);
 if(!pic.tex)page.text("正在展开",374,400,35,snow,.5f);
 page.paragraph(s.region,49,682,355,31,2,water,1.26f);
 int original=-1;for(int j=shelves[2];j<shelves[3];j++)if(art[j].id==chosen){original=j;break;}
 if(original>=0&&s.ring>=0)buttonAt({425,659,289,84},"对照古画",{Look,original},Chosen,31);
 page.text(*s.heading?s.heading:s.type?"沿路细看":"附近还有哪些地方",754,206,38,gold,0,629);
 const char* detail=*s.story?s.story:s.type?"沿着身边的路走，抬头看檐口，留意脚下的地势。":
    "此处建筑按园图推演。看清院子的朝向后，可以直接去附近走走。";
 page.paragraph(detail,752,287,625,33,7,snow,1.57f);
 page.paragraph(s.hint,752,674,626,30,2,skyblue);
 buttonAt({43,788,412,90},"到这里走走",{Go,chosen},Accent);
 int painting=original;
 if(!s.type){
    int a=-1,b=-1;float x=1e6f,y=1e6f;
    for(int j=0;j<count(places);j++)if(j!=chosen){
       float r=(places[j].center-s.center).len();
       if(r<x){y=x;b=a;x=r;a=j;}else if(r<y){y=r;b=j;}
    }
    page.text("按园图直线距离",754,434,28,skyblue);
    const char* dir[]={"北","东北","东","东南","南","西南","西","西北"};
    for(int i=0;i<2;i++){
       int j=i?b:a;char line[512];
       auto v=places[j].center-s.center;
       int k=wrap(int(deg(v.yaw()+22.5f)/45),8);
       phrase(line,sizeof(line),"%s　·　%s约 %d 米",places[j].name,dir[k],int(v.len()+.5f));
       buttonAt({751,474.f+i*116,642,100},line,{Go,j},Chosen,32);
    }
 }
 if(s.ring>=0)buttonAt({469,788,304,90},"看原环景",{Immersive,s.ring},Plain,32);
 else if(painting>=0)buttonAt({469,788,304,90},"对照古画",{Look,painting},Plain,32);
 else buttonAt({469,788,304,90},"上空看全貌",{MapGo,3},Plain,32);
 if(s.image>=0)buttonAt({787,788,297,90},"看原图",{Look,s.image},Plain,32);
 else buttonAt({787,788,297,90},"三园总图",{Look,shelves[3]},Plain,32);
 buttonAt({1098,788,298,90},"附近地图",{MapHere,chosen});
}
inline void UI::enjoy(){
 headerText("园中雅趣","握住器物可以转腕端详");
 for(int i=0;i<5;i++){
    auto& q=objects[i];float x=43+(i%3)*456,y=167+(i/3)*225;
    Rect r{x,y,440,208};bool hot=zone(r,{PickUp,i});
    page.rect(r,hot?cool:satin,22);
    page.text(q.label,x+28,y+52,39,hot?water:gold,0,385);
    page.paragraph(q.notes,x+28,y+119,382,30,2,snow);
 }
 buttonAt({955,392,440,208},"到临水书案旁",{Go,7},Chosen,38);
 page.text("临水听园",45,670,35,skyblue,0,735);
 buttonAt({812,622,584,89},"调时辰　·　看海晏堂喷水",{Open,Sundial},Chosen,34);
 buttonAt({43,733,329,140},"点水唤鱼",{Feed},Accent);
 buttonAt({385,733,328,140},"大水法",{Go,43});
 buttonAt({726,733,328,140},"十二兽首",{Observe,3});
 buttonAt({1067,733,329,140},"看奉茶人",{FindActor,4});
}
inline void UI::portrait(){
 auto& book=v.book;
 headerText("换装留影",clip.active()?"录像暂停中　·　收册继续":"只录园景　·　每段最多 60 秒");
 for(int i=0;i<6;i++){
    const auto& s=silks[i];
    float x=43+(i%3)*237.f,y=173+(i/3)*163.f;
    Rect b{x,y,220,146};bool choose=zone(b,{Role,i});
    page.rect(b,choose?water:book.role==i?cool:satin,20);
    page.rect({x+9,y+9,202,18},s.main,9);
    page.text(s.name,x+110,y+62,38,choose?ink:snow,.5f);
    page.text(s.embroider,x+110,y+112,27,choose?ink:book.role==i?water:skyblue,.5f);
 }
 Rect r{771,172,625,315};
 if(camera.latest>=0){
    page.photo(r,camera.saved(),17,false,Rect{0,0,1,1},1,true);
 }else{
    page.rect(r,dusk,17);page.center("选一身衣裳，试拍看看",r,35,skyblue);
 }
 page.text("取景机位",44,551,35,skyblue);
 for(int i=0;i<6;i++)buttonAt({43+(i%6)*227.f,613,216,98},cameras[i],{Preview,i},i==photo?Chosen:Plain,33,i==0||v.ring<0);
 char info[512];phrase(info,sizeof(info),"%s　·　%s",silks[book.role].name,cameras[photo]);
 page.text(photo?info:"眼前所见　·　不含自己",48,826,31,gold,0,358);
 if(clip.active())buttonAt({423,763,287,109},"结束并保存",{StopShoot},Warn,34);
 else buttonAt({423,763,287,109},clip.busy()?"正在保存":"开始录像",{Shoot,photo},Plain,34,!clip.busy()&&camera.phase<2);
 buttonAt({725,763,285,109},"回看上一段",{Play,-1},Plain,33,clip.lastLength>0&&!clip.busy());
 buttonAt({1027,764,369,109},"拍照并保存",{TakePhoto,photo},Accent,36,camera.phase==0);
}
inline void UI::trip(){
 headerText("泛舟漫步",v.touring()?v.label():"选一段航线，或自行掌舵");
 if(v.touring()){
    char line[512];phrase(line,sizeof(line),"%s　·　已行 %d 米",v.arrival?"已到终点":v.paused?"已暂停":v.joining?"正在接回原路线":v.manual?"自己掌舵":"随路线前进",int(v.walked+.5f));
    page.text(line,44,203,36,gold,0,985);
    buttonAt({43,256,319,104},v.manual&&v.hasCourse()?"回原路线":v.paused?"继续":"暂停",{Hold},Plain,34,!v.arrival);
    buttonAt({377,256,318,104},"掉头返回",{TurnBoat},Plain,34,!v.manual&&!v.joining);
    buttonAt({710,256,327,104},v.sailing()?"看向船头":"看向前路",{FaceFront});
    buttonAt({1052,256,344,104},v.sailing()?"就近上岸":"停步漫游",{LandBoat},Accent);
    buttonAt({43,378,319,101},"自己划桨",{TakeOver},Chosen,34,v.sailing());
    const char* pace[]={"慢游","正常","快行"};
    for(int i=0;i<3;i++)buttonAt({377.f+i*345,378,329,101},pace[i],{ChangeRate,i},
       (i==0?v.cruise<1:i==1?v.cruise==1:v.cruise>1)?Chosen:Plain,33,!v.manual);
    page.text("换段航线",45,544,34,skyblue);
 }else{
    page.photo({43,168,624,313},siteArt(12),22);
    page.text("坐稳再出发",712,208,40,gold,0,661);
    page.paragraph(physical.natural?"中指和拇指捏住，向后划桨接管游船。双手一起划能直行，单手划能拐弯。翻开掌心可上岸。":"推左摇杆或握住侧握向后划，松开后自动回航线。A 暂停或继续，B 上岸。选「自己划桨」可一直手动。",711,287,675,34,4,snow,1.54f);
    page.text("原作的三段航线",45,544,34,skyblue);
 }
 for(int i=0;i<3;i++)buttonAt({43+i*456.f,601,440,116},rides[i].title,{Launch,i},Chosen,36);
 buttonAt({43,750,439,124},"在附近登舟",{Port},Accent,36);
 buttonAt({499,750,439,124},"画一条水路",{MapMode,1});
 buttonAt({955,750,440,124},"画一条步道",{MapMode,2});
}

inline void UI::outing(){
 headerText("舟马出行",v.mounted()?v.label():"选一匹马或一乘轿");
 for(int j=0;j<5;j++){
    Rect card{43+274.f*j,162,257,239};
    char item[24];snprintf(item,sizeof(item),"mount%d",j);
    bool live=j==v.mount.type;
    bool hot=zone(card,{TakeRide,j});
    page.rect(card,hot?water:live?gold:satin,21);
    page.photo({card.x+5,card.y+5,247,157},library.find(item),17);
    page.text(live?(v.mount.horse()?"下马":"下轿"):mounts[j],card.x+128.5f,card.y+199,34,hot||live?ink:snow,.5f,235);
 }
 if(candidate>=0){
    char info[512];phrase(info,sizeof(info),"这里不适合%s，到正大光明前试一试。",candidate<3?"上马":"落轿");
    page.text(info,47,480,34,apricot,0,769);
    buttonAt({855,427,541,99},"到正大光明试乘",{CourtRide,candidate},Accent);
 }else{
    const char* tip=!v.mounted()?"选好就从附近出发，无需先选目的地":v.mount.horse()?
       (physical.natural?"左手中指捏住前推疾驰　·　翻掌选跳跃":"左摇杆推到底疾驰　·　A 跳跃　·　B 下马"):
       physical.natural?(v.mount.planned()?"食指捏合指路　·　翻掌切回原路线":"食指捏合指路　·　翻掌下轿"):
       v.mount.planned()?"扳机指路　·　A 暂停或回原路线　·　B 停轿":"扳机点地指路　·　B 停轿，再按下轿";
    page.text(tip,49,478,32,skyblue,0,991);
    buttonAt({1070,427,326,99},v.book.unlimited?"无限体力":"正常体力",{Endurance},v.book.unlimited?Chosen:Plain,34);
 }
 page.rect({45,555,1350,2},border,1);
 if(v.mounted()){
    auto& m=v.mount;
    buttonAt({44,589,429,112},"规划路线",{MapMode,3+Surface::style(m.type)},Chosen,35);
    if(((m.planned()&&(!m.guiding||(m.diverted&&!m.returning)))||(!m.guiding&&m.leg)))
       buttonAt({490,589,443,112},m.planned()?"回原路线":"继续",{SwitchSedan},Accent,35);
    else buttonAt({490,589,443,112},"看前方",{HandChoice,17},Plain,35);
    if(m.guiding)buttonAt({950,589,445,112},"停在这里",{PauseSedan},Plain,35);
    else if(m.horse())buttonAt({950,589,445,112},"跳一下",{HandChoice,12},Plain,35);
    else buttonAt({950,589,445,112},"指路",{Close},Plain,35);
 }else{
 buttonAt({44,589,429,112},"泛舟与路线",{Open,Trips},Chosen,35);
 buttonAt({490,589,443,112},"附近登舟",{Port},Plain,35);
 buttonAt({950,589,445,112},v.book.sailOn?"迎风升帆 · 开":"迎风升帆 · 关",{Canvas},v.book.sailOn?Chosen:Plain,34);
 }
 buttonAt({44,729,649,126},v.mount.seat==0?"离开御座":"正大光明　·　坐上御座",{Settle,0},Plain,35);
 buttonAt({713,729,682,126},v.mount.seat==1?"离开书案":"上下天光　·　临窗坐下",{Settle,1},Plain,35);
}
inline void UI::showPages(){
 auto& book=v.book;char line[512]{};
 page.use(plane,panelW,panelH);
 if(mode==Outside)return;
 if(mode==Languages||mode==Release||mode==Saves){arrivalPage();return;}
 if(mode==Welcome){drawLesson();return;}
 if(mode==PalmMenu||mode==BareGuide){barePage();return;}
 if(testing()){drawControls();return;}
 if(mode==Home){deck();return;}
 if(mode==Sundial){dialPage();return;}
 if(mode==Fun){enjoy();return;}
 if(mode==Trips){trip();return;}
 if(mode==Outing){outing();return;}
 if(mode==Chart){drawMap();return;}
 if(mode==Portrait){portrait();return;}
 if(mode==Details){details();return;}
 if(mode==Scenery||mode==Spheres){
    bool globe=mode==Spheres;
    headerText(globe?"十一环景":"十三景",globe?physical.natural?"翻掌可走入景中":"固定视点　·　按 A 走入":"选一景，落到园中");
    int total=globe?count(panoramas):count(mainSites);
    int n=(total+7)/8;
    for(int i=0;i<8&&index*8+i<total;i++){
       int k=index*8+i;
       Rect card{43+(i%4)*343.f,166+(i/4)*312.f,325,294};
       if(globe){
          auto& p=panoramas[k];char name[512];phrase(name,sizeof(name),"%s · %s",places[p.id].name,p.name);
          char image[65];snprintf(image,sizeof(image),"v-%s",p.key+2);
          bool has=false;for(auto& a:art)if(same(a.key,image))has=true;
          picture(card,name,has?library.find(image,true):siteArt(p.id),{Immersive,k});
       }else{
          int j=mainSites[k];
          picture(card,places[j].name,siteArt(j),{Go,j},book.seen[j]);
       }
    }
    paging(index,n,{ShowPage,-1},{ShowPage,1},globe?physical.natural?"翻掌后选择返回地面":"按 B 回到刚才的位置":"进入后，在游园册读此处景记");return;
 }
 if(mode==Catalog){
    phrase(line,sizeof(line),"已游 %d 处　·　共 72 处",book.total());
    headerText("三园名录",line);
    for(int i=0;i<16;i++){
       int k=index*16+i;if(k>=count(places))break;
       auto& s=places[k];Rect r{43+(i%4)*343.f,162+(i/4)*155.f,326,139};
       bool hot=zone(r,{Go,k});page.rect(r,hot?water:satin,19);
       char m[512];phrase(m,sizeof(m),"%02d　%s",k+1,s.type==2?"主景":s.type?"附景":"园图推演");
       page.text(m,r.x+21,r.y+35,25,hot?ink:s.type?gold:skyblue,0,252);
       if(book.seen[k])page.disk(r.x+r.w-30,r.y+35,9,hot?ink:water);
       page.text(s.name,r.x+20,r.y+91,35,hot?ink:snow,0,290);
    }
    paging(index,5,{ShowPage,-1},{ShowPage,1},"彩点是你到过的地方");return;
 }
 if(mode==Trails){
    headerText("游览路线","每一站都能自由停留");
    for(int i=0;i<4;i++){
       auto& q=tours[i];float x=43+684*(i%2),y=168+359*(i/2);
       Rect r{x,y,667,337};auto hot=zone(r,{ChooseTrail,i});
       page.rect(r,hot?water:satin,21);page.photo({x+8,y+7,651,205},siteArt(q.stops[i==0?1:0]),15);
       phrase(line,sizeof(line),"%s　·　%d 站",q.name,q.n);
       page.text(line,x+26,y+252,36,hot?ink:gold,0,615);
       phrase(line,sizeof(line),"从%s到%s",places[q.stops[0]].name,places[q.stops[q.n-1]].name);
       page.text(line,x+26,y+301,29,hot?ink:skyblue,0,623);
    }
    return;
 }
 if(mode==Gallery){
    headerText("诸景图册","原页取景、剧照与古画");
    const char* tabs[]={"取景　68","剧照　9","古画　27","全园图"};
    for(int i=0;i<4;i++)tab(43.f+342*i,157,328,tabs[i],{PageOf,i},artSet==i);
    int first=shelves[artSet],last=shelves[artSet+1],n=(last-first+7)/8;
    for(int i=0;i<8;i++){
       int k=first+shelf*8+i;if(k>=last)break;
       auto& q=art[k];Rect r{43+(i%4)*343.f,253+(i/4)*269.f,326,251};
       picture(r,q.name,library.find(q.key,true),{Look,k});
    }
    paging(shelf,n,{ShowPage,-1},{ShowPage,1},"选一幅图，可放大或挂在园中");return;
 }
 if(mode==Print){
    auto& a=art[leaf];headerText(a.name,physical.natural?"中指捏住　·　左手移右手缩放":"左摇杆平移　·　右摇杆缩放");
    auto img=library.find(a.key);
    Rect frame{43,156,1353,768};page.rect(frame,0x091421,18);
    if(img.tex){
       float range=1/zoom,pad=(1-range)*.5f;
       offset.x=limit(offset.x,-pad,pad);offset.y=limit(offset.y,-pad,pad);
       page.photo(frame,img,4,false,{pad+offset.x,pad+offset.y,range,range});
    }else page.center(img.w<0?"原图未能展开，先翻一页再试":"正在展开原图",frame);
    buttonAt({43,957,173,91},"上一幅",{Flip,-1});
    buttonAt({229,957,173,91},"下一幅",{Flip,1});
    buttonAt({415,957,177,91},zoom>1?"全幅":"放大",{MakeLarge});
    if(small||v.onCourse()||companions())buttonAt({605,957,315,91},small?"全屏":"小窗",{WindowSize});
    else buttonAt({605,957,315,91},"挂在身旁",{Hang,leaf});
    if(leaf<68)buttonAt({933,957,463,91},"走进这个机位",{ToCamera,leaf},Accent);
    else if(stillChapter[leaf]>=0){
       buttonAt({933,957,226,91},pages?"回到图册":"返回环景",{Back},Plain);
       buttonAt({1170,957,226,91},"看原片",{Play,stillChapter[leaf]},Accent);
    }else buttonAt({933,957,463,91},pages?"回到图册":"返回环景",{Back},Accent);
    return;
 }
 if(mode==Inspect){
    if(tea.bronze>=0){
       int animal=tea.bronze;
       bool study=animal==4||animal==5||animal==7||animal==9||animal==10;
       char title[512];phrase(title,sizeof(title),"%s　%02d / 12",zodiac[animal],animal+1);
       page.rect({0,0,panelW,panelH},ink,32,.963f);
       page.text(title,31,58,44,gold,0,290);
       page.text(study?"造型推演":"参照馆藏重塑",341,58,30,snow,0,283);
       page.text(physical.natural?"中指捏住转腕　·　双手分合缩放":"握住转腕　·　左摇杆缩放　·　右摇杆旋转",1343,57,32,snow,1,693);
       buttonAt({29,111,175,91},"上一尊",{Piece,-1},Quiet,34);
       buttonAt({218,111,176,91},"下一尊",{Piece,1},Quiet,34);
       buttonAt({408,111,184,91},tea.headOnly?"看全像":"看兽首",{ViewBody},Accent,34);
       buttonAt({606,111,197,91},"复位",{RestoreObject},Quiet,34);
       buttonAt({816,111,192,91},"近看喷水",{PlayClock,animal},Plain,32);
       buttonAt({1020,111,188,91},"十二齐喷",{PlayClock,noon},Plain,32);
       buttonAt({1220,111,132,91},"放下",{Back},Quiet,32);return;
    }
    auto& q=objects[tea.id];page.rect({0,0,panelW,panelH},ink,32,.963f);
    page.text(q.label,31,58,44,gold,0,582);
    page.text(physical.natural?"中指捏住转腕　·　双手分合缩放":"握住转腕　·　左摇杆缩放　·　右摇杆旋转",1343,57,32,snow,1,693);
    buttonAt({29,111,235,91},"上一件",{Piece,-1});
    buttonAt({277,111,235,91},"下一件",{Piece,1});
    buttonAt({525,111,278,91},"放回面前",{RestoreObject});
    buttonAt({816,111,274,91},tea.lid?"合盖":"揭盖",{OpenLid},Accent,36,tea.id<2);
    buttonAt({1103,111,247,91},"放下",{Back},Quiet);return;
 }
 if(mode==Watch){
    page.rect({0,0,panelW,panelH},ink,26,.96f);
    if(film.failed)page.text("短片未能播放，请返回后重试",32,41,32,gold);
    else{
       phrase(line,sizeof(line),"%02d / %02d 秒　·　%s",film.ms/1000,(film.length+999)/1000,film.local?"游园录像":films[film.chapter].name);
       page.text(film.first?line:"正在开映",29,39,32,gold,0,436);
       page.rect({491,35,590,9},border,4);
       page.rect({491,35,590*sat(float(film.ms)/hi(film.length,1)),9},apricot,4);
       zone({491,3,590,67},{Seek,-1});
    }
    buttonAt({1108,9,175,65},film.ended?"重播":film.playing?"暂停":"继续",{Run},Plain,30);
    if(small&&painting<0)buttonAt({1298,9,141,65},"留在身旁",{WindowPin},Chosen,28);
    else buttonAt({1298,9,141,65},"返回",{Back},Plain,30);
    if(film.local){
       page.text("已保存在头显的影片目录　·　点进度条选看",34,131,31,skyblue);
       buttonAt({1132,89,306,80},"从头看",{Seek,0},Accent,31);return;
    }
    for(int i=0;i<count(films);i++)buttonAt({24+i*203.f,87,190,80},films[i].name,{Seek,i},i==film.chapter?Chosen:Plain,31);
    buttonAt({1242,87,197,80},"到这一景",{ShowHere},Accent,30);
    return;
 }
 if(mode==Labyrinth){
    headerText("黄花阵","穿过花墙，找到中心石亭");
    page.photo({43,168,733,489},siteArt(41),22);
    page.text(v.challenge()?v.label():"从哪道门进去？",817,223,41,gold,0,547);
    page.paragraph("在花墙间找路。走不通时点引路，脚边会出现金点。墙挡住的地方不能直接跳过去。",817,311,563,36,5,snow,1.56f);
    if(v.challenge()){
       phrase(line,sizeof(line),"已走 %d 米　%s",int(v.walked+.5f),v.won?"寻亭成功":"");
       page.text(line,819,599,35,water,0,553);
    }
    buttonAt({43,733,320,133},"北门出发",{StartMaze,0},Accent);
    buttonAt({376,733,320,133},"南门出发",{StartMaze,1},Accent);
    buttonAt({709,733,330,133},v.light?"收起引路":"给我引路",{Clue},Plain,34,v.challenge()&&!v.won);
    buttonAt({1052,733,344,133},v.challenge()?"离开黄花阵":"先看全阵",v.challenge()?Action{EndMaze}:Action{ToCamera,52});return;
 }

 if(mode==Settings){
    char rateLine[512]{};
    if(rate)phrase(rateLine,sizeof(rateLine),"最近提交 %d 帧 / 秒",rate);
    headerText("游园设置");
    page.text(rate?rateLine:"偏好只保存在这台头显",377,72,28,skyblue,0,311);
    languageButton({708,30,347,81});
    const char* labels[]={"走动","步速","转身","画面","听园","提示"};
    for(int i=0;i<6;i++)page.text(labels[i],54,209+i*107.f,36,skyblue,0,168);
    auto opt=[&](int j,int n,int col,const char* text,int arg,bool on){
       float w=1162.f/n;
       buttonAt({234+col*w,166+107*j*1.f,w-14,90},text,{Option,arg},on?Chosen:Plain,34);
    };
    opt(0,2,0,physical.natural?"行走与传送":"摇杆与传送",0,!book.jumpOnly);opt(0,2,1,"只用传送",1,book.jumpOnly);
    const char* steps[]={"舒缓","平常","轻快","55°/s","90°/s","135°/s","自动调节","流畅优先","清晰优先"};
    for(int j=0;j<3;j++)for(int k=0;k<3;k++)
       opt(j+1,3,k,steps[j*3+k],2+j*3+k,(j==0?book.tempo:j==1?book.angle:book.quality)==k);
    opt(4,2,0,book.sound?"园声 开":"园声 关",11,book.sound);
    opt(4,2,1,book.buzz?"振动 开":"振动 关",12,book.buzz);
    opt(5,2,0,book.shade?"行进时收窄视野":"视野始终展开",13,book.shade);
    opt(5,2,1,book.labels?"地名 开":"地名 关",14,book.labels);
    if(rate){
       char line[512];phrase(line,sizeof(line),"每眼 %d × %d",eyeWidth,eyeHeight);
       page.text(line,46,858,31,skyblue,0,323);
    }
    buttonAt({rate?366.f:44.f,817,rate?317.f:639.f,79},"园中时辰",{Open,Sundial},Chosen,32);
    buttonAt({699,817,292,79},"校准视角",{Recenter},Plain,31);
    buttonAt({1007,817,388,79},"手柄与键位",{Open,Controls},Accent,32);return;
 }
 if(mode==Help){
    if(physical.natural){
       headerText("手势游园","张开掌心朝向自己");
       const char* topic[]={"点选与传送","走路与转向","双手划船","看清远处","拿起和放回"};
       const char* tip[]={"用右手食指和拇指点地传送。左手捏住走。",
          "拇指和中指捏住，左手前后左右移动，右手左右转身。自动走时，转头就能拐弯。",
          "中指捏住向后划，松开可自动回航线。翻掌可暂停、继续或上岸。",
          "翻掌选望远镜。用右手捏住中指上下移动调倍数，食指捏合拍照，翻掌放下。",
          "点一下拿起，再捏住中指转腕端详。双手捏住，分开放大、合拢缩小。翻掌返回。"};
       for(int i=0;i<5;i++){
          float y=198+i*118.f;page.text(topic[i],54,y,37,gold,0,249);page.paragraph(tip[i],327,y,1040,33,2,snow);
       }
       buttonAt({44,788,432,90},"游园设置",{Open,Settings});
       buttonAt({499,788,435,90},"手势练习",{HandChoice,10},Accent);
       buttonAt({961,788,435,90},"回到园中",{Close});return;
    }
    headerText("怎么操作","把光点放在按钮上，按一下扳机");
    const char* name[]={"行走和转身","跑和跳","蹲下与侧身","扳机与侧握","开册与返回"};
    const char* info[]={"左摇杆走，右摇杆拨动转身。按下右摇杆校准，按下左摇杆开册。",
       "前推到底跑，松开停。快速推两次可持续跑，回拨停。A 跳，X 地图，Y 望远镜。",
       "右摇杆向下蹲、向上起身，也可以自己蹲下。转身横移穿过窄处，走近帘子会让开。",
       "扳机指地，见青环后松开落脚。侧握拿物、掀帘、划桨。升空后右摇杆调高度。",
       "点「＋ 游园册」再开一窗。拖动底栏摆放，点叉单独关闭。"};
    for(int i=0;i<5;i++){
       float y=203+i*119.f;page.text(name[i],54,y,37,gold,0,249);
       page.paragraph(info[i],327,y,1040,33,2,snow);
    }
    buttonAt({44,788,318,90},"游园设置",{Open,Settings});buttonAt({381,788,319,90},"试按和改键",{Open,Controls});
    buttonAt({719,788,337,90},"手柄练习",{GuideStart},Accent);buttonAt({1074,788,322,90},"回到园中",{Close});return;
 }
 if(mode==Stamps){
    phrase(line,sizeof(line),"走过 %d 处　·　游印 %d / 12",book.total(),book.moments());
    headerText("我的游印",line);
    for(int i=0;i<NumMoments;i++){
       float x=43+(i%4)*343.f,y=168+(i/4)*191.f;auto yes=book.unlocked[i];
       page.rect({x,y,326,175},yes?cool:dusk,19);
       page.disk(x+163,y+55,35,yes?apricot:border);phrase(line,sizeof(line),"%02d",i+1);
       page.text(line,x+163,y+55,30,yes?ink:skyblue,.5f);
       page.text(impressions[i],x+163,y+124,35,yes?bright:skyblue,.5f,296);
    }
    buttonAt({43,786,655,91},"看看还没去过的地方",{Open,Catalog});
    buttonAt({716,786,680,91},"去找新的玩法",{Open,Fun},Accent);return;
 }
 if(mode==Meet&&person>=0){
    auto& actor=cast[person];int k=actor.kind;
    headerText(characterName,"园中一遇");
    auto spot=nearest(actor.center.xy());
    page.photo({43,167,668,467},siteArt(spot),22);
    page.text(places[spot].name,46,698,37,water,0,659);
    const char* text[]={"看衣摆随步伐起落，听鞋底落在地面的声音。走过一段路，再看他怎样折返。",
       "先在原地停一会儿，留意他手上的活计和衣袖。","水被一点点提到楼上。看绳索与双手怎样交替转动。",
       "小舟等在南埠，沿缆绳看向水亭。","沿着水面的亮边，看叶片怎样随波移动。","船尾的一圈圈水纹跟着船走。看篙尖离开水面的一刻。","白鹭从水面飞起来，贴着水掠过，起落处会有涟漪。"};
    page.text(k==6?"等它起飞":k==5?"一篙入水":k==2?"看绞盘提水":"停一停，细看",760,232,42,gold,0,613);
    page.paragraph((actor.take==1||actor.take==2)?"两位奉茶人穿过西廊。看她们端稳的茶盘，再低头看跨过门槛时抬起的脚。":text[k],759,338,614,36,5,snow,1.58f);
    if(actor.take==1||actor.take==2)buttonAt({43,784,432,89},"接过盖碗",{PickUp,0},Chosen);
    else buttonAt({43,784,432,89},"附近景记",{About,spot});
    if(k==3||k==5)buttonAt({489,784,431,89},"附近登舟",{Port},Accent);
    else if(k==6||k==4)buttonAt({489,784,431,89},"看水面",{Feed},Accent);
    else if(actor.take==1||actor.take==2)buttonAt({489,784,431,89},"看奉茶片段",{Play,8},Accent);
    else buttonAt({489,784,431,89},"转向他",{FollowActor},Accent);
    buttonAt({934,784,462,89},"继续看",{Close});return;
 }
 if(mode==Finish){
    headerText("离园","足迹和喜好会留在头显里");
    page.photo({43,168,1353,484},siteArt(chosen),22);
    buttonAt({43,739,413,122},"回到园中",{Close},Accent);
    buttonAt({471,739,419,122},"游园存档",{Open,Saves});
    buttonAt({905,739,491,122},"保存并退出",{Exit},Warn);
 }
}
} // namespace ru
