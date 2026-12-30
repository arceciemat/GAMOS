#ifndef DicomVDrawer__HH
#define DicomVDrawer__HH

#include "DicomVOperator.hh"
#include "DicomVLine.hh"
#include "DicomLineDrawingOptions.hh"
#include <vector>

class DicomVImage;
class DicomPolygonSet;
class DicomVLineSet;
class DicomVLineList;
class DicomVLine;
class TLine;

class DicomVDrawer 
{ 
public:
  DicomVDrawer();
  ~DicomVDrawer(){};

public:
  virtual void SetOutputFile( G4String foutName ) = 0;
  virtual void CloseOutputFile() = 0; 
  virtual void DrawXY( DicomVImage*, std::vector<DicomVLineSet*>, G4String extraFileName = "", G4bool bOnlyNonZero = false ) = 0;
  virtual void DrawXZ( DicomVImage*, std::vector<DicomVLineSet*>, G4String extraFileName = "", G4bool bOnlyNonZero = false ) = 0;
  virtual void DrawYZ( DicomVImage*, std::vector<DicomVLineSet*>, G4String extraFileName = "", G4bool bOnlyNonZero = false ) = 0;
  virtual void DrawWithLinesXY( DicomVImage*, DicomVLineList* ) = 0;
  virtual void DrawWithLinesXZ( DicomVImage*, DicomVLineList* ) = 0;
  virtual void DrawWithLinesYZ( DicomVImage*, DicomVLineList* ) = 0;
  virtual void DrawWithLinesXY( DicomVImage*, DicomVLine* ) = 0;
  virtual void DrawWithLinesXZ( DicomVImage*, DicomVLine* ) = 0;
  virtual void DrawWithLinesYZ( DicomVImage*, DicomVLine* ) = 0;
  //  virtual void DrawLinesXY( DicomVLineSet* lineSet, G4double minZ, G4double maxZ ) = 0;
  virtual void DrawLineColorAndStyle( TLine* line, G4String name, G4bool bDrawText ) = 0;
  virtual G4double GetValueAround(size_t , size_t , size_t , G4double , DicomVImage* , std::vector<G4double>* ) { return 0.;};

  void SetOverSurrounding( G4double val ) {
    theOverSurrounding = val;
    bAverageSurroundingBig = true;
  }

  virtual G4bool GetFigureTitle() const = 0;
  virtual void SetFigureTitle( G4bool bst ) = 0;
  void SetDrawHisto1( G4bool bdh ) {
    bDrawHisto1 = G4bool(bdh);
  }
  // CT image drawn in grey scale below the images drawn next (dose, NM), 0 = none
  virtual void SetBackgroundImage( DicomVImage* img ) {
    theBackgroundImage = img;
  }
  DicomVImage* GetBackgroundImage() const {
    return theBackgroundImage;
  }
  // draw only the planes crossed by some line (e.g. one figure per structure per plane, without empty figures)
  void SetOnlyPlanesWithLines( G4bool bopl ) {
    bOnlyPlanesWithLines = bopl;
  }
  // options of the lines that are not in the -fDrawLines file (default: black, with text)
  void SetDefaultLineOptions( const DicomLineDrawingOptions& ldo ) {
    theDefaultLineOptions = ldo;
  }

protected:
  // Struct lines are normally only available in XY planes: build the lines of the cross section of XY lines with the plane
  // Y=pos (orient=DPOrientXZ) or X=pos (orient=DPOrientYZ). The caller owns the returned set
  DicomVLineSet* BuildCrossSection( DicomVLineSet* xySet, DPOrientation orient, G4double pos, G4double defaultHalfThick );
  // coordinate string for file names, integer part zero-padded to the digits of the largest |coordinate| (so that files sort alphabetically)
  G4String CoordToString( G4double val, G4double minVal, G4double maxVal );
  // true if any of the lines has a segment in the plane between minPos and maxPos
  G4bool HasLinesInPlane( const std::vector<DicomVLineSet*>& lineSets, DPOrientation orient, G4double minPos, G4double maxPos );
  // common to all drawers (moved from DicomDrawerROOT)
  DicomPolygonSet* VoxelsInUseClosest( DicomPolygonSet* polySet, DicomVImage* image );
  virtual G4double GetValueSurrounding(size_t ix, size_t iy, size_t iz, G4double value, DicomVImage* image, std::vector<G4double>* imgDatap );

protected:
  G4bool bColorsInitialized;
  G4bool bAverageSurroundingBig;
  G4double theOverSurrounding;
  G4bool bDrawHisto1;
  DicomVImage* theBackgroundImage;
  G4bool bOnlyPlanesWithLines;
  DicomLineDrawingOptions theDefaultLineOptions;
  
};

#endif
  
