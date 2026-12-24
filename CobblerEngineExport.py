import bpy
from mathutils import Matrix
import os


def get_base_color_texture_name(material):
    texture = ""

    if not material or not material.use_nodes:
        return None

    principled = next(
        (node for node in material.node_tree.nodes if node.type == "BSDF_PRINCIPLED"),
        None,
    )
    if not principled:
        return None

    # Check if the Base Color input has a connection
    base_color_input = principled.inputs.get("Base Color")
    if not base_color_input or not base_color_input.is_linked:
        return None

    from_node = base_color_input.links[0].from_node

    if from_node.type == "TEX_IMAGE" and from_node.image:
        texture += from_node.image.name

    roughness_input = principled.inputs.get("Roughness")
    if roughness_input and roughness_input.is_linked:

        from_node = roughness_input.links[0].from_node

        if from_node.type == "TEX_IMAGE" and from_node.image:
            texture += " " + from_node.image.name

    return texture


def actionset(action):
    for ob in bpy.data.objects:
        if not ob.animation_data:
            continue

        # Set the active action
        ob.animation_data.action = action


def write_some_data(context, filepath):
    print("running write_some_data...")
    f = open(filepath, "w", encoding="utf-8")

    scene = bpy.context.scene
    selected_objects = bpy.data.objects

    for obj in selected_objects:
        if obj and obj.type == "ARMATURE":
            obj.data.pose_position = "POSE"

            for pbone in obj.pose.bones:
                pbone.matrix_basis = Matrix.Identity(4)

            bpy.context.view_layer.update()

    bpy.context.view_layer.update()

    for obj in selected_objects:
        if obj and obj.library is None:
            matrix_world = obj.matrix_world
            if obj.override_library:
                if obj.type == "ARMATURE":
                    bones = obj.data.bones
                    pos = obj.location
                    for bone in bones:
                        global_quat = (1, 0, 0, 0)
                        p_bone = obj.pose.bones.get(bone.name)
                        head = matrix_world @ bone.head_local
                        tail = matrix_world @ bone.tail_local
                        parentname = "null"
                        if bone.parent:
                            parentname = bone.parent.name
                        elif obj.parent and obj.parent_type == "BONE":
                            parentname = obj.parent_bone
                        elif p_bone and p_bone.constraints:
                            for constraint in p_bone.constraints:
                                parentname = constraint.subtarget

                        axis, roll_radians = p_bone.bone.AxisRollFromMatrix(
                            p_bone.matrix.to_3x3()
                        )

                        scale = obj.scale.copy()

                        if obj.parent:
                            for i in range(3):
                                scale[i] *= obj.parent.scale[i]

                        f.write(
                            f"SB {bone.name} {roll_radians:f}/{head[0]:f} {head[1]:f} {head[2]:f}/{tail[0]:f} {tail[1]:f} {tail[2]:f}/"
                        )

                        rest_mat = matrix_world @ bone.matrix_local

                        cols = []
                        for col in range(4):
                            vals = " ".join(
                                f"{rest_mat[row][col]:.6f}" for row in range(4)
                            )
                            cols.append(f"{vals}")
                        body = "/".join(cols)
                        f.write(f"{body}")

                        f.write(f" {parentname}\n")
            else:
                if obj.type == "ARMATURE":
                    bones = obj.data.bones
                    pos = obj.location
                    for bone in bones:
                        p_bone = obj.pose.bones.get(bone.name)
                        head = matrix_world @ bone.head_local
                        tail = matrix_world @ bone.tail_local
                        parentname = "null"
                        if bone.parent:
                            parentname = bone.parent.name
                        elif obj.parent and obj.parent_type == "BONE":
                            parentname = obj.parent_bone
                        elif p_bone and p_bone.constraints:
                            for constraint in p_bone.constraints:
                                parentname = constraint.subtarget

                        axis, roll_radians = p_bone.bone.AxisRollFromMatrix(
                            p_bone.matrix.to_3x3()
                        )

                        f.write(
                            f"SB {bone.name} {roll_radians:f}/{head[0]:f} {head[1]:f} {head[2]:f}/{tail[0]:f} {tail[1]:f} {tail[2]:f}/"
                        )

                        rest_mat = matrix_world @ bone.matrix_local

                        cols = []
                        for col in range(4):
                            vals = " ".join(
                                f"{rest_mat[row][col]:.6f}" for row in range(4)
                            )
                            cols.append(f"{vals}")
                        body = "/".join(cols)
                        f.write(f"{body}")

                        f.write(f" {parentname}\n")
                elif obj.type == "MESH" and not obj.get("Exclude"):
                    active_uv_layer = obj.data.uv_layers.active.data

                    vgroup_names = {g.index: g.name for g in obj.vertex_groups}

                    if obj.get("IsHitbox"):
                        f.write(f"H ")

                        if obj.constraints:
                            for constraint in obj.constraints:
                                parentname = constraint.subtarget
                                f.write(f"{parentname}\n")

                        for vert in obj.data.vertices:
                            world_coord = matrix_world @ vert.co
                            f.write(
                                f"HP {world_coord[0]:f} {world_coord[1]:f} {world_coord[2]:f}"
                            )
                            f.write(f"\n")
                        for face in obj.data.polygons:
                            vertices = list(face.vertices)
                            normal = face.normal

                            f.write(f"HF {vertices[0]} {vertices[1]} {vertices[2]}\n")
                    else:
                        f.write(f"O {obj.name}\n")

                        for s in obj.material_slots:
                            if s.material and s.material.use_nodes:
                                tempstr = get_base_color_texture_name(s.material)
                                f.write(f"T {tempstr}\n")

                        for vert in obj.data.vertices:
                            # Convert local coordinate to world coordinate
                            world_coord = matrix_world @ vert.co

                            # Format and save data: Index, X, Y, Z
                            f.write(
                                f"P {world_coord[0]:f} {world_coord[1]:f} {world_coord[2]:f}"
                            )
                            for g in vert.groups:
                                group_name = vgroup_names.get(g.group, "Unknown Group")
                                if g.weight > 0:
                                    f.write(f" {group_name} {g.weight:.4f}")
                            f.write(f"\n")
                        for face in obj.data.polygons:
                            # Convert local coordinate to world coordinate
                            vertices = list(face.vertices)
                            vertsize = len(vertices)
                            normal = face.normal

                            f.write(f"F {vertsize}")

                            for vert in vertices:
                                f.write(f" {vert}")

                            # Format and save data: Index, X, Y, Z
                            f.write(f"/{normal[0]:f} {normal[1]:f} {normal[2]:f}")

                            for loop_idx in face.loop_indices:
                                uv_loop = active_uv_layer[loop_idx]
                                f.write(f"/{uv_loop.uv[0]:f} {uv_loop.uv[1]:f}")
                            f.write(f"\n")
    f.close()

    return {"FINISHED"}


# ExportHelper is a helper class, defines filename and
# invoke() function which calls the file selector.
from bpy_extras.io_utils import ExportHelper
from bpy.props import StringProperty, BoolProperty, EnumProperty
from bpy.types import Operator


class ExportSomeData(Operator, ExportHelper):
    """Cobbler Engine thing"""

    bl_idname = "export_test.some_data"  # important since its how bpy.ops.import_test.some_data is constructed
    bl_label = "Export Some Data"

    # ExportHelper mix-in class uses this.
    filename_ext = ".cbm"

    filter_glob: StringProperty(
        default="*.txt",
        options={"HIDDEN"},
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
            ("OPT_A", "First Option", "Description one"),
            ("OPT_B", "Second Option", "Description two"),
        ),
        default="OPT_A",
    )

    def execute(self, context):
        return write_some_data(context, self.filepath)


# Only needed if you want to add into a dynamic menu
def menu_func_export(self, context):
    self.layout.operator(ExportSomeData.bl_idname, text="Cobbler Engine .cbm file")


# Register and add to the "file selector" menu (required to use F3 search "Text Export Operator" for quick access).
def register():
    bpy.utils.register_class(ExportSomeData)
    bpy.types.TOPBAR_MT_file_export.append(menu_func_export)


def unregister():
    bpy.utils.unregister_class(ExportSomeData)
    bpy.types.TOPBAR_MT_file_export.remove(menu_func_export)


if __name__ == "__main__":
    register()

    # test call
    bpy.ops.export_test.some_data("INVOKE_DEFAULT")
