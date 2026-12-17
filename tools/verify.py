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
    args = parser.parse_args()
    verify_cell(args.archives, args.airport)
    verify_registry(read_stock(args.archives, "pc0", 0x79244688),
                    (args.stage / "fomod/Options/Vanilla/spawnsettings.bin").read_bytes())
    verify_registry(args.enhanced.read_bytes(),
                    (args.stage / "fomod/Options/Enhanced/spawnsettings.bin").read_bytes())
