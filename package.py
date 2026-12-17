"""Package the x64 and x86 Windows builds and reject mixed architectures."""
from pathlib import Path
from hashlib import sha256
from struct import unpack_from
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent
dist = root / "dist"
dist.mkdir(exist_ok=True)
sums = []
for arch, machine in (("x64", 0x8664), ("x86", 0x14C)):
    files = {}
    for name in ("CVNSS4.exe", "CvnssCore.dll"):
        data = (root / "bin" / arch / name).read_bytes()
        header, = unpack_from("<I", data, 0x3C)
        if unpack_from("<4sH", data, header) != (b"PE\0\0", machine):
            raise ValueError(f"Wrong Windows architecture for {arch}/{name}")
        files[name] = data
    files["HUONG-DAN.txt"] = (root / "HUONG-DAN.txt").read_text(encoding="utf-8-sig").replace("\n", "\r\n").encode("utf-8-sig")
    path = dist / f"CVNSS4-Windows-{arch}.zip"
    with ZipFile(path, "w", compression=ZIP_DEFLATED, compresslevel=9) as archive:
        for name, data in files.items():
            archive.writestr(name, data)
    with ZipFile(path) as archive:
        if archive.testzip() or any(archive.read(name) != data for name, data in files.items()):
            raise ValueError(f"ZIP verification failed for {arch}")
    sums.append(f"{sha256(path.read_bytes()).hexdigest()}  {path.name}\n")
(dist / "SHA256SUMS.txt").write_bytes("".join(sums).encode("ascii"))
