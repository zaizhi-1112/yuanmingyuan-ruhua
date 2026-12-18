#pragma once
namespace ru {
// Four neighbouring half-metre cells per texel fit within the GLES 3 size floor.
// The entire lookup is prepared once. No readback, pathfinding or map raster in a moving frame.
inline bool MapState::prepare(const Roads& roads){
 Array<U8> pixels,ride;if(!pixels.set(Ncell)||!ride.set(Ncell))return false;
 Bytes bits=asset("horsemap.bin");uLongf length=Ncell;
 int restored=bits.data?uncompress(ride.p,&length,bits.data,bits.length):Z_DATA_ERROR;
 bits.close();if(restored!=Z_OK||length!=Ncell)return false;
 for(int y=0;y<NY;y++)for(int x=0;x<NX;x++){
    int k=y*NX+x;
    bool river=roads.water[k]||(!roads.flooring[2*k]&&!roads.flooring[2*k+1]);
    int style=river?(roads.water[k]>155?1:2):roads.flooring[k*2+1]?3:roads.ground[k]?4:5;
    pixels[((y/2)*(NX/2)+(x/2))*4+(y&1)*2+(x&1)]=style|(roads.usable(k,true)?8:0)|(roads.usable(k,false)?16:0)|ride[k];
 }
 layer=tex2D(6,NX/2,NY/2,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,pixels.p,false);
 return layer&&validGL("三园水陆地图");
}
inline void MapState::mark(Paper& page,Rect box){
 auto nw=coord({area.x,area.y});
 Rect uv{(nw.x+1380)*2/NX,(610-nw.y)*2/NY,2*area.w/scale()/NX,2*area.h/scale()/NY};
 page.rect(box,0xffffff,10,zoom>6?.93f:.68f,layer,uv,2.f+mode);
}
inline void UI::mapPick(V2 px){
 auto p=chart.coord(px);
 if(chart.mode){
    if(v.plan.alive){v.notice.say(v.time,1.5f,"正在找路，请稍等");return;}
    bool boat=chart.mode==1;
    if(boat){
       float best=21*21;
       for(auto& k:ports){
          float d=(chart.pic(k.wet)-px).mag2();
          if(d<best){best=d;p=k.wet;}
       }
    }
    int state=chart.mode>=3?v.addRideStop(p,limit(14.f/chart.scale(),2.5f,24.f)):v.append(p,boat);
    if(state>=0){
       chart.chosen=true;chart.pin=state==1?v.draft.last():v.plan.points[1];
       chart.nearby=-1;
       if(chart.zoom<1.8f)chart.change(3.4f,chart.pin);
    }else v.notice.say(v.time,2.6f,state==-2?"两点太近，往前一点":state==-4?"已选满 16 站":
       chart.mode>=3?"这里太窄或不相通，请选同一片金色道路":
       boat?"请选择相连的蓝色水道或码头":"请在同一片浅黄色步道上选点");
    return;
 }
 chart.chosen=true;chart.pin=p;chart.nearby=-1;
 float best=32*32;
 for(int j=0;j<count(places);j++){
    auto& location=places[j];
    if(location.type!=2&&chart.zoom<(location.type?1.8f:2.6f))continue;
    float d=(chart.pic(location.center)-px).mag2();
    if(d<best){chart.nearby=j;best=d;chart.pin=location.center;}
 }
}
inline void UI::drawMap(){
 auto& q=chart;auto& draft=v.draft;
 headerText("三园地图",pad.inBook?"按 X 或 B 返回练习":q.mode==0?physical.natural?"左手中指捏住平移":"点选位置　·　左摇杆平移":q.mode==1?"点蓝色水道选站":q.mode==2?"点浅黄色步道选站":"可直接出发，也可选站");
 Rect box=MapState::area;
 auto sheet=library.find("sheet");page.photo(box,sheet,11,true,q.clip());
 if(q.mode||q.zoom>7)q.mark(page,box);
 zone(box,{MapSelect});
 if(q.mode==1){
    for(auto& k:ports){
       V2 u=q.pic(k.wet);if(!q.contains(u,7))continue;
       page.disk(u.x,u.y,7.5f,ink);page.disk(u.x,u.y,4.5f,0xc5ffff);
    }
 }
 if(!q.mode){
    Rect tags[80]{};int n=0;
    for(int weight=2;weight>=0;weight--)for(int j=0;j<count(places);j++){
       auto& s=places[j];if(s.type!=weight||(weight<2&&q.zoom<(weight?1.8f:2.6f)))continue;
       auto xy=q.pic(s.center);if(!q.contains(xy,9))continue;
       page.disk(xy.x,xy.y,9,snow);page.disk(xy.x,xy.y,6,weight==2?coral:dusk);
       float width=lo(201.f,measure(s.name,25)+22);
       Rect r{limit(xy.x-.5f*width,box.x+6,box.x+box.w-width-6),xy.y-54,width,39};
       if(r.y<box.y+3)r.y=xy.y+16;
       bool free=true;for(int i=0;i<n;i++){
          auto& k=tags[i];
          if(r.x<k.x+k.w+6&&k.x<r.x+r.w+6&&r.y<k.y+k.h+5&&k.y<r.y+r.h+5)free=false;
       }
       if(free){
          tags[n++]=r;
          bool hot=zone(r,{MapSelect,j+1});page.rect(r,hot?gold:ink,9,.89f);page.center(s.name,r,25,hot?ink:snow);
       }
    }
 }
 if(q.mode||v.touring()||v.mount.planned()||v.mount.leg){
    const auto& route=q.mode?draft:v.mount.leg?v.excursion:v.current;
    for(int i=1;i<route.line.n;i++){
       V2 a=q.pic(route.line[i-1].pos),b=q.pic(route.line[i].pos);
       float dx=b.x-a.x,dy=b.y-a.y;
       float low=0,high=1;
       auto test=[&](float p,float step,float min,float max){
          if(fabsf(step)<1e-5f)return p>=min&&p<=max;
          float n=(min-p)/step,m=(max-p)/step;
          low=hi(low,lo(m,n));high=lo(high,hi(m,n));return low<high;
       };
       if(!test(a.x,dx,box.x+5,box.x+box.w-5)||!test(a.y,dy,box.y+5,box.y+box.h-5))continue;
       V2 from=a+(b-a)*low,to=a+(b-a)*high;
       page.line(from,to,9,ink);page.line(from,to,5.1f,route.ship?0xede6a1:0xd43e25);
    }
    for(int i=0;i<route.n;i++){
       auto pos=q.pic(route.stops[i]);
       if(!q.contains(pos,17))continue;
       page.disk(pos.x,pos.y,17,ink);char n[12];phrase(n,sizeof(n),"%d",i+1);
       page.text(n,pos.x,pos.y,23,gold,.5f);
    }
 }
 auto u=q.pic(v.body.xy());
 if(q.contains(u,22)){
    float a=v.centralHeading();V2 f=bearing(a);f.y=-f.y;
    page.disk(u.x,u.y,16,snow);page.disk(u.x,u.y,11,0x3265ce);
    page.line(u,u+f*18,6,0x3265ce);
 }
 if(q.chosen&&!q.mode){
    auto z=q.pic(q.pin);
    if(q.contains(z,13)){page.disk(z.x,z.y,15,gold);page.disk(z.x,z.y,8,coral);}
 }
 if(pad.inBook){
    page.text("11 / 15",1225,213,35,water,.5f);
    page.text("地图已打开",1225,285,42,bright,.5f);
    padArt(0,1225,346,1.08f,2);
    page.text("左手再按 X",1225,710,38,snow,.5f);
    buttonAt({1054,755,342,82},"继续练习",{GoOn},Accent,34);
    page.text("左摇杆平移　·　右摇杆缩放　·　按 X、B 或 Y 返回",46,862,30,skyblue);
    return;
 }
 for(int i=0;i<3;i++){
    const char* labels[]={"选点","船路","步道"};tab(1055+i*116.f,162,108,labels[i],{MapMode,i},q.mode==i);
 }
 const char* mounts[]={"骑马","四人轿","八人轿"};
 for(int i=0;i<3;i++)buttonAt({1055+i*116.f,252,108,76},mounts[i],{MapMode,i+3},q.mode==i+3?Chosen:Plain,29);
 buttonAt({1055,341,86,76},"全图",{MapZoom,0},Plain,30);
 buttonAt({1150,341,70,76},"−",{MapZoom,-1},Plain,42,q.zoom>1);
 buttonAt({1229,341,70,76},"＋",{MapZoom,1},Plain,40,q.zoom<54);
 buttonAt({1308,341,87,76},"定位",{MapHere,-1},Plain,30);
 char note[512];
 if(!q.mode){
    const char* place=!q.chosen?"点选地图":q.nearby>=0?places[q.nearby].name:"自选位置";
    page.text(place,1226,473,35,gold,.5f,337);
    const char* actions[]={"到这里走走","从这里登舟","从上空看"};
    for(int i=0;i<3;i++)buttonAt({1055,524+i*103.f,340,88},actions[i],{MapGo,i},i?Plain:Accent,33,q.chosen);
    phrase(note,sizeof(note),physical.natural?"右手中指捏住上下缩放　·　%.1f 倍":"蓝点是你　·　右摇杆放大缩小　·　%.1f 倍",q.zoom);
 }else{
    phrase(note,sizeof(note),"%d 站　·　%.0f 米",draft.n,draft.length());
    page.text(note,1226,471,32,gold,.5f,337);
    buttonAt({1055,524,340,87},"撤回一站",{Undo},Plain,33,draft.n>0);
    buttonAt({1055,626,340,87},"重新选点",{Clear},Plain,33,draft.n>0);
    buttonAt({1055,728,340,87},q.mode>=3&&draft.n<2?(q.mode==3?"自由骑马":"自由乘轿"):q.mode==1&&draft.n==1?"自由划船":q.mode==3?"骑马出发":q.mode>3?"乘轿出发":"沿路线出发",{PlanTrip},Accent,34,
       !v.plan.alive&&(q.mode>=3||draft.n>=(q.mode==1?1:2)));
    phrase(note,sizeof(note),"%s",v.plan.alive?"正在检查沿途的路宽和转弯…":q.mode>=3?
       (draft.n<2?"直接出发，或在金色路面上选两站自动游览":q.mode>3?"沿选好的路线行进，途中点地面可改道":physical.natural?"点下一站　·　出发后翻掌可停":"点下一站　·　出发后推摇杆接手，按 B 停下"):
       draft.n?"点选下一站，最多 16 站":"点图选起点，放大可看清水陆边界");
 }
 page.text(note,46,862,31,skyblue,0,1328);
}
} // namespace ru
