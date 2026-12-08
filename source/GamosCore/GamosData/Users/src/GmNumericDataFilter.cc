#include "GmNumericDataFilter.hh"
#include "GamosCore/GamosData/Management/include/GmDataVerbosity.hh"
#include "GamosCore/GamosData/Management/include/GmVDataAccumulated.hh"

#include "GamosCore/GamosUtils/include/GmGenUtils.hh"

#include "G4Track.hh"
#include "G4UnitsTable.hh"

//----------------------------------------------------------------------------
GmNumericDataFilter::GmNumericDataFilter(G4String name)
  :GmVFilter(name)
{
}

//----------------------------------------------------------------------------
GmNumericDataFilter::~GmNumericDataFilter()
{
}

//----------------------------------------------------------------------------
G4bool GmNumericDataFilter::AcceptStep(const G4Step* aStep)
{
  G4double val = theData[0]->GetValueFromStep( aStep );
#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << GetName() << "  GmNumericDataFilter::AcceptStep " << val << " lowerLimit " << theLowerLimit << " upperLimit " << theUpperLimit << G4endl;
#endif
  if ( val < theLowerLimit ) return FALSE;
  if ( val > theUpperLimit ) return FALSE;
#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) )   G4cout << GetName() << "  GmNumericDataFilter::AcceptStep  ACCEPTED " << G4endl;
#endif

  if( theData[0]->IsAccumulating() ) {
    GmVDataAccumulated* dataAccum = dynamic_cast<GmVDataAccumulated*>(theData[0]);
    dataAccum->Accumulate(aStep);
  }
  
  return TRUE;
  
}

//----------------------------------------------------------------------------
G4bool GmNumericDataFilter::AcceptTrack(const G4Track* aTrack)
{
  G4double val = theData[0]->GetValueFromTrack( aTrack );
#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) )  G4cout << GetName() << "  GmNumericDataFilter::AcceptTrack " << val << " lowerLimit " << theLowerLimit << " upperLimit " << theUpperLimit << G4endl;
#endif

  if( theData[0]->IsAccumulating() ) {
    GmVDataAccumulated* dataAccum = dynamic_cast<GmVDataAccumulated*>(theData[0]);
    dataAccum->Initialise();
  }
  
  if ( val < theLowerLimit ) return FALSE;
  if ( val > theUpperLimit ) return FALSE;
  return TRUE;
    
}

//----------------------------------------------------------------------------
G4bool GmNumericDataFilter::AcceptStackedTrack(const G4Track* aTrack)
{
  G4double val = theData[0]->GetValueFromStackedTrack( aTrack );
#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout <<  GetName() << "  GmNumericDataFilter::AcceptStackedTrack " << val << " lowerLimit " << theLowerLimit << " upperLimit " << theUpperLimit << G4endl;
#endif

  if( theData[0]->IsAccumulating() ) {
    GmVDataAccumulated* dataAccum = dynamic_cast<GmVDataAccumulated*>(theData[0]);
    dataAccum->Initialise();
  }
  
  if ( val < theLowerLimit ) return FALSE;
  if ( val > theUpperLimit ) return FALSE;

  return TRUE;
    
}


//----------------------------------------------------------------------------
void GmNumericDataFilter::show() 
{
}

//----------------------------------------------------------------------------
void GmNumericDataFilter::SetParameters( std::vector<G4String>& params)
{
 if( params.size() == 0 ){
    G4Exception("GmNumericDataFilter::SetParameters",
		"There should be at least one parameter: DATA_NAME ",
		FatalErrorInArgument,
		"There are none");
 }

  GmVData* data = Build1Data( params[0] );
#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(infoVerb) ) G4cout << GetName() << " GmNumericDataFilter::SetParameters " << params[0] << G4endl;
#endif
  data->SetName( params[0] );
  theData.push_back( data );
  
 if( theData[0]->GetCType() == "char" ) {
   if( DataVerb(warningVerb) ) G4Exception("GmNumericDataFilter::SetParameters",
		"Data is not of numeric type",
  		JustWarning,
		G4String("Data is " + params[0] + " Maybe you want to use GmNumericDataFilter?").c_str());
  }

 if( params.size() != 3 ){
   G4String parastr;
   for( unsigned int ii = 0; ii < params.size(); ii++ ){
     parastr += params[ii] + " ";
   }
   G4Exception("GmNumericDataFilter::SetParameters",
	       "There should be three parameters: DATA_NAME LOWER_LIMIT UPPER_LIMIT ",
	       FatalErrorInArgument,
	       G4String("They are: "+parastr).c_str());
 }

 
 theLowerLimit = GmGenUtils::GetValue( params[1] );
 theUpperLimit = GmGenUtils::GetValue( params[2] );
 
}
