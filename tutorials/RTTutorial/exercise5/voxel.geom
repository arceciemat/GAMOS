:ROTM R00 0*deg 0*deg 0*deg 
:VOLU  grid_container BOX 20000/2 23000/2 (3000)/2 G4_AIR
:PLACE grid_container 1 WORLD   R00 0. 0. 0


#:VOLU grid BOX 10/2 10/2 (1000)/2 G4_AIR
#:PLACE_PARAM grid 1 grid_container PHANTOM   2000  2300 3  10. 10. 1000

:VOLU grid BOX 1000/2 1000/2 (1000)/2 G4_AIR
:PLACE_PARAM grid 1 grid_container PHANTOM   20 23 3  1000. 1000. 1000



:CHECK_OVERLAPS * ON
