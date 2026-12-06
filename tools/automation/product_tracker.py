#!/usr/bin/env python3
"""Report Product Layer progress from product/IMPLEMENTATION_TRACKER.md; only VERIFIED counts."""
import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path

STATUSES = ("PENDING", "PARTIAL", "IMPLEMENTED", "VERIFIED", "BLOCKED")
ROW = re.compile(r"^\|\s*([A-Z]{2}-\d{2})\s*\|(.*)\|\s*$")


def parse(text):
    rows = {}
    for line in text.splitlines():
        match = ROW.match(line)
        if not match:
            continue
        cells = [c.strip() for c in match.group(2).split("|")]
        if len(cells) != 5:
            raise ValueError("%s: expected 6 columns" % match.group(1))
        ident, status, depends, evidence = match.group(1), cells[1], cells[2], cells[4]
        if ident in rows:
            raise ValueError("duplicate id " + ident)
        if status not in STATUSES:
            raise ValueError("%s: invalid status %r" % (ident, status))
        if status == "VERIFIED" and (not evidence or evidence == "-"):
            raise ValueError("%s: VERIFIED requires evidence" % ident)
        rows[ident] = {"status": status, "depends": [d.strip() for d in depends.split(",") if d.strip() not in ("", "-")]}
    for ident, row in rows.items():
        for dep in row["depends"]:
            if dep not in rows:
                raise ValueError("%s: unknown dependency %s" % (ident, dep))
    return rows


def report(rows):
    counts = Counter(r["status"] for r in rows.values())
    total = len(rows)
    verified = counts["VERIFIED"]
    return {"total": total, "verified": verified, "percent_verified": round(100.0 * verified / total, 1) if total else 0.0,
            **{s.lower(): counts[s] for s in STATUSES}}


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--file", default=str(Path(__file__).resolve().parents[2] / "product" / "IMPLEMENTATION_TRACKER.md"))
    args = ap.parse_args(argv)
    try:
        result = report(parse(Path(args.file).read_text(encoding="utf-8")))
    except ValueError as exc:
        print("tracker invalid: %s" % exc, file=sys.stderr)
        return 1
    print(json.dumps(result, sort_keys=True))
    return 0


if __name__ == "__main__":
    sys.exit(main())
