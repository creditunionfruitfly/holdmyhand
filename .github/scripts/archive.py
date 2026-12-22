"""Create plain ZIPs, preserving POSIX permissions and the macOS framework links."""
import hashlib
import os
from pathlib import Path
import stat
import sys
import zipfile

folder, target, platform = sys.argv[1:]
source, archive = Path(folder).resolve(), Path(target)
pending = archive.with_suffix(".zip.part")
with zipfile.ZipFile(pending, "w", zipfile.ZIP_DEFLATED) as output:
    for path in sorted(source.rglob("*")):
        rel = path.relative_to(source).as_posix()
        if platform not in ("HTML5", "macOS"):
            rel = "HoldMyHand/" + rel
        if path.is_symlink():
            link = os.readlink(path)
            if platform != "macOS" or os.path.isabs(link) or source not in path.resolve(strict=True).parents:
                raise ValueError("Unexpected link " + rel)
            info = zipfile.ZipInfo(rel)
            info.create_system = 3
            info.external_attr = (stat.S_IFLNK | 0o777) << 16
            output.writestr(info, link.encode("utf-8"))
        elif path.is_file():
            method = zipfile.ZIP_STORED if path.suffix in (".mp3", ".dfl") else zipfile.ZIP_DEFLATED
            output.write(path, rel, compress_type=method)
with zipfile.ZipFile(pending) as check:
    bad = check.testzip()
    if bad or not check.namelist():
        raise ValueError("Bad ZIP " + str(bad))
pending.replace(archive)
with archive.open("rb") as stream:
    digest = hashlib.file_digest(stream, "sha256").hexdigest() if hasattr(hashlib, "file_digest") else hashlib.sha256(stream.read()).hexdigest()
archive.with_suffix(".zip.sha256").write_text(digest + "  " + archive.name + "\n", encoding="utf-8")
