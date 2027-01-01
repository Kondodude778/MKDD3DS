// Keep the original factory ABI. The shared SkyShip/MashBalloon route and
// quaternion kernels are built by the verified course-objects staging pass.
#include "Sato/GeographyObj.h"
GeographyObj*ddNewRetailSkyShip(const CrsData::SObject&);
GeographyObj*ddNewSkyShip(const CrsData::SObject&r){return ddNewRetailSkyShip(r);}
