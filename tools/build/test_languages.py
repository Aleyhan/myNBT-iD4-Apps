# SPDX-License-Identifier: GPL-3.0-only
# the language files and how a phrase is looked up in them; usage: python tools/build/test_languages.py
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from language import FOLDER, Language, pattern, tags
from phrases import runtime, untranslated

APPS = [path.parent.name for path in sorted((FOLDER.parents[1] / "apps").glob("*/page"))]


class Files(unittest.TestCase):
    def setUp(self):
        self.files = {tag: json.loads((FOLDER / f"{tag}.json").read_text(encoding="utf-8")) for tag in tags()}

    # a unit may have a translation in one language and stay as it is in another
    def test_every_language_has_the_same_phrases(self):
        common = set.intersection(*(set(data["words"]) for data in self.files.values()))
        for tag, data in self.files.items():
            missing = [key for key in data["words"] if key not in common]
            self.assertTrue(all(tag in ("ru", "uk") for _ in missing), (tag, missing))

    def test_numbers_and_signs(self):
        for tag, data in self.files.items():
            for words in (data["words"], *data.get("apps", {}).values()):
                for key, text in words.items():
                    self.assertEqual(key.count("#"), text.count("#"), (tag, key))
                    self.assertTrue(text.strip() == text and text and "\t" not in text and "\n" not in text, (tag, key))
                    self.assertTrue(all(ord(char) < 0x10000 for char in text), (tag, key))
                    self.assertLess(len(text.encode()), 200, (tag, key))

    # the page takes a file of at most 32 KB
    def test_size_of_the_phrases_of_an_app(self):
        for tag in tags():
            for app in APPS:
                language = Language(tag, app)
                size = sum(len(phrase) + len(language.say(phrase).encode()) + 2 for phrase in runtime(app))
                self.assertLess(size, 32000, (tag, app))

    def test_pages_have_no_phrase_without_a_translation(self):
        for app in APPS:
            self.assertEqual(untranslated(app), [], app)


    # a sentence that the page puts together from pieces is never found
    def test_sentences_about_faults_are_whole_in_the_page(self):
        page = runtime("fault-codes")
        counted = [key for key in Language("pl", "fault-codes").words if "#" in key and ("fault" in key or "unit" in key)]
        self.assertGreater(len(counted), 8)
        self.assertEqual([key for key in counted if key not in page], [])


class Lookup(unittest.TestCase):
    def test_numbers(self):
        self.assertEqual(pattern("17.6 of 200"), "#.# of #")
        polish = Language("pl", "fault-codes")
        self.assertEqual(polish.say("13 faults in 6 of 14 units"), "Błędy: 13, sterowniki: 6 z 14")
        self.assertEqual(polish.say("Engine 2"), "Silnik 2")

    def test_capitals_and_words_of_one_app(self):
        self.assertEqual(Language("de", "tuning-health").say("OIL"), "ÖL")
        self.assertEqual(Language("tr", "trip-and-fuel").say("CHARGE AIR"), "HAVA")
        self.assertEqual(Language("tr", "particulate-filter").say("REGENERATION LOCKED"), "REJENERASYON KİLİTLİ")
        self.assertNotEqual(Language("pl", "boost-sport").say("Speed"), Language("pl", "acceleration-timer").say("Speed"))

    def test_a_missing_phrase_is_reported_and_a_unit_is_not(self):
        language = Language("pl", "battery")
        self.assertEqual([language.say(text) for text in ("KM/H", "12.5", "NEW WORDS")], ["KM/H", "12.5", "NEW WORDS"])
        self.assertEqual(language.missing, {"NEW WORDS"})


if __name__ == "__main__":
    unittest.main()
