:ROTM RM0 0.*deg 0.*deg 0.*deg

:P POSZ 0
:VOLU world BOX 100. 100. 100. G4_AIR
:VOLU orb1 BOX 3 3 3 G4_WATER
:PLACE orb1 5 world RM0 0. 0. $POSZ
:VOLU orb2 BOX 1 1 1. G4_WATER
:PLACE orb2 1 orb1 RM0 0. 0. $POSZ
