#pragma once
namespace ru {
struct Drapes{
 int owner=-1,piece=-1;
 V3 start{};
 bool pinned[2]{};
 float lift[2]{},gather[2]{},wait[2]{};
 static constexpr float middle=-733.83f,rail=-182.33f,top=8.5044f;
 int locate(const Pose& ray,float& reach)const{
    if(fabsf(ray.f.y)<.001f||fabsf(ray.pos.y-rail)>3.5f)return -1;
    float t=(rail-ray.pos.y)/ray.f.y;
    if(t<.07f||t>3.5f)return -1;
    V3 p=ray.along(t);int j=p.x>middle;
    float x=fabsf(p.x-middle);
    if(x>1.835f||x<.32f+gather[j]*.98f||p.z<5.826f+lift[j]*2.28f||p.z>top)return -1;
    reach=t;return j;
 }
 void grasp(int id,int side,const Palm& h){
    owner=side;piece=id;start=h.handle.pos;
 }
 void move(const Travel& v,float dt,bool free,Response& out){
    V3 eye=v.head.pos;
    if(owner>=0){
       auto& h=v.hands[owner];
       if(!free||!h.tracked||h.hit(Second)){owner=-1;piece=-1;}
       else if(!h.held(Grab)){
          if(lift[piece]>.52f||gather[piece]>.53f)pinned[piece]=true;
          else wait[piece]=v.time+.59f;
          out.tick(owner,.105f,17);owner=-1;piece=-1;
       }
    }
    float dist=fabsf(eye.y-rail);
    bool inside=eye.z>5.68f&&eye.z<8.8f&&dist<1.15f&&fabsf(eye.x-middle)<2.08f;
    for(int j=0;j<2;j++){
       float dz=0,dx=0;
       bool here=inside&&fabsf(eye.x-middle-(j?1:-1)*.84f)<1.23f;
       if(here){dx=ease((1.15f-dist)/.75f);dz=dx*.76f;}
       if(pinned[j]||wait[j]>v.time){dx=1;dz=1;}
       if(owner>=0&&piece==j){
          V3 motion=v.hands[owner].handle.pos-start;
          float high=sat(.16f+motion.z*3.25f),apart=sat(.14f+(j?motion.x:-motion.x)*2.85f);
          if(motion.z<-.105f){pinned[j]=false;wait[j]=0;dz=dx=0;}
          dz=hi(dz,high);dx=hi(dx,apart);
       }
       lift[j]=smooth(lift[j],dz,dt,dz>lift[j]?17.6f:6.3f);
       gather[j]=smooth(gather[j],dx,dt,dx>gather[j]?17.6f:6.3f);
    }
 }
};
} // namespace ru
