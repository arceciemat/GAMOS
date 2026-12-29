#ifndef GmG4PhysicsLists_hh
#define GmG4PhysicsLists_hh

#include "FTFP_BERT.hh"
class G4FTFP_BERT : public  FTFP_BERT 
{
public:
  G4FTFP_BERT() {}
};
 
#include "FTFP_BERT_ATL.hh"
class G4FTFP_BERT_ATL : public  FTFP_BERT_ATL 
{
public:
  G4FTFP_BERT_ATL() {}
};

#include "FTFP_BERT_HP.hh"
class G4FTFP_BERT_HP : public  FTFP_BERT_HP 
{
public:
  G4FTFP_BERT_HP() {}
};
 
#include "FTFP_BERT_TRV.hh"
class G4FTFP_BERT_TRV : public  FTFP_BERT_TRV 
{
public:
  G4FTFP_BERT_TRV() {}
};

#include "FTFP_INCLXX.hh"
class G4FTFP_INCLXX : public  FTFP_INCLXX 
{
public:
  G4FTFP_INCLXX() {}
};
 
#include "FTFP_INCLXX_HP.hh"
class G4FTFP_INCLXX_HP : public  FTFP_INCLXX_HP 
{
public:
  G4FTFP_INCLXX_HP() {}
};

#include "FTFQGSP_BERT.hh"
class G4FTFQGSP_BERT : public  FTFQGSP_BERT 
{
public:
  G4FTFQGSP_BERT() {}
};

#include "FTF_BIC.hh"
class G4FTF_BIC : public  FTF_BIC 
{
public:
  G4FTF_BIC() {}
};

#include "LBE.hh"
class G4LBE : public  LBE 
{
public:
  G4LBE() {}
};

#include "NuBeam.hh"
class G4NuBeam : public  NuBeam 
{
public:
  G4NuBeam() {}
};


#include "QBBC.hh"
class G4QBBC : public  QBBC 
{
public:
  G4QBBC() {}
};
 
#include "QGSP_BERT.hh"
class G4QGSP_BERT : public  QGSP_BERT 
{
public:
  G4QGSP_BERT() {}
};
 
#include "QGSP_BERT_HP.hh"
class G4QGSP_BERT_HP : public  QGSP_BERT_HP 
{
public:
  G4QGSP_BERT_HP() {}
};
 
#include "QGSP_BIC.hh"
class G4QGSP_BIC : public  QGSP_BIC 
{
public:
  G4QGSP_BIC() {}
};
 
#include "QGSP_BIC_HP.hh"
class G4QGSP_BIC_HP : public  QGSP_BIC_HP 
{
public:
  G4QGSP_BIC_HP() {}
};
 
#include "QGSP_FTFP_BERT.hh"
class G4QGSP_FTFP_BERT : public  QGSP_FTFP_BERT 
{
public:
  G4QGSP_FTFP_BERT() {}
};
 
#include "QGSP_INCLXX.hh"
class G4QGSP_INCLXX : public  QGSP_INCLXX 
{
public:
  G4QGSP_INCLXX() {}
};
 
#include "QGSP_INCLXX_HP.hh"
class G4QGSP_INCLXX_HP : public  QGSP_INCLXX_HP 
{
public:
  G4QGSP_INCLXX_HP() {}
};
 
#include "QGS_BIC.hh"
class G4QGS_BIC : public  QGS_BIC 
{
public:
  G4QGS_BIC() {}
};
 
#include "Shielding.hh"
class G4Shielding : public  Shielding 
{
public:
  G4Shielding() {}
};

#include "QGSP_BIC_AllHP.hh"
class G4QGSP_BIC_AllHP : public  QGSP_BIC_AllHP
{
public:
  G4QGSP_BIC_AllHP() {}
};

// physics lists added in Geant4 11.4
#include "G4Version.hh"
#if G4VERSION_NUMBER >= 1140
#include "QBBC_ABLA.hh"
class G4QBBC_ABLA : public  QBBC_ABLA
{
public:
  G4QBBC_ABLA() {}
};

#include "QGSP_BIC_HPT.hh"
class G4QGSP_BIC_HPT : public  QGSP_BIC_HPT
{
public:
  G4QGSP_BIC_HPT() {}
};

// variants of Shielding and lists with thermal neutron scattering (_HPT), built as in G4PhysListFactory
#include "G4ThermalNeutrons.hh"
class G4ShieldingLIQMD : public  Shielding
{
public:
  G4ShieldingLIQMD() : Shielding(1,"HP","",true) {}
};

class G4ShieldingM : public  Shielding
{
public:
  G4ShieldingM() : Shielding(1,"HP","M") {}
};

class G4FTFP_BERT_HPT : public  FTFP_BERT_HP
{
public:
  G4FTFP_BERT_HPT() { RegisterPhysics( new G4ThermalNeutrons ); }
};

class G4FTFP_INCLXX_HPT : public  FTFP_INCLXX_HP
{
public:
  G4FTFP_INCLXX_HPT() { RegisterPhysics( new G4ThermalNeutrons ); }
};

class G4QGSP_BERT_HPT : public  QGSP_BERT_HP
{
public:
  G4QGSP_BERT_HPT() { RegisterPhysics( new G4ThermalNeutrons ); }
};

class G4QGSP_BIC_AllHPT : public  QGSP_BIC_AllHP
{
public:
  G4QGSP_BIC_AllHPT() { RegisterPhysics( new G4ThermalNeutrons ); }
};

class G4QGSP_INCLXX_HPT : public  QGSP_INCLXX_HP
{
public:
  G4QGSP_INCLXX_HPT() { RegisterPhysics( new G4ThermalNeutrons ); }
};

class G4Shielding_HPT : public  Shielding
{
public:
  G4Shielding_HPT() : Shielding() { RegisterPhysics( new G4ThermalNeutrons ); }
};

class G4ShieldingLIQMD_HPT : public  Shielding
{
public:
  G4ShieldingLIQMD_HPT() : Shielding(1,"HP","",true) { RegisterPhysics( new G4ThermalNeutrons ); }
};

class G4ShieldingM_HPT : public  Shielding
{
public:
  G4ShieldingM_HPT() : Shielding(1,"HP","M") { RegisterPhysics( new G4ThermalNeutrons ); }
};
#endif


#endif
