#!/usr/bin/env python3
# OS84 host-side help index generation. Preserve the inherited byte offsets,
# indexed headings/bullet tokens, and lower-case-first ordering observed in
# the st2 native distribution. No firmware format or lookup change.
import argparse
import pathlib
import re


def entries(data):
    if b'\r' in data:
        raise ValueError('Help text must have LF line endings')
    offset = 0
    for line in data.split(b'\n'):
        heading = line if line.startswith(b'#') else None
        if heading is None:
            match = re.match(rb'\* `[^`]*`', line)
            if match:
                heading = match.group()
        if heading is not None:
            pos = str(offset).encode('ascii')
            record = pos + b':' + heading
            if len(record) >= 80:
                raise ValueError(f'Help index record exceeds native 79-byte limit: {record!r}')
            yield record
        offset += len(line) + 1


def index(data):
    def key(record):
        pos, heading = record.split(b':', 1)
        # Native search folds ASCII, not Unicode; swapcase supplies the
        # lower-case-first secondary order of the archived Mac distribution.
        return heading.lower(), heading.swapcase(), pos
    rows = sorted(entries(data), key=key)
    return b'\n'.join(rows) + b'\n'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('helpfile', type=pathlib.Path)
    ap.add_argument('indexfile', type=pathlib.Path)
    args = ap.parse_args()
    payload = index(args.helpfile.read_bytes())
    # Build the entire result before replacing an existing index.
    temp = args.indexfile.with_name(args.indexfile.name + '.tmp')
    temp.write_bytes(payload)
    temp.replace(args.indexfile)


if __name__ == '__main__':
    main()
