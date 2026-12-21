// Diagnostic build only. Read the current track and car and produce
// circle-pad X and A. All physics and race progression remain unmodified.
static int guidePad(KartBody *b){
    static CLPoint *target;
    if(!target)target=RCMGetCourse()->getFirstCLPoint(0);
    if(!target)return 0;
    JGeometry::TVec3f p;
    float dx=0,dz=0;
    for(int j=0;j<8;j++){
        target->getPosition(&p);
        dx=p.x-b->mPos.x;dz=p.z-b->mPos.z;
        float look=800.f+12.f*b->mSpeed;
        if(dx*dx+dz*dz>look*look||!target->getNextPointNumber())break;
        target=target->getNextPoint(0);
    }
    float lateral=dx*b->_308.z-dz*b->_308.x;
    float ahead=dx*b->_308.x+dz*b->_308.z;
    float err=__builtin_atan2f(lateral,ahead);
    float stick=-240.f*err+1450.f*b->mWg.y;
    int x=stick>145?145:stick< -145?-145:int(stick);
    return (unsigned(x)<<16)|(b->mSpeed<30.f||(__builtin_fabsf(err)<.45f&&b->mSpeed<56.f)?1:0);
}
