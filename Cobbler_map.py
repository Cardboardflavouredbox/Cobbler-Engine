import bpy

def getchildren(obj):
    children = []
    for child in obj.children:
        if child and child.type == 'MESH':
            children.append(child)
        
        children.extend(getchildren(child))
    return children


def write_some_data(context, filepath, use_some_setting):
    print("running write_some_data...")
    
    Map = bpy.data.objects.get("Map")
    
    mapchildren = getchildren(Map)
    
    f = open(filepath, "w", encoding='utf-8')
    
    for child in mapchildren:
        if child.mode != 'OBJECT':
            bpy.ops.object.mode_set(mode='OBJECT')
            
        mesh = child.data

        
        if child.get('IsKillbox'):
            print(f"K",file=f)
            for vert in mesh.vertices:
                vertdata = child.matrix_world @ vert.co
                print(f"D{vertdata.x:.6f},{vertdata.y:.6f},{vertdata.z:.6f}",file = f)
            print(f"E",file=f)
            for face in mesh.polygons:
                print("D"+",".join(str(num) for num in face.vertices),file = f)
            print(f"E",file=f)
        elif child.get('Entity'):
            print(f"E{child.get('Team')} {child.get('Entity')} {child.location.x:.6f},{child.location.y:.6f},{child.location.z:.6f}",file=f)
        elif child.get('SpawnPoint'):
            print(f"S{child.get('Team')} {child.location.x:.6f},{child.location.y:.6f},{child.location.z:.6f}",file=f)
        elif child.get('Hitbox'):
            print(f"H",file=f)
            for vert in mesh.vertices:
                vertdata = child.matrix_world @ vert.co
                
                print(f"D{vertdata.x:.6f},{vertdata.y:.6f},{vertdata.z:.6f}",file = f)
            print(f"E",file=f)
            for face in mesh.polygons:
                print("D"+",".join(str(num) for num in face.vertices),file = f)
            print(f"E",file=f)
        else:
            print(f"V",file=f)
            
            for vert in mesh.vertices:
                vertdata = child.matrix_world @ vert.co
                print(f"D{vertdata.x:.6f},{vertdata.y:.6f},{vertdata.z:.6f}",file = f)
            print(f"E",file=f)
            for face in mesh.polygons:
                print("D0 ",end='',file = f)
                
                s = child.material_slots[face.material_index]
                if s.material and s.material.use_nodes:
                    for n in s.material.node_tree.nodes:
                        if n.type == 'TEX_IMAGE':
                            texture = n.image.name
                            texture = texture[:-4]
                            
                            vector_input = n.inputs.get('Vector')
                            
                            if vector_input and vector_input.is_linked:
                                active_uv_layer = mesh.uv_layers[vector_input.links[0].from_node.uv_map].data
                                
                                uvthing = ""
                                for loop_idx in face.loop_indices:
                                    uv_loop = active_uv_layer[loop_idx]
                                    uvthing += " "+"%.6f" % (uv_loop.uv[0]) + "," + "%.6f" % (uv_loop.uv[1])
                            
                                print("D"+texture+uvthing+" ",end='',file = f)
                
                print("E"+",".join(str(num) for num in face.vertices),file = f)
            print(f"E",file=f)
    print("C Sky",file = f)
    
    f.close()

    return {'FINISHED'}


# ExportHelper is a helper class, defines filename and
# invoke() function which calls the file selector.
from bpy_extras.io_utils import ExportHelper
from bpy.props import StringProperty, BoolProperty, EnumProperty
from bpy.types import Operator


class ExportSomeData(Operator, ExportHelper):
    """This appears in the tooltip of the operator and in the generated docs"""
    bl_idname = "export_test.some_data"  # Important since its how bpy.ops.import_test.some_data is constructed.
    bl_label = "Export Some Data"

    # ExportHelper mix-in class uses this.
    filename_ext = ".map"

    filter_glob: StringProperty(
        default="*.txt",
        options={'HIDDEN'},
        maxlen=255,  # Max internal buffer length, longer would be clamped.
    )

    # List of operator properties, the attributes will be assigned
    # to the class instance from the operator settings before calling.
    use_setting: BoolProperty(
        name="Example Boolean",
        description="Example Tooltip",
        default=True,
    )

    type: EnumProperty(
        name="Example Enum",
        description="Choose between two items",
        items=(
            ('OPT_A', "First Option", "Description one"),
            ('OPT_B', "Second Option", "Description two"),
        ),
        default='OPT_A',
    )

    def execute(self, context):
        return write_some_data(context, self.filepath, self.use_setting)


# Only needed if you want to add into a dynamic menu
def menu_func_export(self, context):
    self.layout.operator(ExportSomeData.bl_idname, text="Text Export Operator")


# Register and add to the "file selector" menu (required to use F3 search "Text Export Operator" for quick access).
def register():
    bpy.utils.register_class(ExportSomeData)
    bpy.types.TOPBAR_MT_file_export.append(menu_func_export)


def unregister():
    bpy.utils.unregister_class(ExportSomeData)
    bpy.types.TOPBAR_MT_file_export.remove(menu_func_export)


if __name__ == "__main__":
    register()

    # Test call.
    bpy.ops.export_test.some_data('INVOKE_DEFAULT')
