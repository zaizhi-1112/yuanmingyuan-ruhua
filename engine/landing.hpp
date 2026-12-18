// Only map and aerial landings use this search. Authored entrances and
// deliberate short teleports keep the exact viewpoint chosen by the visitor.
 bool landing(V2 point,float yaw,float reach,V2& destination,float& heading)const{
    auto test=[&](V2 p,float& facing){
       auto sky=[&](V2 q,float z){return !solid(cell(q),z+2.f,z+16.f);};
       if(!usable(cell(p),false)||wet(p)||!sky(p,level(p)))return false;
       float h=step(p);
       if(h>level(p)+.26f||!fits(p,h)||!sky(p,h))return false;
       for(int i=1;i<=4;i++)if(!sky(p+foot(i)*1.55f,h))return false;
       for(int j=0;j<16;j++){
          float angle=deg(yaw+((j+1)/2)*(j%2?22.5f:-22.5f));
          auto d=bearing(angle);
          float floor=h;int open=0;
          for(int n=1;n<=30;n++){
             V2 q=p+d*(n*.17f);float z=step(q);
             if(fabsf(z-floor)>.31f||!fits(q,z))break;
             if(n>8&&n%3==0&&sky(q,z))open++;
             if(n==30&&open>=3){facing=angle;return true;}
             floor=z;
          }
       }
       return false;
    };
    heading=yaw;destination=point;
    if(test(point,heading))return true;
    int origin=cell(point);if(origin<0)return false;
    bool found=false;float best=reach+.01f;
    auto offer=[&](int dx,int dy){
       int x=origin%NX+dx,k=origin+dy*NX+dx;
       if(x<0||x>=NX||k<0||k>=Ncell)return;
       auto p=centerOf(k);float d=(p-point).len();if(d>=best||d>reach)return;
       float facing=yaw;if(!test(p,facing))return;
       d+=fabsf(turn(facing,yaw))*.009f;
       if(d<best){heading=facing;destination=p;best=d;found=true;}
    };
    for(int r=0;r<=int(2*reach)&&r*.5f<best+.38f;r++){
       for(int j=-r;j<=r;j++){offer(j,r);if(r)offer(j,-r);}
       for(int j=1-r;j<r;j++){offer(r,j);offer(-r,j);}
    }
    return found;
 }
