#!/usr/bin/env python3
"""Validate the word lists in data/ (Python standard library only).

Usage:  python3 tools/validate_data.py [data folder] [--native de]

Checks
  profiles     data/<lang>/language.tsv: header, allowed keys, name and answer_article once,
               valid x=y pairs (same rules as the C++ program)
  files        data/<lang>/<level>/<NN_topic>.tsv: CEFR level folder, file name pattern,
               exact header (id, word, context, hint, example_sentence), field count,
               no empty field except the optional context, no empty file
  ids          <topic>_<NNNN> matching the file's topic, unique per language across all levels;
               each topic at most once per level; native language: the numbers of a topic continue
               across levels (every A2 number is higher than all A1 numbers of the topic, ...)
  master       every ID of a target language exists in the native language, in the same
               level and chapter file; native IDs without translation are warnings
  duplicates   native language: the same word twice is a meaning pair and needs a different,
               non-empty context per entry (listed as a note); target languages: the same word
               twice is a collision, every answer counts (listed as a note, no context allowed)
  context      only for meaning pairs, at most 30 characters, no brackets, and it must not
               reveal the target answer of the same ID
  hints        a hint must not contain its own answer word (article removed, case ignored)
  gaps         example sentences: gap marks {…} (answers separated by " | ") only in target
               languages, well formed (no nesting, nothing empty), exactly one gap per target sentence
  extra gaps   data/<lang>/<level>/gaps/<NN_topic>.tsv (id, sentence): target languages only,
               a chapter file of the same name must exist and contain the id, one gap per
               sentence, no sentence twice (also not the word's example sentence)
  grammar      data/<lang>/<level>/grammar/<NN_rule>/pack.tsv (key/value: title, rule, mistake,
               correction, optional forms_header), optional forms.tsv (label, forms) and
               exercises.tsv (id, stage, prompt, cue, choices, answer, translation, explanation,
               words): target languages only, ids <rule>_<NNNN> unique, 3-5 examples and at least
               one exercise of each stage, per stage the rules in check_exercise, every word id
               and key word (optional key_words in pack.tsv) exists, no sentence twice in a pack;
               the note names the chapter where each pack appears (first chapter of the chain
               from which 80 % of its words and all key words are introduced)

Exit code 0 if there are no errors, 1 otherwise. Warnings and notes do not fail the run.
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

WORD_LIST_HEADER = ["id", "word", "context", "hint", "example_sentence"]
GAP_HEADER = ["id", "sentence"]
GAP_FOLDER = "gaps"
GRAMMAR_FOLDER = "grammar"
PACK_HEADER = ["key", "value"]
PACK_KEYS = ["title", "rule", "mistake", "correction"]
FORMS_KEY = "forms_header"
KEY_WORDS_KEY = "key_words"
FORMS_HEADER = ["label", "forms"]
EXERCISE_HEADER = ["id", "stage", "prompt", "cue", "choices", "answer", "translation", "explanation", "words"]
WORD_SHARE = 0.8  # a pack appears and unlocks when 80 % of its words are introduced / learned
STAGES = ["example", "recognize", "complete", "apply"]
PACK_FOLDER = re.compile(r"^\d\d_([a-z0-9]+(?:_[a-z0-9]+)*)$")
OPTIONAL_COLUMNS = {"context"}
PROFILE_HEADER = ["key", "value"]
CEFR_LEVELS = ["A1", "A2", "B1", "B2", "C1", "C2"]
CHAPTER_NAME = re.compile(r"^(\d\d)_([a-z0-9]+(?:_[a-z0-9]+)*)\.tsv$")
ID_PATTERN = re.compile(r"^([a-z0-9]+(?:_[a-z0-9]+)*)_(\d{4})$")
SHORT_WORD = 4  # answer words shorter than this only match whole hint words (or their start)
MAX_CONTEXT = 30


# ---------------------------------------------------------------- data model

@dataclass
class Profile:
    code: str
    name: str = ""
    articles: list[str] = field(default_factory=list)
    article_optional: bool = False
    spellings: list[tuple[str, str]] = field(default_factory=list)


@dataclass
class Entry:
    id: str
    word: str
    context: str
    hint: str
    example: str
    level: str
    chapter: str  # file name, e.g. 01_family.tsv
    line: int

    @property
    def where(self) -> str:
        return f"{self.level}/{self.chapter}:{self.line}"


@dataclass
class Report:
    errors: list[str] = field(default_factory=list)
    warnings: list[str] = field(default_factory=list)
    notes: list[str] = field(default_factory=list)

    def error(self, text: str) -> None:
        self.errors.append(text)

    def warning(self, text: str) -> None:
        self.warnings.append(text)

    def note(self, text: str) -> None:
        self.notes.append(text)


# ---------------------------------------------------------------- reading files

def read_tsv(path: Path, header: list[str], report: Report) -> list[tuple[int, list[str]]] | None:
    """Returns (line number, fields) for every non-empty data line, or None if the file is invalid."""
    try:
        text = path.read_bytes().decode("utf-8")
    except UnicodeDecodeError:
        report.error(f"{path}: not valid UTF-8")
        return None
    text = text.removeprefix("﻿")
    lines = text.splitlines()
    if not lines:
        report.error(f"{path}: file is empty")
        return None
    if lines[0].split("\t") != header:
        report.error(f"{path}:1: header must be: {'<TAB>'.join(header)}")
        return None
    rows = []
    for number, line in enumerate(lines[1:], start=2):
        if not line.strip():
            continue
        fields = line.split("\t")
        if len(fields) != len(header):
            report.error(f"{path}:{number}: expected {len(header)} fields, found {len(fields)}")
            continue
        rows.append((number, fields))
    return rows


def parse_pair(value: str, single_target: bool) -> bool:
    source, sep, target = value.partition("=")
    return bool(sep) and len(source) == 1 and len(target) >= 1 and (not single_target or len(target) == 1)


def load_profile(data: Path, code: str, report: Report) -> Profile | None:
    path = data / code / "language.tsv"
    if not path.exists():
        report.error(f"{path}: language profile is missing")
        return None
    rows = read_tsv(path, PROFILE_HEADER, report)
    if rows is None:
        return None
    profile = Profile(code)
    names = rules = 0
    ok = True
    for number, (key, value) in rows:
        problem = ""
        if key == "name":
            names += 1
            profile.name = value
            problem = "name is empty" if not value else ""
        elif key == "article":
            profile.articles.append(value)
            problem = "article must be one word" if not value or " " in value else ""
        elif key == "answer_article":
            rules += 1
            profile.article_optional = value == "optional"
            problem = "" if value in ("required", "optional") else "answer_article must be required or optional"
        elif key in ("spelling", "accent"):
            if not parse_pair(value, key == "accent"):
                problem = f"{key} must look like x=y, found '{value}'"
            elif key == "spelling":
                profile.spellings.append(tuple(value.split("=", 1)))
        else:
            problem = f"unknown key '{key}'"
        if problem:
            report.error(f"{path}:{number}: {problem}")
            ok = False
    if names != 1:
        report.error(f"{path}: 'name' must appear exactly once")
        ok = False
    if rules != 1:
        report.error(f"{path}: 'answer_article' must appear exactly once")
        ok = False
    return profile if ok else None


def check_chapter_file(path: Path, report: Report) -> str | None:
    """Returns the topic of a valid chapter file name."""
    match = CHAPTER_NAME.match(path.name)
    if not match:
        report.error(f"{path}: file name must look like 01_topic.tsv (lower case, digits, underscores)")
        return None
    return match.group(2)


def check_row(path: Path, number: int, fields: list[str], topic: str, report: Report) -> bool:
    ok = True
    for column, value in zip(WORD_LIST_HEADER, fields):
        if not value.strip() and column not in OPTIONAL_COLUMNS:
            report.error(f"{path}:{number}: '{column}' is empty")
            ok = False
        elif value and value != value.strip():
            report.error(f"{path}:{number}: '{column}' has spaces at the start or end")
            ok = False
    match = ID_PATTERN.match(fields[0])
    if not match:
        report.error(f"{path}:{number}: id '{fields[0]}' must look like {topic}_0001")
        ok = False
    elif match.group(1) != topic:
        report.error(f"{path}:{number}: id '{fields[0]}' must start with the file topic '{topic}_'")
        ok = False
    return ok


def load_entries(data: Path, code: str, report: Report) -> list[Entry]:
    entries: list[Entry] = []
    language_folder = data / code
    for level_folder in sorted(p for p in language_folder.iterdir() if p.is_dir()):
        if level_folder.name not in CEFR_LEVELS:
            report.error(f"{level_folder}: unknown level folder (expected one of {', '.join(CEFR_LEVELS)})")
            continue
        topics: dict[str, str] = {}
        for path in sorted(level_folder.iterdir()):
            if path.name in (GAP_FOLDER, GRAMMAR_FOLDER) and path.is_dir():
                continue  # extra gap sentences and grammar packs have their own checks
            if path.suffix != ".tsv":
                report.warning(f"{path}: ignored (not a .tsv file)")
                continue
            topic = check_chapter_file(path, report)
            if topic is not None and topic in topics:
                report.error(f"{path}: topic '{topic}' already used by {topics[topic]} in {level_folder.name}"
                             " (one file per topic and level)")
            elif topic is not None:
                topics[topic] = path.name
            rows = read_tsv(path, WORD_LIST_HEADER, report)
            if topic is None or rows is None:
                continue
            if not rows:
                report.error(f"{path}: chapter has no words (empty files are not allowed)")
            for number, fields in rows:
                if check_row(path, number, fields, topic, report):
                    entries.append(Entry(*fields, level_folder.name, path.name, number))
    return entries


# ---------------------------------------------------------------- text helpers

def alternatives(word: str) -> list[str]:
    return [part.strip() for part in word.split(" | ") if part.strip()]


def normalize(text: str, profile: Profile) -> str:
    text = " ".join(text.lower().split())
    for source, target in profile.spellings:
        text = text.replace(source.lower(), target.lower())
    return text


def without_article(text: str, profile: Profile) -> str:
    first, _, rest = text.partition(" ")
    articles = {article.lower() for article in profile.articles}
    return rest if rest and first in articles else text


def answer_core(word: str, profile: Profile) -> str:
    """The word without its article, for the hint check."""
    return without_article(normalize(word, profile), profile)


def comparison_key(word: str, profile: Profile) -> str:
    """When two words count as the same question or answer: like the program, the article is only
    ignored if the profile says answer_article optional."""
    text = normalize(word, profile)
    return without_article(text, profile) if profile.article_optional else text


def tokens(text: str) -> list[str]:
    return re.findall(r"[^\W\d_]+", text)


def hint_reveals(hint: str, core: str, profile: Profile) -> bool:
    hint_tokens = tokens(normalize(hint, profile))
    for part in tokens(core):
        if len(part) < 2 or part in {article.lower() for article in profile.articles}:
            continue  # single letters (U-Bahn, T-Shirt) and articles reveal nothing
        if len(part) >= SHORT_WORD:
            if any(part in token for token in hint_tokens):
                return True
        elif any(token.startswith(part) for token in hint_tokens):
            return True
    return False


# ---------------------------------------------------------------- checks

def check_unique_ids(entries: list[Entry], code: str, report: Report) -> dict[str, Entry]:
    by_id: dict[str, Entry] = {}
    for entry in entries:
        if entry.id in by_id:
            report.error(f"{code}/{entry.where}: duplicate id {entry.id} (first in {by_id[entry.id].where})")
        else:
            by_id[entry.id] = entry
    return by_id


def highest_numbers(entries: list[Entry]) -> dict[tuple[str, str], int]:
    """Highest ID number per (topic, level). Entries with an invalid ID or level are skipped."""
    highest: dict[tuple[str, str], int] = {}
    for entry in entries:
        match = ID_PATTERN.match(entry.id)
        if match is None or entry.level not in CEFR_LEVELS:
            continue
        key = (match.group(1), entry.level)
        highest[key] = max(highest.get(key, 0), int(match.group(2)))
    return highest


def check_numbering_across_levels(entries: list[Entry], code: str, report: Report) -> None:
    """Numbers continue per topic across levels: each ID must be higher than every ID of the same
    topic in a lower level. O(n * number of levels)."""
    highest = highest_numbers(entries)
    for entry in entries:
        match = ID_PATTERN.match(entry.id)
        if match is None or entry.level not in CEFR_LEVELS:
            continue
        topic, number = match.group(1), int(match.group(2))
        for lower in CEFR_LEVELS[:CEFR_LEVELS.index(entry.level)]:
            top = highest.get((topic, lower), 0)
            if number <= top:
                report.error(f"{code}/{entry.where}: id {entry.id} must be higher than {topic}_{top:04d} "
                             f"in {lower} (numbers continue per topic across levels)")
                break


def duplicate_groups(entries: list[Entry], profile: Profile, report: Report) -> dict[str, list[Entry]]:
    """Groups entries by their normalized word (each alternative counts), keyed by the word as first
    written in the files. Reports an alternative that appears twice in the same entry."""
    groups: dict[str, list[Entry]] = {}
    display: dict[str, str] = {}
    for entry in entries:
        for alternative in alternatives(entry.word):
            key = comparison_key(alternative, profile)
            group = groups.setdefault(display.setdefault(key, alternative), [])
            if entry in group:
                report.error(f"{profile.code}/{entry.where}: '{alternative}' appears twice in {entry.id}")
            else:
                group.append(entry)
    return groups


def check_meaning_pair(word: str, group: list[Entry], code: str, report: Report) -> None:
    """Native language: the same word twice is a meaning pair and needs distinct contexts."""
    for entry in group:
        if not entry.context:
            report.error(f"{code}/{entry.where}: '{word}' also exists as "
                         f"{', '.join(e.id for e in group if e is not entry)}; a meaning pair needs a context")
    contexts = [entry.context for entry in group if entry.context]
    if len(contexts) != len(set(contexts)):
        report.error(f"{code}: meaning pair '{word}' ({', '.join(e.id for e in group)}) needs different contexts")
    if all(entry.context for entry in group):
        report.note(f"{code}: meaning pair '{word}': " + " / ".join(f"{e.id} ({e.context})" for e in group))


def check_duplicates(entries: list[Entry], profile: Profile, is_native: bool, report: Report) -> None:
    paired: set[str] = set()
    for word, group in duplicate_groups(entries, profile, report).items():
        if len(group) < 2:
            continue
        paired.update(entry.id for entry in group)
        if is_native:
            check_meaning_pair(word, group, profile.code, report)
        else:
            report.note(f"{profile.code}: collision '{word}': {', '.join(e.id for e in group)} "
                        "- every answer of these cards counts as correct")
    for entry in entries:
        if entry.context and not is_native:
            report.error(f"{profile.code}/{entry.where}: context is only used in the native language")
        elif entry.context and entry.id not in paired:
            report.error(f"{profile.code}/{entry.where}: context '{entry.context}' is only allowed for meaning pairs")


def check_context_format(entries: list[Entry], code: str, report: Report) -> None:
    for entry in entries:
        if len(entry.context) > MAX_CONTEXT:
            report.error(f"{code}/{entry.where}: context is longer than {MAX_CONTEXT} characters")
        if any(bracket in entry.context for bracket in "()[]"):
            report.error(f"{code}/{entry.where}: context must not contain brackets (the program adds them)")


def check_hints(entries: list[Entry], profile: Profile, report: Report) -> None:
    for entry in entries:
        for alternative in alternatives(entry.word):
            if hint_reveals(entry.hint, answer_core(alternative, profile), profile):
                report.error(f"{profile.code}/{entry.where}: hint '{entry.hint}' reveals the answer '{alternative}'")


def check_against_master(target: dict[str, Entry], master: dict[str, Entry], profile: Profile, native: str,
                         report: Report) -> None:
    code = profile.code
    for entry_id, entry in target.items():
        original = master.get(entry_id)
        if original is None:
            report.error(f"{code}/{entry.where}: id {entry_id} does not exist in the master list ({native})")
            continue
        if (original.level, original.chapter) != (entry.level, entry.chapter):
            report.error(f"{code}/{entry.where}: id {entry_id} belongs to {native}/{original.level}/{original.chapter}")
        # The native context is shown with the native question; it must not reveal the target answer.
        for alternative in alternatives(entry.word):
            if original.context and hint_reveals(original.context, answer_core(alternative, profile), profile):
                report.error(f"{native}/{original.where}: context '{original.context}' reveals the "
                             f"{code} answer '{alternative}'")
    missing = sorted(set(master) - set(target))
    if missing:
        report.warning(f"{code}: {len(missing)} master ids not translated yet (e.g. {', '.join(missing[:3])})")


def parse_gaps(text: str) -> tuple[int, str]:
    """Counts the gaps {…} in a text (same rules as Engine/GapText). Returns (count, error)."""
    count = 0
    position = 0
    while True:
        start = next((i for i in range(position, len(text)) if text[i] in "{}"), -1)
        if start < 0:
            return count, ""
        if text[start] == "}":
            return count, f"'}}' at position {start + 1} has no '{{'"
        end = next((i for i in range(start + 1, len(text)) if text[i] in "{}"), -1)
        if end < 0:
            return count, f"'{{' at position {start + 1} is never closed"
        if text[end] == "{":
            return count, f"'{{' at position {end + 1} is inside another gap"
        if any(not answer.strip() for answer in text[start + 1:end].split("|")):
            return count, f"gap at position {start + 1} is empty or has an empty answer"
        count += 1
        position = end + 1


def check_gaps(entries: list[Entry], code: str, is_native: bool, report: Report) -> None:
    for entry in entries:
        count, error = parse_gaps(entry.example)
        if error:
            report.error(f"{code}/{entry.where}: example sentence: {error}")
        elif is_native and count:
            report.error(f"{code}/{entry.where}: gap marks {{…}} are only allowed in target languages")
        elif not is_native and count != 1:
            report.error(f"{code}/{entry.where}: example sentence has {count} gaps, word lists need exactly one")


def filled(text: str) -> str:
    """The sentence as shown without gaps (main form of every gap), for duplicate checks."""
    return re.sub(r"\{([^{}|]*)[^{}]*\}", lambda m: m.group(1).strip(), text).strip()


def check_gap_files(data: Path, code: str, is_native: bool, entries: list[Entry], report: Report) -> int:
    """Checks data/<code>/<level>/gaps/*.tsv. Returns the number of extra gap sentences."""
    by_chapter: dict[tuple[str, str], dict[str, Entry]] = {}
    for entry in entries:
        by_chapter.setdefault((entry.level, entry.chapter), {})[entry.id] = entry
    count = 0
    for folder in sorted((data / code).glob(f"*/{GAP_FOLDER}")):
        if not folder.is_dir() or folder.parent.name not in CEFR_LEVELS:
            continue
        if is_native:
            report.error(f"{folder}: extra gap sentences are only allowed in target languages")
            continue
        for path in sorted(folder.iterdir()):
            if path.suffix != ".tsv":
                report.warning(f"{path}: ignored (not a .tsv file)")
                continue
            chapter = by_chapter.get((folder.parent.name, path.name))
            if chapter is None:
                report.error(f"{path}: no chapter file {folder.parent.name}/{path.name} with words")
                continue
            rows = read_tsv(path, GAP_HEADER, report)
            if rows is None:
                continue
            if not rows:
                report.error(f"{path}: file has no sentences (empty files are not allowed)")
            seen = {entry_id: {filled(entry.example)} for entry_id, entry in chapter.items()}
            for number, (entry_id, sentence) in rows:
                where = f"{path}:{number}"
                if entry_id not in chapter:
                    report.error(f"{where}: id {entry_id} is not in {folder.parent.name}/{path.name}")
                    continue
                gaps, error = parse_gaps(sentence)
                if error:
                    report.error(f"{where}: sentence: {error}")
                elif gaps != 1:
                    report.error(f"{where}: sentence has {gaps} gaps, word lists need exactly one")
                elif filled(sentence) in seen[entry_id]:
                    report.error(f"{where}: sentence of {entry_id} is already used for this word")
                else:
                    seen[entry_id].add(filled(sentence))
                    count += 1
    return count


def first_gap_answers(text: str) -> list[str]:
    match = re.search(r"\{([^{}]*)\}", text)
    return [a.strip() for a in match.group(1).split("|")] if match else []


def check_exercise(where: str, stage: str, fields: dict[str, str], known_words: set[str], report: Report) -> None:
    """Rules per stage. Gaps {…} mark the grammar point in target sentences."""
    prompt, choices, answer = fields["prompt"], fields["choices"], fields["answer"]
    gaps, error = parse_gaps(prompt)
    if error:
        report.error(f"{where}: prompt: {error}")
        return
    options = alternatives(choices)
    if stage != "recognize" and options:
        report.error(f"{where}: only recognize exercises have choices")
    if stage != "apply" and answer:
        report.error(f"{where}: only apply exercises have an answer (the others take it from the gaps)")
    if stage != "apply" and not fields["translation"]:
        report.error(f"{where}: {stage} needs a translation")
    if stage == "apply" and fields["translation"]:
        report.error(f"{where}: apply prompts are the translation already, leave translation empty")
    if stage != "example" and not fields["explanation"]:
        report.error(f"{where}: {stage} needs a short explanation")
    if stage == "recognize":
        if gaps != 1:
            report.error(f"{where}: recognize needs exactly one gap, found {gaps}")
        elif len(options) < 2 or len(set(options)) != len(options):
            report.error(f"{where}: recognize needs at least two different choices")
        elif first_gap_answers(prompt)[0] not in options:
            report.error(f"{where}: the answer '{first_gap_answers(prompt)[0]}' is not among the choices")
    if stage == "complete" and gaps == 0:
        report.error(f"{where}: complete needs at least one gap")
    if stage == "apply":
        if gaps:
            report.error(f"{where}: apply prompts are native sentences without gaps")
        if not answer:
            report.error(f"{where}: apply needs its solutions in answer")
    if any(mark in answer for mark in "{}"):
        report.error(f"{where}: answer must not contain gap marks")
    words = alternatives(fields["words"])
    if not words:
        report.error(f"{where}: words must name the word list ids used in the sentence")
    for word in words:
        if word not in known_words:
            report.error(f"{where}: word id {word} does not exist")


def read_pack_info(path: Path, report: Report) -> dict[str, str] | None:
    rows = read_tsv(path, PACK_HEADER, report)
    if rows is None:
        return None
    values: dict[str, str] = {}
    for number, (key, value) in rows:
        if key not in PACK_KEYS and key not in (FORMS_KEY, KEY_WORDS_KEY):
            report.error(f"{path}:{number}: unknown key '{key}'")
        elif key in values:
            report.error(f"{path}:{number}: key '{key}' appears twice")
        else:
            values[key] = value
    missing = [key for key in PACK_KEYS if not values.get(key)]
    if missing:
        report.error(f"{path}: missing or empty: {', '.join(missing)}")
        return None
    return values


def check_forms(folder: Path, header: str, report: Report) -> None:
    path = folder / "forms.tsv"
    columns = alternatives(header)
    if not path.exists():
        if columns:
            report.error(f"{folder}: pack.tsv has forms_header but forms.tsv is missing")
        return
    if not columns:
        report.error(f"{folder}: forms.tsv needs forms_header in pack.tsv (e.g. ser | estar)")
        return
    rows = read_tsv(path, FORMS_HEADER, report)
    if rows is None:
        return
    if not rows:
        report.error(f"{path}: no rows")
    for number, (label, forms) in rows:
        if not label or len(alternatives(forms)) != len(columns):
            report.error(f"{path}:{number}: needs a label and {len(columns)} forms ({' | '.join(columns)})")


def check_pack(folder: Path, rule: str, known_words: set[str], used_ids: set[str],
               report: Report) -> tuple[list[str], list[str]] | None:
    """Checks one pack folder. Returns (word ids in order and once, key word ids) or None if it is invalid."""
    if not (folder / "pack.tsv").exists() or not (folder / "exercises.tsv").exists():
        report.error(f"{folder}: needs pack.tsv and exercises.tsv")
        return None
    info = read_pack_info(folder / "pack.tsv", report)
    rows = read_tsv(folder / "exercises.tsv", EXERCISE_HEADER, report)
    if info is None or rows is None:
        return None
    check_forms(folder, info.get(FORMS_KEY, ""), report)
    for key in alternatives(info.get(KEY_WORDS_KEY, "")):
        if key not in known_words:
            report.error(f"{folder}/pack.tsv: key word id {key} does not exist")
    counts = {stage: 0 for stage in STAGES}
    words: list[str] = []
    sentences: dict[str, str] = {}
    for number, values in rows:
        fields = dict(zip(EXERCISE_HEADER, values))
        where = f"{folder}/exercises.tsv:{number}"
        entry_id, stage = fields["id"], fields["stage"]
        match = ID_PATTERN.match(entry_id)
        if not match or match.group(1) != rule:
            report.error(f"{where}: id '{entry_id}' must be {rule}_<NNNN>")
        elif entry_id in used_ids:
            report.error(f"{where}: id {entry_id} is used twice")
        used_ids.add(entry_id)
        if stage not in STAGES:
            report.error(f"{where}: unknown stage '{stage}' (expected one of {', '.join(STAGES)})")
            continue
        if not fields["prompt"]:
            report.error(f"{where}: prompt is empty")
            continue
        counts[stage] += 1
        check_exercise(where, stage, fields, known_words, report)
        for sentence in solved_sentences(stage, fields):
            key = sentence_key(sentence)
            if key in sentences:
                report.error(f"{where}: the sentence '{sentence}' is already used in {sentences[key]}")
            else:
                sentences[key] = entry_id
        words += [w for w in alternatives(fields["words"]) if w not in words]
    if not 3 <= counts["example"] <= 5:
        report.error(f"{folder}: needs 3-5 examples, found {counts['example']}")
    for stage in STAGES[1:]:
        if counts[stage] == 0:
            report.error(f"{folder}: needs at least one {stage} exercise")
    return words, alternatives(info.get(KEY_WORDS_KEY, ""))


def solved_sentences(stage: str, fields: dict[str, str]) -> list[str]:
    """The target sentences an exercise teaches: the filled prompt, for apply every solution."""
    if stage == "apply":
        return alternatives(fields["answer"])
    return [filled(fields["prompt"])]


def sentence_key(sentence: str) -> str:
    """Comparison form: lower case, without punctuation and extra spaces."""
    return " ".join(re.sub(r"[¿?¡!.,;:\"'«»()–—-]", " ", sentence.lower()).split())


def chain_positions(entries: list[Entry]) -> tuple[dict[str, int], list[str]]:
    """Word id -> position of its chapter in the chain (levels in CEFR order, chapters by file name)."""
    chapters = sorted({(CEFR_LEVELS.index(e.level), e.chapter, e.level) for e in entries})
    names = [f"{level} {chapter.removesuffix('.tsv')}" for _, chapter, level in chapters]
    index = {(level, chapter): i for i, (_, chapter, level) in enumerate(chapters)}
    return {e.id: index[(e.level, e.chapter)] for e in entries}, names


def home_chapter(words: list[str], key_words: list[str], positions: dict[str, int]) -> int | None:
    """First chapter position from which 80 % of the words and all key words are introduced, or None."""
    known = sorted(positions[w] for w in words if w in positions)
    needed = max(1, -(-len(words) * 4 // 5))  # ceil(0.8 * n)
    if not words or len(known) < needed or any(k not in positions for k in key_words):
        return None
    return max([known[needed - 1]] + [positions[k] for k in key_words])


def check_grammar(data: Path, code: str, is_native: bool, entries: list[Entry], report: Report) -> tuple[int, int]:
    """Checks data/<code>/<level>/grammar/. Returns (packs, exercises)."""
    positions, chapter_names = chain_positions(entries)
    packs = exercises = 0
    used_ids: set[str] = set()
    for level in CEFR_LEVELS:
        grammar = data / code / level / GRAMMAR_FOLDER
        if not grammar.is_dir():
            continue
        if is_native:
            report.error(f"{grammar}: grammar packs are only allowed in target languages")
            continue
        for folder in sorted(grammar.iterdir()):
            match = PACK_FOLDER.match(folder.name)
            if not folder.is_dir():
                report.warning(f"{folder}: ignored (not a pack folder)")
                continue
            if not match:
                report.error(f"{folder}: folder name must be NN_<rule> (lower case, digits, _)")
                continue
            before = len(used_ids)
            result = check_pack(folder, match.group(1), set(positions), used_ids, report)
            if result is None:
                continue
            home = home_chapter(*result, positions)
            if home is None:
                report.error(f"{folder}: less than 80 % of its words exist, so it never appears")
            else:
                report.note(f"{code}: grammar pack {level}/{folder.name} appears in {chapter_names[home]}")
            packs += 1
            exercises += len(used_ids) - before
    return packs, exercises


def chapter_summary(entries: list[Entry]) -> dict[str, int]:
    counts: dict[str, int] = {}
    for entry in entries:
        key = f"{entry.level}/{entry.chapter}"
        counts[key] = counts.get(key, 0) + 1
    return counts


def validate(data: Path, native: str = "de") -> tuple[Report, dict[str, dict[str, int]]]:
    """Validates the whole data folder. Returns the report and the word count per chapter."""
    report = Report()
    summaries: dict[str, dict[str, int]] = {}
    codes = sorted(p.name for p in data.iterdir() if p.is_dir()) if data.is_dir() else []
    if native not in codes:
        report.error(f"{data}: native language folder '{native}' is missing")
        return report, summaries

    master: dict[str, Entry] = {}
    for code in [native] + [c for c in codes if c != native]:
        profile = load_profile(data, code, report)
        if profile is None:
            continue
        entries = load_entries(data, code, report)
        by_id = check_unique_ids(entries, code, report)
        check_duplicates(entries, profile, code == native, report)
        check_context_format(entries, code, report)
        check_hints(entries, profile, report)
        check_gaps(entries, code, code == native, report)
        extra = check_gap_files(data, code, code == native, entries, report)
        if extra:
            report.note(f"{code}: {extra} extra gap sentences in gaps/")
        packs, exercises = check_grammar(data, code, code == native, entries, report)
        if packs:
            report.note(f"{code}: {packs} grammar packs with {exercises} exercises")
        summaries[code] = chapter_summary(entries)
        if code == native:
            check_numbering_across_levels(entries, code, report)
            master = by_id
        else:
            check_against_master(by_id, master, profile, native, report)
    return report, summaries


# ---------------------------------------------------------------- command line

def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="Validate the word lists in data/.")
    parser.add_argument("data", nargs="?", default=str(Path(__file__).resolve().parent.parent / "data"))
    parser.add_argument("--native", default="de")
    args = parser.parse_args(argv)

    report, summaries = validate(Path(args.data), args.native)
    for code, counts in summaries.items():
        total = sum(counts.values())
        print(f"{code}: {total} words in {len(counts)} chapters")
    for note in report.notes:
        print(f"NOTE    {note}")
    for warning in report.warnings:
        print(f"WARNING {warning}")
    for error in report.errors:
        print(f"ERROR   {error}")
    print(f"{len(report.errors)} errors, {len(report.warnings)} warnings, {len(report.notes)} notes")
    return 1 if report.errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
