"""Blender source for the two local EmberTrial waymarks. Distances in metres."""
from math import cos, sin, tau, pi
from pathlib import Path
import bpy
import bmesh

OUT = Path(__file__).resolve().parents[1] / "Artifacts/M8_02/Polish"
OUT.mkdir(exist_ok=True, parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
palette = {
    "Slate": (.043, .063, .079, 1),
    "Copper": (.44, .193, .042, 1),
    "Edge": (.79, .49, .14, 1),
    "Inlay": (1, .28, .02, 1),
    "Recess": (.008, .013, .018, 1),
}
materials = []
for key, color in palette.items():
    mat = bpy.data.materials.new(key)
    mat.diffuse_color = color
    materials.append(mat)
verts, faces, slots = [], [], []

def face(ids, slot):
    faces.append(ids)
    slots.append(slot)

def loft(rows, slot, closed=False):
    first = len(verts)
    size = len(rows[0])
    for row in rows:
        verts.extend(row)
    for i in range(len(rows) if closed else len(rows)-1):
        a, b = first+i*size, first+((i+1)%len(rows))*size
        for j in range(size):
            k = (j+1)%size
            face((a+j,a+k,b+k,b+j),slot)
    if not closed:
        last=first+size*(len(rows)-1)
        face(list(reversed(range(first, first+size))), slot)
        face(list(range(last,last+size)), slot)

def point(radius, angle, z, x=0, y=0):
    return x+radius*cos(angle), y+radius*sin(angle), z

def post(x, y, profile, slot, count=8, turn=pi/8):
    loft([[point(r,turn+tau*i/count,z,x,y) for i in range(count)] for z,r in profile],slot)

def arc(r,w,z,slot,a=0,b=tau,depth=.006,segments=96):
    whole=(b-a)>=tau-.00001
    steps=max(2,round(segments*(b-a)/tau))
    section=[(r-w/2,z-depth),(r+w/2,z-depth),(r+w/2,z),(r-w/2,z)]
    loft([[point(radius,a+(b-a)*i/steps,h) for radius,h in section]
          for i in range(steps+int(not whole))],slot,whole)

def prism(outline,z,h,slot):
    loft([[(x,y,k) for x,y in outline] for k in (z,z+h)],slot)

def kite(r,a,length,width,z,slot):
    x,y,_=point(r,a,z)
    prism([(x+u*cos(a)-v*sin(a),y+u*sin(a)+v*cos(a)) for u,v in
           [(length,0),(0,width),(-length,0),(0,-width)]],z,.005,slot)

def seal(checkpoint):
    # Radial bevels and dark grooves keep the strokes legible in direct sunlight.
    post(0,0,[(-.165,.95),(-.012,.95),(.007,.93),(.013,.90)],0,64)
    arc(.924,.014,.014,1)
    arc(.815,.151,.017,4)
    arc(.863,.013,.024,2)
    arc(.769,.020,.025,3)
    arc(.735,.016,.022,1)
    for i in range(12):
        a=i*tau/12
        arc(.899,.038,.022,1,a+.025,a+tau/12-.025)
        arc(.821,.020,.025,3,a+.064,a+tau/12-.064)
        kite(.82,a,.063,.047,.024,1)
        kite(.82,a,.044,.026,.030,3)
        for shift in [-2,-1,1,2]:
            kite(.893,a+shift*.067,.020,.008,.028,2)
    if checkpoint:
        for i in range(8):
            a=i*pi/4
            arc(.578,.032,.021,1,a+.08,a+pi/4-.08)
            kite(.547,a,.166,.081,.018,4)
            kite(.547,a,.133,.043,.024,3)
            kite(.35,a,.04,.016,.023,2)
        arc(.45,.011,.021,1)
        arc(.255,.037,.022,1)
        arc(.196,.013,.026,3)
        kite(0,0,.174,.128,.025,3)
        kite(0,0,.108,.075,.032,4)
    else:
        for i in range(4):
            a=i*pi/2
            kite(.985,a,.115,.060,.013,1)
            kite(.985,a,.080,.028,.019,3)
            arc(.691,.013,.022,1,a+.047,a+pi/2-.047)

def crown():
    # Separate origin keeps the crown upright on steep ground.
    y=0.0
    post(0,y,[(-.235,.235),(.058,.235),(.108,.191),(.167,.191),(.207,.15)],0)
    for z,r,slot in [(.075,.222,1),(.139,.195,2),(.199,.17,1),(.253,.154,3)]:
        post(0,y,[(z-.014,r),(z+.012,r)],slot)
    post(0,y,[(.17,.15),(.282,.15),(.32,.114),(.495,.091),(.53,.104)],0)
    post(0,y,[(.353,.12),(.404,.115)],4)
    post(0,y,[(.47,.123),(.53,.142),(.555,.131)],1)
    post(0,y,[(.545,.11),(.569,.11)],3)
    for side in (-1,1):
        rows=[]
        for z,dx,xsize,ysize in [(.146,.137,.049,.066),(.34,.169,.051,.067),
                                (.55,.21,.038,.056),(.883,.24,.031,.051),(1.19,.196,.003,.005)]:
            rows.append([(side*dx+sx*xsize,y+sy*ysize,z) for sx,sy in
                         [(1,.6),(.58,1),(-.58,1),(-1,.6),(-1,-.6),(-.58,-1),(.58,-1),(1,-.6)]])
        loft(rows,1)
    # Two nested, open rhombi frame a hovering octahedral coal.
    for radius,width,slot in [(.204,.014,2),(.164,.008,3)]:
        rows=[]
        for i in range(4):
            a=pi/2*i
            rows.append([((radius+d)*cos(a),y+dy,.855+1.37*(radius+d)*sin(a))
                         for d,dy in [(-width,-width),(width,-width),(width,width),(-width,width)]])
        loft(rows,slot,True)
    post(0,y,[(.685,.003),(.827,.075),(.873,.075),(1.035,.003)],3,6,0)
    post(0,y,[(.835,.082),(.867,.082)],2,6,0)

def export(name):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    for mat in materials: mesh.materials.append(mat)
    for f,slot in zip(mesh.polygons,slots): f.material_index=slot
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(island_margin=.003)
    bpy.ops.object.mode_set(mode='OBJECT')
    mesh.calc_loop_triangles()
    print(name, len(mesh.loop_triangles), "triangles")
    bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,object_types={'MESH'},
        axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',
        mesh_smooth_type='FACE',use_triangles=True,bake_anim=False)
    verts.clear()
    faces.clear()
    slots.clear()
    return obj

seal(False)
altar=export("SM_ET_AltarHalo")
seal(True)
stone=export("SM_ET_Waystone")
crown()
beacon=export("SM_ET_WaystoneCrown")
beacon.location=(1.35,.994,0)
altar.location.x=-1.35
stone.location.x=1.35
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'Waymarks.blend'),compress=True)
