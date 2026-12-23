"""CO2 scale, millimetres. Run with CadQuery 2.7.0 in a writable folder."""
import cadquery as c
from collections import Counter
import struct
R=72.5
barL,barW,barH=75.15,12.75,12.75
pitch,inner=10.3,44
offset=(inner+pitch)/2
plate,boss=8,4
bore,head,depth=4.8,9.4,5.4
gap=2.15
topZ=2*(plate+boss)+barH
wallH=topZ-plate-gap
hxL,hxW=33.75,20.45
xiaoW,xiaoL=17.7,21
def box(x,y,z,l,w,h):
    return c.Workplane('XY',origin=(x,y,z)).box(l,w,h,centered=(True,True,False))
def disk(r,z,h):
    return c.Workplane('XY',origin=(0,0,z)).circle(r).extrude(h)
def mount(part,x):
    part=part.union(box(x,0,plate,19,12,boss).edges('|Z').fillet(1))
    for dx in [-pitch/2,pitch/2]:
        for dia,h in [(head,depth),(bore,plate+boss+1)]:
            part=part.cut(disk(dia/2,-1,h+1).translate((x+dx,0,0)))
    return part
test=mount(box(0,0,0,24,17,plate).edges('|Z').fillet(2),0)
base=disk(R,0,wallH).edges('<Z').chamfer(1.2).cut(disk(R-2.8,plate,wallH))
base=mount(base,-offset)
# USB access slot, open at the top, with a flat cable entry
base=base.cut(box(0,70,plate,18,16,wallH))
# Raised insulated adhesive lands and side guides. Ends open for leads.
def cradle(part,x,y,l,w,alongY):
    part=part.union(box(x,y,plate,l-5,w-5,2))
    for s in [-1,1]:
        if alongY:
            rail=box(x+s*(l/2+1.35),y,plate,1.8,w-6,4)
        else:
            rail=box(x,y+s*(w/2+1.35),plate,l-6,1.8,4)
        part=part.union(rail)
    return part
base=cradle(base,0,57,xiaoW,xiaoL,True)
base=cradle(base,-22,32,hxL,hxW,False)
# tie points for the USB lead or harness
for x in [-19,19]:
    base=base.union(box(x,52,plate,5,5,5).edges('|Z').fillet(1))
# Rev 5. Deck is printed upright with its thin annular locating rail.
# The 4 mm spacer is now removable to keep both printed faces flat.
rimID,rimHeight,rimWidth=120,10,4
assert rimID/2+rimWidth<R-2
lid=disk(R,0,plate).edges('>Z').fillet(1.4).edges('<Z').chamfer(.5)
rail=disk(rimID/2+rimWidth,plate,rimHeight).cut(disk(rimID/2,plate-1,rimHeight+2)).edges('>Z').fillet(1.4)
lid=lid.union(rail)
spacer=box(0,0,0,19,12,boss).edges('|Z').fillet(1)
for dx in [-pitch/2,pitch/2]:
    hole=disk(bore/2,-1,plate+boss+2).translate((dx,0,0))
    spacer=spacer.cut(hole)
    lid=lid.cut(hole.translate((offset,0,0))).cut(disk(head/2,plate-depth,depth+1).translate((offset+dx,0,0)))
# Flat adhesive lands enclosed by narrow recessed locating grooves.
padDiameter,padHeight=13,4
pitchFeet=79
landR=padDiameter/2+0.7
markR=landR+1.3
markDepth=.6
xy=[(i*pitchFeet/2,j*pitchFeet/2) for i in (-1,1) for j in (-1,1)]
pads=[]
for x,y in xy:
    assert (x*x+y*y)**.5+markR < R-1.2
    mark=c.Workplane('XY',origin=(x,y,-1)).circle(markR).circle(landR).extrude(1+markDepth)
    base=base.cut(mark)
    pads.append(disk(padDiameter/2,-padHeight,padHeight).translate((x,y,0)))
    # Ensure the entire adhesive face sits on solid, flat PETG.
    contact=disk(padDiameter/2,0,.2).translate((x,y,0))
    assert abs(base.val().intersect(contact.val()).Volume()-contact.val().Volume()) < 1e-4
def save(p,name):
    assert p.val().isValid() and len(p.solids().vals())==1
    p.val().exportStep(name+'.step')
    p.val().exportStl(name+'.stl',tolerance=.025,angularTolerance=.075,relative=False)
    edges=Counter()
    with open(name+'.stl','rb') as f:
        f.seek(84)
        for t in struct.iter_unpack('<12fH',f.read()):
            a,b,d=t[3:6],t[6:9],t[9:12]
            edges.update([(a,b),(b,d),(d,a)])
    assert all(i!=j and v==edges[j,i]==1 for (i,j),v in edges.items())
    print(name, 'watertight', len(edges)//3, 'triangles')
for i,p in enumerate([test,base,lid,spacer]):
    save(p,['00-Fit','01-Base-Stopper','02-RimDeck','03-UpperSpacer'][i])
up=lid.translate((0,0,topZ-plate))
bar=box(0,0,plate+boss,barL,barW,barH)
for x in (-offset,offset):
    for dx in (-pitch/2,pitch/2):
        bar=bar.cut(disk(1.65,0,50).translate((x+dx,0,0)))
parts=[base,up,bar,box(-22,32,plate+3,hxL,hxW,2.5),box(0,57,plate+3,xiaoW,xiaoL,4.6),spacer.translate((offset,0,topZ-plate-boss))]
asm=c.Assembly()
for i,(p,name,col) in enumerate(zip(parts,['Base','Deck','CellEnvelope','HX711Envelope','XIAOEnvelope','UpperSpacer'],['slategray','lightsteelblue','gray','seagreen','black','steelblue'])):
    for q in parts[:i]:
        assert p.val().intersect(q.val()).Volume()<1e-5
    asm.add(p,name=name,color=c.Color(col))
for i,pad in enumerate(pads):
    assert base.val().intersect(pad.val()).Volume()<1e-5
    asm.add(pad,name='FlatStopper'+str(i+1),color=c.Color(.75,.85,.9,.65))
asm.export('Assembly.step')
print('No nominal solid overlaps. Height',topZ+rimHeight+padHeight,'gap',gap)

# Check nominal cylinder envelope and assembled stack.
foot=disk(55,topZ,15)
assert up.val().intersect(foot.val()).Volume()<1e-5
assert abs(c.importers.importStep('02-RimDeck.step').val().Volume()-lid.val().Volume()) < .01
def zs(name,zoff=0):
    with open(name+'.stl','rb') as f:
        f.seek(84)
        z=[t[k]+zoff for t in struct.iter_unpack('<12fH',f.read()) for k in (5,8,11)]
    return min(z),max(z)
a,b=zs('01-Base-Stopper')
d,e=zs('02-RimDeck',topZ-plate)
s,t=zs('03-UpperSpacer',topZ-plate-boss)
print('Mesh extents (mm)',a,b,d,e,s,t)
assert abs(d-b-gap)<1e-4 and abs(t-d)<1e-4 and abs(s-(plate+boss+barH))<1e-4

assert abs(c.importers.importStep("01-Base-Stopper.step").val().Volume()-base.val().Volume())<.01
