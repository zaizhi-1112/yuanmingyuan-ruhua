#pragma once
// The walking surface, raycast and actual eye use the same static geometry.
// Here the sparse blocks cover only the low four metres above a floor.
struct Clearance{
 struct Cell{U32 id,shape;
    U32 profile()const{return shape&0xffffffu;}
    int paving()const{return int(shape>>24);}
    int key()const{return int(id&0x7fffffffu);}bool soft()const{return (id>>31)!=0;}};
 struct Shape{U32 bits[25];};
 Bytes blob{};
 const Cell* cells=nullptr;
 const Shape* shapes=nullptr;
 Array<int> offsets;
 ~Clearance(){blob.close();}
 bool read(){
    blob=asset("clearance.bin");Reader in(blob);
    if(in.num()!=0x46313044)return false;
    int n=int(in.num());U32 m=in.num();
    if(n<=0||n>Ncell||!m||m>U32(n))return false;
    cells=in.take<Cell>(n);shapes=in.take<Shape>(m);
    if(!in.ok||in.n||!offsets.set(Ncell/64+1))return false;
    int cursor=0,last=-1;
    for(int i=0;i<offsets.n;i++){
       while(cursor<n&&cells[cursor].key()<64*i){
          auto c=cells[cursor++];if(c.profile()>=m||c.key()<=last)return false;
          last=c.key();
       }
       offsets[i]=cursor;
    }
    return cursor==n;
 }
 const Cell* find(int k)const{
    if(k<0||k>=Ncell||!cells)return nullptr;
    int i=offsets[k>>6],e=offsets[(k>>6)+1];
    while(i<e){
       int mid=(i+e)>>1,v=cells[mid].key();
       if(v==k)return cells+mid;
       if(v<k)i=mid+1;else e=mid;
    }
    return nullptr;
 }
 U32 column(const Cell& a,V2 p)const{
    int key=a.key();
    int x=limit(int((p.x+1380.f)*10)-5*(key%NX),0,4);
    int y=limit(int((610.f-p.y)*10)-5*(key/NX),0,4);
    return shapes[a.profile()].bits[y*5+x];
 }
 bool occupied(const Cell& a,V2 p,float loZ,float hiZ)const{
    if(loZ>hiZ||hiZ<0||loZ>=4)return false;
    int low=limit(int(floorf(loZ*8)),0,31),high=limit(int(floorf(hiZ*8)),0,31);
    return !!(column(a,p)&(~0u<<low)&(~0u>>(31-high)));
 }
};
struct BodyShape{
 float height=1.977f,angle=0;
 bool sideways=false;
 V2 point(int index)const{
    if(!index)return {};
    constexpr V2 ring[]={{1,0},{.707f,.707f},{0,1},{-.707f,.707f},{-1,0},{-.707f,-.707f},{0,-1},{.707f,-.707f}};
    V2 a=ring[index-1];
    if(!sideways)return a*.257f;
    return V2{a.x*.251f,a.y*.138f}.rot(angle);
 }
};
