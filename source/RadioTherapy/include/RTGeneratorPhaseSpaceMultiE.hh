#ifndef RTGeneratorPhaseSpaceMultiE_HH
#define RTGeneratorPhaseSpaceMultiE_HH

// Primary generator that reads the particles from IAEA phase space files, one file for each nominal energy of an RTIonPlan
// (e.g. phase spaces after the nozzle of a proton therapy machine).
//
// The plan (beam states, accelerator and phantom movements, beam frame) is handled by an RTIonPlanScanSpotSource (RTVPlanSource)
// that is created by this generator and has the name given by the parameter
//    /gamos/setParam RTGeneratorPhaseSpaceMultiE:SourceName   (default: source)
// so that all the plan parameters and commands of the source are used as usual (source:PlanFileNamePrefix, /gamos/generator/RTPlan/...)
//
// Each time the energy of the beam state changes the phase space file of that energy is selected, from the list of files
//    /gamos/setParam RTGeneratorPhaseSpaceMultiE:FileListName <FILE_NAME>
// that has one line for each energy:  ENERGY(MeV) PHASE_SPACE_FILE_NAME (without .IAEAphsp/.IAEAheader)
// The plan energy must be equal to one of the energies of the list, within
//    /gamos/setParam RTGeneratorPhaseSpaceMultiE:EnergyTolerance  (default 0.01 MeV)
//
// The particles of the phase space file are defined in the frame of the beam with the origin in the beam axis at the phase space plane.
// The parameters
//    RTGeneratorPhaseSpaceMultiE:OriginalBeamRotAngles  ANG_X ANG_Y ANG_Z   rotation applied first
//    RTGeneratorPhaseSpaceMultiE:OriginalBeamInvert     1                   change sign of position and momentum (instead of rotating)
//    RTGeneratorPhaseSpaceMultiE:OriginalBeamDisplacement DX DY DZ          displacement applied after the rotation
// convert it to the frame of the RTVPlanSource, in which a beam without deflection goes along -Z (IEC 61217)
// (e.g. for phase spaces with the beam along +Z: OriginalBeamRotAngles 0 180*deg 0).
// The particle is then deflected like the scan spot (divergence), rotated by the gantry angles and moved to the beam start point of the plan.
//
// Other parameters:
//    RTGeneratorPhaseSpaceMultiE:MaxNRecycle   number of times that a file is read again when it ends (default 1000)
//
// Each event of the plan is a beam particle: one particle is read from the file of the energy of the spot, and its weight is
// multiplied by (number of particles in file)/(number of original histories of the file), so that the dose is per beam particle.
// Multithreading: all the threads share the position of each phase space file (each particle is read once), and the plan spot is
// chosen from the global event ID (the plan must not move accelerator volumes, as in the other RTPlan sources).

#include "globals.hh"
#include <map>
#include <vector>
#include "GamosCore/GamosGenerator/include/GmGeneratorFromFile.hh"
#include "G4ThreeVector.hh"

class G4Event;
class G4ParticleDefinition;
class iaea_record_type;
class iaea_header_type;
class RTIonPlanScanSpotSource;

class RTGeneratorPhaseSpaceMultiE: public GmGeneratorFromFile
{
public:
  RTGeneratorPhaseSpaceMultiE();
  ~RTGeneratorPhaseSpaceMultiE();
  virtual void Init();
  void GeneratePrimaries(G4Event* evt);

protected:
  struct PSFileData {
    G4String theName;
    iaea_header_type* theHeader;
    iaea_record_type* theRecord;
    G4double theNParticles;     // number of particles in file
    G4double theNOrigEvents;    // number of original histories
    G4double theWeightFactor;   // nParticles/nOrigEvents
    void* theShared;            // file position, shared by all threads
  };

  void ReadFileList();
  PSFileData* GetFileData( G4double energy );
  G4bool ReadParticle( PSFileData* fd ); // false if file has no more particles
  void SelectFile( G4double energy );
  G4ParticleDefinition* GetParticleDef( G4int iaeaType ) const;

protected:
  RTIonPlanScanSpotSource* theRTSource;
  G4String theSourceName;
  G4String theFileListName;
  G4double theEnergyTolerance;
  G4int theMaxNRecycle;

  std::map<G4double,G4String> theFileNames;     // energy - file name
  std::map<G4double,PSFileData*> theFiles;      // energy - file data (opened when first used)
  PSFileData* theCurrentFile;

  G4ThreeVector theOriginalBeamDisplacement;
  G4double theOriginalBeamRotAngleX;
  G4double theOriginalBeamRotAngleY;
  G4double theOriginalBeamRotAngleZ;
  G4bool bOriginalBeamInvert;
};

#endif
