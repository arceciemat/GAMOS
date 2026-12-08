#include "DicomLineSet.hh"
#include "DicomPolygonList.hh"
#include "DicomVImageStr.hh"
#include "DicomParameterMgr.hh"
#include "DicomVerbosity.hh"

#include "GamosCore/GamosUtils/include/GmGenUtils.hh"


//-----------------------------------------------------------------------------
DicomLineSet::DicomLineSet(G4String name, DPOrientation ori )
: DicomVLineSet(name,ori)
{

}

//-----------------------------------------------------------------------------
void DicomLineSet::FindVoxelsInXY( DicomVImageStr* imageStr )
{
#ifndef GAMOS_NO_VERBOSE
  if( DicomVerb(infoVerb) ) G4cout << theName << " DicomLineSet::FindVoxelsInXY in image " << imageStr->GetName() << " " << DicomVImage::GetModalityStr(imageStr->GetModality()) << G4endl;
#endif
  for( size_t ii = 0; ii < theLineLists.size(); ii++ ) {
#ifndef GAMOS_NO_VERBOSE
    if( DicomVerb(debugVerb) ) G4cout << "@@ DicomLineSet::FindVoxelsInXY " << theName << G4endl; 
#endif
    (static_cast<DicomPolygonList*>(theLineLists[ii]))->FindVoxelsInXY(imageStr);
  }

}

