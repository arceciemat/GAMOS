:ROTM R00 0.*deg 0.*deg 0.*deg

:VOLU world BOX 50. 50. 50. G4_AIR

:VOLU source TUBE 0. 1. 2.5 G4_WATER
:PLACE source 1 world R00 0. 0. 0.

:VOLU container BOX 11. 11. 11. G4_Al
:PLACE container 1 world R00 22. 0. 0.
:PLACE container 2 world R00 22. 27. 0.

:VOLU detector TUBE 0. 10. 10. G4_Si
:PLACE detector 1 container R00 0. 0. 0.


:CHECK_OVERLAPS * ON
