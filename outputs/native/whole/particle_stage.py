"""Adapt JPAC scene state and expand JPA's two indexed GX quad lists."""
import re

def adapt(path, s):
    if path == 'include/Kaneshige/Course/CrsData.h':
        return s.replace('    bool isSkyFollow()', '    bool isSnowEnabled() const { return mObjectData && mObjectData->snowEnabled; }\n    bool isSkyFollow()')
    if path == 'include/Sato/JPEffectMgr.h':
        return s.replace('    u8 _00[0x18];','''    u8 _00[12];
    JPAEmitterManager *mScene;
    u8 _10[8];''')
    if not path.startswith('libs/JSystem/JParticle/'):
        return s
    # The PICA backend always clips. No XF register flush or coplanar mode.
    if path.endswith('JPAResource.cpp'):
        s='extern "C" { extern unsigned ddParticleActive; void ddFlushParticles(); }\n'+s
        s=s.replace('    if (data->mEmitter->mEmitterCallback) {\n        data->mEmitter->mEmitterCallback->drawAfter', '    ddFlushParticles();\n    if (data->mEmitter->mEmitterCallback) {\n        data->mEmitter->mEmitterCallback->drawAfter')
        s = re.sub(r'    if \(p[BC]sp->isClipOn\(\)\) \{[^{}]*\} else \{[^{}]*\}', '', s)
        s = s.replace('GXSetMisc(GX_MT_XF_FLUSH, 0);','')
        s = s.replace('void JPAResource::setPTev()', '''// Array selection belongs to the current particle pass, like GX state.
static const u8 *quadPos, *quadTex;
void ddParticleQuad(const u8 *dl, unsigned bytes) {
    unsigned count=dl[2];
    if (!quadPos || !quadTex || bytes<3+count*2 || (count!=4 && count!=8)) return;
    ddParticleActive=1;
    GXBegin(GX_QUADS, GX_VTXFMT0, count);
    for (unsigned i=0;i<count;i++) {
        const s8 *p=(const s8*)quadPos+3*dl[3+i*2];
        const u8 *uv=quadTex+2*dl[4+i*2];
        GXPosition3f32(p[0],p[1],p[2]);
        GXTexCoord2f32(uv[0],uv[1]);
    }
    GXEnd();
    ddParticleActive=0;
}
void JPAResource::setPTev()''')
        s = s.replace('GXSetArray(GX_VA_POS, jpa_pos + pos_offset, 3);','quadPos=jpa_pos + pos_offset;')
        s = s.replace('GXSetArray(GX_VA_TEX0, jpa_crd + crd_offset, 2);','quadTex=jpa_crd + crd_offset;')
        s = s.replace('GXSetArray(GX_VA_TEX0, jpa_crd, 2);','quadTex=jpa_crd;')
    if path.endswith('JPAEmitterManager.cpp'):
        s = s.replace('GXSetCoPlanar(GX_FALSE);','').replace('GX_VA_TEX0, GX_POS_XYZ','GX_VA_TEX0, GX_TEX_ST')
        s = s.replace('GX_INDEX8','GX_DIRECT')
    if path.endswith('JPABaseShape.cpp'):
        # Hold the last color if its key precedes the end of the animation.
        s = s.replace('if (i == data[j].index)', 'if (j < a2 && i == data[j].index)')
        s = s.replace('static u8 jpa_dl[32]', 'void ddParticleQuad(const u8*, unsigned);\nstatic u8 jpa_dl[32]')
        s = s.replace('GXCallDisplayList(', 'ddParticleQuad(').replace('GX_INDEX8','GX_DIRECT')
    return s
