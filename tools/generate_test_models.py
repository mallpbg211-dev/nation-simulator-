#!/usr/bin/env python3
"""Generate humanoid skeletal models (.glb and .iqm) with 'idle' and 'walk' animations
for NATION SIMULATOR (raylib 5.5, Android OpenGL ES 2.0).

Includes:
- assets/test_models/humanoid_test.glb
- assets/test_models/humanoid_test.iqm (fixed: includes IQM_COLOR vertex array + named material)
- assets/models/president.glb (dark suit, white shirt, red tie, skin, hair)
- assets/models/npc.glb (bright light-toned outfit ready for bright per-NPC tinting)

No external Python packages required (standard library only).
License of generated assets: CC0-1.0 (original procedural geometry).
"""

import json
import math
import os
import struct
from typing import Dict, List, Tuple


# ---------------------------------------------------------------------------
# 12-bone humanoid skeleton: (name, parent_index, local_translation)
# Forward direction of character mesh is -Z (matches yaw=0 -> -Z in PlayerController).
# ---------------------------------------------------------------------------
BONES: List[Tuple[str, int, Tuple[float, float, float]]] = [
    ("hips", -1, (0.0, 0.95, 0.0)),
    ("spine", 0, (0.0, 0.20, 0.0)),
    ("chest", 1, (0.0, 0.24, 0.0)),
    ("head", 2, (0.0, 0.28, 0.0)),
    ("upper_arm_l", 2, (-0.24, 0.14, 0.0)),
    ("forearm_l", 4, (0.0, -0.26, 0.0)),
    ("upper_arm_r", 2, (0.24, 0.14, 0.0)),
    ("forearm_r", 6, (0.0, -0.26, 0.0)),
    ("thigh_l", 0, (-0.11, -0.05, 0.0)),
    ("shin_l", 8, (0.0, -0.44, 0.0)),
    ("thigh_r", 0, (0.11, -0.05, 0.0)),
    ("shin_r", 10, (0.0, -0.44, 0.0)),
]

# Base limb boxes: (bone_index, min_local, max_local, part_tag)
BoxSpec = Tuple[int, Tuple[float, float, float], Tuple[float, float, float], str]

BASE_LIMB_BOXES: List[BoxSpec] = [
    (0, (-0.15, -0.08, -0.10), (0.15, 0.12, 0.10), "trousers"),   # hips / pelvis
    (1, (-0.14, -0.02, -0.09), (0.14, 0.22, 0.09), "jacket"),     # spine
    (2, (-0.18, -0.02, -0.11), (0.18, 0.24, 0.11), "jacket"),     # chest
    (3, (-0.11, 0.00, -0.11), (0.11, 0.22, 0.11), "skin"),        # head
    (4, (-0.06, -0.25, -0.06), (0.06, 0.03, 0.06), "jacket"),     # upper_arm_l
    (5, (-0.05, -0.20, -0.05), (0.05, 0.02, 0.05), "jacket"),     # forearm_l
    (6, (-0.06, -0.25, -0.06), (0.06, 0.03, 0.06), "jacket"),     # upper_arm_r
    (7, (-0.05, -0.20, -0.05), (0.05, 0.02, 0.05), "jacket"),     # forearm_r
    (8, (-0.07, -0.42, -0.07), (0.07, 0.02, 0.07), "trousers"),   # thigh_l
    (9, (-0.06, -0.40, -0.07), (0.06, 0.02, 0.07), "trousers"),   # shin_l
    (10, (-0.07, -0.42, -0.07), (0.07, 0.02, 0.07), "trousers"),  # thigh_r
    (11, (-0.06, -0.40, -0.07), (0.06, 0.02, 0.07), "trousers"),  # shin_r
]

# Extra detail boxes for readable silhouette (hair, hands, shoes, shirt V, tie)
DETAIL_BOXES: List[BoxSpec] = [
    (3, (-0.115, 0.18, -0.115), (0.115, 0.25, 0.115), "hair"),    # hair top
    (3, (-0.115, 0.07, 0.06), (0.115, 0.21, 0.118), "hair"),      # hair back (+Z)
    (5, (-0.045, -0.27, -0.045), (0.045, -0.20, 0.045), "skin"),  # left hand
    (7, (-0.045, -0.27, -0.045), (0.045, -0.20, 0.045), "skin"),  # right hand
    (9, (-0.065, -0.46, -0.11), (0.065, -0.40, 0.07), "shoes"),   # left shoe (-Z forward)
    (11, (-0.065, -0.46, -0.11), (0.065, -0.40, 0.07), "shoes"),  # right shoe (-Z forward)
    (2, (-0.065, 0.04, -0.118), (0.065, 0.23, -0.105), "shirt"),  # white shirt bib (-Z)
    (2, (-0.022, 0.01, -0.124), (0.022, 0.21, -0.113), "tie"),    # tie (-Z)
    (1, (-0.022, 0.12, -0.102), (0.022, 0.22, -0.090), "tie"),    # lower tie tip (-Z)
]


def part_color(style: str, part: str) -> Tuple[int, int, int, int]:
    if style == "test":
        return (225, 234, 246, 255)
    if style == "president":
        palette = {
            "jacket": (34, 46, 70, 255),     # dark navy formal suit (jas gelap)
            "trousers": (40, 50, 72, 255),   # dark navy trousers
            "shirt": (244, 246, 250, 255),   # crisp white dress shirt
            "tie": (204, 38, 44, 255),       # bright diplomatic red tie (dasi)
            "skin": (232, 188, 152, 255),    # warm natural skin
            "hair": (52, 38, 30, 255),       # dark brown hair
            "shoes": (48, 46, 52, 255),      # formal leather shoes
        }
        return palette[part]
    if style == "npc":
        # Kept bright so multiplying by per-NPC DrawModel tint produces vivid, non-black outfits
        palette = {
            "jacket": (246, 248, 252, 255),
            "trousers": (196, 198, 206, 255),
            "shirt": (252, 252, 255, 255),
            "tie": (180, 204, 232, 255),
            "skin": (240, 204, 174, 255),
            "hair": (118, 92, 72, 255),
            "shoes": (132, 128, 124, 255),
        }
        return palette[part]
    raise ValueError(f"Unknown style: {style}")


def quat_from_euler_xyz(rx: float, ry: float, rz: float) -> Tuple[float, float, float, float]:
    """Return unit quaternion (x, y, z, w) from Euler XYZ angles in radians."""
    hx, hy, hz = rx * 0.5, ry * 0.5, rz * 0.5
    cx, sx = math.cos(hx), math.sin(hx)
    cy, sy = math.cos(hy), math.sin(hy)
    cz, sz = math.cos(hz), math.sin(hz)

    w = cx * cy * cz - sx * sy * sz
    x = sx * cy * cz + cx * sy * sz
    y = cx * sy * cz - sx * cy * sz
    z = cx * cy * sz + sx * sy * cz
    norm = math.sqrt(x * x + y * y + z * z + w * w) or 1.0
    return (x / norm, y / norm, z / norm, w / norm)


def compute_world_joint_positions() -> List[Tuple[float, float, float]]:
    world: List[Tuple[float, float, float]] = []
    for _idx, (_name, parent, local_t) in enumerate(BONES):
        if parent < 0:
            world.append(local_t)
        else:
            px, py, pz = world[parent]
            world.append((px + local_t[0], py + local_t[1], pz + local_t[2]))
    return world


def build_humanoid_mesh(style: str = "test"):
    """Build triangulated humanoid mesh with CCW outward triangles and RGBA vertex colors."""
    world_joints = compute_world_joint_positions()
    positions: List[Tuple[float, float, float]] = []
    normals: List[Tuple[float, float, float]] = []
    texcoords: List[Tuple[float, float]] = []
    colors: List[Tuple[int, int, int, int]] = []
    joints: List[Tuple[int, int, int, int]] = []
    weights: List[Tuple[float, float, float, float]] = []
    indices: List[int] = []

    faces = [
        ((0.0, 0.0, 1.0), [(0, 0, 1), (1, 0, 1), (1, 1, 1), (0, 1, 1)]),      # +Z
        ((0.0, 0.0, -1.0), [(1, 0, 0), (0, 0, 0), (0, 1, 0), (1, 1, 0)]),     # -Z (front)
        ((1.0, 0.0, 0.0), [(1, 0, 1), (1, 0, 0), (1, 1, 0), (1, 1, 1)]),      # +X
        ((-1.0, 0.0, 0.0), [(0, 0, 0), (0, 0, 1), (0, 1, 1), (0, 1, 0)]),     # -X
        ((0.0, 1.0, 0.0), [(0, 1, 1), (1, 1, 1), (1, 1, 0), (0, 1, 0)]),      # +Y
        ((0.0, -1.0, 0.0), [(0, 0, 0), (1, 0, 0), (1, 0, 1), (0, 0, 1)]),     # -Y
    ]
    uvs = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]

    boxes = list(BASE_LIMB_BOXES)
    if style != "test":
        boxes.extend(DETAIL_BOXES)

    for bone_idx, bmin, bmax, part in boxes:
        jx, jy, jz = world_joints[bone_idx]
        xs = (jx + bmin[0], jx + bmax[0])
        ys = (jy + bmin[1], jy + bmax[1])
        zs = (jz + bmin[2], jz + bmax[2])
        rgba = part_color(style, part)

        for nrm, corners in faces:
            base = len(positions)
            for corner_i, (cx, cy, cz) in enumerate(corners):
                positions.append((xs[cx], ys[cy], zs[cz]))
                normals.append(nrm)
                texcoords.append(uvs[corner_i])
                colors.append(rgba)
                joints.append((bone_idx, 0, 0, 0))
                weights.append((1.0, 0.0, 0.0, 0.0))
            indices.extend([base + 0, base + 1, base + 2, base + 0, base + 2, base + 3])

    return positions, normals, texcoords, colors, joints, weights, indices


def sample_animation_pose(anim_name: str, phase: float) -> Tuple[
    List[Tuple[float, float, float]],
    List[Tuple[float, float, float, float]],
]:
    """Return local (translation, rotation_xyzw) per bone for normalized phase in [0, 1]."""
    angle = phase * 2.0 * math.pi
    translations = [b[2] for b in BONES]
    rotations = [(0.0, 0.0, 0.0, 1.0) for _ in BONES]

    if anim_name == "idle":
        bob = 0.015 * math.sin(angle)
        hx, hy, hz = BONES[0][2]
        translations[0] = (hx, hy + bob, hz)
        rotations[2] = quat_from_euler_xyz(0.04 * math.sin(angle), 0.0, 0.0)
        rotations[4] = quat_from_euler_xyz(0.0, 0.0, 0.06 + 0.03 * math.sin(angle))
        rotations[6] = quat_from_euler_xyz(0.0, 0.0, -0.06 - 0.03 * math.sin(angle))
    elif anim_name == "walk":
        s = math.sin(angle)
        c = math.cos(angle)
        bob = 0.04 * abs(math.sin(angle))
        hx, hy, hz = BONES[0][2]
        translations[0] = (hx, hy + bob, hz)
        rotations[1] = quat_from_euler_xyz(0.05, 0.10 * s, 0.0)
        rotations[2] = quat_from_euler_xyz(0.05, -0.14 * s, 0.0)
        # Legs
        rotations[8] = quat_from_euler_xyz(0.55 * s, 0.0, 0.0)
        rotations[9] = quat_from_euler_xyz(max(0.0, -0.65 * c), 0.0, 0.0)
        rotations[10] = quat_from_euler_xyz(-0.55 * s, 0.0, 0.0)
        rotations[11] = quat_from_euler_xyz(max(0.0, 0.65 * c), 0.0, 0.0)
        # Opposite arm swing
        rotations[4] = quat_from_euler_xyz(-0.45 * s, 0.0, 0.08)
        rotations[5] = quat_from_euler_xyz(-0.35 + 0.20 * s, 0.0, 0.0)
        rotations[6] = quat_from_euler_xyz(0.45 * s, 0.0, -0.08)
        rotations[7] = quat_from_euler_xyz(-0.35 - 0.20 * s, 0.0, 0.0)
    else:
        raise ValueError(f"Unknown anim: {anim_name}")

    return translations, rotations


def write_glb(out_path: str, style: str = "test") -> None:
    positions, normals, texcoords, colors, joints, weights, indices = build_humanoid_mesh(style)
    world_joints = compute_world_joint_positions()

    bin_buf = bytearray()

    def append_bytes(data: bytes) -> Tuple[int, int]:
        while len(bin_buf) % 4 != 0:
            bin_buf.append(0)
        offset = len(bin_buf)
        bin_buf.extend(data)
        return offset, len(data)

    buffer_views: List[Dict] = []
    accessors: List[Dict] = []

    def add_accessor(
        data: bytes,
        count: int,
        comp_type: int,
        acc_type: str,
        target: int = 0,
        min_vals: List[float] = None,
        max_vals: List[float] = None,
        normalized: bool = False,
    ) -> int:
        byte_offset, byte_length = append_bytes(data)
        bv: Dict = {"buffer": 0, "byteOffset": byte_offset, "byteLength": byte_length}
        if target != 0:
            bv["target"] = target
        bv_idx = len(buffer_views)
        buffer_views.append(bv)

        acc: Dict = {
            "bufferView": bv_idx,
            "componentType": comp_type,
            "count": count,
            "type": acc_type,
        }
        if normalized:
            acc["normalized"] = True
        if min_vals is not None:
            acc["min"] = min_vals
        if max_vals is not None:
            acc["max"] = max_vals
        acc_idx = len(accessors)
        accessors.append(acc)
        return acc_idx

    pos_bytes = b"".join(struct.pack("<3f", *p) for p in positions)
    pos_min = [min(p[i] for p in positions) for i in range(3)]
    pos_max = [max(p[i] for p in positions) for i in range(3)]
    acc_pos = add_accessor(pos_bytes, len(positions), 5126, "VEC3", 34962, pos_min, pos_max)

    nrm_bytes = b"".join(struct.pack("<3f", *n) for n in normals)
    acc_nrm = add_accessor(nrm_bytes, len(normals), 5126, "VEC3", 34962)

    uv_bytes = b"".join(struct.pack("<2f", *uv) for uv in texcoords)
    acc_uv = add_accessor(uv_bytes, len(texcoords), 5126, "VEC2", 34962)

    col_bytes = b"".join(struct.pack("<4B", *c) for c in colors)
    acc_col = add_accessor(col_bytes, len(colors), 5121, "VEC4", 34962, normalized=True)

    jnt_bytes = b"".join(struct.pack("<4B", *j) for j in joints)
    acc_jnt = add_accessor(jnt_bytes, len(joints), 5121, "VEC4", 34962)

    wgt_bytes = b"".join(struct.pack("<4f", *w) for w in weights)
    acc_wgt = add_accessor(wgt_bytes, len(weights), 5126, "VEC4", 34962)

    idx_bytes = b"".join(struct.pack("<H", idx) for idx in indices)
    acc_idx = add_accessor(idx_bytes, len(indices), 5123, "SCALAR", 34963)

    ibm_chunks = []
    for wx, wy, wz in world_joints:
        col_major = [
            1.0, 0.0, 0.0, 0.0,
            0.0, 1.0, 0.0, 0.0,
            0.0, 0.0, 1.0, 0.0,
            -wx, -wy, -wz, 1.0,
        ]
        ibm_chunks.append(struct.pack("<16f", *col_major))
    acc_ibm = add_accessor(b"".join(ibm_chunks), len(BONES), 5126, "MAT4")

    children_map: Dict[int, List[int]] = {i: [] for i in range(len(BONES))}
    for idx, (_name, parent, _t) in enumerate(BONES):
        if parent >= 0:
            children_map[parent].append(idx)

    nodes: List[Dict] = []
    for idx, (name, _parent, local_t) in enumerate(BONES):
        node: Dict = {
            "name": name,
            "translation": list(local_t),
            "rotation": [0.0, 0.0, 0.0, 1.0],
            "scale": [1.0, 1.0, 1.0],
        }
        if children_map[idx]:
            node["children"] = children_map[idx]
        nodes.append(node)

    mesh_node_idx = len(nodes)
    nodes.append({"name": f"humanoid_{style}_mesh", "mesh": 0, "skin": 0})

    gltf_anims: List[Dict] = []
    num_keys = 25
    duration = 1.0
    times = [duration * k / (num_keys - 1) for k in range(num_keys)]
    time_bytes = struct.pack(f"<{num_keys}f", *times)
    acc_time = add_accessor(time_bytes, num_keys, 5126, "SCALAR", 0, [0.0], [duration])

    for anim_name in ("idle", "walk"):
        bone_trans: List[List[Tuple[float, float, float]]] = [[] for _ in BONES]
        bone_rots: List[List[Tuple[float, float, float, float]]] = [[] for _ in BONES]
        for k in range(num_keys):
            phase = k / (num_keys - 1)
            tr, rt = sample_animation_pose(anim_name, phase)
            for b in range(len(BONES)):
                bone_trans[b].append(tr[b])
                bone_rots[b].append(rt[b])

        samplers: List[Dict] = []
        channels: List[Dict] = []

        hips_t_bytes = b"".join(struct.pack("<3f", *v) for v in bone_trans[0])
        acc_hips_t = add_accessor(hips_t_bytes, num_keys, 5126, "VEC3")
        s_t_idx = len(samplers)
        samplers.append({"input": acc_time, "interpolation": "LINEAR", "output": acc_hips_t})
        channels.append({"sampler": s_t_idx, "target": {"node": 0, "path": "translation"}})

        for b in range(len(BONES)):
            rot_bytes = b"".join(struct.pack("<4f", *q) for q in bone_rots[b])
            acc_rot = add_accessor(rot_bytes, num_keys, 5126, "VEC4")
            s_r_idx = len(samplers)
            samplers.append({"input": acc_time, "interpolation": "LINEAR", "output": acc_rot})
            channels.append({"sampler": s_r_idx, "target": {"node": b, "path": "rotation"}})

        gltf_anims.append({"name": anim_name, "channels": channels, "samplers": samplers})

    while len(bin_buf) % 4 != 0:
        bin_buf.append(0)

    base_factor = [1.0, 1.0, 1.0, 1.0] if style != "test" else [0.85, 0.90, 0.96, 1.0]

    gltf_doc = {
        "asset": {"version": "2.0", "generator": "nation_simulator_generate_test_models.py"},
        "scene": 0,
        "scenes": [{"nodes": [0, mesh_node_idx]}],
        "nodes": nodes,
        "meshes": [
            {
                "name": f"humanoid_{style}",
                "primitives": [
                    {
                        "attributes": {
                            "POSITION": acc_pos,
                            "NORMAL": acc_nrm,
                            "TEXCOORD_0": acc_uv,
                            "COLOR_0": acc_col,
                            "JOINTS_0": acc_jnt,
                            "WEIGHTS_0": acc_wgt,
                        },
                        "indices": acc_idx,
                        "material": 0,
                        "mode": 4,
                    }
                ],
            }
        ],
        "materials": [
            {
                "name": f"{style}_mat",
                "pbrMetallicRoughness": {
                    "baseColorFactor": base_factor,
                    "metallicFactor": 0.05,
                    "roughnessFactor": 0.75,
                },
            }
        ],
        "skins": [
            {
                "name": "humanoid_skin",
                "inverseBindMatrices": acc_ibm,
                "joints": list(range(len(BONES))),
                "skeleton": 0,
            }
        ],
        "animations": gltf_anims,
        "buffers": [{"byteLength": len(bin_buf)}],
        "bufferViews": buffer_views,
        "accessors": accessors,
    }

    json_bytes = json.dumps(gltf_doc, separators=(",", ":")).encode("utf-8")
    while len(json_bytes) % 4 != 0:
        json_bytes += b" "

    total_len = 12 + 8 + len(json_bytes) + 8 + len(bin_buf)
    header = struct.pack("<3I", 0x46546C67, 2, total_len)
    json_chunk = struct.pack("<2I", len(json_bytes), 0x4E4F534A) + json_bytes
    bin_chunk = struct.pack("<2I", len(bin_buf), 0x004E4942) + bytes(bin_buf)

    with open(out_path, "wb") as f:
        f.write(header)
        f.write(json_chunk)
        f.write(bin_chunk)


def write_iqm(out_path: str) -> None:
    positions, normals, texcoords, colors, joints, weights, indices = build_humanoid_mesh("test")
    num_verts = len(positions)
    num_tris = len(indices) // 3
    num_bones = len(BONES)

    text_buf = bytearray(b"\x00")
    str_offsets: Dict[str, int] = {"": 0}

    def add_str(s: str) -> int:
        if s in str_offsets:
            return str_offsets[s]
        off = len(text_buf)
        text_buf.extend(s.encode("utf-8") + b"\x00")
        str_offsets[s] = off
        return off

    mesh_name_off = add_str("humanoid_test")
    mat_name_off = add_str("default_white")
    bone_name_offs = [add_str(b[0]) for b in BONES]
    anim_names = [("idle", 30, 30.0), ("walk", 30, 30.0)]
    anim_name_offs = [add_str(a[0]) for a in anim_names]

    while len(text_buf) % 4 != 0:
        text_buf.append(0)

    meshes_bytes = struct.pack("<6I", mesh_name_off, mat_name_off, 0, num_verts, 0, num_tris)

    # Vertex arrays (6 streams: POS, UV, NORMAL, BLENDINDEXES, BLENDWEIGHTS, COLOR)
    # Including IQM_COLOR prevents unbound vertexColor=0 black fallback on ES2 without VAO.
    pos_data = b"".join(struct.pack("<3f", *p) for p in positions)
    uv_data = b"".join(struct.pack("<2f", *uv) for uv in texcoords)
    nrm_data = b"".join(struct.pack("<3f", *n) for n in normals)
    bi_data = b"".join(struct.pack("<4B", *j) for j in joints)
    bw_data = b"".join(
        struct.pack("<4B", *(int(round(x * 255.0)) for x in w)) for w in weights
    )
    col_data = b"".join(struct.pack("<4B", *c) for c in colors)

    tri_chunks = []
    for t in range(num_tris):
        v0, v1, v2 = indices[t * 3], indices[t * 3 + 1], indices[t * 3 + 2]
        tri_chunks.append(struct.pack("<3I", v2, v1, v0))
    tris_bytes = b"".join(tri_chunks)

    joints_bytes = b"".join(
        struct.pack(
            "<Ii10f",
            bone_name_offs[i],
            BONES[i][1],
            BONES[i][2][0],
            BONES[i][2][1],
            BONES[i][2][2],
            0.0,
            0.0,
            0.0,
            1.0,
            1.0,
            1.0,
            1.0,
        )
        for i in range(num_bones)
    )

    anim_frames: List[
        Tuple[List[Tuple[float, float, float]], List[Tuple[float, float, float, float]]]
    ] = []
    anim_structs = []
    first_frame = 0
    for idx, (aname, fcount, fps) in enumerate(anim_names):
        anim_structs.append(struct.pack("<3IfI", anim_name_offs[idx], first_frame, fcount, fps, 1))
        for f in range(fcount):
            phase = f / fcount
            anim_frames.append(sample_animation_pose(aname, phase))
        first_frame += fcount
    anims_bytes = b"".join(anim_structs)
    total_frames = len(anim_frames)

    poses_chunks = []
    per_bone_min_max: List[Tuple[List[float], List[float]]] = []
    for b in range(num_bones):
        mins = [1e9] * 7
        maxs = [-1e9] * 7
        for tr_list, rot_list in anim_frames:
            vals = [
                tr_list[b][0], tr_list[b][1], tr_list[b][2],
                rot_list[b][0], rot_list[b][1], rot_list[b][2], rot_list[b][3],
            ]
            for c in range(7):
                mins[c] = min(mins[c], vals[c])
                maxs[c] = max(maxs[c], vals[c])
        per_bone_min_max.append((mins, maxs))

        offsets = [mins[c] for c in range(7)] + [1.0, 1.0, 1.0]
        scales = [
            ((maxs[c] - mins[c]) / 65535.0) if (maxs[c] > mins[c]) else 0.0
            for c in range(7)
        ] + [0.0, 0.0, 0.0]

        poses_chunks.append(struct.pack("<iI10f10f", BONES[b][1], 0x7F, *offsets, *scales))
    poses_bytes = b"".join(poses_chunks)

    frame_words: List[int] = []
    for tr_list, rot_list in anim_frames:
        for b in range(num_bones):
            mins, maxs = per_bone_min_max[b]
            vals = [
                tr_list[b][0], tr_list[b][1], tr_list[b][2],
                rot_list[b][0], rot_list[b][1], rot_list[b][2], rot_list[b][3],
            ]
            for c in range(7):
                span = maxs[c] - mins[c]
                if span > 1e-8:
                    q = int(round((vals[c] - mins[c]) * 65535.0 / span))
                    q = max(0, min(65535, q))
                else:
                    q = 0
                frame_words.append(q)
    frames_bytes = struct.pack(f"<{len(frame_words)}H", *frame_words)
    num_framechannels = num_bones * 7

    header_size = 124
    cursor = header_size

    def place(chunk: bytes) -> int:
        nonlocal cursor
        off = cursor
        cursor += len(chunk)
        return off

    ofs_text = place(bytes(text_buf))
    ofs_meshes = place(meshes_bytes)

    num_va = 6
    va_placeholder_size = num_va * 20
    ofs_va = cursor
    cursor += va_placeholder_size

    ofs_pos = place(pos_data)
    ofs_uv = place(uv_data)
    ofs_nrm = place(nrm_data)
    ofs_bi = place(bi_data)
    ofs_bw = place(bw_data)
    ofs_col = place(col_data)

    # IQMVertexArray: (type, flags, format, size, offset)
    # Types: 0=POS, 1=TEXCOORD, 2=NORMAL, 4=BLENDINDEXES, 5=BLENDWEIGHTS, 6=COLOR
    # Formats: 7=FLOAT, 1=UBYTE
    va_bytes = b"".join([
        struct.pack("<5I", 0, 0, 7, 3, ofs_pos),
        struct.pack("<5I", 1, 0, 7, 2, ofs_uv),
        struct.pack("<5I", 2, 0, 7, 3, ofs_nrm),
        struct.pack("<5I", 4, 0, 1, 4, ofs_bi),
        struct.pack("<5I", 5, 0, 1, 4, ofs_bw),
        struct.pack("<5I", 6, 0, 1, 4, ofs_col),
    ])
    assert len(va_bytes) == va_placeholder_size

    ofs_tris = place(tris_bytes)
    ofs_joints = place(joints_bytes)
    ofs_poses = place(poses_bytes)
    ofs_anims = place(anims_bytes)
    ofs_frames = place(frames_bytes)
    total_size = cursor

    header = struct.pack(
        "<16s27I",
        b"INTERQUAKEMODEL\x00",
        2,                  # version
        total_size,         # filesize
        0,                  # flags
        len(text_buf),      # num_text
        ofs_text,           # ofs_text
        1,                  # num_meshes
        ofs_meshes,         # ofs_meshes
        num_va,             # num_vertexarrays
        num_verts,          # num_vertexes
        ofs_va,             # ofs_vertexarrays
        num_tris,           # num_triangles
        ofs_tris,           # ofs_triangles
        0,                  # ofs_adjacency
        num_bones,          # num_joints
        ofs_joints,         # ofs_joints
        num_bones,          # num_poses
        ofs_poses,          # ofs_poses
        len(anim_names),    # num_anims
        ofs_anims,          # ofs_anims
        total_frames,       # num_frames
        num_framechannels,  # num_framechannels
        ofs_frames,         # ofs_frames
        0,                  # ofs_bounds
        0,                  # num_comment
        0,                  # ofs_comment
        0,                  # num_extensions
        0,                  # ofs_extensions
    )
    assert len(header) == header_size

    with open(out_path, "wb") as f:
        f.write(header)
        f.write(text_buf)
        f.write(meshes_bytes)
        f.write(va_bytes)
        f.write(pos_data)
        f.write(uv_data)
        f.write(nrm_data)
        f.write(bi_data)
        f.write(bw_data)
        f.write(col_data)
        f.write(tris_bytes)
        f.write(joints_bytes)
        f.write(poses_bytes)
        f.write(anims_bytes)
        f.write(frames_bytes)


def validate_glb(path: str) -> None:
    with open(path, "rb") as f:
        glb = f.read()
    magic, ver, length = struct.unpack_from("<3I", glb, 0)
    assert magic == 0x46546C67 and ver == 2 and length == len(glb)
    jlen, jtype = struct.unpack_from("<2I", glb, 12)
    assert jtype == 0x4E4F534A
    doc = json.loads(glb[20 : 20 + jlen].decode("utf-8"))
    assert len(doc["skins"][0]["joints"]) == len(BONES)
    assert [a["name"] for a in doc["animations"]] == ["idle", "walk"]
    attrs = doc["meshes"][0]["primitives"][0]["attributes"]
    assert "COLOR_0" in attrs


def validate_iqm(path: str) -> None:
    with open(path, "rb") as f:
        iqm = f.read()
    hdr = struct.unpack_from("<16s27I", iqm, 0)
    assert hdr[0] == b"INTERQUAKEMODEL\x00" and hdr[1] == 2 and hdr[2] == len(iqm)
    assert hdr[6] == 1 and hdr[8] == 6  # 1 mesh, 6 vertex arrays (incl. IQM_COLOR)
    assert hdr[14] == len(BONES) and hdr[16] == len(BONES) and hdr[18] == 2
    ofs_va = hdr[10]
    va_types = []
    for va_i in range(hdr[8]):
        va_entry = struct.unpack_from("<5I", iqm, ofs_va + va_i * 20)
        assert 124 <= va_entry[4] < len(iqm)
        va_types.append(va_entry[0])
    assert 6 in va_types  # IQM_COLOR present


def main() -> None:
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    test_dir = os.path.join(repo_root, "assets", "test_models")
    models_dir = os.path.join(repo_root, "assets", "models")
    os.makedirs(test_dir, exist_ok=True)
    os.makedirs(models_dir, exist_ok=True)

    glb_test = os.path.join(test_dir, "humanoid_test.glb")
    iqm_test = os.path.join(test_dir, "humanoid_test.iqm")
    pres_glb = os.path.join(models_dir, "president.glb")
    npc_glb = os.path.join(models_dir, "npc.glb")

    write_glb(glb_test, "test")
    write_iqm(iqm_test)
    write_glb(pres_glb, "president")
    write_glb(npc_glb, "npc")

    validate_glb(glb_test)
    validate_iqm(iqm_test)
    validate_glb(pres_glb)
    validate_glb(npc_glb)

    for p in (glb_test, iqm_test, pres_glb, npc_glb):
        print(f"Generated & validated: {p} ({os.path.getsize(p)} bytes)")


if __name__ == "__main__":
    main()
