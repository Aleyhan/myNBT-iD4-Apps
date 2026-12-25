# SPDX-License-Identifier: GPL-3.0-only
# the English phrases that an app's page writes while it runs, taken from its C++ sources
from pathlib import Path
import re

from language import UNCHANGED, pattern, translated

ROOT = Path(__file__).resolve().parents[2]
SHARED = ("platform/idrive", "platform/sport-page", "platform/control-page")
# a word with a capital, alone or with more behind it, without a place for a value
SENTENCE = re.compile(r"[A-Z][a-z]+([ -][^%=]*)?$")
LITERAL = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
NAMES = ROOT / "apps/fault-codes/texts/dtc-texts.txt"


def sources(app):
    for folder in (ROOT / "apps" / app, *(ROOT / part for part in SHARED)):
        yield from (path for path in sorted(folder.rglob("*.[ch]pp")) if not path.name.startswith("test_"))


# the literals of a file as the page looks them up: adjoining ones joined and numbers as #
def literals(path):
    code = re.sub(r"//[^\n]*", "", path.read_text(encoding="utf-8"))
    code = re.sub(r'"\s*\n\s*"', "", re.sub(r"^\s*#.*$", "", code, flags=re.MULTILINE))
    for text in LITERAL.findall(code):
        text = re.sub(r"\\x([0-9A-Fa-f]{2})", lambda code: chr(int(code[1], 16)), text)
        yield re.sub(r"%0?\d*l*[ud]", "#", text)


def unit_names():
    lines = NAMES.read_text(encoding="utf-8").splitlines()
    return [line.split("|", 1)[1] for line in lines if line.startswith("A ")]


def shown(app):
    found = [text for path in sources(app) for text in literals(path)]
    return dict.fromkeys(found + (unit_names() if app == "fault-codes" else []))


# every phrase that has a translation in any language, in the order of the sources and as the page looks it up
def runtime(app):
    keys = (text if text in translated() else pattern(text) for text in shown(app))
    return [key for key in dict.fromkeys(keys) if key in translated()]


# a literal that reads like something for the driver and has no translation
def untranslated(app):
    return [text for text in shown(app) if SENTENCE.match(text) and text not in UNCHANGED and
            text not in translated() and pattern(text) not in translated()]
