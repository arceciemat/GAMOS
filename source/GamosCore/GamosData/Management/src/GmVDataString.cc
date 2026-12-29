#include "GmVDataString.hh"
#include "GmDataVerbosity.hh"

#include "G4Step.hh"
#include "G4Track.hh"
#include "GamosCore/GamosBase/Base/include/GmAnalysisMgr.hh"
#include "GamosCore/GamosBase/Base/include/GmParameterMgr.hh"

//----------------------------------------------------------------
GmVDataString::GmVDataString()
{
  theCType = "char";
  theNChar = 25;
  theNBytes = theNChar;
}

//----------------------------------------------------------------
void GmVDataString::SetNumberOfChars()
{
  theNChar = G4int(GmParameterMgr::GetInstance()->GetNumericValue(theName+":NumberOfChars",theNChar));
  theNBytes = theNChar;
}

//----------------------------------------------------------------
GmVDataString::~GmVDataString()
{
}


//----------------------------------------------------------------
void GmVDataString::BookHisto( G4String , G4int , G4int, GmAnalysisMgr* )
{

  G4Exception("GmVDataString::BookHisto",
	      "A string data cannot be used in an histogram",
	      FatalErrorInArgument,
	      G4String("Data= " + theName).c_str());
  
}


//----------------------------------------------------------------
void GmVDataString::FillHisto( const G4Step*, G4int )
{

  G4Exception("GmVDataString::FillHisto",
	      "A string data cannot be used in an histogram",
	      FatalErrorInArgument,
	      G4String("Data= " + theName).c_str());

}

//----------------------------------------------------------------
void GmVDataString::FillHisto( const G4Track*, G4int )
{

  G4Exception("GmVDataString::FillHisto",
	      "A string data cannot be used in an histogram",
	      FatalErrorInArgument,
	      G4String("Data= " + theName).c_str());

}

//----------------------------------------------------------------
void GmVDataString::FillHisto( const G4Track*, const G4Track*, G4int )
{ 
  G4Exception("GmVDataString::FillHisto",
	      "A string data cannot be used in an histogram",
	      FatalErrorInArgument,
	      G4String("Data= " + theName).c_str());

}

//----------------------------------------------------------------
void GmVDataString::FillHisto( const G4Event*, G4int )
{

  G4Exception("GmVDataString::FillHisto",
	      "A string data cannot be used in an histogram",
	      FatalErrorInArgument,
	      G4String("Data= " + theName).c_str());

}
//----------------------------------------------------------------
void GmVDataString::FillHisto( const G4Run*, G4int )
{

  G4Exception("GmVDataString::FillHisto",
	      "A string data cannot be used in an histogram",
	      FatalErrorInArgument,
	      G4String("Data= " + theName).c_str());

}


//----------------------------------------------------------------
void GmVDataString::WriteText( const G4Step* aStep, G4bool bIsFirst )
{
  G4String data = GetStringValueFromStep( aStep );
  if( !bIsFirst ) *theFileOutText << ",";
  *theFileOutText << "\"" << data << "\"";

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteText " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteText( const G4Track* aTrack, G4bool bIsFirst )
{

  G4String data = GetStringValueFromTrack( aTrack );
  if( !bIsFirst ) *theFileOutText << ",";
  *theFileOutText << "\"" << data << "\"";

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteText " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteText( const G4Track* aTrack1, const G4Track* aTrack2, G4bool bIsFirst )
{
  G4String data = GetStringValueFromSecoTrack( aTrack1, aTrack2 );
  if( !bIsFirst ) *theFileOutText << ",";
  *theFileOutText << "\"" << data << "\"";

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteText " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteText( const G4Event* aEvent, G4bool bIsFirst )
{

  G4String data = GetStringValueFromEvent( aEvent );
  if( !bIsFirst ) *theFileOutText << ",";
  *theFileOutText << "\"" << data << "\"";

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteText " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteText( const G4Run* aRun, G4bool bIsFirst )
{

  G4String data = GetStringValueFromRun( aRun );
  if( !bIsFirst ) *theFileOutText << ",";
  *theFileOutText << "\"" << data << "\"";

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteText " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteBin( const G4Step* aStep )
{
  G4String data = GetStringValueFromStep( aStep );
  data.resize(theNChar,'\0'); // write always theNChar characters: pad with '\0' (before, characters after the string end were read) or truncate
  theFileOutBin->write(data.c_str(), sizeof(char)*theNChar);

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteBin " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteBin( const G4Track* aTrack )
{
  G4String data = GetStringValueFromTrack( aTrack );
  data.resize(theNChar,'\0'); // write always theNChar characters: pad with '\0' (before, characters after the string end were read) or truncate
  theFileOutBin->write(data.c_str(), sizeof(char)*theNChar);

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteBin " << theName << " " << data << G4endl;
#endif

}


//----------------------------------------------------------------
void GmVDataString::WriteBin( const G4Track* aTrack1, const G4Track* aTrack2 )
{
  G4String data = GetStringValueFromSecoTrack( aTrack1, aTrack2 ).c_str();
  data.resize(theNChar,'\0'); // write always theNChar characters: pad with '\0' (before, characters after the string end were read) or truncate
  theFileOutBin->write(data.c_str(), sizeof(char)*theNChar);

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteBin " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteBin( const G4Event* aEvent )
{

  G4String data = GetStringValueFromEvent( aEvent );
  data.resize(theNChar,'\0'); // write always theNChar characters: pad with '\0' (before, characters after the string end were read) or truncate
  theFileOutBin->write(data.c_str(), sizeof(char)*theNChar);

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteBin " << theName << " " << data << G4endl;
#endif

}

void GmVDataString::WriteBin( const G4Run* aRun )
{

  G4String data = GetStringValueFromRun( aRun );
  data.resize(theNChar,'\0'); // write always theNChar characters: pad with '\0' (before, characters after the string end were read) or truncate
  theFileOutBin->write(data.c_str(), sizeof(char)*theNChar);

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteBin " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteCout( const G4Step* aStep, G4bool bIsFirst )
{
  G4String data = GetStringValueFromStep( aStep );
  if( !bIsFirst ) G4cout << ",";
  G4cout << "\"" << data << "\"";

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteCout " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteCout( const G4Track* aTrack, G4bool bIsFirst )
{

  G4String data = GetStringValueFromTrack( aTrack );
  if( !bIsFirst ) G4cout << ",";
  G4cout << "\"" << data << "\"";

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteCout " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteCout( const G4Track* aTrack1, const G4Track* aTrack2, G4bool bIsFirst )
{
  G4String data = GetStringValueFromSecoTrack( aTrack1, aTrack2 );
  if( !bIsFirst ) G4cout << ",";
  G4cout << "\"" << data << "\"";

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteCout " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
void GmVDataString::WriteCout( const G4Event* aEvent, G4bool bIsFirst )
{

  G4String data = GetStringValueFromEvent( aEvent );
  if( !bIsFirst ) G4cout << ",";
  G4cout << "\"" << data << "\"";

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteCout " << theName << " " << data << G4endl;
#endif

}
//----------------------------------------------------------------
void GmVDataString::WriteCout( const G4Run* aRun, G4bool bIsFirst )
{

  G4String data = GetStringValueFromRun( aRun );
  if( !bIsFirst ) G4cout << ",";
  G4cout << "\"" << data << "\"";

#ifndef GAMOS_NO_VERBOSE
  if( DataVerb(debugVerb) ) G4cout << " GmVDataString::WriteCout " << theName << " " << data << G4endl;
#endif

}

//----------------------------------------------------------------
G4String GmVDataString::GetStringValueFromStep( const G4Step* )
{
  G4Exception("GmVDataString::GetStringValue(aTrack)",
	      "This method should not be called, check implementation of data class",
	      FatalErrorInArgument,
	      G4String("DATA= "+theName).c_str()); 
  return "";
}
  
//----------------------------------------------------------------
G4String GmVDataString::GetStringValueFromTrack( const G4Track* )
{
  G4Exception("GmVDataString::GetStringValue(aTrack)",
	      "This method should not be called, check implementation of data class",
	      FatalErrorInArgument,
	      G4String("DATA= "+theName).c_str()); 
  return "";
}

//----------------------------------------------------------------
G4String GmVDataString::GetStringValueFromSecoTrack( const G4Track* , const G4Track* )
{
  G4Exception("GmVDataString::GetStringValue(aTrack1,aTrack2)",
	      "This method should not be called, check implementation of data class",
	      FatalErrorInArgument,
	      G4String("DATA= "+theName).c_str()); 
  return "";
}

//----------------------------------------------------------------
G4String GmVDataString::GetStringValueFromEvent( const G4Event* )
{
  G4Exception("GmVDataString::GetStringValue(aTrack)",
	      "This method should not be called, check implementation of data class",
	      FatalErrorInArgument,
	      G4String("DATA= "+theName).c_str()); 
  return "";
}

//----------------------------------------------------------------
G4String GmVDataString::GetStringValueFromRun( const G4Run* )
{
  G4Exception("GmVDataString::GetStringValue(aTrack)",
	      "This method should not be called, check implementation of data class",
	      FatalErrorInArgument,
	      G4String("DATA= "+theName).c_str()); 
  return "";
}


