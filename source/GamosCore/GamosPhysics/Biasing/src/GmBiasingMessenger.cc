#include "G4ProcessAttribute.hh"
#include "G4ProcessManager.hh"

#include "GmBiasingMessenger.hh"
#include "GmBiasingMgr.hh"

#include "GamosCore/GamosUtils/include/GmGenUtils.hh"
#include "GamosCore/GamosUtils/include/GmG4Utils.hh"
#include "GamosCore/GamosBase/Base/include/GmUIcmdWithAString.hh"

//-----------------------------------------------------------------------
GmBiasingMessenger::GmBiasingMessenger() 
{
  theManager = GmBiasingMgr::GetInstance();
  
  operatorCmd = new GmUIcmdWithAString("/gamos/physics/biasing/createOperator",this);
  operatorCmd->SetGuidance("Creates a Geant4 biasing operator");
  operatorCmd->SetParameterName("choice",true);
  operatorCmd->AvailableForStates(G4State_PreInit,G4State_Idle); // Idle: replayed on worker threads

  rtOperatorCmd = new GmUIcmdWithAString("/gamos/physics/biasing/createRTOperator",this);
  rtOperatorCmd->SetGuidance("Creates a biasing operator for radiotherapy accelerators and adds to it all the particles and processes it needs. Arguments: NAME TYPE, where TYPE is UBS, DBS or EWBS");
  rtOperatorCmd->SetParameterName("choice",true);
  rtOperatorCmd->AvailableForStates(G4State_PreInit,G4State_Idle); // Idle: replayed on worker threads

  oper2LogVolCmd = new GmUIcmdWithAString("/gamos/physics/biasing/associateOper2LogVol",this);
  oper2LogVolCmd->SetGuidance("Associate a logical volume to a biasing operator");
  oper2LogVolCmd->SetParameterName("choice",true);
  oper2LogVolCmd->AvailableForStates(G4State_Idle);

  addProcCmd = new GmUIcmdWithAString("/gamos/physics/biasing/addProcesses2Oper",this);
  addProcCmd->SetGuidance("Add a process to be biased to an operator");
  addProcCmd->SetParameterName("choice",true);
  addProcCmd->AvailableForStates(G4State_PreInit,G4State_Idle); // Idle: replayed on worker threads

  addPartCmd = new GmUIcmdWithAString("/gamos/physics/biasing/addParticles2Oper",this);
  addPartCmd->SetGuidance("Add a particle to be biased (all processes plus NonPhysicsBias) to an operator");
  addPartCmd->SetParameterName("choice",true);
  addPartCmd->AvailableForStates(G4State_PreInit,G4State_Idle); // Idle: replayed on worker threads

  addPartProcCmd = new GmUIcmdWithAString("/gamos/physics/biasing/addParticleProcesses2Oper",this);
  addPartProcCmd->SetGuidance("Add a process of a particle to be biased to an operator");
  addPartProcCmd->SetParameterName("choice",true);
  addPartProcCmd->AvailableForStates(G4State_PreInit,G4State_Idle); // Idle: replayed on worker threads

}

//-----------------------------------------------------------------------
GmBiasingMessenger::~GmBiasingMessenger() 
{
  if (operatorCmd) delete operatorCmd;
  if (rtOperatorCmd) delete rtOperatorCmd;
  if (oper2LogVolCmd) delete oper2LogVolCmd;
  if (addProcCmd) delete addProcCmd;
  if (addPartCmd) delete addPartCmd;
  if (addPartProcCmd) delete addPartProcCmd;
}

//-----------------------------------------------------------------------
void GmBiasingMessenger::SetNewValue(G4UIcommand * command,
						   G4String newValues)    
{ 
  std::vector<G4String> wl = GmGenUtils::GetWordsInString( newValues );
  
  if (command == operatorCmd) {
    theManager->CreateOperator( wl );
  } else if (command == rtOperatorCmd) {
    theManager->CreateRTOperator( wl );
  } else if (command == oper2LogVolCmd) {
    theManager->AssocOper2LogVol( wl );
  } else if (command == addProcCmd) {
    theManager->AddProcesses2Oper( wl );
  } else if (command == addPartCmd) {
    theManager->AddParticles2Oper( wl );
  } else if (command == addPartProcCmd) {
    theManager->AddParticleProcesses2Oper( wl );
  }
}

