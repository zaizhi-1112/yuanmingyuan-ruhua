#pragma once
// A shared list for the renderer and the offline collision pass. Positions are
// in metres. Every visual tier of a plant receives the same displacement.
namespace verge {
struct Move {unsigned mesh,index;float dx,dy,dz,root,lift;};
static constexpr Move plantings[]={
#include "avenue.inc"
};
inline void apply(unsigned mesh,unsigned n,float& x,float& y,float& z,float& radius,float* matrix){
 for(const auto& a:plantings){
    if(a.mesh<mesh)continue;
    if(a.mesh>mesh)break;
    if(a.index!=n)continue;
    x+=a.dx;y+=a.dy;z+=a.dz;
    matrix[3]+=a.dx;matrix[7]+=a.dy;matrix[11]+=a.dz;
    if(a.lift>0){
       // Upright trees never mix horizontal coordinates into elevation.
       // Use these two free coefficients to lift only the lower crown.
       matrix[8]=1024.f+a.lift;matrix[9]=a.root;
       radius+=a.lift*.5f;
    }
    break;
 }
}
inline float height(float z,const float* m){
 if(m[8]<1024)return z;
 auto ease=[](float v){return v<0?0.f:v>1?1.f:v*v*(3-2*v);};
 float h=z-m[9];
 return z+(m[8]-1024)*ease((h-.04f)/1.16f)*(1-ease((h-3.f)/7.f));
}
}
