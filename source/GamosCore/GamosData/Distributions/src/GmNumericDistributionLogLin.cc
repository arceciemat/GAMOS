#include "GmNumericDistributionLogLin.hh"
#include "GamosCore/GamosData/Distributions/include/GmDistributionVerbosity.hh"

#include "GamosCore/GamosData/Management/include/GmVData.hh"
#include "GamosCore/GamosUtils/include/GmGenUtils.hh"
#include "GamosCore/GamosUtils/include/GmFileIn.hh"

//---------------------------------------------------------------------
GmNumericDistributionLogLin::GmNumericDistributionLogLin(G4String name)
  : GmVNumericDistribution(name)
{
  CheckNValues();
}


//---------------------------------------------------------------------
G4double GmNumericDistributionLogLin::InterpolateValue(const G4double& indexVal, const G4double& indexDown, const G4double& indexUp, const G4double& valDown, const G4double& valUp )
{
  G4double logIndexDown = log(indexDown);
  G4double value = valDown + (log(indexVal)-logIndexDown)/(log(indexUp)-logIndexDown)*(valUp-valDown);
#ifndef GAMOS_NO_VERB
#ifndef GAMOS_NO_VERBOSE
  if( DistVerb(debugVerb) ) G4cout << " GmNumericDistributionLogLin::InterpolateValue " << value 
				   << " valDown= " << valDown << " valUp= " << valUp 
				   << " logIndexVal= " << log(indexVal)
				   << " logIndexDown= " << logIndexDown << " logIndexUp= " << log(indexUp) << G4endl;
#endif
#endif

  return value;

}

