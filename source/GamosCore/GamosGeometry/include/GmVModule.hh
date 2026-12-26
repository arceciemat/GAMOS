#ifndef GmVModule_h
#define GmVModule_h

// Base class for geometry modules 
// Pedro Arce
// 31.08.2009: Creation

#include <vector>
#include <map>
#include <sstream>
#include "G4tgrLineProcessor.hh"

class GmVModule { 

 public:
  GmVModule( const std::vector<G4String>& par );
  ~GmVModule();

 public:
  virtual void BuildObjects() = 0;

  friend std::ostream& operator<<(std::ostream&, const GmVModule&);

  const G4String& GetName() const {
    return theName; 
  }
  void SetWord( G4String nameW, G4int idW );

  std::vector<G4String> GetParams() const {
    return theParams;
  }
  G4String GetParam( G4int ii );
  G4String GetParam( G4String name );
  void ReplaceParam( G4int ii, G4String val );
  void ReplaceParam( G4String name, G4String val );

  void SetLineProcessor(G4tgrLineProcessor* lp ){
    theLineProcessor = lp;
  }

protected:
  void BuildObject( std::ostringstream& fout );

  G4String PrintW(G4String name );
  G4String PrintWVal(G4String name );

  // Half of the HVL chord divided by the cosine of the line angle, as needed by GetPosRound
  G4double GetHalfHVLX( G4double hvl, G4double slope );
  // Position of the circle centre (posCircleZ is the distance to the focus along Z), so that the line that starts at the focus with this slope traverses a length equal to the HVL
  G4double GetPosRound( G4double posCircleZ, G4double slope, G4double profR, G4double hvlX, G4int sign );
  
protected:
  G4String theName; 
  std::map<G4String,G4String> theWords;
  std::map<G4String,G4int> theWordIDs; // number of parameter that corresponds to each word. Needed for ReplaceParam(name): to change theParams

  G4tgrLineProcessor* theLineProcessor;

protected:
  std::vector<G4String> theParams;

}; 

#endif
