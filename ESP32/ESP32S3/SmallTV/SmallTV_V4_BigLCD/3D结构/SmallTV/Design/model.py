# SmallTV 12 degree. Units mm. Requires cadquery-ocp.
import os,tempfile
from pathlib import Path
from OCP.STEPControl import STEPControl_Reader,STEPControl_Writer,STEPControl_AsIs
from OCP.TopoDS import TopoDS,TopoDS_Iterator,TopoDS_Compound
from OCP.BRepBndLib import BRepBndLib
from OCP.Bnd import Bnd_Box
from OCP.TopAbs import TopAbs_SOLID,TopAbs_EDGE
from OCP.TopExp import TopExp_Explorer
from OCP.BRep import BRep_Builder
from OCP.BRepTools import BRepTools
from OCP.BRepCheck import BRepCheck_Analyzer
def getstep(fn):
 rd=STEPControl_Reader();print(rd.ReadFile(fn),rd.TransferRoots(),flush=True);return rd.OneShape()
def kids(s):
 it=TopoDS_Iterator(s)
 while it.More():yield it.Value();it.Next()
def objs(s,mode=TopAbs_SOLID):
 it=TopExp_Explorer(s,mode)
 while it.More():yield it.Current();it.Next()
def bounds(s):
 b=Bnd_Box();BRepBndLib.AddOptimal_s(s,b,False,False)
 return tuple(round(v,4)for v in (*b.CornerMin().Coord(),*b.CornerMax().Coord())) if not b.IsVoid() else ()
def compound(seq):
 c=TopoDS_Compound();bb=BRep_Builder();bb.MakeCompound(c)
 for item in seq:bb.Add(c,item)
 return c
def put(s,fn):
 w=STEPControl_Writer();w.Transfer(s,STEPControl_AsIs);print(w.Write(fn))
from OCP.gp import gp_Pnt,gp_Dir,gp_Ax2,gp_Trsf,gp_Ax1,gp_Vec
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder
from OCP.BRepFilletAPI import BRepFilletAPI_MakeFillet
from OCP.BRepAlgoAPI import BRepAlgoAPI_Fuse,BRepAlgoAPI_Cut,BRepAlgoAPI_Common
from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
from OCP.BRepMesh import BRepMesh_IncrementalMesh
from OCP.StlAPI import StlAPI_Writer
import math
def box(x,y,z,X,Y,Z):return BRepPrimAPI_MakeBox(gp_Pnt(x,y,z),gp_Pnt(X,Y,Z)).Shape()
def cyl(x,y,r,z,Z):return BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(x,y,z),gp_Dir(0,0,1)),r,Z-z).Shape()
def edgeRound(s,r,pred):
 fil=BRepFilletAPI_MakeFillet(s);seen=set()
 for edge in objs(s,TopAbs_EDGE):
  b=bounds(edge)
  if b not in seen and pred(*b):fil.Add(r,TopoDS.Edge(edge));seen.add(b)
 assert seen
 return fil.Shape()
def rounded(x,y,z,X,Y,Z,r):
 return edgeRound(box(x,y,z,X,Y,Z),r,lambda a,b,c,d,e,f:f-c>0.1)
def op(tool,a,b):
 t=tool(a,b);t.Build()
 if not t.IsDone():raise ValueError('boolean')
 return t.Shape()
def sub(a,*bs):
 for b in bs:a=op(BRepAlgoAPI_Cut,a,b)
 return a
def join(a,*bs):
 for b in bs:a=op(BRepAlgoAPI_Fuse,a,b)
 return a
def shell(front):
 a,b=(-8.4,0) if front else (0,16.8)
 base=rounded(-4.1,-5.8,a,64.2,48.9,b,5.2)
 def roll(x,y,z,X,Y,Z):return abs(z-Z)<.001 and abs(z-(a if front else b))<.001 and abs(y+5.8)<.001 and X-x>15
 base=edgeRound(base,1.25,roll)
 return sub(base,rounded(-2.45,-4.15,-6.8 if front else -1,62.55,47.25,1 if front else 15.2,3.55))
screws=[(x,y)for x in [2.2,56.4]for y in [-2.9,45.8]]
ANGLE=math.radians(12)
RISE=10.4  # assembled floor offset in mm

def basefoot():
 # B: a single rear-shell ledge. Round the XZ outline in sections
 # parallel to the PCB lower edge, then cut the horizontal contact face.
 from OCP.BRepOffsetAPI import BRepOffsetAPI_ThruSections
 from OCP.BRepTools import BRepTools
 from OCP.TopAbs import TopAbs_FACE
 loft=BRepOffsetAPI_ThruSections(True,True,1e-6)
 for y,half,lip in [(-13,23.2,-3.2),(-4.35,20.25,-1.85)]:
  solid=rounded(30.05-half,lip,0,30.05+half,16.8,1,6.4)
  plane=next(f for f in objs(solid,TopAbs_FACE) if bounds(f)[5]<.001)
  wr=BRepTools.OuterWire_s(TopoDS.Face(plane))
  t=gp_Trsf()
  t.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(1,0,0)),math.pi/2)
  t.SetTranslationPart(gp_Vec(0,y,0))
  loft.AddWire(TopoDS.Wire(BRepBuilderAPI_Transform(wr,t,True).Shape()))
 loft.Build()
 t=gp_Trsf();t.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(1,0,0)),-ANGLE)
 cut=BRepBuilderAPI_Transform(box(-10,-40,-30,80,-RISE,40),t,True).Shape()
 p=sub(loft.Shape(),cut)
 # Ease the rim where the base meets the desk.
 p=edgeRound(p,.48,lambda x,y,z,X,Y,Z:X-x>12 and abs(y*math.cos(ANGLE)-z*math.sin(ANGLE)+RISE)<.0005 and abs(Z-z)<.001)
 # Keep the front shell removable. Its underside is y=-5.80.
 return sub(p,box(-10,-6.15,-12,80,0,.35))
def front_shell():
 s=shell(True)
 # Front view is from negative Z. Window follows LCD active area.
 s=sub(s,rounded(8.62,4,-10,50.82,36,-6,1.25),cyl(2.92,19.177,1.35,-10,-6))
 s=edgeRound(s,.52,lambda x,y,z,X,Y,Z:abs(z+8.4)<.001 and abs(z-Z)<.001 and abs(y-4)<.01 and X-x>30)
 # Recessed decorative groove, screen registration and LED light well
 s=sub(s,sub(rounded(7.12,2.5,-9,52.32,37.5,-8.02,2.75),rounded(7.82,3.2,-10,51.62,36.8,-7.9,2.05)))
 s=join(s,sub(cyl(2.92,19.177,3.15,-6.8,-2.3),cyl(2.92,19.177,2.15,-7,-2)))
 for x,y in screws:s=join(s,cyl(x,y,2.46,-6.8,0))
 for x,y in screws:s=sub(s,cyl(x,y,.825,-6.65,.5))
 # PCB support outside the LCD, left positioning pins 
 for y in [3,37]:
  s=join(s,cyl(3,y,2.13,-6.8,0),cyl(3,y,.76,0,1.15))
 for y,Y in [(-.25,1.50),(38.5,40.25)]:
  s=join(s,box(10,y,-6.8,57.4,Y,0))
 for x,y,X,Y in [(5.35,4,6.5,14),(5.35,26,6.5,36),(59.0,3,60.35,8),(59.0,32,60.35,37)]:
  s=join(s,box(x,y,-6.8,X,Y,-3.95))
 return s
def rear_shell():
 s=shell(False)
 for x,y in screws:
  s=join(s,cyl(x,y,2.46,0,15.2))
  s=sub(s,cyl(x,y,1.20,-1,18),cyl(x,y,2.10,15.9,18))
 for x,y in [(3,3),(3,37),(56.0,3),(56.2,32.4)]:
  s=join(s,cyl(x,y,1.55 if x>50 else 1.93,1.75,15.2))
 # Side switch: 3.2 mm stem in 4.2 bore, shallow finger relief
 def xc(y,z,r,x,X):
  return BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(x,y,z),gp_Dir(1,0,0)),r,X-x).Shape()
 s=join(s,box(-3.1,5.75,.5,-1.25,15.25,10.9))
 s=sub(s,xc(10.513,5.7,4.25,-6,-2.72),xc(10.513,5.7,2.1,-6,0))
 # Rotary encoder base rests behind a locally relieved wall
 slot=edgeRound(box(-6,19.78,3.05,0,33.38,6.15),.62,lambda x,y,z,X,Y,Z:X-x>5)
 s=sub(s,box(-2.86,20.65,.55,0,32.51,4.05),slot)
 s=join(s,funnel(True))
 s=sub(s,funnel(False),rounded(24.44,-.68,8,36.94,6.92,11,2.65))
 for x in [39.95,50.1]:s=join(s,box(x,9.65,13,x+1.75,17.35,15.2))
 for i in range(4):
  y=9.73+i*2.15
  s=sub(s,rounded(42.3,y,14,49.5,y+1.1,18,.53))
 s=sub(s,cyl(8.476,36.66,3.25,14,18))
 for i in [-2,-1,0,1,2]:
  length=4.4 if abs(i)==2 else 7.2 if i else 8.0
  s=sub(s,rounded(44.96-length/2,35.05+i*1.8-.5,14,44.96+length/2,35.05+i*1.8+.5,18,.46))
 for i in range(6):
  x=19.4+i*3.15
  s=sub(s,rounded(x,12.5,14,x+1.55,19.5,18,.74))
 return join(s,basefoot())
def display():
 # 0.20 mm adhesive on the inside lip
 return box(6.9,1.975,-6.6,58.6,38.025,-4.2)
def stl(s,name,rear=False):
 t=gp_Trsf()
 if rear:t.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(1,0,0)),math.pi)
 t.SetTranslationPart(gp_Vec(4.1,48.9 if rear else 14.54,16.8 if rear else 8.4))
 m=BRepBuilderAPI_Transform(s,t,True).Shape()
 BRepMesh_IncrementalMesh(m,.015,False,.12,True).Perform()
 w=StlAPI_Writer();w.ASCIIMode=False
 assert w.Write(m,name)
def savepart(s,name):
 assert len(list(objs(s)))==1 and BRepCheck_Analyzer(s).IsValid(),name
 print(name,bounds(s),flush=True)
 BRepTools.Write_s(s,"Design/"+name+".brep")
 put(s,name+".step")
 if name in ['Front','Rear']:stl(s,name+".stl",name=='Rear')
def ribbon():
 # R2 nominal route, 11.5 mm contact strip. Ends outside connector.
 def bend(r):
  return edgeRound(box(50,14.25,-5.4-(r-2),60.1+r,25.75,2.2+(r-2)),r,lambda x,y,z,X,Y,Z:x>61 and Y-y>10)
 return sub(bend(2.06),bend(1.94),box(45,10,-10,53.15,30,5),box(45,10,-10,58.6,30,-2))


from OCP.TopAbs import TopAbs_FACE
from OCP.BRepOffsetAPI import BRepOffsetAPI_ThruSections
def funnel(outer):
 loft=BRepOffsetAPI_ThruSections(True,True,1e-6)
 sections=[(9.3,30.4,15.6,10.8,3.8),(10.2,30.4,15.6,10.8,3.8),(16.8,28.8,22,14.8,5.5)] if outer else [(10.2,30.4,13.4,8.4,2.6),(16.8,28.8,19,12.2,4.2),(18,28.8,19,12.2,4.2)]
 for z,x,w,h,r in sections:
  s=rounded(x-w/2,3.11-h/2,z,x+w/2,3.11+h/2,z+1,r)
  f=next(f for f in objs(s,TopAbs_FACE) if bounds(f)[5]<z+.01)
  loft.AddWire(BRepTools.OuterWire_s(TopoDS.Face(f)))
 loft.Build()
 return sub(loft.Shape(),box(0,-20,15.6,70,30,22)) if outer else loft.Shape()
def fitted_sensor():
 t=gp_Trsf();t.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,0,1)),math.pi)
 t.SetTranslationPart(gp_Vec(61.398,17.473,0))
 return BRepBuilderAPI_Transform(getstep('SHT40_12x8.step'),t,True).Shape()

if __name__=="__main__":
 out=tempfile.mkdtemp(prefix="build_",dir=Path(__file__).resolve().parent)
 print(out)
 os.chdir(out)
 os.mkdir("Design")
 savepart(front_shell(),"Front")
 savepart(rear_shell(),"Rear")
