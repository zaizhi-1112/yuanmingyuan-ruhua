#pragma once
#include "gpu.hpp"
#include "avenue.hpp"
#include "park.hpp"
namespace ru {
struct Vertex16{U16 x,y,z,tag;};
#include "stow.hpp"
struct Transform{float m[12];};
struct Instance{V3 center;float radius;Transform tr;};
struct Range{
 U32 type,fixed;V3 center;float radius;struct Tier{U32 start,n;} tiers[8];
};
static_assert(sizeof(Range)==88&&sizeof(Instance)==64);
struct Mesh {
 GLuint vb,ib;U32 vo,io,nv,ni,first,n,range,nRange,kind,group;bool cutout;
};
#include "tiles.hpp"
struct Bounds{
 V3 pos;float r;
 bool visible(const Eye& c,float horizon,float factor,float& distance)const{
    V3 v=pos-c.pos;float d=c.f.dot(v),s=r+.12f;
    if(d< -s||d>horizon+s||r<d*factor||fabsf(c.r.dot(v))>d*c.xx+s*sqrtf(1+c.xx*c.xx)||fabsf(c.u.dot(v))>d*c.yy+s*sqrtf(1+c.yy*c.yy))return false;
    float t=v.len();if(t>horizon+s||r<t*factor)return false;
    distance=hi(t*.36f,t-r*.89f);return true;
 }
};
struct Model{
 Tiles tiles;bool combine=true;
 Instance drape[2]{};
 void curtain(int i,float open,float raise){
    const auto& src=drape[i];if(!src.radius)return;
    auto& q=transforms[mesh[1157+i].first];q=src;
    float hook=-733.83f+(i?1:-1)*1.81f;
    float w=1-open*.68f,h=1-raise*.855f;
    q.center.x=hook+(q.center.x-hook)*w;
    q.center.z=8.5044f+(q.center.z-8.5044f)*h;
    auto a=q.tr.m;
    for(int j=0;j<3;j++){a[j]*=w;a[j+8]*=h;}
    a[3]=hook+(a[3]-hook)*w;
    a[11]=8.5044f+(a[11]-8.5044f)*h;
 }
 Array<Mesh> mesh;Array<Range> ranges;Array<Instance> transforms;
 Array<Vertex16*> skin;Array<GLuint> buffers;
 GLuint palette=0,passengerCargo=0;
 size_t bytes=0;
 int nPalette=0;
 bool load(){
    Bytes blob=asset("garden.bin");
    bool ok=store(blob);
    blob.close();
    return ok;
 }
 bool store(Bytes& blob){
    Reader in(blob);if(in.num()!=0x47564d31)return false;
    int nm=(int)in.num();nPalette=int(in.num());
    if(nm<1800||nm>4096||nPalette<417||nPalette>2048||!mesh.set(nm)||!skin.set(nm))return false;
    memset(skin.p,0,nm*sizeof(Vertex16*));
    const U8* colors=in.take<U8>(nPalette*4);
    if(!colors)return false;
    palette=tex2D(0,nPalette,1,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,colors,false);
    Array<U8> draft,indexBytes;Tiles::Writer writer;
    // Store vertex and index data separately. Keep individual transfers small
    // so the driver need not stage large blocks for every visible submesh.
    // A single large mesh stays contiguous and may exceed the target size.
    constexpr U32 cap=256*1024;
    if(!draft.reserve(cap)||!indexBytes.reserve(cap))return false;
    int first=0;
    auto flush=[&](int end){
       if(!draft.n)return true;
       GLuint name[2]{};glGenBuffers(2,name);
       for(int j=0;j<2;j++){
          auto& q=j==0?draft:indexBytes;
          glBindBuffer(GL_ARRAY_BUFFER,name[j]);
          glBufferData(GL_ARRAY_BUFFER,q.n,q.p,GL_STATIC_DRAW);
          if(!buffers.add(name[j]))return false;
          bytes+=q.n;q.clear();
       }
       for(int i=first;i<end;i++){mesh[i].vb=name[0];mesh[i].ib=name[1];}
       first=end;
       return validGL("场景缓冲");
    };
    for(int j=0;j<nm;j++){
       Mesh& m=mesh[j];m={};m.nv=in.num();m.ni=in.num();m.n=in.num();m.nRange=in.num();m.kind=in.num();m.group=in.num();
       if(m.nv>65536||m.ni>3000000||m.n>8192||m.nRange>65536){logMessage("分区数量错误 %d",j);return false;}
       auto vv=in.take<Vertex16>(m.nv);auto ix=in.take<U16>(m.ni);
       auto items=in.take<Instance>(m.n);auto seg=in.take<Range>(m.nRange);
       if(!in.ok)return false;
       if(!m.nv)continue;
       for(U32 i=0;i<m.nv;i++)if(vv[i].tag&0x8000){m.cutout=true;break;}
       U32 iv=m.nv*8,ii=(m.ni*2+3)&~3u;
       if(draft.n+indexBytes.n+iv+ii>cap&&!flush(j))return false;
       m.vo=draft.n;m.io=indexBytes.n;
       auto a=draft.allocate(iv),b=indexBytes.allocate(ii);
       if(!a||(ii&&!b))return false;
       memcpy(a,vv,iv);
       if(ii){memcpy(b,ix,m.ni*2);if(ii>m.ni*2)memset(b+m.ni*2,0,ii-m.ni*2);}
       if(!m.n&&m.nRange&&seg[0].type!=6){
          skin[j]=(Vertex16*)malloc(iv);if(!skin[j])return false;
          memcpy(skin[j],vv,iv);
       }
       m.first=transforms.n;m.range=ranges.n;
       if(m.n){
          auto q=transforms.allocate(m.n);if(!q)return false;
          memcpy(q,items,m.n*sizeof(Instance));
          if(m.kind>=2&&m.kind<=9)for(U32 i=0;i<m.n;i++)
             verge::apply(j,i,q[i].center.x,q[i].center.y,q[i].center.z,q[i].radius,q[i].tr.m);
          // Draw aside only the two silk drapes upstairs. The wooden frame stays put.
          if((j==1157||j==1158)&&m.n==1&&fabsf(q->center.y+182.33f)<.07f){
             drape[j-1157]=*q;
          }
       }
       if(m.nRange){
          auto s=ranges.allocate(m.nRange);if(!s)return false;
          memcpy(s,seg,m.nRange*sizeof(Range));
       }
       if(!j)m.n=0;
       if(!writer.stage(tiles,m,vv,ix,items,seg))return false;
    }
    if(in.n||!flush(nm)||tiles.offsets.n!=ranges.n)return false;
    bytes+=writer.upload(tiles);
    if(mesh[cargoId].nv!=count(skiffCargo))return false;
    glGenBuffers(1,&passengerCargo);glBindBuffer(GL_ARRAY_BUFFER,passengerCargo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(skiffCargo),skiffCargo,GL_STATIC_DRAW);
    if(!buffers.add(passengerCargo))return false;
    bytes+=sizeof(skiffCargo);
    glBindBuffer(GL_ARRAY_BUFFER,0);
    return validGL("载入模型");
 }
 void drop(){
    if(buffers.n)glDeleteBuffers(buffers.n,buffers.p);
    if(palette)glDeleteTextures(1,&palette);
    for(auto& p:skin){free(p);p=nullptr;}
    tiles.drop();palette=0;buffers.clear();
 }
};
struct Part {int id;Instance instance;GLuint custom;U32 offset;};
struct Command{int id;U32 start,tri,instances,offset,custom,vo;};
struct Batch {
 TileList small;
 int calls()const{return commands.n+int(small.size>0);}
 Array<Command> commands;Array<Transform> matrices;
 int triangles=0;
 bool init(){return commands.reserve(17000)&&matrices.reserve(22500);}
 void clear(){small.clear();commands.clear();matrices.clear();triangles=0;}
 void add(int id,const Range::Tier& level,const Instance& pose,GLuint custom=0,U32 vo=0){
    if(!level.n)return;
    if(commands.n){
       auto& last=commands[commands.n-1];
       if(last.id==id&&last.start==level.start&&last.tri==level.n&&last.instances<42&&last.custom==custom&&last.vo==vo){
          if(matrices.add(pose.tr)){last.instances++;triangles+=level.n;}
          return;
       }
    }
    Command item{id,level.start,level.n,1,U32(matrices.n),custom,vo};
    if(!matrices.add(pose.tr))return;
    commands.add(item);triangles+=level.n;
 }
 void draw(const Model& model,const Shader& shader,GLuint vao,int pass=0)const{
    glBindVertexArray(vao);if(pass!=2)small.draw(model.tiles);
    int old=-1;GLuint lastI=0,lastV=0;
    for(const auto& d:commands){
       auto& m=model.mesh[d.id];
       if(pass&&m.cutout!=(pass==2))continue;
       if(m.ib!=lastI){glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,m.ib);lastI=m.ib;}
       if(old!=d.id||d.custom||lastV!=m.vb){
          GLuint next=d.custom?d.custom:m.vb;
          if(next!=lastV){glBindBuffer(GL_ARRAY_BUFFER,next);lastV=next;}
          glVertexAttribIPointer(0,4,GL_UNSIGNED_SHORT,8,(void*)(uintptr_t)(d.custom?d.vo:m.vo));old=d.id;
       }
       glUniform4fv(shader.model,3*d.instances,matrices[d.offset].m);
       glDrawElementsInstanced(GL_TRIANGLES,d.tri*3,GL_UNSIGNED_SHORT,(void*)(uintptr_t)(m.io+2*d.start),d.instances);
    }
 }
};
struct Sector{
 int id;
 void submit(const Model& m,Batch& out,const Eye& head,bool shadow,bool reflection,float radius,float farPlane,float quality,float bias,const Part* moving=nullptr,float zoom=1.f)const{
    const Mesh& a=m.mesh[id];
    const U32 n=moving?1:a.n;
    if(!n)return;
    const bool tree=a.kind>=2,earth=a.kind==1;
    if(earth&&shadow)return;
    // Resolve the main view by distance. Turning your head or revealing a
    // busy courtyard should not rebuild the roof you are looking at.
    float pressure=sat((quality-1.13f)/.73f);
    const float keep=reflection?.0075f*quality:mix(.00069f,.0015f,pressure)/zoom;
    float factor=shadow?3.8f:reflection?quality*3.f:quality*bias;
    for(U32 k=0;k<a.nRange;k++){
       const Range& range=m.ranges[a.range+k];
       for(U32 j=0;j<n;j++){
          const Instance& pose=moving?moving->instance:m.transforms[a.first+j];
          Bounds bound=range.fixed?Bounds{range.center,range.radius}:Bounds{pose.center,pose.radius};
          float d=0;
          if(shadow){
             V2 v=bound.pos.xy()-head.pos.xy();
             if(bound.r<.031f||fabsf(v.x)>radius*1.55f+bound.r+18||fabsf(v.y)>radius*1.38f+bound.r+9||bound.pos.z>44+radius)continue;
             d=radius*.15f+v.len()*.42f;
          }else if(!bound.visible(head,farPlane,keep,d))continue;
          int tier=0;
          if(!shadow&&!reflection)d/=zoom;
          if(tree){
             bool bush=a.kind>=6;
             float t=(pose.center-head.pos).len();
             float D=(shadow?(pose.center.xy()-head.pos.xy()).len():hi(.415f*t,t-pose.radius*.78f))*(bush?1.57f:1)*sqrtf(quality)*(shadow||reflection?1.f:mix(.79f,1.f,pressure)/sqrtf(zoom));
             int lev=(!shadow&&!reflection&&D<3.55f)?0:D<(shadow?5:reflection?4:15)?1:D<(shadow?22:reflection?18:53)?2:3;
             if(int(a.kind)-(bush?6:2)!=lev)continue;
          }else{
             if(range.type==5){
                if(d>(shadow?54.f:reflection?89.f:mix(330.f,190.f,pressure)))continue;
                tier=(shadow||reflection)?0:d<40?2:d<115?1:0;
             }else{
             if(!shadow&&!reflection&&range.type==0){
                d*=quality<1.05f?.62f:mix(.78f,1.32f,pressure);
             }else if(moving&&!shadow&&!reflection)d*=lo(1.26f,quality*.78f);
             else d*=factor;
             if(earth)tier=d<125?2:d<300?1:0;
             else if(range.type==0)tier=d<4?7:d<10?6:d<17?5:d<26?4:d<53?3:d<106?2:d<236?1:0;
             else if(range.type==3)tier=d<6?5:d<14?4:d<28?3:d<52?2:d<125?1:0;
             else if(range.type==6)tier=0;
             else{
                if(!moving&&((!shadow&&!reflection&&d>505&&bound.r<d*.008f)||((shadow||reflection)&&d>172&&bound.r<d*.022f)))continue;
                float D=d*(range.type==2?.42f:moving&&!reflection?.35f:1);
                tier=D<2.6f?0:D<5.5f?1:D<10.3f?2:D<23?3:4;
             }
             }
          }
          // The gilded inscription is a complete mesh. Its thin strokes cannot be decimated independently.
          if(id==742&&!shadow&&!reflection&&d<62)tier=7;
          if(m.combine&&!moving&&!tree&&!earth&&id!=1157&&id!=1158&&out.small.append(m.tiles,a.range+k,j,tier,range.tiers[tier].n)){
             out.triangles+=range.tiers[tier].n;continue;
          }
          out.add(id,range.tiers[tier],pose,moving?moving->custom:0,moving?moving->offset:0);
       }
    }
 }
};
struct Garden{
 Model model;Batch main,aux;Array<int> fixed,skyline;
 GLuint vao=0,twig=0,noise=0;
 bool preferSpeed=false;float bias=1.f,quality=1.24f,magnify=1;
 float horizon(float z)const{return lo(3900.f,mix(1190.f,890.f,sat((quality-1.13f)/.73f))+hi(0.f,z-6)*5.3f+102.f*(magnify-1));}
 bool init(){
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glEnableVertexAttribArray(0);
    if(!model.load()||!main.init()||!aux.init())return false;
    for(int i=0;i<model.mesh.n;i++)if(model.mesh[i].n){
       bool vessel=false;for(int k:boatHull)if(i==k)vessel=true;
       if(!vessel)(model.mesh[i].kind==10?skyline:fixed).add(i);
    }
    noise=noiseMap();twig=branchMap();
    return noise&&twig&&validGL("纹理");
 }
 void gather(Batch& b,const Eye& e,int pass,float radius,const Array<Part>& live){
    b.clear();bool shadow=pass==2,mirror=pass==1;
    float far=mirror?114.f+hi(0.f,e.pos.z-6)*4.3f:horizon(e.pos.z);
    if(!pass&&preferSpeed&&e.pos.z>=195.f*magnify&&skyline.n){
       for(int id:skyline){
          auto& m=model.mesh[id];auto& a=model.transforms[m.first];float d=0;
          if(Bounds{a.center,a.radius}.visible(e,far,0,d))b.add(id,model.ranges[m.range].tiers[0],a);
       }
       return;
    }
    const bool swap=!pass&&nearFountain(e.pos,magnify);
    for(int i:fixed)if(!swap||!oldFigure(i))Sector{i}.submit(model,b,e,shadow,mirror,radius,far,quality,bias,nullptr,pass?1.f:magnify);
    if(!shadow)for(const auto& p:live)Sector{p.id}.submit(model,b,e,false,mirror,radius,far,quality,bias,&p,pass?1.f:magnify);
    b.small.upload(model.tiles);

 }
 void drop(){
    main.small.drop();aux.small.drop();model.drop();glDeleteVertexArrays(1,&vao);
    glDeleteTextures(1,&twig);glDeleteTextures(1,&noise);
 }
};
} // namespace ru
