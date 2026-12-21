// Native material blocks. These replace the missing J3D block implementations
// only in the ARM staging tree. Keep the accessors used by the game.
struct J3DTevBlock {
    u16 textures[8];
    J3DGXColorS10 colors[4];
    J3DGXColor constants[4];
    u16 getTexNo(u32 i) const{return i<8?textures[i]:0xffff;}
    void setTexNo(u32 i,u16 v){if(i<8)textures[i]=v;}
    void setTexNo(u32 i,const u16 *v){if(v)setTexNo(i,*v);}
    J3DGXColorS10 *getTevColor(u32 i){return i<4?colors+i:nullptr;}
    void setTevColor(u32 i,const J3DGXColorS10 &v){if(i<4)colors[i]=v;}
    void setTevColor(u32 i,const J3DGXColorS10 *v){if(v)setTevColor(i,*v);}
    J3DGXColor *getTevKColor(u32 i){return i<4?constants+i:nullptr;}
    void setTevKColor(u32 i,const J3DGXColor &v){if(i<4)constants[i]=v;}
    void setTevKColor(u32 i,const J3DGXColor *v){if(v)setTevKColor(i,*v);}
};
struct J3DColorBlock {
    J3DGXColor colors[2];
    J3DColorChan channels[4];
    u8 count,cull;
    u8 getCullMode() const{return cull;}
    void setCullMode(u8 v){cull=v;}
    u8 getColorChanNum() const{return count;}
    J3DColorChan *getColorChan(u32 i){return i<4?channels+i:nullptr;}
    J3DGXColor *getMatColor(u32 i){return i<2?colors+i:nullptr;}
};
struct J3DPEBlock {
    J3DZMode depth;
    J3DFog fog;
    J3DZMode *getZMode(){return &depth;}
    J3DFog *getFog(){return &fog;}
};
struct J3DTexGenBlock {
    J3DTexCoord coord[8];
    J3DTexMtx *matrices[10];
    J3DNBTScale scale;
    J3DTexCoord *getTexCoord(u32 i){return i<8?coord+i:nullptr;}
    J3DTexMtx *getTexMtx(u32 i){return i<10?matrices[i]:nullptr;}
    J3DNBTScale *getNBTScale(){return &scale;}
};
