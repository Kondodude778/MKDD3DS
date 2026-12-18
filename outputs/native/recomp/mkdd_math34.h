/* Native, alias-safe 3x4 math. Keep single rounding at paired instruction boundaries. */
static inline void mkdd_concat34(float *out,const float *a,const float *b) {
    float dst[12];
    for (int i=0;i<12;i+=4) {
        for (int j=0;j<4;j++) {
            float t=a[i]*b[j];
            t=(float)((double)a[i+1]*b[4+j]+t);
            t=(float)((double)a[i+2]*b[8+j]+t);
            dst[i+j]=j==3 ? t+a[i+3] : t;
        }
    }
    memcpy(out,dst,sizeof dst);
}
static inline void mkdd_translate34(float *out,const float *a,float x,float y,float z) {
    memmove(out,a,48);
    out[3]+=x; out[7]+=y; out[11]+=z;
}
