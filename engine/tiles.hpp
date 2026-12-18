#pragma once
// Included in the ru namespace after Range. Keep the source vertices for all
// non-static meshes. Re-use identical vertex IDs across the eight LODs.
struct Tiles{
 struct Point{V3 xyz;U32 tag;};
 struct Lookup{int base[8],first;};
 Array<Lookup> offsets;
 Array<U16> ids;
 Array<U32> bases;
 GLuint vertices=0;
 struct Writer{
    Array<Point> points;
    Array<int> index;
    bool stage(Tiles& t,const Mesh& m,const Vertex16* v,const U16* ids,const Instance* placements,const Range* segments){
       Lookup* tab=t.offsets.allocate(m.nRange);
       if(!tab&&m.nRange)return false;
       if(m.nRange)memset(tab,0xff,m.nRange*sizeof(Lookup));
       if(m.cutout||m.kind!=0||m.n<1||m.n>8||!m.nRange)return true;
       if(!index.set(m.nv))return false;
       // A tier stores the indices for all occurrences of that same object.
       int first=t.bases.n;
       for(U32 r=0;r<m.nRange;r++)tab[r].first=first;
       for(U32 j=0;j<m.n;j++){
          int zero=points.n;
          if(!t.bases.add(U32(zero)))return false;
          memset(index.p,0xff,m.nv*sizeof(int));
          const float* a=placements[j].tr.m;
          for(U32 r=0;r<m.nRange;r++)for(int l=0;l<8;l++){
             auto& levels=segments[r].tiers;auto range=levels[l];
             if(!range.n||range.n>320)continue;
             int reuse=-1;
             for(int k=0;k<l;k++)if(range.start==levels[k].start&&range.n==levels[k].n){reuse=k;break;}
             if(reuse>=0){tab[r].base[l]=tab[r].base[reuse];continue;}
             U32 n=range.n*3;
             if(range.start>m.ni||m.ni-range.start<n)return false;
             if(!j){tab[r].base[l]=t.ids.n;if(!t.ids.allocate(m.n*n))return false;}
             auto dest=t.ids.p+tab[r].base[l]+j*n;
             for(U32 h=0;h<n;h++){
                U32 p=ids[range.start+h];
                if(p>=m.nv)return false;
                int& cursor=index[p];
                if(cursor<0){
                   auto q=v[p];
                   auto row=[&](const float* u){return u[0]*q.x+u[1]*q.y+u[2]*q.z+u[3];};
                   cursor=points.n;
                   if(!points.add({{row(a),row(a+4),row(a+8)},65536u|q.tag}))return false;
                }
                // A single source mesh never has more than 65,536 vertices.
                // Expand only the current view into 32-bit indices on upload.
                if(cursor-zero>65535)return false;
                dest[h]=U16(cursor-zero);
             }
          }
       }
       return true;
    }
    size_t upload(Tiles& t)const{
       if(!points.n)return 0;
       glGenBuffers(1,&t.vertices);glBindBuffer(GL_ARRAY_BUFFER,t.vertices);
       size_t n=points.n*sizeof(Point);
       glBufferData(GL_ARRAY_BUFFER,n,points.p,GL_STATIC_DRAW);return n;
    }
 };
 void drop(){if(vertices)glDeleteBuffers(1,&vertices);vertices=0;}
};
struct TileList {
 struct Span{int base,n;U32 start;};
 Array<Span> spans,previous;Array<U32> stream;
 GLuint elements=0;
 int size=0;
 void clear(){spans.clear();size=0;}
 bool append(const Tiles& t,U32 range,U32 j,int tier,U32 tri){
    if(!tri||!t.vertices)return false;
    int at=t.offsets[range].base[tier];
    if(at<0)return false;
    int n=int(tri)*3;
    if(!spans.add({at+int(j)*n,n,t.bases[t.offsets[range].first+j]}))return false;
    size+=n;return true;
 }
 void upload(const Tiles& t){
    if(!size)return;
    if(elements&&previous.n==spans.n&&!memcmp(previous.p,spans.p,spans.n*sizeof(Span)))return;
    if(!stream.set(size)){size=0;return;}
    auto p=stream.p;
    for(auto& r:spans){
       const U16* src=t.ids.p+r.base;
       for(int k=0;k<r.n;k++)p[k]=r.start+src[k];
       p+=r.n;
    }
    if(!elements)glGenBuffers(1,&elements);
    glBindBuffer(GL_ARRAY_BUFFER,elements);
    glBufferData(GL_ARRAY_BUFFER,size*sizeof(U32),stream.p,GL_STREAM_DRAW);
    previous.clear();
    if(previous.set(spans.n))memcpy(previous.p,spans.p,spans.n*sizeof(Span));
 }
 void draw(const Tiles& t)const{
    if(!size||!elements)return;
    glBindBuffer(GL_ARRAY_BUFFER,t.vertices);
    glVertexAttribIPointer(0,4,GL_UNSIGNED_INT,sizeof(Tiles::Point),nullptr);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,elements);
    glDrawElements(GL_TRIANGLES,size,GL_UNSIGNED_INT,nullptr);
 }
 void drop(){if(elements)glDeleteBuffers(1,&elements);elements=0;}
};
