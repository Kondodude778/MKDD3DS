// WarioL only. The caller passes the real Course::loadModelData principal BMD and archive
// entry sizes, paired native mesh, animations and five texture pages from the original J3D table.
// Registration and full asset digest run ONCE during load. No texture/content scan per draw.
static const DDMesh *wrCourseMesh195;
static const unsigned char *wrSource195;
static unsigned wrFNV195(const void*p,unsigned n){unsigned h=2166136261u;for(const unsigned char*v=p;n--;h=(h^*v++)*16777619u){}return h;}
void ddBindWarioL195(const DDMesh*m,const void *src,unsigned len,const void *bt,unsigned nb,const void *bk,unsigned nk,const unsigned char*const pages[5]){
 wrCourseMesh195=NULL;wrSource195=NULL;
 if(!ddLDb||ddLDb->mesh!=m||!m||!src||!pages||!bt||!bk||len!=476896||nb!=384||nk!=544||
    m->shapeCount!=13||m->groupCount!=13||m->vertexCount!=13940||m->indexCount!=26004)return;
 static const unsigned pageOff[5]={346976,322400,295104,262336,245952};
 for(unsigned i=0;i<5;i++)if((uintptr_t)pages[i]!=(uintptr_t)src+pageOff[i])return;
 if(wrFNV195(src,len)!=0x2757be87u||wrFNV195(bt,nb)!=0x8bd29bf8u||wrFNV195(bk,nk)!=0xceb4b901u)return;
 const DDMeshGroup*g=(const DDMeshGroup*)((const u8*)m+m->groups);
 static const struct{unsigned char shape;unsigned short first,count;} srcGroup[5]={{2,5434,939},{12,25040,963},{6,14120,3696},{4,10958,2994},{3,6374,4584}};
 const DDMeshShape*sh=(const DDMeshShape*)((const u8*)m+m->shapes);
 for(unsigned i=0;i<5;i++){const DDMeshShape*s=sh+srcGroup[i].shape;if(s->count!=1||s->first>=13)return;
  const DDMeshGroup*q=g+s->first;if(q->first!=srcGroup[i].first||q->count!=srcGroup[i].count||q->used!=1||q->kind||q->slots!=1)return;}
 wrCourseMesh195=m;wrSource195=src;
}
