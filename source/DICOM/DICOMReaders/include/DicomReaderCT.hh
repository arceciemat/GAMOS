#ifndef DicomReaderCT__HH
#define DicomReaderCT__HH
#include "DicomVReaderImage.hh"
class DcmDataSet;
class DicomPolygonSet;
class DicomVImage;

class DicomReaderCT : public DicomVReaderImage
{ 
public:
  DicomReaderCT(DcmDataset* dset);
  DicomReaderCT(G4String fileName );
  DicomReaderCT();
  ~DicomReaderCT(){};

public:
  virtual void DICOMCreateImages();
  void RecalculateMateIDFromMateDens();

  static void AddMaterial( std::vector<G4String> data );
  static void AddMaterialDensity( std::vector<G4String> data );
  static void AddCT2Density( std::vector<G4String> data );
  static G4double Hounsfield2density(G4int Hval);
  // value is density (:CT2D) or SPR (:CT2SPR)
  static size_t GetMaterialIndex( G4double value );
  static size_t GetMaterialIndexByDensity( G4double density );
  DicomVImage* GetMateIDImage() const {
    return theMateIDImage;
  }
  DicomVImage* GetMateDensImage() const {
    return theMateDensImage;
  }
  G4bool IsOnlyHU() const {
    return bOnlyHU;
  }
  void SetOnlyHU( G4bool bohu ) {
    bOnlyHU = bohu;
  }
  
	// Windows: exported through CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS, no declspec needed
	static G4bool IsMaterialDensities();
	static std::map<G4double, G4String> GetMaterials();
	static std::map<G4int, G4double> GetCT2Density();
	static std::map<G4double, G4String> GetMaterialDensities();

  //----- HU -> SPR mode (:CT2SPR): voxel density = SPR / s_m(material)
  // s_m = (S/rho)_material / (S/rho)_water at the SPR energy (:MATE_SPRMASS, see GmSPRMassTableUA)
  static void AddCT2SPR( std::vector<G4String> data );
  static void SetSPREnergy( std::vector<G4String> data );
  static void SetSPRParticle( std::vector<G4String> data );
  static void AddMaterialSPRMass( std::vector<G4String> data );
  static void SetSPRMassEnergy( std::vector<G4String> data );
  static void SetSPRMidpointMaxStep( std::vector<G4String> data );
  static G4double Hounsfield2SPR(G4double Hval);
  // for s_m computed by DICOM2G4 (:SPR_GEOM)
  static G4double GetSPREnergy() { return theSPREnergy; }
  static G4String GetSPRParticle() { return theSPRParticle == "" ? G4String("proton") : theSPRParticle; }
  static G4bool HasMaterialSPRMass( const G4String& name ) { return theMateSPRMass.find(name) != theMateSPRMass.end(); }
  static void SetMaterialSPRMass( const G4String& name, G4double sm ) { theMateSPRMass[name] = sm; }
  static void SetSPRMassEnergy( G4double ener, const G4String& part ) { theSPRMassEnergy = ener; theSPRMassParticle = part; }
  static G4bool IsSPRMode() { return !theCT2SPR.empty(); }
  // Convert the SPR stored in the density image to density, using the material of each voxel. Call once, before writing
  void ConvertSPRToDensity();

private:
  static void BuildSPRThresholds();
  static size_t GetMaterialIndexSPR( G4double spr );
  static G4double HUOfSPR( G4double spr );

private:
  static G4bool bMaterialDensities;
  static std::map<G4double,G4String> theMaterials;
  static std::map<G4double,G4String> theMaterialDensities;
  static std::map<G4int,G4double> theCT2Density;

  static std::map<G4double,G4double> theCT2SPR;
  static G4double theSPREnergy;
  static G4String theSPRParticle;
  static std::map<G4String,G4double> theMateSPRMass;
  static G4double theSPRMassEnergy;
  static G4String theSPRMassParticle;
  static std::vector<G4double> theSPRThresholds; // one per material, same order as theMaterials
  static std::vector<G4double> theSPRMassByIndex;
  static std::vector<G4double> theRhoLimByIndex;
  static std::vector<G4String> theNameByIndex;
  static G4bool bSPRThresholdsBuilt;
  static G4double theSPRMidpointMaxStep;
  G4bool bSPRConverted;

  DicomVImage* theMateIDImage;
  DicomVImage* theMateDensImage;
  G4bool bOnlyHU;
};

#endif
  
