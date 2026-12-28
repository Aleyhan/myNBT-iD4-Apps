# SPDX-License-Identifier: GPL-3.0-only
# build the Favorites page, its localized texts, PNG/XML database and QNX diagnostic reader
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "build/favorites"
NAME = "Favorites"
sys.path.insert(0, str(ROOT / "tools/build"))
sys.path.insert(0, str(ROOT / "platform/sport-page/panel"))
sys.path.insert(0, str(HERE / "panel"))
import qnx_toolchain as qnx
from idrive_page import build_images, build_library, write_symbols, write_texts
from session_log import build_session_log
from layout import Panel

PROGRAMS = ("nbt_sport", "nbt_fav_check", "nbt_log")


def build_assets(stage):
    xml = stage / f"{NAME}.xml"
    build_images(stage / f"{NAME}_ALL_Images.zip", Panel().generate(xml))
    shutil.copyfile(HERE / f"page/{NAME}.manifest", stage / f"{NAME}.manifest")
    write_texts(stage / f"{NAME}_ALL_Texts.zip", ("Favorites", "Favorites"), xml)


def page(args, stage):
    shared = ROOT / "platform/sport-page"
    files = ("page.cpp", "visit.cpp", "subscriptions.cpp", "reports.cpp", "tick.cpp", "task.cpp", "popup.cpp", "settings.cpp")
    sources = [HERE / "page/entry.cpp", *(shared / f for f in files)]
    sources += ["-DSPORT_PAGE_CHANNELS=sport::channelCount", "-DSPORT_PAGE_RAW_LIMIT=0xFFFFFFFFu", HERE / "reader/files.cpp"]
    library = stage / f"lib{NAME}.so"
    nm, providers = build_library(args, library, sources)
    write_symbols(library, nm, providers, stage / "symbols.txt")
    build_assets(stage)


def check_program(binary):
    most = ROOT / "platform/most-dsi"
    sources = [HERE / "reader/nbt_fav_check.cpp", most / "dsi_client.cpp", most / "most/client.cpp"]
    command = [qnx.tool("qcc"), *qnx.CXX_FLAGS, "-I" + most.as_posix(), "-I" + ROOT.as_posix(),
               *(path.as_posix() for path in sources), "-o", binary.as_posix(), "-lm"]
    subprocess.run(command, cwd=binary.parent, check=True)


def package(stage, folder):
    payload = folder / "payload"
    payload.mkdir(exist_ok=True)
    with ZipFile(folder / f"{NAME}.zip", "w") as archive:
        for path in sorted(stage.iterdir()):
            if path.name != "symbols.txt":
                info = ZipInfo(f"{NAME}/" + path.name)
                info.create_system = 3
                info.external_attr = (0o100755 if path.name in PROGRAMS else 0o100644) << 16
                archive.writestr(info, path.read_bytes(), compress_type=ZIP_DEFLATED)
            path.replace(payload / path.name)


def main():
    parser = argparse.ArgumentParser()
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--hu", type=Path, help="root of the extracted NBT filesystem")
    source.add_argument("--fw", type=Path, default=ROOT / "local/hmi-libs", help="two Classic framework libraries")
    parser.add_argument("--assets-only", action="store_true", help="generate and verify XML, PNGs and Texts only")
    args = parser.parse_args()
    folder = OUT / "page"
    folder.mkdir(exist_ok=True, parents=True)
    if args.assets_only:
        with tempfile.TemporaryDirectory(dir=folder) as temp:
            stage = Path(temp)
            build_assets(stage)
            payload = OUT / "assets"
            payload.mkdir(exist_ok=True)
            for path in sorted(stage.iterdir()):
                path.replace(payload / path.name)
        print(OUT / "assets")
        return
    args.sdp = qnx.sdp_root()
    args.fw = (args.hu / "opt/hmi/lib" if args.hu else args.fw).resolve()
    qnx.use_toolchain()
    os.environ["TMP"] = os.environ["TEMP"] = str(folder)
    reader = [ROOT / "platform/sport-reader/build.py", "--files", HERE / "reader/files.cpp", "--out", OUT / "reader"]
    subprocess.run([sys.executable, "-B", *reader], cwd=ROOT, check=True)
    with tempfile.TemporaryDirectory(dir=folder) as temp:
        stage = Path(temp)
        page(args, stage)
        shutil.copyfile(OUT / "reader/nbt_sport", stage / "nbt_sport")
        check_program(stage / "nbt_fav_check")
        build_session_log(stage / "nbt_log")
        package(stage, folder)
    print(folder / f"{NAME}.zip")


if __name__ == "__main__":
    main()
