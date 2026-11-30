#ifndef GmGenerConfFileReader_hh
#define GmGenerConfFileReader_hh 1

// Helper for the 2DCorrelGaussian / DoubleGaussian / TripleGaussian position-direction
// distributions: finds and reads the 'confXE<energy>' file of an energy.
//
// - The file is looked for with the names PREFIX+E, PREFIX+0E, PREFIX+E.0
//   (PREFIX+0E.0 as last resort).
// - The file is read only once per thread; the parameters are cached by (prefix,energy).
// - If a file cannot be opened, the error (errno) is reported and the open is retried
//   a few times (transient failures of the file system), before raising a fatal exception.

#include <map>
#include <vector>
#include <cstdio>
#include <cerrno>
#include <cstring>
#include <unistd.h>
#include "globals.hh"
#include "G4Threading.hh"
#include "G4Exception.hh"
#include "GamosCore/GamosUtils/include/GmFileIn.hh"

class GmGenerConfFileReader
{
public:
  static const std::vector<G4String>& GetParams( const G4String& prefix, const G4String& energy )
  {
    static G4ThreadLocal std::map<G4String,std::vector<G4String> >* cache = 0;
    if( !cache ) cache = new std::map<G4String,std::vector<G4String> >;

    G4String key = prefix + energy;
    std::map<G4String,std::vector<G4String> >::const_iterator ite = cache->find( key );
    if( ite != cache->end() ) return ite->second;

    const G4int nCand = 4;
    const G4String candidates[nCand] = { prefix+energy, prefix+"0"+energy, prefix+energy+".0", prefix+"0"+energy+".0" };
    const G4int nRounds = 5;
    G4String fileName = "";
    G4String errors = "";
    for( G4int ir = 0; ir < nRounds && fileName == ""; ir++ ) {
      errors = "";
      for( G4int ic = 0; ic < nCand; ic++ ) {
	errno = 0;
	if( FILE* file = fopen( candidates[ic].c_str(), "r" ) ) {
	  fclose( file );
	  fileName = candidates[ic];
	  break;
	} else {
	  errors += "\n   " + candidates[ic] + " : " + std::strerror( errno ) + " (errno " + std::to_string( errno ) + ")";
	}
      }
      if( fileName == "" && ir < nRounds-1 ) usleep( 100000 ); // retry after 0.1 s
    }
    if( fileName == "" ) {
      G4Exception( "GmGenerConfFileReader::GetParams",
		   "Configuration file not found",
		   FatalException,
		   ( "Cannot open the configuration file for energy " + energy + " (after "
		     + std::to_string( nRounds ) + " tries), tried:" + errors ).c_str() );
    }

    GmFileIn fin = GmFileIn::GetInstance( fileName, true );
    std::vector<G4String> params;
    fin.GetWordsInLine( params );
    fin.Close();

    (*cache)[key] = params;
    return (*cache)[key];
  }
};

#endif
