import os  # one thread only (set before numpy is imported)
for _v in ("OMP_NUM_THREADS","OPENBLAS_NUM_THREADS","MKL_NUM_THREADS","NUMEXPR_NUM_THREADS") : os.environ.setdefault(_v,"1")
import sys
#https://www.tutorialspoint.com/python/python_gui_programming.htm
import matplotlib as mpl
mpl.use("Agg")  # no window: figures are only saved with savefig
import matplotlib.pyplot as plt
from matplotlib.figure import Figure
import matplotlib.mlab as mlab
import re
import numpy as np

from checkPythonVersion import *
from MyHistos import Histo1D
from GetColor import *

verbose = 1

###################################
def line_fit(X, Y):

    xbar = sum(X)/len(X)
    ybar = sum(Y)/len(Y)
    n = len(X) # or len(Y)

    numer = sum([xi*yi for xi,yi in zip(X, Y)]) - n * xbar * ybar
    denum = sum([xi**2 for xi in X]) - n * xbar**2

    slope = numer / denum
    const = ybar - slope * xbar

    if verbose >= 3 : print('line fit: y = {:.2f} + {:.4f} x'.format(const, slope))

    return const, slope

###################################
def split_line_with_quotes(line):
    # Regular expression to match words within quotes and words outside quotes
    pattern = re.compile(r'"([^"]+)"|(\S+)')

    # Find all matches in the line
    matches = pattern.findall(line)

    # Extract words from matches, handling quotes
    words = [match[0] or match[1] for match in matches]

    return words

###### -------------- main ----------- ######
#histoData = pd.read_csv(sys.argv[1])
checkPythonVersion()
bFit = False
bSort = True
bError = False
fdpi=100
minX = sys.float_info.min
maxX = sys.float_info.max
nStepX = 100
fileName = ""
hName = ""
fileOutName = "histXvsYs"
bLogY = False

### Manage arguments 
if len(sys.argv) == 2 :
    fileName = sys.argv[1]
else :
    ii = 1
    while ii < len(sys.argv):
        #print(ii,"PARAM",sys.argv[ii+1]) #GDEB
        if sys.argv[ii] == "-f" :
            fileName = sys.argv[ii+1]
            bParamTypeFound = True
            ii = ii+2
        elif sys.argv[ii] == "-fOut" :
            fileOutName = sys.argv[ii+1]
            bParamTypeFound = True
            ii += 2
        elif sys.argv[ii] == "-hName" :
            hName = sys.argv[ii+1]
            bParamTypeFound = True
            ii += 2
        elif sys.argv[ii] == "-minX" :
            minX = float(sys.argv[ii+1])
            bParamTypeFound = True
            ii += 2
        elif sys.argv[ii] == "-maxX" :
            maxX = float(sys.argv[ii+1])
            bParamTypeFound = True
            ii += 2
        elif sys.argv[ii] == "-nStepX" :
            nStepX = float(sys.argv[ii+1])
            bParamTypeFound = True
            ii += 2
        elif sys.argv[ii] == "-logY" :
            bLogY = bool(int(int(sys.argv[ii+1])))
            bParamTypeFound = True
            ii += 2
        elif sys.argv[ii] == "-bErr" :
            bError = bool(int(sys.argv[ii+1]))
            ii = ii+2
        elif sys.argv[ii] == "-dpi" :
            fdpi  = float(sys.argv[ii+1])
            ii += 2
        elif sys.argv[ii] == "-fit" :
            bFit = bool(int(sys.argv[ii+1]))
            ii = ii+2
        elif sys.argv[ii] == "-sort" :
            bSort = bool(int(sys.argv[ii+1]))
            ii = ii+2
        else :
            print("!!! ERROR: PARAMETER NOT FOUND ",sys.argv[ii])
            sys.exit()
            
### Read file
file = open(fileName)

bData = 0
lines = file.readlines()
if len(lines) == 0 :
    print("!!! ERROR FILE IS EMPTY",fileName)
    sys.exit()

if lines[0][0:5] == ":DATA" :
    bData = 1
    words = split_line_with_quotes(lines[0])
    if len(lines) < 2 :
        print("!!! ERROR: file has a ':DATA' line but no data lines",fileName)
        sys.exit()
    # number of Y columns is taken from the first data line
    nDataWords = len(lines[1].split())
    nColumns = nDataWords-1
    if bError :
        nColumns = int(nColumns/2)
    if verbose >= 2 : print("NCOLUMS",nColumns)
    if nColumns < 1 :
        print("!!! ERROR: first data line must have at least two columns: X Y1 (... YN), it is",lines[1])
        sys.exit()
    if len(words) == 2 and nColumns == 1 :
        # ':DATA <Y_axis>' : the only name is that of the Y axis
        XAxisName = "X"
        YAxisNames = [words[1]]
    else :
        XAxisName = words[1] if len(words) > 1 else "X"
        YAxisNames = words[2:]
    for ii in range(len(YAxisNames),nColumns) :
        YAxisNames.append("YVAL"+str(ii+1))
    if len(YAxisNames) != nColumns :
        print("!!! ERROR: header has",len(YAxisNames),"Y names but data has",nColumns,"Y columns")
        sys.exit()
    if verbose >= 2 : print("1NCOLUMNS",nColumns,"xAxis ",XAxisName,"yAxis ",YAxisNames)  #GDEB
else :
    if verbose >= 1 : print("!!! WARNING: first word of file ",fileName," should be ':DATA'; first line is",lines[0])
    words = lines[1].rstrip().split()
    nColumns = len(words)-1
    if bError :
        nColumns = int(nColumns/2)
    if verbose >= 2 : print("NCOLUMS",nColumns)
    if len(words) < 2:
        if verbose >= 0 : print("!!! ERROR: first line must contain at least two words: <X_axis> <Y_axis_1> (... <Y_axis_N>, it is",lines[1])
        sys.exit()
    XAxisName = "XVALs"
    YAxisNames = []
    for ii in range (1,len(words)):
        YAxisNames.append("YVAL"+str(ii))


XPos = []
YPos = []
YPosErr = []
for il in range(nColumns) :
    ylist = []
    YPos.append(ylist)
    ylistErr = []
    YPosErr.append(ylistErr)
    
for il in range(bData,len(lines)) :
    words = lines[il].rstrip().split()
    XPos.append(float(words[0]))
    if bError == False :
        for iy in range(nColumns) :
            if verbose >= 3 : print(iy,"NCOLUM",nColumns,len(words),words)
            YPos[iy].append(float(words[iy+1]))
            YPosErr[iy].append(0.)
#            print(il,iy,"NO ERR YPOS",float(words[iy+1]),len(YPos[iy]))#GDEB
    else:
        for iy in range(nColumns) :
            if verbose >= 3 : print(iy,"NCOLUM",nColumns,len(words),words)
            #print("Y id ",int(iy/2),iy,len(words))  #GDEB
            YPos[iy].append(float(words[2*iy+1]))
            YPosErr[iy].append(float(words[2*iy+2]))
#            print(il,iy,"YPOS",float(words[2*iy+1]),"+-",float(words[2*iy+2]),len(YPos[iy]),len(YPosErr[iy]))#GDEB

#print("BEFORE ORDER",YPos[0]) #GDEB
NPoints = len(XPos)
if bSort :
    SortIdx = sorted(range(NPoints), key=lambda k: XPos[k])
    XPosS = []
    for sid in SortIdx :
        XPosS.append(XPos[sid])
    XPos = XPosS
    
    for il in range(nColumns) :
        YPosS = []
        YPosErrS = []
        for sid in SortIdx :
            # print("YPOSS",il,sid,len(YPos),len(YPos[il])) #GDEB
            YPosS.append(YPos[il][sid])
            YPosErrS.append(YPosErr[il][sid])
        YPos[il] = YPosS
        YPosErr[il] = YPosErrS
    
#print("AFTER ORDER",YPos[0]) #GDEB

#plt.xlim(float(his1.xmin),float(his1.xmax))
plt.xlabel(XAxisName)
minYl = []
maxYl = []
for il in range(nColumns) :
    minYl.append(min(YPos[il]))
    maxYl.append(max(YPos[il]))
minY = max(minYl)
maxY = max(maxYl)

plt.grid()
for il in range(nColumns) :
    if verbose >= 2 : print("MAKE PLOT il=",il,YAxisNames[il])
    lcolor = GetColor(il)
    hLS='None'
    if minX == sys.float_info.min or maxX == sys.float_info.max or nStepX == sys.maxsize :
        hist_values, bin_edges = np.histogram(XPos, bins=int(nStepX))
        bin_centers = 0.5 * (bin_edges[:-1] + bin_edges[1:])
        plt.errorbar(XPos,YPos[il], yerr=YPosErr[il], color=lcolor,fmt='o', markersize=4.)  # errors if   YPosErr[il] are not 0
        minX = bin_edges[0]
        maxX = bin_edges[len(bin_edges)-1]
    else :
        hist_values, bin_edges = np.histogram(XPos, bins=int(nStepX), range=(minX, maxX))
        bin_centers = 0.5 * (bin_edges[:-1] + bin_edges[1:])
        plt.errorbar(XPos,YPos[il], yerr=YPosErr[il], color=lcolor,fmt='o', markersize=4.)  # errors if   YPosErr[il] are not 0
        plt.xlim(minX, maxX)
    
    if bLogY : 
        plt.yscale('log')
        
#    plt.legend()
    xtPos = min(XPos)+(max(XPos)-min(XPos))*0.7
    if verbose >= 3 : print("MAXY ",max(YPos[il]),"*",(0.7-il*0.1)) 
    if verbose >= 3 : print(il,"TEXT POS",maxY)
    ytPos = minY+(maxY-minY)*(0.5-(il*0.1))
    if verbose >= 3 : print(il,"TEXT POS",xtPos,ytPos,maxY)
    if verbose >= 3 : print(il,"PLOT",XPos,YPos[il])
    #    if verbose >= 3 : print("YAXIS",il,len(YAxisNames))
    if len(YPos) != 1 :
        plt.text(xtPos,ytPos,YAxisNames[il], color=lcolor)
    else :
        ytPos = minY+(maxY-minY)*(0.5-(il*0.1))
        plt.ylabel(YAxisNames[il], color=lcolor,rotation=90)

    #   plt.draw()
    ### Fit to a line
    if bFit == True :
        const,slope = line_fit(XPos, YPos[il])
        if verbose >= 2 : print(YAxisNames[il],'const fit {:.3f}'.format(const), 'SLOPE fit: {:.3f}'.format(slope))
        hXFit = []
        hYFit = []
        hXFit.append(XPos[0])
        hXFit.append(XPos[NPoints-1])
        hYFit.append(const+XPos[0]*slope)
        hYFit.append(const+XPos[NPoints-1]*slope)
        plt.plot(hXFit, hYFit, linestyle='dotted',color=lcolor)
        ytPos = minY+(maxY-minY)*(0.5-(il*0.1)-0.05)
        plt.text(xtPos,ytPos,'{:.2f}'.format(const)+'+X*{:.2f}e-3'.format(slope), color=lcolor)
        
plt.savefig(fileOutName+".jpg",dpi=fdpi)

fhis = open(fileOutName+".csv",'w')
for il in range(nColumns) :
    his = Histo1D
    his.name = hName if hName != "" else YAxisNames[il]
    step = (max(XPos)-min(XPos))/(len(XPos)-1)
    his.nbin = len(XPos)
    his.xmin = minX-step/2.
    his.xmax = maxX+step/2.
    his.data = YPos[il]
    if len(YPosErr[il]) != 0 :
        his.dataErr = YPosErr[il] 
    else :
        his.dataErr = [0] * his.nbin

    if verbose >= 3 : print(min(XPos),"HISmin/max", his.xmin ,step,maxX-minX) #,"DATA",his.data)
    if verbose >= 3 : print(max(XPos),"ERR",his.dataErr)
    his.Write(his,fhis)
