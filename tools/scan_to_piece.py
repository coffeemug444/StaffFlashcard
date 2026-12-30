#!/usr/bin/env python3
"""Turns scanned or photographed sheet music into a piece for Staff Flashcard.

Give it the pages of one piece in order, as images or PDFs:

    tools/scan_to_piece.py --name "Adelita" page1.jpg page2.jpg
    tools/scan_to_piece.py adelita.pdf

The notes are recognised with homr (https://github.com/liebharc/homr), which
runs on this computer. The first run needs `--setup`, which installs homr into
its own folder and downloads its models (about 600 MB in all).

The app's "Import scan" button runs this script too, with `--choose` to ask
for the files in a dialog.

The result is a MusicXML file in the app's pieces folder. Recognition is good
but not perfect: check the piece against the paper, and fix wrong notes by
opening the file in a notation editor such as MuseScore.
"""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import venv
import xml.etree.ElementTree as ET
from pathlib import Path

HOMR_PACKAGES = ["homr==1.0.0", "onnxruntime"]
IMAGE_SUFFIXES = {".png", ".jpg", ".jpeg", ".bmp", ".tif", ".tiff", ".webp"}
PDF_DPI = 300

# The script is copied next to the app when the app is built.
HERE = Path(__file__).resolve().parent
APP_DIRECTORY = HERE if (HERE / "font.ttf").exists() else HERE.parent / "build" / "bin"
PROGRAMS = "Scripts" if os.name == "nt" else "bin"
CANCELLED = 2  # the exit code if no files were chosen


def data_directory() -> Path:
    base = os.environ.get("XDG_DATA_HOME") or str(Path.home() / ".local" / "share")
    return Path(base) / "staff-flashcard"


def homr_program() -> Path:
    return data_directory() / "omr" / PROGRAMS / ("homr.exe" if os.name == "nt" else "homr")


def fail(message: str) -> None:
    sys.exit("scan_to_piece: " + message)


def run_quietly(command: list) -> None:
    done = subprocess.run(command, capture_output=True, text=True, check=False)
    if done.returncode != 0:
        tail = "\n".join((done.stdout + done.stderr).strip().splitlines()[-5:])
        fail(f"could not install the recogniser.\n{tail}")


def set_up() -> None:
    environment = data_directory() / "omr"
    print("Installing the recogniser (about 600 MB, only once) ...", flush=True)
    venv.EnvBuilder(with_pip=True, clear=True).create(environment)
    python = environment / PROGRAMS / ("python.exe" if os.name == "nt" else "python")
    run_quietly([python, "-m", "pip", "install", "--quiet", *HOMR_PACKAGES])
    print("Downloading the recognition models ...", flush=True)
    run_quietly([homr_program(), "--init"])
    print("The recogniser is installed.", flush=True)


def choose_files() -> list[Path]:
    """Asks for the pages in a file dialog. Empty if none were chosen."""
    title = "Choose the pages of one piece"
    patterns = " ".join("*" + suffix for suffix in sorted(IMAGE_SUFFIXES | {".pdf"}))
    dialogs = [
        ["kdialog", "--title", title, "--multiple", "--separate-output",
         "--getopenfilename", str(Path.home()), f"Sheet music ({patterns})"],
        ["zenity", "--file-selection", "--multiple", "--separator=\n", "--title", title,
         f"--file-filter=Sheet music | {patterns}"],
    ]
    if "KDE" not in os.environ.get("XDG_CURRENT_DESKTOP", ""):
        dialogs.reverse()
    for dialog in dialogs:
        if shutil.which(dialog[0]) is not None:
            done = subprocess.run(dialog, capture_output=True, text=True, check=False)
            return [Path(line) for line in done.stdout.splitlines() if line.strip()]
    try:
        import tkinter
        from tkinter import filedialog
    except ImportError:
        fail("choosing files needs kdialog, zenity or Python's tkinter.")
    window = tkinter.Tk()
    window.withdraw()
    chosen = filedialog.askopenfilenames(
        title=title, filetypes=[("Sheet music", patterns), ("All files", "*")]
    )
    window.destroy()
    return [Path(name) for name in chosen]


def pages_of(source: Path, work: Path, index: int) -> list[Path]:
    """The pages of one input file as images in the work folder."""
    suffix = source.suffix.lower()
    if suffix == ".pdf":
        if shutil.which("pdftoppm") is None:
            fail("reading a PDF needs pdftoppm (from poppler).")
        prefix = work / f"{index:03d}"
        subprocess.run(
            ["pdftoppm", "-r", str(PDF_DPI), "-png", str(source), str(prefix)], check=True
        )
        pages = sorted(work.glob(f"{index:03d}-*.png"))
        if not pages:
            fail(f"{source} has no pages.")
        return pages
    if suffix in IMAGE_SUFFIXES:
        # Copied, because homr writes its results next to the image.
        page = work / f"{index:03d}{suffix}"
        shutil.copyfile(source, page)
        return [page]
    fail(f"{source} is neither a PDF nor an image.")


def recognise(pages: list[Path]) -> list[Path]:
    """Runs homr on each page and returns the MusicXML files, in order."""
    results = []
    for number, page in enumerate(pages, start=1):
        print(f"Reading page {number} of {len(pages)} ...", flush=True)
        done = subprocess.run(
            [homr_program(), str(page)], capture_output=True, text=True, check=False
        )
        result = page.with_suffix(".musicxml")
        if done.returncode != 0 or not result.exists():
            tail = "\n".join((done.stdout + done.stderr).strip().splitlines()[-5:])
            fail(f"no music was recognised on page {number}.\n{tail}")
        results.append(result)
    return results


def merge(results: list[Path], title: str) -> ET.ElementTree:
    """Joins the first part of every page into one score."""
    score = ET.parse(results[0])
    root = score.getroot()
    part = root.find("part")
    if part is None:
        fail("the recognised score has no part.")
    for result in results[1:]:
        more = ET.parse(result).getroot().find("part")
        if more is not None:
            part.extend(more.findall("measure"))
    for number, measure in enumerate(part.findall("measure"), start=1):
        measure.set("number", str(number))

    for old in root.findall("work") + root.findall("movement-title"):
        root.remove(old)
    work = ET.Element("work")
    ET.SubElement(work, "work-title").text = title
    root.insert(0, work)
    return score


def report(piece: Path) -> None:
    """Says what the app makes of the piece, if the app has been built."""
    app = APP_DIRECTORY / ("StaffFlashcard.exe" if os.name == "nt" else "StaffFlashcard")
    if not app.exists():
        return
    done = subprocess.run(
        [app, "--piece-info", str(piece)], capture_output=True, text=True, check=False
    )
    if done.returncode != 0:
        fail(f"{piece.name} was imported, but: {(done.stdout + done.stderr).strip()}")
    print(done.stdout.strip(), flush=True)


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Turn scanned sheet music for guitar into a piece for Staff Flashcard."
    )
    parser.add_argument("pages", nargs="*", type=Path, help="images or PDFs, in page order")
    parser.add_argument("--name", help="the title of the piece (default: the first file's name)")
    parser.add_argument(
        "--out",
        type=Path,
        default=APP_DIRECTORY / "pieces",
        help="where to put the piece (default: the app's pieces folder)",
    )
    parser.add_argument("--force", action="store_true", help="replace an existing piece")
    parser.add_argument(
        "--unique", action="store_true", help="add a number to the name if it is taken"
    )
    parser.add_argument(
        "--choose", action="store_true", help="ask for the pages in a file dialog"
    )
    parser.add_argument(
        "--setup-if-missing",
        action="store_true",
        help="install the recogniser first if it is not there yet",
    )
    parser.add_argument(
        "--setup", action="store_true", help="install the recogniser (about 600 MB)"
    )
    arguments = parser.parse_args()

    if arguments.choose:
        print("Choose the pages of one piece ...", flush=True)
        # Sorted, as dialogs do not keep the order of the selection.
        arguments.pages = sorted(choose_files())
        if not arguments.pages:
            sys.exit(CANCELLED)
    if arguments.setup or (arguments.setup_if_missing and not homr_program().exists()):
        set_up()
        if not arguments.pages:
            return
    if not arguments.pages:
        parser.error("give at least one image or PDF")
    if not homr_program().exists():
        fail("the recogniser is not installed yet. Run this once with --setup.")
    for source in arguments.pages:
        if not source.is_file():
            fail(f"{source} does not exist.")

    title = arguments.name or arguments.pages[0].stem
    file_name = "".join("_" if c in '/\\:*?"<>|' or ord(c) < 32 else c for c in title).strip()
    if not file_name.strip("."):
        fail("the name cannot be used as a file name.")
    target = arguments.out / (file_name + ".musicxml")
    for number in range(2, 1000):
        if not (arguments.unique and target.exists()):
            break
        target = arguments.out / f"{file_name} {number}.musicxml"
    if target.exists() and not arguments.force:
        fail(f"{target} exists already. Use --force to replace it, or another --name.")

    with tempfile.TemporaryDirectory(prefix="scan_to_piece-") as work_name:
        work = Path(work_name)
        pages = []
        for index, source in enumerate(arguments.pages):
            pages += pages_of(source, work, index)
        score = merge(recognise(pages), title)
        arguments.out.mkdir(parents=True, exist_ok=True)
        score.write(target, encoding="UTF-8", xml_declaration=True)

    print(f"Wrote {target}", flush=True)
    report(target)


if __name__ == "__main__":
    main()
