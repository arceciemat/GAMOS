#include "RadioprotectionVerbosity.hh"

GmVerbosity SHVerb;
#include "globals.hh"
/** Constructor   
 */
RadioprotectionVerbosity::RadioprotectionVerbosity(){
  SHVerb.SetFilterLevel(silentVerb);
#ifndef GAMOS_NO_VERBOSE
  if( SHVerb(infoVerb) ) G4cout << " RadioprotectionVerbosity " << SHVerb.GetFilterLevel() << G4endl;
#endif
}


void RadioprotectionVerbosity::SetFilterLevel( int fl )
{
  SHVerb.SetFilterLevel( fl );
}

int RadioprotectionVerbosity::GetFilterLevel() const
{
 return SHVerb.GetFilterLevel();
}
