"""Check generated world patches against the installed Steam archives."""

import argparse
from pathlib import Path
import re
import runpy
from struct import iter_unpack, pack, unpack_from


PROJECT = Path(__file__).resolve().parents[1]
SARC_MEMBERS = runpy.run_path(str(PROJECT.parent / "Asset Composition/tools/stage_blz.py"))["members"]
ACTORS = (
    (0x704A, "generic\\pd_generic_female_1.cdoll", "pd_ms_airport_female1"),
    (0x788C, "generic\\pd_generic_female_2.cdoll", "pd_ms_airport_female2"),
    (0x80D0, "generic\\pd_generic_male_1.cdoll", "pd_ms_airport_male1"),
    (0xAA5A, "generic\\pd_generic_male_1.cdoll", "pd_ms_airport_male2"),
)


def read_stock(archives, table, key):
    tab = archives / (table + ".tab")
    [(offset, size)] = [
        (offset, size)
        for name, offset, size in iter_unpack("<III", tab.read_bytes()[4:])
        if name == key
    ]
    with tab.with_suffix(".arc").open("rb") as archive:
        archive.seek(offset)
        return archive.read(size)


def require(ok, explanation):
    if not ok:
        raise ValueError(explanation)


def verify_cell(archives, output):
    retail = SARC_MEMBERS(read_stock(archives, "pc1", 0xEE974579))
    updated = SARC_MEMBERS(output.read_bytes())
    require(retail.keys() == updated.keys(), "Airport archive directory changed")
    changed = [name for name in retail if retail[name] != updated[name]]
    require(changed == ["f1m03.interiors.nl.blo"], f"Unexpected changed members {changed}")
    [location] = changed
    reversed_patch = updated[location]
    for _, previous, model in ACTORS:
        old = previous.encode()
        new = ("missionspecific\\" + model + ".cdoll").encode()
        before = pack("<H", len(old)) + old
        after = pack("<H", len(new)) + new
        require(reversed_patch.count(after) == 1, f"Expected one {model} spawn")
        reversed_patch = reversed_patch.replace(after, before)
    require(reversed_patch == retail[location], "Untargeted airport properties changed")
    print(f"Airport cell verified with four model swaps and {len(retail) - 1} preserved members.")


def verify_racer(archives, output):
    original = SARC_MEMBERS(read_stock(archives, "pc2", 0x982B2FB9))
    updated = SARC_MEMBERS(output.read_bytes())
    require(original.keys() == updated.keys(), "Bandar Selekeh archive directory changed")
    changed = [name for name in original if original[name] != updated[name]]
    require(changed == ["18x22.nl.blo"], f"Unexpected changed members {changed}")
    updated_cell = updated[changed[0]]
    original_cell = original[changed[0]]
    count_offset = 0xC6AB4
    reference = b"missionspecific\\pd_ms_racechallengegirl.cdoll"
    variant = pack("<IBH", 0xE47C51FC, 3, len(reference)) + reference
    require(updated_cell.count(variant) == 1 and updated_cell.index(variant) == 0xC6C30,
            "Expected Demonica in the third Titus ZJ")
    require(unpack_from("<H", updated_cell, count_offset)[0] == 43, "Racer field count is incorrect")
    reversed_cell = updated_cell.replace(variant, b"", 1)
    reversed_cell = reversed_cell[:count_offset] + pack("<H", 42) + reversed_cell[count_offset + 2:]
    require(reversed_cell == original_cell, "Untargeted Bandar Selekeh properties changed")
    print(f"Demonica verified on the stock racing route with {len(original) - 1} preserved archive members.")


def verify_taxi(baseline, output):
    path_start, spawn_start, spawn_end = 0xC5857, 0xC5D20, 0xC633D
    name = "18x22.nl.blo"
    updated = SARC_MEMBERS(output.read_bytes())
    require(baseline.keys() == updated.keys(), "Taxi test changed the archive directory")
    require([key for key in baseline if baseline[key] != updated[key]] == [name],
            "Taxi test changed another archive member")
    original = baseline[name]
    edited = updated[name]
    require(edited[:spawn_end] == original[:spawn_end] and edited.endswith(original[spawn_end:]),
            "Taxi test changed existing world objects")
    extra = edited[spawn_end:len(edited) - len(original[spawn_end:])]
    path_size = spawn_start - path_start - (212 - 28) * 4
    original_vehicle = b"vehicles\\lave\\lave.v025_sportcar.ee"
    fixtures = (
        (b"vehicles\\lave\\lave.v005_tuktuk_taxi.ee", b"aipath_taxicab", -6886, -4659),
        (b"vehicles\\lave\\lave.v002_sedan_taxi.ee", b"aipath_taxisak", -6790, -4655.4),
    )
    for taxi, route, expected_x, expected_z in fixtures:
        growth = len(taxi) - len(original_vehicle)
        size = path_size + spawn_end - spawn_start + growth
        path, spawn, extra = extra[:path_size], extra[path_size:size], extra[size:]
        require(path.startswith(original[path_start:path_start + 9]) and
                spawn.startswith(original[spawn_start:spawn_start + 9]) and
                path.endswith(b"\x01\x03\x00\x04\x00inst") and spawn.endswith(b"\x01\x03\x00\x04\x00inst"),
                "Taxi record boundaries are invalid")
        point_offset = 0xC58C4 - path_start
        require(unpack_from("<I", path, point_offset)[0] == 28, "Taxi path must have seven spline points")
        points = list(iter_unpack("<4f", path[point_offset + 4:point_offset + 4 + 28 * 4]))
        require([point[0] for point in points] == [-58, -29, 0, 48, 96, 130, 149],
                "Taxi path must follow the east access road")
        require(route in path and route in spawn and taxi in spawn and b"vfspasx1.aiteam" in spawn,
                "Taxi must have its own path and an occupied driver seat")
        x, y, z = unpack_from("<3f", spawn, 0xC625F - spawn_start + growth + 36)
        require(x == expected_x and abs(z - expected_z) < 0.001 and abs(y - 221.236) < 0.001,
                "Taxi did not spawn on the access road")
    require(not extra, "Unexpected records after the taxi fixtures")
    print("Occupied Rickshaw and Sakura verified on the east access road with all six racers preserved.")


def verify_colonel(archives, output):
    original = read_stock(archives, "pc4", 0xB14CA1A8).splitlines(keepends=True)
    patched = output.read_bytes().splitlines(keepends=True)
    require(len(original) == len(patched), "The translated text table row count changed")
    changed = set()
    for before, after in zip(original, patched, strict=True):
        if before == after:
            continue
        prefix, old_text, trailing = before.split(b"#D#", 3)[1:]
        old_columns = trailing.split(b"#D#,#D#")
        require(old_text == b"," and b"Colonel Relutzu" in old_columns[0], "Unexpected translation override")
        expect = before.replace(b"Colonel Relutzu", b"Colonel Ken Merdeka", 1)
        require(expect == after, "Other translation data changed")
        changed.add(prefix)
    require(changed == {b"age28_desc_txt_01", b"age28_msg_01", b"age28_tin_txt_01"}, "Wrong Colonel labels")
    print("Colonel Merdeka verified with three English name changes and all other fields preserved.")


def verify_added_record(before, after, count, node, size):
    length = unpack_from("<H", before, count)[0]
    require(unpack_from("<H", after, count)[0] == length + 1, "Challenge 32 registry count did not increase")
    require(after.count(node) == 1, "Challenge 32 registry record should appear once")
    start = after.index(node)
    original = after[:count] + pack("<H", length) + after[count + 2:start] + after[start + size:]
    require(original == before, "Challenge 32 changed an existing registry record")
    return after[start:start + size]


def verify_challenge(archives, output):
    employer = SARC_MEMBERS(read_stock(archives, "pc1", 0x91411D16))
    location = SARC_MEMBERS((output / "cch32emp.nlz").read_bytes())
    before = employer.pop("cch31emp.nl.blo")
    after = location.pop("cch32emp.nl.blo")
    require(employer == location, "Challenge 32 changed an existing employer asset")
    require((output / "cch32emp.flz").read_bytes() == read_stock(archives, "pc1", 0xD75BB4FD),
            "Challenge 32 changed its stock far assets")
    require(after.count(b"cch32") == 7 and b"msy.cch32Emp.complete" in after and b"cch31" not in after,
            "Challenge 32 employer events are not isolated")
    expected = bytearray(before.replace(b"cch31", b"cch32").replace(
        b"7B408036-B24C-462E-AF4D-083E854DE96B", b"1CB890FB-770C-4BB0-A4E3-00ADE0046B12"))
    for position in (0x114, 0x27A, 0x413, 0x5DD, 0x7C8, 0xA54, 0xBE3, 0xD2A, 0x1222):
        expected[position:position + 4] = pack("<I", 0x5D8DDFF2)
    course = SARC_MEMBERS(read_stock(archives, "pc2", 0x4A5B7DC3))["cch32.bl.bl"]
    origin = unpack_from("<3f", course, 0x4177 + 36)
    flag = unpack_from("<3f", before, 0x12C3 + 36)
    for matrix in (0x206, 0x3BA, 0x569, 0x881, 0x960, 0xB6F, 0xE26, 0x1149, 0x12C3):
        at = matrix + 36
        placed = unpack_from("<3f", after, at)
        original_pos = unpack_from("<3f", before, at)
        require(all(abs(found - (new + prev - ref)) < 0.002 for found, new, prev, ref in
                    zip(placed, origin, original_pos, flag, strict=True)),
                "Challenge 32 flag is outside the original restart position")
        expected[at:at + 12] = after[at:at + 12]
    require(expected == after, "Challenge 32 changed untargeted employer behavior")

    world = read_stock(archives, "pc0", 0xEED7F12F)
    icons = read_stock(archives, "pc0", 0xE523EC44)
    region_key = pack("<IBHH", 0xC684A5E5, 1, 5, 3)
    icon_key = pack("<IBHH", 0x34C72AE3, 1, 5, 15)
    region = verify_added_record(world, (output / "world.bin").read_bytes(), 3,
                                 region_key + bytes.fromhex("94f15e2b05"), 81)
    icon = verify_added_record(icons, (output / "icons_global.bin").read_bytes(), 12,
                               icon_key + bytes.fromhex("41c5df0105"), 150)
    require(b"employers\\challengeemp\\cch32emp" in region and b"cch32Emp" in icon,
            "Challenge 32 registration uses the wrong location or map icon")
    require(unpack_from("<3f", icon, 14) == unpack_from("<3f", after, 0x881 + 36),
            "Challenge 32 map icon and world flag have different positions")
    print("Challenge 32 verified with one employer, one world region and one map icon.")


def verify_seagulls(archives, executable):
    general = SARC_MEMBERS(read_stock(archives, "pc0", 0xFC60DCC1))
    require(general["seagull_dif.dds"].startswith(b"DDS "), "Missing the original seagull texture")
    bounds = []
    for part in ("body", "leftwing", "rightwing"):
        stem = f"seagull_lod1-{part}"
        model = general[stem + ".rbm"]
        require(model.startswith(b"\x05\x00\x00\x00RBMDL") and
                unpack_from("<II", model, 45) == (1, 0xD5D78AE0) and
                b"seagull_dif.dds" in model and stem.encode() in general[f"seagull-{part}.lod"].lower(),
                f"Missing the original seagull {part} render block")
        bounds.append(unpack_from("<6f", model, 21))
    body, left, right = bounds
    require(body[0] < 0 < body[3] < 0.1 and left[3] > 0.45 and right[0] < -0.45,
            "Seagull model axes differ from the wing transforms")
    creatures = read_stock(archives, "pc0", 0x0E4FFCD3)
    gull = creatures.index(pack("<I", 0x3C8ACCA2))
    require(pack("<IBi", 0x207377C3, 1, 0) in creatures[gull:gull + 100],
            "Native seagull sprite index changed")

    image = executable.read_bytes()
    nt = unpack_from("<I", image, 0x3C)[0]
    sections = unpack_from("<H", image, nt + 6)[0]
    table = nt + 24 + unpack_from("<H", image, nt + 20)[0]
    call = 0x200EB7
    for index in range(sections):
        offset = table + index * 40
        virtual, size, raw = unpack_from("<III", image, offset + 12)
        if virtual <= call < virtual + size:
            at = raw + call - virtual
            require(image[at] == 0xE8 and call + 5 + unpack_from("<i", image, at + 1)[0] == 0x2D0BA0,
                    "Native bird render call does not match Steam")
            break
    else:
        raise ValueError("Native bird render call is outside the executable sections")
    print("Verified the three stock seagull meshes, sprite index and native render call.")


def verify_registry(original, patched):
    signature = b"\x87\x76\x1f\xee\x01\x04\x00"
    start = patched.index(signature) + len(signature)
    original_count = unpack_from("<H", original, start)[0]
    patched_count = unpack_from("<H", patched, start)[0]
    require(patched_count == original_count + len(ACTORS), "Wrong paperdoll record count")
    ids = []
    cursor = start + 2
    for _ in range(patched_count):
        ids.append(unpack_from("<I", patched, cursor)[0])
        cursor += 9
        for _ in range(2):
            cursor += 7 + unpack_from("<H", patched, cursor + 5)[0]
    require(ids == sorted(set(ids)), "Paperdoll records must remain in key order")

    model_names = "|".join(stem for _, _, stem in ACTORS).encode("ascii")
    district = rb"models\\characters\\paperdolls\\cdoll\\missionspecific\\"
    entity = rb"Exported\\CDoll\\"
    record = (
        rb".{4}\x01\x05\x00\x02\x00\x22\xda\x73\x19\x03.{2}"
        + district + b"(" + model_names + rb")\.cdoll"
        + rb"\xed\xd0\x9e\x39\x03.{2}" + entity + rb"\1\.ee"
    )
    restored, removed = re.subn(record, b"", patched, flags=re.DOTALL)
    require(removed == len(ACTORS), "Unexpected airport crew registry records")
    restored = restored[:start] + pack("<H", original_count) + restored[start + 2:]
    require(restored == original, "Existing spawn settings changed")
    print(f"Registry verified with {original_count} preserved records and four new references.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archives", type=Path)
    parser.add_argument("enhanced", type=Path)
    parser.add_argument("stage", type=Path)
    parser.add_argument("airport", type=Path)
    parser.add_argument("demonica", type=Path)
    parser.add_argument("taxi", type=Path)
    parser.add_argument("racer_taxi", type=Path)
    parser.add_argument("colonel", type=Path)
    parser.add_argument("challenge", type=Path)
    parser.add_argument("executable", type=Path)
    args = parser.parse_args()
    verify_cell(args.archives, args.airport)
    verify_racer(args.archives, args.demonica)
    verify_taxi(SARC_MEMBERS(read_stock(args.archives, "pc2", 0x982B2FB9)), args.taxi)
    verify_taxi(SARC_MEMBERS(args.demonica.read_bytes()), args.racer_taxi)
    verify_colonel(args.archives, args.colonel)
    verify_challenge(args.archives, args.challenge)
    verify_seagulls(args.archives, args.executable)
    verify_registry(read_stock(args.archives, "pc0", 0x79244688),
                    (args.stage / "fomod/Options/Vanilla/spawnsettings.bin").read_bytes())
    verify_registry(args.enhanced.read_bytes(),
                    (args.stage / "fomod/Options/Enhanced/spawnsettings.bin").read_bytes())
