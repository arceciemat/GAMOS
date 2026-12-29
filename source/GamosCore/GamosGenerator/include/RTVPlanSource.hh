#ifndef RTVPlanSource_H
#define RTVPlanSource_H
//
#include "GmParticleSource.hh"
#include "G4ParticleDefinition.hh"
#include "RTIonPlanControlPoint.hh"
#include "RTPlanParamReader.hh"
#include "RTPlanMgr.hh"
#include "G4RotationMatrix.hh"

class RTVPlanBeam;
class G4RunManager;
class G4VPhysicalVolume;
class GmVModule;
class GmGeometryUtils;
class GmModuleMgr;
class GmVGenerDistPosition2D;
class G4Event;
class GmNumericDistributionLinLin;
class GmParameterMgr;
class GmAnalysisMgr;

class RTVPlanSource : public GmParticleSource, public RTPlanParamReader
{
public:
  RTVPlanSource( const G4String& name);
  ~RTVPlanSource(){}

  virtual G4PrimaryVertex* GenerateVertex( G4double time );
  RTBeamStateData GetRTBeamStateData( G4double& time, G4Event* evt, G4bool& bOK ); // time is only used for printing 

  virtual G4String GetParticleName() const {
    return theParticleDef->GetParticleName(); }

  virtual void AssociatePlanVolumes( std::vector<G4String> wl );
  virtual void AssociatePlanLimitingDeviceAngle( std::vector<G4String> wl );
  virtual void DefineAcceleratorVolume( std::vector<G4String> wl );
  void AssociateBeamVolumes( std::vector<G4String> wl );
  //--- Remove the files <base>+segSuffixes[i] of the beams, if the file of the whole plan <base>+suffix exists
  void RemoveSegmentFiles( const std::vector<G4String>& segSuffixes, const G4String& suffix );
  //--- Multithreading with volumes associated to the beam (e.g. range shifter): run the plan with one run (/run/beamOn) for each beam
  //--- Multithreading with DumpAtBeam/DumpAtControlPoint/DumpAtScanSpot: run the plan with one run for each beam/control point/scan spot
  //--- Arguments: SOURCE_NAME TOTAL_NUMBER_OF_EVENTS
  void BeamOnPerBeam( std::vector<G4String> wl );
  
  size_t GetNoBeams() const {
    return theBeams.size();
  }
  RTVPlanBeam* GetBeam( G4int ii );
  virtual void PlotBeamStates(){};
  std::map<G4String,GmVModule*> GetRTPlanGmModuleAssoc() const {
    return theRTPlanGmModuleAssoc;
  }
  std::map<G4String,std::vector<G4VPhysicalVolume*> > GetRTPlanG4PVsAssoc() const {
    return theRTPlanG4PVsAssoc;
  }
  //! Interface for generators that do not use the energy/position/direction distributions (phase space generators):
  //! it asks the plan for the beam state of the event, and if it has changed it moves the beam frame, the accelerator and the phantom
  RTBeamStateData GetBeamStateForEvent( G4Event* evt, G4bool& bOK, G4bool& bChanged );
  //! Transforms a position (relative to the beam axis) and direction defined in the beam frame (undeflected beam along -Z) to the world frame
  void TransformFromBeam( const G4ThreeVector& relPos, const G4ThreeVector& relDir, G4ThreeVector& pos, G4ThreeVector& dir ) const;
  void SetMovePhantom( G4bool bmp ) {
    bMovePhantom = bmp;
  }

protected:
  //  virtual G4double GetSpotSize( RTBeamStateData spData ) = 0;
  virtual void SetSpotSize( GmVGenerDistPosition2D* psitionDistribution2D, const RTBeamStateData& spdata ) = 0;
  void Initialize( const G4String& partName);
  void InitializeGeometry();
  void InitializeRun();
  void MoveBeamVolumes( const RTBeamStateData& bsdata, const G4ThreeVector& direction, G4bool bOpenClose );
  void PlacePhantomInMaster(); // multithreading: phantom is placed once in the master thread, before the workers start
  virtual void ReadPlanData() = 0;

  void BuildRTPlan2G4Associations();
  void MoveAccelerator(const RTBeamStateData& spdata);
  void MovePhantom(const RTBeamStateData& spdata);
  void BuildRTBeam2G4Associations();

  void PredictInitialDisplacement(const RTBeamStateData& spdata );

  void CheckParamInAllControlPoints(G4String rtVName);

  void MoveBeam(const RTBeamStateData& spdata);

 
private:
  void InitializeDistributions();
  void InitializeGeom();
  void DefineLateralSpreadingDevice( std::vector<G4String> wl );
 
protected:
  G4String thePlanFileName;
  G4String theBeamFileName;
  G4String theCPFileName;
  G4ParticleDefinition* theParticleDef;

  std::vector<RTVPlanBeam*> theBeams;

  G4bool bInitProtonsPerMU;
  GmNumericDistributionLinLin * theTimeEnergyDataDistribution;
  G4double theRotAngleX;
  G4double theRotAngleY;
  G4double theRotAngleZ;

  G4bool bEGauss;  
  G4double theEnergySigma;

  G4bool bDiscGaussian;
  G4double theDiscRadius;
  G4double theDiscSigma;

  G4bool bDirAngle;
  G4bool bDirAngle2D;
  G4double theOpeningAngle;
  G4double theOpeningAngleX;
  G4double theOpeningAngleY;
  
  GmGeometryUtils* theGeomUtils;
  GmModuleMgr* theModuleMgr;
  G4RunManager* theG4RunManager;
  
  G4int theEventID;
  G4bool bInitialized;
  
  std::map<G4String,GmVModule*> theRTPlanGmModuleAssoc; 
  std::map<G4String,G4String> theRTPlanVoluAssoc;
  std::map<G4String,std::vector<G4VPhysicalVolume*> > theRTPlanG4PVsAssoc;
  std::vector<G4String> theRTBeamVoluAssoc;
  G4String theLDAVolu;
  G4VPhysicalVolume* theLDAG4PV;
  G4String theAcceleratorVolume;
  G4VPhysicalVolume* theAcceleratorPV;
  G4ThreeVector theAcceleratorInitialPos;
  G4ThreeVector theOrigPhantomTranslation;
  G4RotationMatrix theOrigPhantomRotMat;
  std::vector<G4VPhysicalVolume*> theRTBeamG4PVs;
  std::vector<G4ThreeVector> theRTBeamPosition;
  std::vector<G4RotationMatrix> theRTBeamRotation;
  
  G4bool bCoordSystemPatient;
  GmVGenerDistPosition2D* thePositionDistribution2D;

  G4bool bInitializedGeom;
  G4bool bMovePhantom; 
  //  G4bool bBeamOriginAtZero;
  G4bool bIsocenterAtZero;  
  //  G4bool bIsocentreAtZero;

  GmParameterMgr* theParamMgr;
  void BookHistoControlPoint(G4int iib, G4int iicp);
  void FillRTHistoControlPoint(G4int hNum, const RTBeamStateData& data);
  void FillRTIonHistoControlPoint(G4int hNum, const RTBeamStateData& data);
  
  RTPlanMgr* theRTPlanMgr;

  G4bool bPhantomMoved;           // MovePhantom has been done at least once
  G4ThreeVector theLastPhantomIsocenter; // isocenter and PositionZ for which it was done
  G4double theLastPhantomPositionZ;
  static G4bool bBeamByBeam;      // the plan is run beam by beam (BeamOnPerBeam): beam volumes are moved by the master between runs
  G4bool bBeamVolumesMoved;       // volumes associated to the beam have been moved at least once
  G4double theLastBeamVolAngleY;  // gantry and pitch angles for which they were moved
  G4double theLastBeamVolAngleZ;
  virtual void GetCorrectPosDirFrame( G4ThreeVector& centre, G4ThreeVector& axis, G4ThreeVector& dirX, G4ThreeVector& dirY ) const;

  G4ThreeVector theBeamStartPos; // beam start point, set in MoveBeam
  G4RotationMatrix theBeamRotation; // gantry, pitch and limiting device rotations, set in MoveBeam
  G4ThreeVector theBeamDirectionDiv; // beam direction with divergence, before gantry rotations, set in MoveBeam

  G4bool bRTHistoControlPoint;
  G4double theLastLimitingDeviceAngle;
  G4String theLateralSpreadingDevice;
  //  G4bool bPhantomMoved;

};

#endif // RTVPlanSource_H
