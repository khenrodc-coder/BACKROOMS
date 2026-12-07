import json
import shutil
import struct
from pathlib import Path
import numpy as np

# Replace with your exact .glb file path
GLB_PATH = Path("SlenderMan_BACKROOMS_RIGGED.glb")

# Matches any animation whose name contains these (case-insensitive)
TARGET_KEYWORDS = ("walk", "run")

# Set to True to force forward-direction handling on Walk & Run clips;
# set to False to only apply when MODEL_FORWARD_AXIS and ENGINE_FORWARD_AXIS oppose each other.
FORCE_FLIP_FORWARD = True

# Set to True to produce the OPPOSITE movement direction from the current transform
INVERT_MOVEMENT = True

# Allowed values: "+X", "-X", "+Y", "-Y", "+Z", "-Z"
MODEL_FORWARD_AXIS = "+Z"
ENGINE_FORWARD_AXIS = "-Z"

AXIS_TO_VEC = {
    "+X": np.array([1.0, 0.0, 0.0], dtype=np.float32),
    "-X": np.array([-1.0, 0.0, 0.0], dtype=np.float32),
    "+Y": np.array([0.0, 1.0, 0.0], dtype=np.float32),
    "-Y": np.array([0.0, -1.0, 0.0], dtype=np.float32),
    "+Z": np.array([0.0, 0.0, 1.0], dtype=np.float32),
    "-Z": np.array([0.0, 0.0, -1.0], dtype=np.float32),
}


def parse_axis(axis_str: str):
    key = axis_str.strip().upper()
    if key not in AXIS_TO_VEC:
        raise ValueError(
            f"Invalid axis '{axis_str}'. Use one of {list(AXIS_TO_VEC.keys())}"
        )
    sign = -1.0 if key.startswith("-") else 1.0
    idx = {"X": 0, "Y": 1, "Z": 2}[key[1]]
    return idx, sign, AXIS_TO_VEC[key]


if not GLB_PATH.exists():
    fallback_path = Path("assets") / "models" / GLB_PATH.name
    if fallback_path.exists():
        GLB_PATH = fallback_path
    else:
        raise FileNotFoundError(
            f"File not found: {GLB_PATH}\n"
            f"Also checked: {fallback_path}"
        )

BACKUP_PATH = GLB_PATH.with_suffix(".bak.glb")

model_idx, _, model_vec = parse_axis(MODEL_FORWARD_AXIS)
_, _, engine_vec = parse_axis(ENGINE_FORWARD_AXIS)

axis_opposes = float(np.dot(model_vec, engine_vec)) < 0.0
base_flip = FORCE_FLIP_FORWARD or axis_opposes

# Opposite of base_flip when INVERT_MOVEMENT is True
apply_flip = (not base_flip) if INVERT_MOVEMENT else base_flip

# Create backup once so repeated runs never overwrite the original backup
if not BACKUP_PATH.exists():
    shutil.copy2(GLB_PATH, BACKUP_PATH)
    print(f"Created backup at: {BACKUP_PATH}")

raw = GLB_PATH.read_bytes()
magic, version, _ = struct.unpack_from("<III", raw, 0)
assert magic == 0x46546C67 and version == 2, "Not a valid glTF 2.0 GLB file"

json_len, json_type = struct.unpack_from("<II", raw, 12)
assert json_type == 0x4E4F534A, "Missing JSON chunk"
json_start = 20
json_end = json_start + json_len
gltf = json.loads(raw[json_start:json_end].decode("utf-8").rstrip(" \x00"))

bin_len, bin_type = struct.unpack_from("<II", raw, json_end)
assert bin_type == 0x004E4942, "Missing BIN chunk"
bin_start = json_end + 8
bin_data = bytearray(raw[bin_start: bin_start + bin_len])


def read_accessor_f32(acc_idx: int, components: int) -> np.ndarray:
    acc = gltf["accessors"][acc_idx]
    bv = gltf["bufferViews"][acc["bufferView"]]
    offset = bv.get("byteOffset", 0) + acc.get("byteOffset", 0)
    stride = bv.get("byteStride", components * 4)
    count = acc["count"]
    out = np.zeros((count, components), dtype=np.float32)
    for i in range(count):
        pos = offset + i * stride
        out[i] = struct.unpack_from(f"<{components}f", bin_data, pos)
    return out


def write_accessor_f32(acc_idx: int, arr: np.ndarray) -> None:
    acc = gltf["accessors"][acc_idx]
    bv = gltf["bufferViews"][acc["bufferView"]]
    offset = bv.get("byteOffset", 0) + acc.get("byteOffset", 0)
    components = arr.shape[1]
    stride = bv.get("byteStride", components * 4)
    for i in range(arr.shape[0]):
        pos = offset + i * stride
        struct.pack_into(f"<{components}f", bin_data, pos, *arr[i].tolist())
    if components == 3:
        acc["min"] = arr.min(axis=0).tolist()
        acc["max"] = arr.max(axis=0).tolist()


def flip_translation_for_forward(t: np.ndarray, fwd_idx: int) -> np.ndarray:
    out = t.copy()
    if apply_flip:
        out[:, fwd_idx] *= -1.0
    return out


def flip_rotation_for_forward(q: np.ndarray, fwd_idx: int) -> np.ndarray:
    out = q.copy()
    if apply_flip:
        if fwd_idx == 2:
            out[:, 0] *= -1.0
        elif fwd_idx == 0:
            out[:, 2] *= -1.0
        else:
            out[:, 0] *= -1.0
            out[:, 2] *= -1.0
        norms = np.linalg.norm(out, axis=1, keepdims=True)
        out = out / np.maximum(norms, 1e-8)
    return out


all_anim_names = [a.get("name", "<unnamed>")
                  for a in gltf.get("animations", [])]
matched_anims = []
updated_channels = 0

for anim in gltf.get("animations", []):
    anim_name = anim.get("name", "")
    lower_name = anim_name.lower()
    if not any(kw in lower_name for kw in TARGET_KEYWORDS):
        continue
    matched_anims.append(anim_name)
    samplers = anim["samplers"]
    for ch in anim["channels"]:
        sampler = samplers[ch["sampler"]]
        out_idx = sampler["output"]
        path = ch["target"]["path"]
        if path == "rotation":
            q = read_accessor_f32(out_idx, 4)
            write_accessor_f32(
                out_idx, flip_rotation_for_forward(q, model_idx))
            updated_channels += 1
        elif path == "translation":
            t = read_accessor_f32(out_idx, 3)
            write_accessor_f32(
                out_idx, flip_translation_for_forward(t, model_idx))
            updated_channels += 1

if not matched_anims:
    print(
        f"No Walk/Run animations matched. Found animations: {all_anim_names}")
else:
    json_bytes = json.dumps(gltf, separators=(",", ":")).encode("utf-8")
    while len(json_bytes) % 4 != 0:
        json_bytes += b" "

    while len(bin_data) % 4 != 0:
        bin_data.append(0)

    total_len = 12 + 8 + len(json_bytes) + 8 + len(bin_data)
    out_buf = bytearray()
    out_buf += struct.pack("<III", 0x46546C67, 2, total_len)
    out_buf += struct.pack("<II", len(json_bytes), 0x4E4F534A)
    out_buf += json_bytes
    out_buf += struct.pack("<II", len(bin_data), 0x004E4942)
    out_buf += bin_data

    GLB_PATH.write_bytes(out_buf)
    print(
        f"Done: updated {updated_channels} channels across {matched_anims} "
        f"in {GLB_PATH} (apply_flip={apply_flip}, invert={INVERT_MOVEMENT})"
    )
