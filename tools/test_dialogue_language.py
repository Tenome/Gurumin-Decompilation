"""Round-trip test of the Dialogue tool's language-pack mode.

    python tools/test_dialogue_language.py <game folder>

Copies bin\\map.itm and two 3ddata\\open*.itm scripts into a temporary scratch "game folder" (nothing is written
to the real one), then checks: UTF-8 save and reload, unchanged lines identical to the game's text, characters that
Shift-JIS lacks accepted for a language pack and refused for a mod folder, emoji refused, language name rules.
"""
import glob
import os
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dialogue_tool as dt  # noqa: E402

SPANISH_LINE = "¿Qué tal, Parin? ¡Ñandú!"


def copy_scratch_game(game, scratch):
    os.makedirs(os.path.join(scratch, "bin"))
    os.makedirs(os.path.join(scratch, "3ddata"))
    shutil.copy(os.path.join(game, "bin", "map.itm"), os.path.join(scratch, "bin"))
    scenes = [p for p in sorted(glob.glob(os.path.join(game, "3ddata", "open*.itm")))
              if dt.is_scene(dt.load_plain(p))][:2]
    for path in scenes:
        shutil.copy(path, os.path.join(scratch, "3ddata"))


def load_pack_sources(game, language):
    return [(name, rel, dt.load_language_plain(game, language, rel)[0]) for name, rel in dt.text_files(game)]


def changes_for(sources, first_texts):
    """Change the first line of the first Message of map.itm and of the first subtitle of each scene."""
    by_file = {}
    for name, _rel, plain in sources:
        entries = dt.parse_file(plain, name, dt.LANGUAGE_ENCODING)
        entry = next(e for e in entries if e["kind"] in ("Message", "Subtitle"))
        texts = list(entry["texts"])
        texts[0] = first_texts
        by_file[name] = (plain, [(entry, texts)], entry)
    return by_file


def main():
    game = sys.argv[1]
    scratch = tempfile.mkdtemp(prefix="dialogue_language_test_")
    try:
        copy_scratch_game(game, scratch)
        run(scratch)
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    print("ok")


def run(scratch):
    for bad in ("", "English", "english", "a/b", "..", "Span\\ish", "Español"):
        try:
            dt.check_language_name(bad)
        except ValueError:
            continue
        raise SystemExit("language name accepted: %r" % bad)
    assert dt.check_language_name("Spanish 2-b_c") == "Spanish 2-b_c"
    assert dt.check_language_name("Japanese") == "Japanese"

    sources = load_pack_sources(scratch, "Spanish")
    assert [n for n, _r, _p in sources][0] == "map.itm" and len(sources) == 3, [n for n, _r, _p in sources]
    for name, rel, plain in sources:
        game_plain = dt.load_plain(os.path.join(scratch, rel))
        assert plain == game_plain.decode("cp932").encode("utf-8")

    try:
        dt.encode_text(SPANISH_LINE, False, "cp932")
    except ValueError as exc:
        assert "¿" in str(exc) and "Ñ" in str(exc), exc
    else:
        raise SystemExit("mod mode accepted characters Shift-JIS lacks")
    # The English game's rules: dialogue spaces and commas full-width, subtitle commas '^' (fields are comma
    # separated), letters and the punctuation the game reads as one byte unchanged.
    assert dt.encode_text(SPANISH_LINE, False, "utf-8").decode("utf-8") == "¿Qué\u3000tal，\u3000Parin?\u3000¡Ñandú!"
    assert dt.encode_text(SPANISH_LINE, False, "utf-8", subtitle=True).decode("utf-8") == "¿Qué tal^ Parin? ¡Ñandú!"
    assert dt.encode_text('Say "hi"; it\'s 1-2.', False, "utf-8").decode("utf-8") == "Say\u3000”hi”；\u3000it's\u30001-2."
    for refused in ("emoji \U0001F600", "two\nlines"):
        try:
            dt.encode_text(refused, False, "utf-8")
        except ValueError:
            continue
        raise SystemExit("language mode accepted %r" % refused)

    for name, (plain, changes, entry) in changes_for(sources, SPANISH_LINE).items():
        rel = next(r for n, r, _p in sources if n == name)
        path = dt.language_text_path(scratch, "Spanish", rel)
        assert path.endswith(rel + ".txt") and os.sep + "languages" + os.sep + "Spanish" + os.sep + "text" in path
        dt.save_language_plain(dt.apply(plain, changes), path)
        saved = open(path, "rb").read()
        assert saved.startswith(b"\xef\xbb\xbf")
        saved.decode("utf-8-sig")

    reloaded = load_pack_sources(scratch, "Spanish")
    for (name, rel, before), (_n, _r, after) in zip(sources, reloaded):
        entries_before = dt.parse_file(before, name, "utf-8")
        entries_after = dt.parse_file(after, name, "utf-8")
        assert len(entries_before) == len(entries_after)
        different = [(b, a) for b, a in zip(entries_before, entries_after) if b["texts"] != a["texts"]]
        assert len(different) == 1, (name, len(different))
        subtitle = different[0][1]["kind"] == "Subtitle"
        assert different[0][1]["texts"][0] == dt.english_game_text(SPANISH_LINE, subtitle)
        assert before.count(b"\n") == after.count(b"\n")
        game_plain = dt.load_plain(os.path.join(scratch, rel))
        assert unchanged_lines_match_game(after, game_plain, different[0][1]), name
    print("map.itm.txt and scenes: UTF-8 with BOM, one changed entry each, other lines identical to the game's")

    for name, rel, plain in reloaded:
        pack_plain, _source = dt.load_language_plain(scratch, "Spanish", rel)
        assert pack_plain == plain
    assert dt.utf8_plain_from_file("ñ".encode("cp932", "replace") + "日本".encode("cp932")) == "?日本".encode("utf-8")
    fresh = dt.load_language_plain(scratch, "Other", reloaded[0][1])
    assert fresh[1].endswith(os.path.join("bin", "map.itm")) and fresh[0] == sources[0][2]


def unchanged_lines_match_game(after_utf8, game_cp932, changed_entry):
    """Every line except the changed one re-encodes to the game's original bytes."""
    after_lines = after_utf8.split(b"\n")
    game_lines = game_cp932.split(b"\n")
    changed_line = after_utf8[:changed_entry["spans"][0][0]].count(b"\n")
    for number, (a, g) in enumerate(zip(after_lines, game_lines)):
        if number != changed_line and a.decode("utf-8").encode("cp932", "replace") != g:
            return False
    return len(after_lines) == len(game_lines)


if __name__ == "__main__":
    main()
