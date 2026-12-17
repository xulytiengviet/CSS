"""Audit CVNSS4 ZIPs without launching, loading or modifying any program in them."""
import argparse
from hashlib import sha256
from io import BytesIO
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parent.parent
ARCHES = {"x64": 0x8664, "x86": 0x14C}
LIMIT = 8 * 1024 * 1024


def check(ok, reason):
    if not ok:
        raise ValueError(reason)


def digest(data):
    return sha256(data).hexdigest()


def pe_info(data, machine, dll):
    check(len(data) >= 64 and data[:2] == b"MZ", "Invalid DOS header")
    header, = struct.unpack_from("<I", data, 60)
    check(header + 24 <= len(data), "Missing PE header")
    magic, target = struct.unpack_from("<4sH", data, header)
    check(magic == b"PE\0\0" and target == machine, "Wrong architecture")
    flags, = struct.unpack_from("<H", data, header + 22)
    check(bool(flags & 0x2000) == dll, "Wrong PE file type")


def embedded_core(exe, machine):
    # Read the length-prefixed .NET resource as data. Do not load the assembly.
    check(b"CvnssCore.dll\0" in exe, "Missing core resource name")
    start = 0
    candidates = []
    while True:
        start = exe.find(b"MZ", start + 1)
        if start < 0:
            break
        if start < 4:
            continue
        size, = struct.unpack_from("<I", exe, start - 4)
        if 64 <= size <= len(exe) - start:
            core = exe[start:start + size]
            try:
                pe_info(core, machine, True)
            except ValueError:
                continue
            candidates.append(core)
            check(len(candidates) == 1, "Multiple embedded DLLs")
    check(len(candidates) == 1, "Missing embedded DLL")
    return candidates[0]


def collect(folder, build=None):
    lines = (folder / "SHA256SUMS.txt").read_text(encoding="ascii").splitlines()
    checks = {}
    for line in lines:
        checksum, name = line.split()
        check(name not in checks, "Duplicate checksum entry")
        checks[name] = checksum
    check(set(checks) == {f"CVNSS4-Windows-{a}.zip" for a in ARCHES}, "Unexpected manifest")
    files = {}
    for arch, machine in ARCHES.items():
        name = f"CVNSS4-Windows-{arch}.zip"
        path = folder / name
        check(path.stat().st_size <= LIMIT, "Unexpected archive size")
        raw = path.read_bytes()
        check(digest(raw) == checks[name], f"SHA-256 mismatch for {name}")
        files[name] = raw
        with ZipFile(BytesIO(raw)) as z:
            check(sorted(z.namelist()) == ["CVNSS4.exe", "Huongdan.txt"], "Unexpected ZIP entries")
            check(all(i.file_size <= LIMIT and not i.flag_bits & 1 for i in z.infolist()),
                  "Encrypted or oversized ZIP entry")
            z.read("Huongdan.txt").decode("utf-8-sig")
            exe = z.read("CVNSS4.exe")
        pe_info(exe, machine, False)
        files[f"{arch}/CVNSS4.exe"] = exe
        files[f"{arch}/CvnssCore.dll"] = embedded_core(exe, machine)
        if build:
            for binary in ("CVNSS4.exe", "CvnssCore.dll"):
                check(files[f"{arch}/{binary}"] == (build / arch / binary).read_bytes(),
                      f"Build mismatch for {arch}/{binary}")
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--folder", type=Path, default=ROOT / "downloads")
    parser.add_argument("--compare-build", type=Path, help="Directory containing x64 and x86 builds")
    parser.add_argument("--defender", action="store_true", help="Scan disposable copies on Windows")
    parser.add_argument("--require-signer", metavar="THUMBPRINT",
                        help="Require valid timestamped Authenticode signatures on both EXEs and DLLs")
    args = parser.parse_args()
    if args.require_signer is not None:
        if not args.defender or len(args.require_signer) != 40 or any(
                c not in "0123456789abcdefABCDEF" for c in args.require_signer):
            parser.error("--require-signer needs --defender and a 40-character certificate thumbprint")
    files = collect(args.folder, args.compare_build)
    for name, data in files.items():
        print(digest(data), name, flush=True)
    print("Integrity checks passed. Checksums do not establish safety.", flush=True)
    if args.defender:
        with TemporaryDirectory(prefix="CVNSS4-review-") as tmp:
            for name, data in files.items():
                target = Path(tmp) / name
                target.parent.mkdir(exist_ok=True)
                target.write_bytes(data)
            cmd = ["powershell.exe", "-NoProfile", "-NonInteractive", "-File",
                   str(ROOT / "tools" / "scan-defender.ps1"), tmp]
            if args.require_signer:
                cmd += ["-RequireSigner", args.require_signer]
            subprocess.run(cmd, check=True)
            for name, data in files.items():
                check((Path(tmp) / name).read_bytes() == data, f"Changed during scan: {name}")


if __name__ == "__main__":
    main()
