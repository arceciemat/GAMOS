#ifndef GmVGenerDistPositionVolumesAndSurfaces_HH
#define GmVGenerDistPositionVolumesAndSurfaces_HH
#include "G4ThreeVector.hh"
#include "G4RotationMatrix.hh"
class G4VSolid;
class G4TouchableHistory;

struct GVSTouchableInfo{
  G4String name;
  const G4VSolid* solid;
  G4ThreeVector pos;
  G4RotationMatrix rotmat;
};

#include "GamosCore/GamosGenerator/include/GmVGenerDistPosition.hh"
#include "GamosCore/GamosBase/Base/include/GmUIcmdWithAString.hh"
#include "GmVPositionObjectPos.hh"
#include "GmVPositionOrigin.hh"
#include "G4ThreeVector.hh"
#include "G4RotationMatrix.hh"
class GmGeometryUtils;
class GmVGenerDistPositionVolumesAndSurfaces : public GmVGenerDistPosition
{ 
public:
  GmVGenerDistPositionVolumesAndSurfaces();
  virtual ~GmVGenerDistPositionVolumesAndSurfaces();

  virtual void SetParams( const std::vector<G4String>& params );
  void AddVolumes( const std::vector<G4String>& params ); // add volumes to the ones already defined
  virtual void ResetParams(); // set again the original volumes plus the added ones

  virtual G4ThreeVector GeneratePosition( GmParticleSource* source );

private:
  void AddTouchables( const std::vector<G4String>& params );
  std::vector< std::vector<G4String> > theAddedParams;

protected:
  std::vector<GVSTouchableInfo*> theTouchableInfos;
  std::vector<G4double> theTotalObjectDimensions;

  GmVPositionObjectPos* theObject;
  GmVPositionOrigin* theOrigin;

  G4bool bOnlyVolume;
  GmGeometryUtils* theGeomUtils;
  G4TouchableHistory* theTouchable;

};


#endif
