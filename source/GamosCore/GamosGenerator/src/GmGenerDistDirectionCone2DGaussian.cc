#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif
#include <cmath>
#include "GmGenerDistDirectionCone2DGaussian.hh"
#include "GmGenerVerbosity.hh"
#include "GamosCore/GamosGenerator/include/GmParticleSource.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"
#include "CLHEP/Random/RandGauss.h"
#include "CLHEP/Units/SystemOfUnits.h"

//---------------------------------------------------------------------
GmGenerDistDirectionCone2DGaussian::GmGenerDistDirectionCone2DGaussian()
{
  theSigmaOpeningAngleX = 0.;
  theSigmaOpeningAngleY = 0.;
}

//---------------------------------------------------------------------
G4ThreeVector GmGenerDistDirectionCone2DGaussian::GenerateDirection( GmParticleSource* )
{
#ifndef GAMOS_NO_VERBOSE
  if( GenerVerb(debugVerb) ) G4cout << " GmGenerDistDirectionCone2DGaussian::Generate:  initial dir " << theAxisDir << " opening angleX (deg) " << theSigmaOpeningAngleX/CLHEP::deg << " opening angleY (deg) " << theSigmaOpeningAngleY/CLHEP::deg << G4endl;
#endif
  // the angles projected on the X and Y planes are independent Gaussians
  G4double angX = CLHEP::RandGauss::shoot( 0., theSigmaOpeningAngleX );
  G4double angY = CLHEP::RandGauss::shoot( 0., theSigmaOpeningAngleY );
  G4double theta = std::sqrt( angX*angX + angY*angY );
  G4double phi = std::atan2( angY, angX );

  G4ThreeVector newDir = theAxisDir; 
  newDir.rotate( theta, thePerpDir );
#ifndef GAMOS_NO_VERBOSE
  if( GenerVerb(debugVerb) ) G4cout << " GmGenerDistDirectionCone2DGaussian::Generate:  dir after theta rotation " << newDir << " theta " << theta << G4endl;
#endif
  newDir.rotate( phi , theAxisDir );

#ifndef GAMOS_NO_VERBOSE
   if( GenerVerb(infoVerb) ) G4cout << " GmGenerDistDirectionCone2DGaussian::Generate:  final dir " << newDir << G4endl;
#endif

  return newDir;

}

//---------------------------------------------------------------------
void GmGenerDistDirectionCone2DGaussian::SetParams( const std::vector<G4String>& params )
{
  if( params.size() != 5 ) {
    G4Exception(" GmGenerDistDirectionCone2DGaussian::SetParam",
		"Wrong argument",
		FatalErrorInArgument,
		"To set direction you have to add 5 parameters: DIR_X DIR_Y DIR_Z SIGMA_OPENING_ANGLEX SIGMA_OPENING_ANGLEY");
  }


  theSigmaOpeningAngleX = GmGenUtils::GetValue( params[3] );
  theSigmaOpeningAngleY = GmGenUtils::GetValue( params[4] );

  SetDirection( G4ThreeVector(GmGenUtils::GetValue( params[0] ), GmGenUtils::GetValue( params[1] ), GmGenUtils::GetValue( params[2] ) ) );

#ifndef GAMOS_NO_VERBOSE
  if( GenerVerb(infoVerb) ) G4cout << " GmGenerDistDirectionCone2DGaussian::SetParams theAxisDir " << theAxisDir << "thePerpDir " << thePerpDir << " opening angle X " << theSigmaOpeningAngleX << " angle Y " << theSigmaOpeningAngleY << G4endl;
#endif

}

//---------------------------------------------------------------------
void GmGenerDistDirectionCone2DGaussian::SetDirection( G4ThreeVector dir )
{
  if( dir.mag2() == 0. ) {
    G4Exception("GmGenerDistDirectionCone2DGaussian::SetDirection",
		"Wrong argument",
		FatalErrorInArgument,
		"The direction cannot be 0 0 0");
  }
  theAxisDir = dir.unit();

  //----- X axis of the distribution: perpendicular to the cone axis and to the global Y axis (the gantry rotation axis),
  //      so that it changes smoothly with the gantry angle. It is the global X for cones along +Z and -Z
  G4ThreeVector dirX;
  if( std::fabs(theAxisDir.y()) < 0.707 ) {
    dirX = G4ThreeVector(0.,1.,0.).cross(theAxisDir);
    if( theAxisDir.z() < 0. ) dirX = -dirX;
  } else { // cone axis closer to the Y axis: use the global X, projected perpendicularly to the cone axis
    dirX = G4ThreeVector(1.,0.,0.) - theAxisDir.x()*theAxisDir;
  }
  thePerpDir = theAxisDir.cross(dirX).unit(); // a rotation around it moves theAxisDir towards dirX
}
