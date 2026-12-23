"""Compare numbers that occur more than once in the two papers.

    python -I numbers.py MANUSCRIPT REPORT        prints six lists; every line is a candidate for reading, not a fault

A  same entry id and same two words after the number, different values
B  two statements that share most of their rare words but not their numbers
C  "a of b (p%)" or "a of b (0.p)" where p is not a/b, or a is larger than b
E  two numbers of three or more digits that differ in one digit, or by two swapped digits, in similar words
F  "a of b" for every b of 30 or more that occurs with different a: a count seen once beside one seen often is suspect
D  "Section N.M" of the same paper that does not exist, and "RP-nnn, Section N.M" where that section has no RP-nnn
"""
import re
import sys
from collections import Counter, defaultdict

NUM = r"(?<![\w.§-])[-−]?\d[\d,]*(?:\.\d+)?(?![\w]*[a-f]\d|\w)"
ENTRY = r"\b(?:E\d\d|X\d{1,2}|T1b|T1|T2|RP-\d{3}|R-\d|P[1235]|MG-\d{3,4})\b"
STOP = set("the a an of in and or to for with that this is are was were be by on at as it its not no from than all any "
           "one each per but so which who has have had only also into their they them these those both after before "
           "section table item items rulings report technical manuscript slot".split())


def plain(text):
    return text.replace("−", "-").replace("**", "").replace("`", "").replace("*", "")


def value(text):
    return float(text.replace(",", "").replace("−", "-"))


def statements(path):
    """Paragraphs and table rows, cut into sentences; each with the line it starts on."""
    out, block, start, head = [], [], 1, ""
    lines = open(path, encoding="utf-8").read().split("\n")

    def flush():
        text = plain(" ".join(x.strip() for x in block))
        ids = re.findall(ENTRY, text[:60])
        offset = 0
        for part in re.split(r"(?<=[.;:])\s+(?=[A-Z0-9(])|\s\|\s", text):
            seen, line = 0, start
            for row in block:
                seen += len(plain(row.strip())) + 1
                if seen > offset:
                    break
                line += 1
            offset += len(part) + 1
            if part.strip():
                out.append((line, head, ids[:1], part.strip()))

    for number, line in enumerate(lines + [""], 1):
        if line.startswith("## References"):
            break
        fresh = not line.strip() or line.startswith(("|", "#", "- ")) or re.match(r"\s*\d+\. |\s+- ", line)
        if fresh and block:
            flush()
            block = []
        if line.startswith("#"):
            found = re.match(r"#+ (\d+(?:\.\d+\w?)*)", line)
            head = found.group(1) if found else line.strip("# ")
        elif line.strip():
            if not block:
                start = number
            block.append(line)
    return out


def words(text):
    return [w for w in re.findall(r"[a-z][a-z-]{2,}", text.lower()) if w not in STOP]


def main(paths):
    data = [(name, s) for name, path in zip(("MS", "TR"), paths) for s in statements(path)]

    print("== A")
    table = defaultdict(lambda: defaultdict(list))
    for name, (line, _, row, text) in data:
        ids = set(re.findall(ENTRY, text)) or set(row)
        for hit in re.finditer(NUM, text):
            after = text[hit.end():hit.end() + 60]
            of = re.match(r" of (?:the |all )?([\d,]+)", after)
            tail = words(after[of.end():] if of else after)[:2]
            if len(tail) == 2 and re.match(r"[ %]", after or "x"):
                for entry in ids if len(ids) <= 2 else ():
                    key = (entry, " ".join(tail), "of " + of.group(1) if of else "")
                    table[key][value(hit.group())].append(f"{name}{line}")
    count = 0
    for key, found in sorted(table.items()):
        if len(found) > 1:
            count += 1
            print(" ".join(key).strip(), "|", "; ".join(f"{v:g}: {','.join(sorted(set(p)))}" for v, p in found.items()))
    print("A keys with more than one value:", count, "of", len(table))

    print("== B")
    freq = Counter(w for _, s in data for w in set(words(s[3])))
    cards = []
    for name, (line, _, _, text) in data:
        rare = {w for w in words(text) if freq[w] <= 40}
        numbers = {value(x) for x in re.findall(NUM, text)}
        if len(rare) >= 4 and numbers:
            cards.append((name, line, rare, numbers, text))
    index = defaultdict(set)
    for i, card in enumerate(cards):
        for w in card[2]:
            index[w].add(i)
    count = 0
    for i, (name, line, rare, numbers, text) in enumerate(cards):
        for j, shared in Counter(k for w in rare for k in index[w] if k > i).items():
            other = cards[j]
            if shared >= 4 and shared / min(len(rare), len(other[2])) >= 0.5 and numbers - other[3] and other[3] - numbers:
                count += 1
                print(f"{name}{line} | {text[:260]}\n    {other[0]}{other[1]} | {other[4][:260]}")
    print("B pairs:", count, "from", len(cards), "statements with a number")

    print("== C")
    checked = 0
    for name, (line, _, _, text) in data:
        hits = [(a, b, p, u) for a, b, p, u in re.findall(
            r"([\d,]*\d) of (?:the |all )?([\d,]*\d)\b[^.;()\d]{0,60}\((\d+(?:\.\d+)?)(%?)(?! (?:interval|CI|\d))", text)]
        hits += [(a, b, p, "%") for p, a, b in re.findall(r"(\d+(?:\.\d+)?)% \(([\d,]*\d) of (?:the )?([\d,]*\d)", text)]
        for a, b, p, unit in hits:
            if not unit and not p.startswith("0."):
                continue
            checked += 1
            digits = len(p.split(".")[1]) if "." in p else 0
            share = value(a) / value(b) * (100 if unit else 1)
            if abs(share - float(p)) > 0.51 * 10 ** -digits:
                print(f"{name}{line} | {a} of {b} is not {p}{unit} | {text[:160]}")
        for a, b in re.findall(r"(?<![\d.,])([\d,]*\d) of (?:the |all )?([\d,]*\d)(?![\d.])", text):
            if value(a) > value(b):
                print(f"{name}{line} | {a} of {b}")
    print("C percentages checked:", checked)

    print("== E")
    places = defaultdict(list)
    for name, (line, _, _, text) in data:
        for hit in re.finditer(NUM, text):
            digits = hit.group().replace(",", "").lstrip("-")
            if len(digits.replace(".", "").lstrip("0")) >= 3 and not re.fullmatch(r"20[12]\d", digits):
                near = set(words(text[max(0, hit.start() - 70):hit.start()])) | set(words(text[hit.end():hit.end() + 70]))
                places[digits].append((f"{name}{line}", near, text[max(0, hit.start() - 70):hit.end() + 50]))
    count = 0
    for a in sorted(places):
        for b in sorted(places):
            if a < b and len(a) == len(b):
                off = [i for i in range(len(a)) if a[i] != b[i]]
                swapped = len(off) == 2 and off[1] - off[0] == 1 and a[off[0]] == b[off[1]] and a[off[1]] == b[off[0]]
                if "." not in [a[i] for i in off] + [b[i] for i in off] and (len(off) == 1 or swapped):
                    best = max(((len(x[1] & y[1]), x, y) for x in places[a] for y in places[b]), key=lambda t: t[0])
                    if best[0] >= 3:
                        count += 1
                        print(f"{a} / {b} | {best[1][0]}: ...{best[1][2]}...\n    {best[2][0]}: ...{best[2][2]}...")
    print("E near misses:", count)

    print("== F")
    totals = defaultdict(lambda: defaultdict(list))
    for name, (line, _, _, text) in data:
        for hit in re.finditer(r"(?<![\d.,])(\d[\d,]*) (?:of|against) (?:the |all )?(\d[\d,]*\d)(?![\d.])", text):
            around = " ".join(text[max(0, hit.start() - 60):hit.end() + 50].split())
            totals[value(hit.group(2))][value(hit.group(1))].append(f"{name}{line} ...{around}...")
    count = 0
    for total, parts in sorted(totals.items()):
        if total >= 30 and len(parts) > 1:
            for part, seen in sorted(parts.items()):
                count += 1
                print(f"{part:g} of {total:g} ({len(seen)}x) | {seen[0]}")
    print("F counts that share their total with another count:", count)

    print("== D")
    heads = {name: {s[1] for n, s in data if n == name} for name in ("MS", "TR")}
    body = defaultdict(str)
    for name, (_, head, _, text) in data:
        body[name, head] += " " + text
    checked = 0
    for name, (line, _, _, text) in data:
        for hit in re.finditer(r"([\w-]+ )?Sections? (\d+(?:\.\d+\w?)*)", text):
            other = (hit.group(1) or "").strip().lower()
            where = {"report": "TR", "manuscript": "MS"}.get(other, name)
            number = hit.group(2)
            checked += 1
            if not any(h == number or h.startswith(number + ".") for h in heads[where]):
                print(f"{name}{line} | no Section {number} in {where} | {text[max(0, hit.start() - 60):hit.end() + 20]}")
            before = re.search(r"(RP-\d{3}|MG-\d{3,4})[ ,(]{1,3}$", text[:hit.start(2) - 8])
            if before and where == name and before.group(1) not in body[name, number]:
                print(f"{name}{line} | {before.group(1)} is not in {name} Section {number}")
    print("D pointers checked:", checked)


if __name__ == "__main__":
    main(sys.argv[1:3])
