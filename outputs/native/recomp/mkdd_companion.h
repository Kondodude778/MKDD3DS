/* Native companion. Race-state field layout cross-checked against WiiDS
   (Maddex712/WiiDS, GPL-3.0), PAL singleton addresses from the local build.
   The UI uses bounded, read-only snapshots and independent geometry. */
#include "mkdd_companion_font.h"
extern uint8_t *mkdd_recomp_mem1;
typedef struct {
    unsigned rank, first, second, driver, item[2], lap, time;
    float x,z;
    bool positioned;
} CompanionKart;
static struct {
    unsigned count, target, course, mode, laps;
    CompanionKart kart[8];
} companion;
static bool companion_span(unsigned a,unsigned n) {
    return mkdd_recomp_mem1 && a>=0x80000000u && n<=0x1800000u &&
           a-0x80000000u<=0x1800000u-n;
}
static unsigned companion_u(unsigned a,unsigned n) {
    if(!companion_span(a,n))return 0;
    const uint8_t *p=mkdd_recomp_mem1+(a-0x80000000u);
    unsigned v=0;
    for(unsigned i=0;i<n;i++)v=(v<<8)|p[i];
    return v;
}
static float companion_f(unsigned a) {
    unsigned v=companion_u(a,4);float f;memcpy(&f,&v,4);return f;
}
static bool companion_sample(unsigned sda) {
    memset(&companion,0,sizeof companion);
    unsigned manager=companion_u(sda-23576u,4);
    if(!companion_span(manager,0x68)||companion_u(sda-23844u,1))return false;
    unsigned info=companion_u(manager+0x38,4);
    if(!companion_span(info,0x2a0))return false;
    unsigned mode=companion_u(info+8,4),count=companion_u(info+0x1c,2);
    if(mode<1||mode>7||count<1||count>8)return false;
    companion.mode=mode;companion.count=count;
    companion.target=companion_u(info+0x114,2);
    if(companion.target>=count)companion.target=0;
    companion.course=companion_u(companion_u(manager+0x44,4),4);
    if(!mkdd_pica_native_course_available(companion.course))companion.course=mkdd_native_course_id;
    companion.laps=mode<=3?companion_u(manager+0x2e,2):0;
    unsigned control=companion_u(sda-20088u,4),items=companion_u(sda-21696u,4);
    for(unsigned i=0;i<count;i++){
        CompanionKart *k=&companion.kart[i];
        unsigned checker=companion_u(manager+0x48+4*i,4);
        if(companion_span(checker,0x8c)){
            k->rank=companion_u(checker+0x88,4);
            k->lap=companion_u(checker+0x2c,4);
            k->time=companion_u(checker+0x84,4);
        }
        unsigned ki=info+0x30+0x18*i;
        k->first=companion_u(companion_u(ki+8,4),2);
        k->second=companion_u(companion_u(ki+0x10,4),2);
        k->driver=2;k->item[0]=k->item[1]=255;
        unsigned body=companion_u(control+0xa0+4*i,4);
        if(companion_span(body,0x5b4)){
            k->x=companion_f(body+0x11c);k->z=companion_f(body+0x13c);
            k->positioned=isfinite(k->x)&&isfinite(k->z)&&fabsf(k->x)<1e7f&&fabsf(k->z)<1e7f;
            k->driver=companion_u(body+0x5b2,1);
        }
        if(companion_span(items,0x39c))for(unsigned j=0;j<2;j++){
            unsigned obj=companion_u(items+0x2cc+8*i+4*j,4);
            if(companion_span(obj,0x128)&&companion_u(obj+0x120,4)==i&&companion_u(obj+0x124,1)==j){
                unsigned kind=companion_u(obj+0x7c,4);
                if(kind<=21)k->item[j]=kind;
            }
        }
    }
    return true;
}
static MkddClipVertex companion_vertices[8192];
static unsigned companion_used;
static void companion_quad(float l,float t,float w,float h) {
    if(companion_used+6>8192)return;
    float x=l/160.f-1.f,y=1.f-t/120.f,r=x+w/160.f,b=y-h/120.f;
    MkddClipVertex q[6]={{x,y,0,1,1,1,1,1},{x,b,0,1,1,1,1,1},{r,b,0,1,1,1,1,1},
                         {x,y,0,1,1,1,1,1},{r,b,0,1,1,1,1,1},{r,y,0,1,1,1,1,1}};
    memcpy(companion_vertices+companion_used,q,sizeof q);companion_used+=6;
}
static void companion_paint(MkddPicaFrames *r,const float *color) {
    if(companion_used)draw_inner(r,0x90,companion_vertices,companion_used,color,NULL,1,1);
    companion_used=0;
}
static void companion_text(float x,float y,const char *s) {
    for(;*s;s++,x+=7){
        unsigned c=(unsigned char)*s;
        if(c<32||c>126)continue;
        for(unsigned j=0;j<12;j++){
            unsigned row=companion_font[c-32][j];
            for(unsigned i=0;i<8;){
                if(!(row&(1u<<i))){i++;continue;}
                unsigned start=i;
                while(i<8&&(row&(1u<<i)))i++;
                companion_quad(x+start,y+j,i-start,1);
            }
        }
    }
}
static float companion_route[2048][3],companion_bounds[4];
static unsigned companion_route_count,companion_route_id=~0u;
static int companion_axes[2]={1,2};
static float companion_axis(int axis,float x,float z) {
    return axis==1?x:axis==-1?-x:axis==2?z:-z;
}
static void companion_load_route(unsigned id) {
    if(companion_route_id==id)return;
    companion_route_id=id;companion_route_count=0;
    companion_axes[0]=1;companion_axes[1]=2;
    if(!mkdd_pica_native_course_available(id))return;
    char path[160];snprintf(path,sizeof path,"sdmc:/3ds/mkdd/assets/courses/converted/%s/route.mk3r",native_course_names[id]);
    FILE *f=fopen(path,"rb");if(!f)return;
    char magic[4];unsigned h[6];
    if(fread(magic,1,4,f)==4&&!memcmp(magic,"MK3R",4)&&fread(h,4,6,f)==6&&h[0]==1&&h[3]<=2048)
        companion_route_count=fread(companion_route,12,h[3],f);
    fclose(f);
    if(!companion_route_count)return;
    companion_bounds[0]=companion_bounds[2]=companion_route[0][0];
    companion_bounds[1]=companion_bounds[3]=companion_route[0][2];
    for(unsigned i=0;i<companion_route_count;i++){
        float x=companion_route[i][0],z=companion_route[i][2];
        if(!isfinite(x)||!isfinite(z)){companion_route_count=0;return;}
        companion_bounds[0]=fminf(companion_bounds[0],x);companion_bounds[2]=fmaxf(companion_bounds[2],x);
        companion_bounds[1]=fminf(companion_bounds[1],z);companion_bounds[3]=fmaxf(companion_bounds[3],z);
    }
}
static void companion_map(float x,float z,float *u,float *v) {
    float dx=companion_bounds[2]-companion_bounds[0],dz=companion_bounds[3]-companion_bounds[1];
    float scale=fminf(162.f/fmaxf(1,dx),164.f/fmaxf(1,dz));
    *u=230+(companion_axis(companion_axes[0],x,z)-(companion_bounds[0]+companion_bounds[2])*.5f)*scale;
    *v=145+(companion_axis(companion_axes[1],x,z)-(companion_bounds[1]+companion_bounds[3])*.5f)*scale;
}
/* Compact display names are original text labels, with IDs read from the
   same game state as the companion data. */
static const char *companion_name(unsigned id) {
    static const char *const names[]={"?","Baby M","Baby L","Para","Koopa","Peach","Daisy","Mario","Luigi","Wario","Waluigi","Yoshi","Birdo","DK","Diddy","Bowser","Jr.","Toad","Toadette","Boo","Petey"};
    return id<sizeof names/sizeof *names?names[id]:"?";
}
static const char *companion_item(unsigned kind) {
    static const char *const names[]={"GREEN","?","RED","BANANA","GIANT","MUSH","?","CHOMP","BOMB","?","?","EGG","GOLD","SPINY","?","FAKE","EMPTY","3 GREEN","3 MUSH","3 RED","?","FIRE"};
    return kind<sizeof names/sizeof *names?names[kind]:"--";
}
typedef struct { C3D_Tex tex;float uv[4];unsigned state; } CompanionArt;
static CompanionArt companion_faces[21],companion_items[22],companion_map_icons[21],companion_map_art,companion_letters,companion_window,companion_lap_art,companion_time_art,companion_logo;
static unsigned companion_art_course=~0u;
static bool companion_load_art(CompanionArt *art,const char *path) {
    if(!art->state){
        FILE *f=mkdd_asset_open(path);
        art->state=1;
        if(f){
            Tex3DS_Texture t=Tex3DS_TextureImportStdio(f,&art->tex,NULL,false);fclose(f);
            if(t){
                const Tex3DS_SubTexture *s=Tex3DS_GetSubTexture(t,0);
                if(s&&!Tex3DS_SubTextureRotated(s)){
                    art->uv[0]=s->left;art->uv[1]=s->top;art->uv[2]=s->right;art->uv[3]=s->bottom;
                    C3D_TexSetFilter(&art->tex,GPU_LINEAR,GPU_LINEAR);art->state=2;
                }else C3D_TexDelete(&art->tex);
                Tex3DS_TextureFree(t);
            }
        }
    }
    return art->state==2;
}
static void companion_art_rect(MkddPicaFrames *r,CompanionArt *art,float x,float y,float w,float hgt,float u,float v,float u2,float v2) {
    float l=x/160-1,b=1-(y+hgt)/120,t=1-y/120,h=l+w/160;
    MkddClipVertex q[6]={{l,t,0,1,1,1,1,1,u,v},{l,b,0,1,1,1,1,1,u,v2},{h,b,0,1,1,1,1,1,u2,v2},
                         {l,t,0,1,1,1,1,1,u,v},{h,b,0,1,1,1,1,1,u2,v2},{h,t,0,1,1,1,1,1,u2,v}};
    const float white[]={1,1,1,1};draw_inner(r,0x90,q,6,white,&art->tex,1,1);
}
static void companion_named_image(MkddPicaFrames *r,CompanionArt *art,const char *path,float x,float y,float w,float hgt) {
    if(companion_load_art(art,path))companion_art_rect(r,art,x,y,w,hgt,art->uv[0],art->uv[1],art->uv[2],art->uv[3]);
}
static void companion_image(MkddPicaFrames *r,CompanionArt *art,const char *kind,unsigned id,float x,float y,float w,float hgt) {
    char path[100];snprintf(path,sizeof path,"ui/companion/duo_%s_%02u.t3x",kind,id);
    companion_named_image(r,art,path,x,y,w,hgt);
}
static void companion_lettering(MkddPicaFrames *r,const char *s,float x,float y,float size,unsigned palette,float max_width) {
    if(!companion_load_art(&companion_letters,"ui/companion/duo_letters.t3x")){
        const float paper[]={.95f,.94f,.90f,1};
        companion_text(x,y,s);companion_paint(r,paper);return;
    }
    float advance=size*.77f;
    if(strlen(s)*advance>max_width){size*=max_width/(strlen(s)*advance);advance=size*.77f;}
    for(;*s;s++,x+=advance){
        unsigned ch=(unsigned char)*s;
        if(ch>='A'&&ch<='Z')ch+='a'-'A';
        int i=ch>='0'&&ch<='9'?ch-'0':ch>='a'&&ch<='z'?10+ch-'a':ch==':'?36:ch=='.'?37:ch=='/'?38:ch=='-'?39:-1;
        if(i<0)continue;
        unsigned cell=palette*40+i;
        float u=(cell%16)/16.f,v=(cell/16)/8.f;
        float l=companion_letters.uv[0],top=companion_letters.uv[1],du=companion_letters.uv[2]-l,dv=companion_letters.uv[3]-top;
        companion_art_rect(r,&companion_letters,x,y,size,size,l+u*du,top+v*dv,l+(u+1.f/16)*du,top+(v+1.f/8)*dv);
    }
}
static void companion_icon(MkddPicaFrames *r,CompanionArt *art,const char *kind,unsigned id,float x,float y) {
    companion_image(r,art,kind,id,x,y,18,18);
}
static void companion_portrait(MkddPicaFrames *r,unsigned id,float x,float y,float size) {
    if(id<1||id>20)return;
    companion_named_image(r,&companion_window,"ui/companion/duo_hud_window.t3x",x,y,size,size);
    companion_image(r,&companion_faces[id],"face",id,x+1,y+1,size-2,size-2);
}
static const char *companion_course_name(unsigned id) {
    switch(id){
    case 0x21:return "Baby Park";case 0x22:return "Peach Beach";case 0x23:return "Daisy Cruiser";
    case 0x24:return "Luigi Circuit";case 0x25:return "Mario Circuit";case 0x26:return "Yoshi Circuit";
    case 0x28:return "Mushroom Bridge";case 0x29:return "Mushroom City";case 0x2a:return "Waluigi Stadium";
    case 0x2b:return "Wario Colosseum";case 0x2c:return "Dino Dino Jungle";case 0x2d:return "DK Mountain";
    case 0x2f:return "Bowser Castle";case 0x31:return "Rainbow Road";case 0x32:return "Dry Dry Desert";
    case 0x33:return "Sherbet Land";default:return "Battle";
    }
}
static void companion_idle(MkddPicaFrames *r) {
    if(!mkdd_pica_begin_bottom_ui())return;
    MkddPicaRasterState saved=r->last_raster,bg={0,0x4a9,0x3f0000,0};
    bool valid=r->raster_valid,font=r->font_colors;r->font_colors=false;
    mkdd_pica_apply_gx_raster_state(r,&bg);
    const float graphite[]={.071f,.071f,.078f,1};
    companion_quad(0,0,320,240);companion_paint(r,graphite);
    companion_named_image(r,&companion_logo,"ui/companion/duo_hud_logo.t3x",80,77,160,50);
    companion_lettering(r,"Standings and map",93,145,10,0,140);
    companion_lettering(r,"appear during a race",83,159,10,0,160);
    flush_draw_batch(r);r->font_colors=font;
    if(valid)mkdd_pica_apply_gx_raster_state(r,&saved);else r->raster_valid=false;
    mkdd_pica_end_bottom_ui();
}
static bool companion_imported_map(MkddPicaFrames *r,unsigned id) {
    static struct {char magic[4];int axes[2];float bounds[4];} record;
    static bool verified;
    if(companion_art_course!=id){
        if(companion_map_art.state==2){flush_draw_batch(r);C3D_TexDelete(&companion_map_art.tex);}
        memset(&companion_map_art,0,sizeof companion_map_art);
        companion_art_course=id;verified=false;
        char name[100];snprintf(name,sizeof name,"ui/companion/duo_map_%02u.bin",id);
        FILE *f=mkdd_asset_open(name);
        if(f){
            verified=fread(&record,sizeof record,1,f)==1&&!memcmp(record.magic,"MAP1",4);
            fclose(f);
        }
        verified=verified&&abs(record.axes[0])+abs(record.axes[1])==3&&
            abs(record.axes[0])>=1&&abs(record.axes[1])>=1&&
            isfinite(record.bounds[0])&&isfinite(record.bounds[1])&&
            isfinite(record.bounds[2])&&isfinite(record.bounds[3])&&
            record.bounds[2]>record.bounds[0]&&record.bounds[3]>record.bounds[1];
    }
    if(!verified)return false;
    float dx=record.bounds[2]-record.bounds[0],dz=record.bounds[3]-record.bounds[1];
    float scale=fminf(162/dx,164/dz);
    companion_image(r,&companion_map_art,"overview",id,230-dx*scale/2,145-dz*scale/2,dx*scale,dz*scale);
    if(companion_map_art.state==1) {
        companion_map_art.state=0;
        companion_image(r,&companion_map_art,"map",id,230-dx*scale/2,145-dz*scale/2,dx*scale,dz*scale);
    }
    if(companion_map_art.state!=2)return false;
    memcpy(companion_bounds,record.bounds,sizeof companion_bounds);
    memcpy(companion_axes,record.axes,sizeof companion_axes);
    return true;
}
static void companion_line(float x,float y,float x2,float y2) {
    if(companion_used+6>8192)return;
    float dx=x2-x,dy=y2-y,len=sqrtf(dx*dx+dy*dy);
    if(len<.05f)return;
    float nx=-dy/len*1.25f,ny=dx/len*1.25f;
    float xx[4]={x+nx,x-nx,x2-nx,x2+nx},yy[4]={y+ny,y-ny,y2-ny,y2+ny};
    const unsigned idx[6]={0,1,2,0,2,3};
    for(unsigned i=0;i<6;i++){
        unsigned j=idx[i];companion_vertices[companion_used++]=(MkddClipVertex){xx[j]/160-1,1-yy[j]/120,0,1,1,1,1,1};
    }
}
void mkdd_draw_companion(unsigned sda) {
    MkddPicaFrames *r=active_frame;
    if(!r||!companion_sample(sda)||!mkdd_pica_begin_bottom_ui())return;
    r->race_layer=true;
    MkddPicaRasterState saved=r->last_raster,bg={0,0x4a9,0x3f0000,0};
    bool valid=r->raster_valid,font=r->font_colors;r->font_colors=false;
    mkdd_pica_apply_gx_raster_state(r,&bg);
    const float base[]={.071f,.071f,.078f,1},panel[]={.114f,.114f,.125f,1},accent[]={.35f,.82f,.95f,1},gold[]={1,.78f,.26f,1};
    companion_quad(0,0,320,240);companion_paint(r,base);
    CompanionKart *p=&companion.kart[companion.target];
    if(p->rank>=1&&p->rank<=8){companion_quad(4,39+24*(p->rank-1),135,23);companion_paint(r,panel);}
    const float hair[]={.14f,.14f,.15f,1};
    for(unsigned j=1;j<8;j++)companion_quad(20,39+24*j,118,1);
    companion_quad(0,32,320,1);companion_paint(r,hair);
    unsigned lap=p->lap<companion.laps?p->lap+1:1;
    char text[48];
    if(companion.laps){
        companion_named_image(r,&companion_lap_art,"ui/companion/duo_hud_lap.t3x",8,6,36,18);
        snprintf(text,sizeof text,"%u/%u",lap,companion.laps);
        companion_lettering(r,text,47,4,23,2,85);
    }
    if(p->time<6000000){
        companion_named_image(r,&companion_time_art,"ui/companion/duo_hud_time.t3x",167,6,36,18);
        snprintf(text,sizeof text,"%02u:%02u.%03u",p->time/60000,(p->time/1000)%60,p->time%1000);
        companion_lettering(r,text,203,5,18,1,112);
    }
    companion_lettering(r,companion_course_name(companion.course),145,37,13,0,168);
    const char *mode=companion.mode==1?"Time Trial":companion.mode==2?"Grand Prix":companion.mode==3?"Versus":"Battle";
    companion_lettering(r,mode,150,51,9,0,160);
    for(unsigned i=0;i<companion.count;i++){
        CompanionKart *k=&companion.kart[i];
        if(k->rank<1||k->rank>8)continue;
        unsigned front=k->driver==1?k->second:k->first,back=k->driver==1?k->first:k->second;
        float y=39+24*(k->rank-1);
        snprintf(text,sizeof text,"%u",k->rank);
        companion_lettering(r,text,6,y+4,16,1,17);
        companion_portrait(r,back,25,y+1,21);
        companion_portrait(r,front,40,y+10,13);
        companion_lettering(r,companion_name(back),57,y+2,10,0,58);
        companion_lettering(r,companion_name(front),57,y+12,8,0,58);
        for(unsigned j=0;j<2;j++)if(k->item[j]<22&&k->item[j]!=16)
            companion_image(r,&companion_items[k->item[j]],"item",k->item[j],112+10*j,y+5,13,13);
    }
    companion_load_route(companion.course);
    bool imported=companion_imported_map(r,companion.course);
    if(imported||companion_route_count){
        if(!imported)for(unsigned i=1;i<companion_route_count;i++){
            float x,y,x2,y2;
            companion_map(companion_route[i-1][0],companion_route[i-1][2],&x,&y);
            companion_map(companion_route[i][0],companion_route[i][2],&x2,&y2);
            companion_line(x,y,x2,y2);
        }
        companion_paint(r,accent);
        for(unsigned i=0;i<companion.count;i++)if(companion.kart[i].positioned){
            CompanionKart *kart=&companion.kart[i];
            float x,y;companion_map(kart->x,kart->z,&x,&y);
            if(x<145||x>315||y<62||y>228)continue;
            unsigned cid=kart->driver==1?kart->first:kart->second;
            if(cid>0&&cid<21){
                companion_image(r,&companion_map_icons[cid],"mapicon",cid,x-6,y-6,12,12);
                if(companion_map_icons[cid].state==2)continue;
            }
            companion_quad(x-2,y-2,5,5);
        }
        companion_paint(r,gold);
    }
    flush_draw_batch(r);r->font_colors=font;
    if(valid)mkdd_pica_apply_gx_raster_state(r,&saved);else r->raster_valid=false;
    mkdd_pica_end_bottom_ui();
}
