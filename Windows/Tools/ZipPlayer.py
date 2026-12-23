"""Split the Windows archive along Unreal's native container boundaries."""
import argparse
import hashlib
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

repo = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser()
parser.add_argument("windows", type=Path, help="Output/Windows after a clean BuildPlayer run")
parser.add_argument("destination", type=Path, help="Output folder for the two ZIPs")
args = parser.parse_args()
root = args.windows.resolve(strict=True)
destination = args.destination.resolve()
if destination == root or root in destination.parents:
    raise SystemExit("Choose a destination outside the game folder")
destination.mkdir(parents=True, exist_ok=True)

# Keep only the shipping tree and its notices. Refuse unexpected files in
# the runtime directories, such as debug files or an editor user's settings.
parts = [[], []]
for path in sorted(root.rglob("*")):
    rel = path.relative_to(root)
    if path.is_symlink() or not path.resolve().is_relative_to(root):
        raise SystemExit(f"Unexpected link: {rel}")
    if not path.is_file() or rel.parts[0] not in ("Engine", "PrisonManor", "PrisonManor.exe", "NOTICES.txt"):
        continue
    if len(rel.parts) > 1:
        if rel.parts[1] in ("Saved", "Intermediate", "DerivedDataCache"):
            continue
        if path.suffix.lower() not in (".exe", ".dll", ".bin", ".cur", ".pak", ".ucas", ".utoc") and rel.as_posix() != "Engine/Config/StagedBuild_PrisonManor.ini":
            raise SystemExit(f"Review before packaging: {rel}")
    is_extra = path.name.startswith("PrisonManor-Windows") and path.suffix == ".ucas" and path.stem != "PrisonManor-Windows"
    parts[int(is_extra)].append((path, rel.as_posix()))

for required in ["PrisonManor.exe", "PrisonManor/Binaries/Win64/PrisonManor-Win64-Shipping.exe",
                 "NOTICES.txt", "PrisonManor/Content/Paks/PrisonManor-Windows.ucas",
                 "PrisonManor/Content/Paks/PrisonManor-Windows.utoc", "PrisonManor/Content/Paks/PrisonManor-Windows.pak"]:
    if not (root / required).is_file():
        raise SystemExit(f"Missing {required}")
if not parts[1]:
    raise SystemExit("Check MaxIoStorePartitionSizeMB and create a new staged build")

parts[0].append((repo / "Windows" / "Play.txt", "开始漫游.txt"))
for name in ("LICENSE.md", "LICENSE-ASSETS.md", "LICENSE-CODE.md", "LICENSES.md", "THIRD_PARTY_NOTICES.md"):
    parts[0].append((repo / name, name))
targets = [destination / f"Prison-Manor-Windows-0{i}-of-02.zip" for i in (1, 2)]
if any(t.exists() for t in targets):
    raise SystemExit("Use a fresh destination. Existing ZIPs will not be overwritten.")
for out, files in zip(targets, parts):
    with ZipFile(out, "x", ZIP_DEFLATED, compresslevel=1) as z:
        for path, rel in files:
            z.write(path, "Prison Manor/" + ("Prison Manor.exe" if rel == "PrisonManor.exe" else rel))
    if out.stat().st_size >= 2_000_000_000:
        raise SystemExit(f"Revisit partition size for {out.name}")
    with ZipFile(out) as z:
        if z.testzip() is not None:
            raise SystemExit(f"CRC failed for {out.name}")
    with out.open("rb") as stream:
        print(hashlib.file_digest(stream, "sha256").hexdigest(), out.name, flush=True)
