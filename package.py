"""Package the x64 and x86 Windows builds and reject mixed architectures."""
from argparse import ArgumentParser
from pathlib import Path
from hashlib import sha256
from struct import unpack_from
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent
parser = ArgumentParser(description=__doc__)
parser.add_argument("--out", type=Path, default=root / "dist")
dist = parser.parse_args().out
dist.mkdir(exist_ok=True, parents=True)
sums = []
for arch, machine in (("x64", 0x8664), ("x86", 0x14C)):
    binaries = {}
    for name in ("CVNSS4.exe", "CvnssCore.dll"):
        data = (root / "bin" / arch / name).read_bytes()
        header, = unpack_from("<I", data, 0x3C)
        if unpack_from("<4sH", data, header) != (b"PE\0\0", machine):
            raise ValueError(f"Wrong Windows architecture for {arch}/{name}")
        binaries[name] = data
    exe, core = binaries["CVNSS4.exe"], binaries["CvnssCore.dll"]
    # .NET manifest resources have a little-endian 32-bit length prefix.
    offset = exe.find(core)
    if (offset < 4 or exe.count(core) != 1 or
            unpack_from("<I", exe, offset - 4)[0] != len(core)):
        raise ValueError(f"Missing or stale embedded core for {arch}")
    files = {"CVNSS4.exe": exe}
    files["Huongdan.txt"] = (root / "Huongdan.txt").read_text(encoding="utf-8-sig").replace("\n", "\r\n").encode("utf-8-sig")
    path = dist / f"CVNSS4-Windows-{arch}.zip"
    with ZipFile(path, "w", compression=ZIP_DEFLATED, compresslevel=9) as archive:
        for name, data in files.items():
            archive.writestr(name, data)
    with ZipFile(path) as archive:
        if archive.namelist() != ["CVNSS4.exe", "Huongdan.txt"]:
            raise ValueError(f"Unexpected ZIP entries for {arch}")
        if archive.testzip() or any(archive.read(name) != data for name, data in files.items()):
            raise ValueError(f"ZIP verification failed for {arch}")
    sums.append(f"{sha256(path.read_bytes()).hexdigest()}  {path.name}\n")
(dist / "SHA256SUMS.txt").write_bytes("".join(sums).encode("ascii"))
