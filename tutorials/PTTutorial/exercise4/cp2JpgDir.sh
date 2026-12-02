python3 /home/arce/bin/dicomImagesReorder.py
# run in fig.XXX/all
#DIRNAME=$1
#FINT=`echo "$file" | grep -o "_" | wc -l`
TYPE=$1
#echo DIRNAME $DIRNAME
#rm -r $DIRNAME
#mkdir -vp $DIRNAME/all 
#FINT=3
file=`ls *XY*jpg | tail -1 `
FINT=`echo "$file" | grep -o "_" | wc -l`
#if [[ $file == *"err"* ]]; then
#    FINT=4
#fi
#if [[ $file == *"GammaIndex"* ]]; then
#    FINT=6
#fi
echo FINT $FINT $file
ISOCX=`grep IsocenterPosition_X RTIonPlanControlPoint_1_1 | awk '{print $3}' `
ISOCY=`grep IsocenterPosition_Y RTIonPlanControlPoint_1_1 | awk '{print $3}' `
ISOCZ=`grep IsocenterPosition_Z RTIonPlanControlPoint_1_1 | awk '{print $3}' `
#FINT_GUESS=`ls his*XY*jpg | head -1 | cut -d "_" -f2`
##ls his*XY*${TYPE}*jpg | head -1
##jpg.CTorig/all/hisG4dcmCT_MateDens_XY_-0779.jpg.jpg
#if [ $FINT_GUESS != "XY" ]; then
#    FINT_GUESS=`ls his*XY*jpg | head -1 | cut -d "_" -f3`
#    if [ $FINT_GUESS == "XY" ]; then
#	FINT=4
#    else 
#	FINT=5
#    fi
#fi
#file1=`ls his*XY*${TYPE}*jpg | head -1`
#if [[ $file1 == *"hisGammaIndex"* ]]; then
#    FINT=6
#else
#    FINT=4
#fi
#echo $file1 FINT $FINT TYPE $TYPE ISOCs $ISOCX $ISOCY $ISOCZ
diffPOS=99999
closestXY=$ISOCZ
ls his*${TYPE}*XY* |
    ( while read file ; do
    pos=${file##*_}
    pos=${pos%.jpg}
    pos=`echo $pos | sed s/.logY//g`
    diff=`echo $pos $ISOCZ | awk '{d=($1)-($2);print (d>0)?d:-d}' `
    mdiff=`echo $diff $diffPOS | awk '{print int(($1)-($2)-0.9999)}' `
    #echo diff $diff mdiff $mdiff pos $pos
    if [ $mdiff -lt 0 ] ; then
	diffPOS=$diff
	closestXY=$pos
    fi
#  echo $ISOCZ $file CLOSESTXY $closestXY diffPOS $diffPOS pos $pos diff $diff 
done
echo FINAL CLOSESTXY $closestXY diffPOS $diffPOS
cp -v his*${TYPE}*XY*_${closestXY}.jpg ../
)

diffPOS=99999
closestXZ=$ISOCY
#echo CLOSESTXZ $closestXZ diffPOS $diffPOS
ls his*${TYPE}*XZ* | ( while read file ; do
pos=${file##*_}
pos=${pos%.jpg}
    pos=`echo $pos | sed s/.logY//g`
    diff=`echo $pos $ISOCY | awk '{d=($1)-($2);print (d>0)?d:-d}' `
    mdiff=`echo $diff $diffPOS | awk '{print int(($1)-($2)-0.9999)}' `
    if [ $mdiff -lt 0 ] ; then
	diffPOS=$diff
	closestXZ=$pos
    fi
# echo $ISOCY $pos diff $diff CLOSESTXZ $closestXZ diffPOS $diffPOS
done
echo FINAL CLOSESTXZ $closestXZ diffPOS $diffPOS
cp -v his*${TYPE}*XZ*_${closestXZ}.jpg ../
)

diffPOS=99999
closestYZ=$ISOCX
ls his*${TYPE}*YZ* | ( while read file ; do
    pos=${file##*_}
    pos=${pos%.jpg}
    pos=`echo $pos | sed s/.logY//g`
    diff=`echo $pos $ISOCX | awk '{d=($1)-($2);print (d>0)?d:-d}' `
    mdiff=`echo $diff $diffPOS | awk '{print int(($1)-($2)-0.9999)}' `
    if [ $mdiff -lt 0 ] ; then
	diffPOS=$diff
	closestYZ=$pos
    fi
#    echo $file  $ISOCX CLOSESTYZ $closestYZ diffPOS $diffPOS
done
echo FINAL CLOSESTYZ $closestYZ diffPOS $diffPOS
cp -v his*${TYPE}*YZ*_${closestYZ}.jpg ../ 
)
#mv -v his*${TYPE}*.jpg ..

#du $DIRNAME
