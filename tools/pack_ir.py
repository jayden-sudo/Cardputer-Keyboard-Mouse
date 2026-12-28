"""Regenerate the two offline databases from a local Flipper-IRDB source ZIP."""
import argparse
from pathlib import Path
import re
import struct
import subprocess
import tempfile
from zipfile import ZipFile
import zlib

HEADER = b"Filetype: IR signals file\nVersion: 1\n#\n"


def pages(archive):
    for item in archive.infolist():
        if not item.filename.lower().endswith(".ir"):
            continue
        path = item.filename.split("/", 1)[1]
        if any(p.startswith(".") or p.endswith((" ", ".")) or
               re.search(r'[<>:"\\|?*\x00-\x1f]', p) for p in path.split("/")):
            continue
        data = archive.read(item).replace(b"\r\n", b"\n").strip()
        if not data.startswith(HEADER.split(b"#")[0]):
            continue
        # Keep each command intact and fit the firmware's button and block limits.
        parts = []
        part, count = HEADER, 0
        for record in re.split(b"(?m)^name:", data)[1:]:
            button = b"name:" + record.strip(b"\n") + b"\n"
            if len(HEADER) + len(button) > 16000:
                continue
            if len(part) + len(button) > 16000 or count == 64:
                parts.append(part)
                part, count = HEADER, 0
            part += button
            count += 1
        if count:
            parts.append(part)
        for i, part in enumerate(parts, 1):
            name = path if len(parts) == 1 else path[:-3] + f"_{i:02}.ir"
            yield path, name, part


def validated(archive, validator):
    records = list(pages(archive))
    with tempfile.TemporaryDirectory() as tmp:
        stream = Path(tmp) / "records"
        with stream.open("wb") as out:
            for _, _, data in records:
                out.write(f"{len(data)}\n".encode() + data)
        counts = subprocess.check_output([validator.resolve(), stream]).splitlines()
    seen = set()
    for (source, name, data), count in zip(records, counts, strict=True):
        if int(count) and name.casefold() not in seen:
            seen.add(name.casefold())
            yield source, name, data, int(count)


def pack(records, edition, capacity):
    # IR01 + root offset. Each block has compressed and original uint16 lengths.
    blob = bytearray(b"IR01\0\0\0\0")
    tree, unique = {}, {}
    block = bytearray()

    def flush():
        if block:
            packed = zlib.compress(block, 9)
            blob.extend(struct.pack("<HH", len(packed), len(block)))
            blob.extend(packed)
            block.clear()

    for _, name, data, _ in sorted(records, key=lambda r: r[1]):
        if data not in unique:
            if len(block) + len(data) > capacity:
                flush()
            unique[data] = (len(blob), len(block), len(data))
            block.extend(data)
        node = tree
        *parents, leaf = name.split("/")
        if len(parents) > 8 or len(name.encode()) > 213:
            raise ValueError(name)
        for folder in parents:
            node = node.setdefault(folder, {})
        node[leaf] = unique[data]
    flush()

    def directory(node):
        # Postorder. A zero file length denotes a subdirectory.
        entries = bytearray(struct.pack("<H", len(node)))
        for name, target in sorted(node.items(), key=lambda p: p[0].casefold()):
            if isinstance(target, dict):
                target = (directory(target), 0, 0)
            if not 0 < len(name.encode()) < 96:
                raise ValueError(name)
            entries.extend(struct.pack("<IHHB", *target, len(name.encode())))
            entries.extend(name.encode())
        offset = len(blob)
        blob.extend(entries)
        return offset

    root = directory(tree)
    struct.pack_into("<I", blob, 4, root)
    output = Path("assets") / edition / "remotes.bin"
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(blob)
    print(edition, len({r[0] for r in records}), "sources,", len(records), "files,",
          sum(r[3] for r in records), "keys,", len(blob), "bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("validator", type=Path)
    args = parser.parse_args()
    with ZipFile(args.archive) as archive:
        records = list(validated(archive, args.validator))
    if not records:
        raise ValueError("No compatible remotes")
    pack([r for r in records if not r[1].startswith("_Converted_/")], "curated", 16384)
    pack(records, "standard", 32768)
