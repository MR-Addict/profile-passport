"""CAEL desktop enclosure. Millimetres. Python 3.12, see requirements.txt.
Design frame is as seen from the FRONT: +X right, +Y up the display, +Z into case.
Mirror X on export for right-handed real-world coordinates. Rear frame (x,u,v)
has u vertical from the table, v horizontal from the front foot toward the rear.
"""
from math import sin, cos, tan, radians, pi
from pathlib import Path
import zipfile
import numpy as np
import trimesh as tm
from manifold3d import Manifold as M, CrossSection as CS, OpType
ROOT = Path(__file__).resolve().parents[2]
W,H,D,ANGLE = 88.,110.,58.,12.
WALL,FACE,LID = 2.8,2.4,3.
R = 8.
BW,BH,BT = 60.,95.,8.5
CX,CY,GAP = 3.5,55.,0.4
SCREEN = (0.,69.3,33.2,43.6,3.8)
LED,MIC = (-22.3,63.4),(22.7,69.2)
USB_Y = 54.
KEY_Y = [83.7,69.,54.]
KEY_Z = FACE+BT/2
STANDOFF = .90  # pusher tip distance from nominal body edge
PORT_W,PORT_H,PITCH_MIN,PITCH_MAX = 14.,7.6,20.,26.
PORT_Y = 16.
PILOT = 2.65
a=radians(ANGLE)
s,c,t=sin(a),cos(a),tan(a)
SEAM=D-LID
LH=(H-s*SEAM)/c
BOSSES=[(x,y) for x in (-38.4,38.4) for y in (11.,92.)]
def union(parts):
    return M.batch_boolean(parts,OpType.Add)
def cut(body,holes):
    return M.batch_boolean([body,*holes],OpType.Subtract)
def box(x,y,z,w,h,d):
    return M.cube((w,h,d),True).translate((x,y,z))
def ring(x,y,z,w,h,r,n=12):
    pts=[]
    for i,(dx,dy) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        for j in range(n+1):
            b=(i+j/n)*pi/2
            pts.append((x+dx*(w/2-r)+r*cos(b),y+dy*(h/2-r)+r*sin(b),z))
    return pts
def rr(x,y,z0,z1,w,h,r):
    return M.hull_points(ring(x,y,z0,w,h,r)+ring(x,y,z1,w,h,r))
def loft(x,y,z0,z1,w0,h0,r0,w1,h1,r1):
    return M.hull_points(ring(x,y,z0,w0,h0,r0)+ring(x,y,z1,w1,h1,r1))
def tri_x(x0,x1,pts):
    return M.hull_points([(x,y,z) for x in (x0,x1) for y,z in pts])
def tri_y(y0,y1,pts):
    return M.hull_points([(x,y,z) for y in (y0,y1) for x,z in pts])
def cyl(x,y,z0,z1,r):
    return M.cylinder(z1-z0,r,r,48).translate((x,y,z0))
def rear(part):
    return part.rotate((-ANGLE,0,0))
def world(part):
    return part.rotate((ANGLE,0,0))
def wedge(inner=False):
    # Convex loft. The lower edge follows the table and the front has a printable bevel.
    b=WALL if inner else 0
    points=[]
    for z,bevel in ([(FACE,0),(66,0)] if inner else [(0,1.45),(1.45,0),(66,0)]):
        lo=z*t+(b-.5 if inner else 0)/c+bevel
        hi=H-b-bevel
        points+=ring(0,(hi+lo)/2,z,W-2*(b+bevel),hi-lo,R-b-bevel)
    return M.hull_points(points).trim_by_plane((0,-s,-c),-SEAM)
def panel_holes(u):
    holes=[rr(0,u,-1,LID+1,PORT_W,PORT_H,2.1)]
    for sign in [-1,1]:
        holes.append(rr(sign*(PITCH_MIN+PITCH_MAX)/4,u,-1,LID+1,
                        3.6+(PITCH_MAX-PITCH_MIN)/2,3.6,1.79))
    return holes
def side_part(side,y,start,end,h,w,r):
    # Z extrusion turned to point from centre to the selected side.
    return rr(0,0,start,end,w,h,r).rotate((0,90*side,0)).translate((0,y,KEY_Z))
def button(side,y):
    edge=BW/2+side*CX
    stop=W/2-5.4
    outer=W/2+1.65
    cap=side_part(side,y,stop-.15,outer,9.6,5.,2.2)
    flange=side_part(side,y,stop-1.6,stop,12.,7.5,1.7)
    pin=side_part(side,y,edge+STANDOFF,stop-1.4,6.,2.9,1.25)
    return cap+flange+pin
def plane_mark():
    # Debossed paper airplane and dotted trail. Fill the shallow grooves with paint.
    lines=[(-28,19,-13,26),(-13,26,-17,14),(-17,14,-22,18),(-22,18,-28,19),
           (-22,18,-13,26),(-25,14,-23,15.6),(-29,11,-27.5,12.1)]
    return union([(cyl(x,y,-.2,.6,.72)+cyl(u,v,-.2,.6,.72)).hull()
                  for x,y,u,v in lines])
def make_body():
    outer=wedge()
    skin=outer-wedge(True)
    reinforcements=[]
    holes=[]
    for x,u in BOSSES:
        post=rear(cyl(x,u,0,SEAM+1,4.25))
        reinforcements.append(post)
        holes.append(rear(cyl(x,u,SEAM-13,SEAM+1,PILOT/2)))
    # Key guides and floating plungers. Their flanges remain inside the case.
    for sign,ys in [(-1,KEY_Y[:1]),(1,KEY_Y)]:
        for y in ys:
            reinforcements.append(box(sign*(W/2-2.7),y,6.9,5.4,14.8,10.4))
            holes.append(side_part(sign,y,W/2-7,W/2+1,10.3,5.7,2.35))
    # Stops engage only straight sections, and clear the downward USB plug.
    # Rear entry edges get a lead-in chamfer for blind-mate badge insertion.
    z_clear,z_entry=8.8,11.3
    for sign in [-1,1]:
        ys=CY+sign*(BH/2+GAP+1.25)
        inner_y=ys-sign*2.5/2
        stop=box(CX,ys,6.55,44,2.5,8.7)
        lead=tri_x(CX-22.5,CX+22.5,
                   [(inner_y,z_clear),(inner_y+sign*1.5,z_entry),(inner_y-sign*.6,z_entry)])
        for y in (18.5,94.8):
            xs=CX+sign*(BW/2+GAP+1.05)
            inner_x=xs-sign*2.1/2
            side_stop=box(xs,y,6.55,2.1,6,8.7)
            side_lead=tri_y(y-3.5,y+3.5,
                            [(inner_x,z_clear),(inner_x+sign*1.5,z_entry),(inner_x-sign*.6,z_entry)])
            reinforcements.append(cut(side_stop,[side_lead]))
        reinforcements.append(cut(stop,[lead]))
    # Slim internal USB-C plug guide rib in the lower-left cavity.
    reinforcements.append(rr(-40.3,32.,3.8,6.2,3.4,17.,1.4))
    skin=skin+(union(reinforcements)^outer)
    x,y,w,h,r=SCREEN
    holes+=[M.hull_points(ring(x,y,-.1,w+2.4,h+2.4,r+1.2)+ring(x,y,1.1,w,h,r)),
            rr(x,y,.99,FACE+1,w,h,r),cyl(*MIC,-1,4,1.65),
            # Stepped LED aperture: 4.6x3.8 outer window plus 1.95 mm seat for 1.75 mm light-pipe.
            rr(*LED,-1,.9,4.6,3.8,1.55),cyl(*LED,.9,4,.975),plane_mark()]
    for i in range(-2,3):
        slot=rr(0,0,-1,4,10.,1.85,.91)
        holes.append(slot.rotate((0,0,42)).translate((25,22+i*3.9,0)))
    # Tapered acoustic scoop behind the five speaker slots, kept inside the front wall.
    holes.append(loft(25,22,1.0,FACE,10.2,24.4,2.4,14.6,28.2,4.2))
    return cut(skin,holes)
def make_cover():
    # u is height. Build local cover with inside at z=0, outside at z=LID.
    panel=M.hull_points(ring(0,LH/2,0,W,LH,R)+ring(0,LH/2,LID-.85,W,LH,R)
                      +ring(0,LH/2,LID,W-1.7,LH-1.7,R-.85))
    holes=panel_holes(PORT_Y)
    for x,u in BOSSES:
        holes.append(cyl(x,u,-1,LID+1,1.75))
    panel=rear(cut(panel,holes).translate((0,0,SEAM)))
    # Rails printed from lid, with 1.1 mm for compressible foam against the badge.
    pads=[]
    for x in (-15.,22.):
        for u in (29.,79.):
            rail=rear(rr(x,u,0,SEAM+.25,13.,4.4,1.7))
            pads.append(rail.trim_by_plane((0,0,1),FACE+BT+1.1))
    return union([panel,*pads])
def coupon():
    return cut(rr(0,0,0,LID,40,17,3),panel_holes(0))

def physical(m):
    return m.mirror((1,0,0))
def on_bed(m):
    x0,y0,z0,x1,y1,z1=m.bounding_box()
    return m.translate((-(x0+x1)/2,-(y0+y1)/2,-z0))
def mesh(m):
    data=m.to_mesh()
    return tm.Trimesh(data.vert_properties[:,:3],data.tri_verts)
def parts():
    return {'01_shell':make_body(),'02_rear':make_cover(),
            '03_power':button(-1,KEY_Y[0]),**{f'04_key_{i+1}':button(1,y) for i,y in enumerate(KEY_Y)}}
def fit_frame(shell):
    # Same functional boundaries as the body; save material in the two unused areas.
    return cut(shell.trim_by_plane((0,0,-1),-12.6),
               [rr(-4,30,-1,3,43,26,3),rr(0,97,-1,3,45,6,2)])
def orientations(p):
    return {'01_shell':physical(p['01_shell']),
            '02_rear':physical(world(p['02_rear'])).rotate((180,0,0)),
            '03_power':physical(p['03_power']).rotate((0,90,0)),
            '04_key':physical(p['04_key_1']).rotate((0,-90,0)),
            'test_front':physical(fit_frame(p['01_shell'])),
            'test_usb':coupon()}
def print3mf(objs,filename):
    # Plain 3MF Core, no printer profiles, six separately selectable objects.
    content='''<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>'''
    rel='''<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>'''
    out=['<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02"><resources>']
    for i,(name,m) in enumerate(objs.items(),1):
        out.append(f'<object id="{i}" name="{name}" type="model"><mesh><vertices>')
        out.extend(f'<vertex x="{x:.7f}" y="{y:.7f}" z="{z:.7f}"/>' for x,y,z in m.vertices)
        out.append('</vertices><triangles>')
        out.extend(f'<triangle v1="{x}" v2="{y}" v3="{z}"/>' for x,y,z in m.faces)
        out.append('</triangles></mesh></object>')
    out.append('</resources><build>')
    for i,(idx,x,y) in enumerate([(1,48,60),(2,142,60),(3,55,128),(4,80,128),(4,105,128),(4,130,128)]):
        out.append(f'<item objectid="{idx}" transform="1 0 0 0 1 0 0 0 1 {x} {y} 0"/>')
    out.append('</build></model>')
    with zipfile.ZipFile(filename,'w',zipfile.ZIP_DEFLATED) as f:
        for file,contents in [('[Content_Types].xml',content),('_rels/.rels',rel),('3D/3dmodel.model',''.join(out))]:
            f.writestr(file,'<?xml version="1.0" encoding="UTF-8"?>'+contents)
def validate(p):
    from itertools import combinations
    badge=rr(CX,CY,FACE,FACE+BT,BW,BH,7)
    plug=box(CX-BW/2-7,USB_Y,KEY_Z,14,20,7.8)
    socket=rear(box(0,PORT_Y,SEAM-16,34,14,32))
    def check(a,b,name):
        overlap=(a^b).volume()
        if overlap>1e-5: raise ValueError(f'{name}: overlap {overlap:.6f} mm³')
    for (n,m),(k,l) in combinations({**p,'badge':badge,'male':plug,'socket':socket}.items(),2):
        check(m,l,n+' vs '+k)
    for k,m in list(p.items())[2:]:
        sign=1 if k=='03_power' else -1
        # At 0.7 travel the tip remains 0.2 mm away from a bare case edge.
        for x in (0.25,0.5,0.7):
            check(m.translate((sign*x,0,0)),p['01_shell']+badge,k+' travel')
    # Additional clearance check with assumed 0.5 mm proud native side keys.
    badge += union([side_part(side,y,BW/2+side*CX-.5,BW/2+side*CX+.5,10,2.6,1.2)
                    for side,ys in [(1,KEY_Y),(-1,KEY_Y[:1])] for y in ys])
    fixed=union([p['01_shell'],*list(p.values())[2:]])
    for z in np.arange(0,60.1,.5):
        # Move parallel to desk, then normal to the face for the final 10 mm.
        check((badge+plug).translate((0,max(0,(z-10)*t),z)),fixed,f'load {z}')
    for z in range(0,45,2):
        check((p['02_rear']+socket).translate((0,z*s,z*c)),fixed+badge+plug,'cover')
    for x,u in BOSSES:
        check(rear(cyl(x,u,SEAM-11,D+2,1.29)),p['01_shell']+p['02_rear'],'pilot axis')
    cg=mesh(world(union(list(p.values())))).center_mass
    assert abs(cg[0])<36 and 3<cg[2]<55
    return cg
def main():
    out=ROOT/'out'/'enclosure'
    dest=out/'stl'
    dest.mkdir(parents=True,exist_ok=True)
    p=parts()
    cg=validate(p)
    print('Uniform solid centre, front edge reference, mm',cg)
    objs={}
    for k,m in orientations(p).items():
        assert len(m.decompose())==1
        obj=mesh(on_bed(m))
        file=dest/(k+'.stl')
        obj.export(file)
        obj=tm.load_mesh(file)
        assert obj.is_watertight and obj.is_winding_consistent and obj.is_volume
        assert obj.area_faces.min()>1e-8 and abs(obj.bounds[0,2])<.0001
        print(k, obj.extents.round(2),len(obj.faces),'triangles',round(obj.volume/1000,2),'cm³')
        if not k.startswith('test'): objs[k]=obj
    print3mf(objs,out/'CAEL-print.3mf')
if __name__=='__main__':
    main()
