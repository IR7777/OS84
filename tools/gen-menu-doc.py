#!/usr/bin/env python3
# ****************************************************************************
#  tools/gen-menu-doc.py                                        DB48X project
# ****************************************************************************
#
#   Generate doc/8-menus-tree-<model>.md — a full description of the soft-menu
#   hierarchy, formatted to resemble the calculator's 3-row × 6-button
#   display.
#
#   Source of truth:   src/menu.cc   (MENU macros)
#   Name lookup:       src/ids.tbl   (CMD / NAMED / ALIAS entries)
#   Link targets:      doc/commands/*.md  (## headings)
#   Output:            doc/8-menus-tree-{dm42,dm32}.md
#
# ****************************************************************************
#   (C) 2026 Christophe de Dinechin <christophe@dinechin.org>
#   This software is licensed under the terms outlined in LICENSE.txt
# ****************************************************************************

import argparse
import collections
import re
import sys
from pathlib import Path

ROOT      = Path(__file__).resolve().parent.parent
# Explicit UTF-8: Windows defaults read_text/write_text to the locale (e.g. cp1252).
TEXT_ENCODING = 'utf-8'
MENU_CC   = ROOT / 'src'  / 'menu.cc'
UI_CC     = ROOT / 'src'  / 'user_interface.cc'
IDS_TBL   = ROOT / 'src'  / 'ids.tbl'
DOC_CMDS  = ROOT / 'doc'  / 'commands'

SOFTKEYS  = 6   # buttons per row
PLANES    = 3   # rows per page

# Physical key labels per calculator model
KEY_LABELS = {
    'dm42': {
        'KEY_SIGMA': 'Σ+',  'KEY_INV':   '1/x', 'KEY_SQRT':  '√x',
        'KEY_LOG':   'LOG',  'KEY_LN':    'LN',   'KEY_XEQ':   'XEQ',
        'KEY_STO':   'STO',  'KEY_RCL':   'RCL',  'KEY_RDN':   'R↓',
        'KEY_SIN':   'SIN',  'KEY_COS':   'COS',  'KEY_TAN':   'TAN',
        'KEY_ENTER': 'ENTER','KEY_SWAP':  'x⇆y', 'KEY_CHS':   '+/-',
        'KEY_E':     'EEX',  'KEY_BSP':   '⌫',   'KEY_UP':    '▲',
        'KEY_7':     '7',    'KEY_8':     '8',    'KEY_9':     '9',
        'KEY_DIV':   '÷',   'KEY_DOWN':  '▼',   'KEY_4':     '4',
        'KEY_5':     '5',    'KEY_6':     '6',    'KEY_MUL':   '×',
        'KEY_SHIFT': '🟨',  'KEY_1':     '1',    'KEY_2':     '2',
        'KEY_3':     '3',    'KEY_SUB':   '-',    'KEY_EXIT':  'EXIT',
        'KEY_0':     '0',    'KEY_DOT':   '.',    'KEY_RUN':   'R/S',
        'KEY_ADD':   '+',
    },
    'dm32': {},  # populated from native access descriptor below

}
KEY_LABELS['dm42n'] = KEY_LABELS['dm42']   # DM42N shares DM42 key labels

# Alpha letter assigned to each physical key (from user_interface.cc key_label)
# Same for all models — letters are logical, not physical
KEY_LETTERS = {
    'KEY_SIGMA': 'A', 'KEY_INV':  'B', 'KEY_SQRT': 'C',
    'KEY_LOG':   'D', 'KEY_LN':   'E', 'KEY_XEQ':  'F',
    'KEY_STO':   'G', 'KEY_RCL':  'H', 'KEY_RDN':  'I',
    'KEY_SIN':   'J', 'KEY_COS':  'K', 'KEY_TAN':  'L',
    'KEY_SWAP':  'M', 'KEY_CHS':  'N', 'KEY_E':    'O',
    'KEY_7':     'P', 'KEY_8':    'Q', 'KEY_9':    'R',
    'KEY_DIV':   'S', 'KEY_4':    'T', 'KEY_5':    'U',
    'KEY_6':     'V', 'KEY_MUL':  'W', 'KEY_1':    'X',
    'KEY_2':     'Y', 'KEY_3':    'Z',
}

SHIFT_SYMBOLS = ['', '🟨 ', '🟦 ']   # plane 0/1/2


# ─────────────────────────── helpers ────────────────────────────────────────

def strip_c_comments(text):
    """Remove // and /* */ C/C++ comments."""
    # Keep quoted text intact, including strings containing // or /*.
    pattern = r'"(?:[^"\\]|\\.)*"|\'(?:[^\'\\]|\\.)*\'|/\*.*?\*/|//[^\n]*'
    return re.sub(pattern, lambda m: m[0] if m[0][0] in '\"\'' else
                  ' ' + '\n' * m[0].count('\n'), text, flags=re.DOTALL)


def split_top_level(text):
    """Split *text* on top-level commas (not inside parens/strings)."""
    tokens, depth, in_str, esc, start = [], 0, False, False, 0
    for i, c in enumerate(text):
        if esc:             esc = False; continue
        if c == '\\' and in_str: esc = True; continue
        if c == '"':        in_str = not in_str; continue
        if in_str:          continue
        if c in '([{':      depth += 1
        elif c in ')]}':    depth -= 1
        elif c == ',' and depth == 0:
            tokens.append(text[start:i]); start = i + 1
    tokens.append(text[start:])
    return tokens


def extract_c_string(tok):
    """Return the value of the first C string literal found in *tok*."""
    m = re.search(r'"((?:[^"\\]|\\.)*)"', tok)
    if not m:
        return None
    s = m.group(1)
    s = s.replace('\\t', '')   # \t = cursor-position hint in SelfInsert labels
    s = s.replace('\\n', ' ')
    return s


# ───────────────────────── ids.tbl parsing ──────────────────────────────────

def ascii_key(text):
    return text.translate(str.maketrans('ABCDEFGHIJKLMNOPQRSTUVWXYZ',
                                         'abcdefghijklmnopqrstuvwxyz'))


class CommandNames(dict):
    def __init__(self):
        super().__init__()
        self.aliases = collections.defaultdict(list)
        self.owners = collections.defaultdict(set)

    def register(self, ident, spelling, canonical=False):
        if canonical:
            self[ident] = spelling
        if spelling not in self.aliases[ident]:
            self.aliases[ident].append(spelling)
        self.owners[ascii_key(spelling)].add(ident)


def parse_ids_tbl(path):
    """Canonical spellings and aliases, keyed by actual object identity.

    This is a source index, not a replacement for native command::lookup.
    Ambiguous spellings are never assigned to the first matching command.
    """
    text = strip_c_comments(path.read_text(encoding=TEXT_ENCODING))
    text = re.sub(r'^\s*#.*(?:\\\n.*)*$', '', text, flags=re.MULTILINE)
    names = CommandNames()
    for m in re.finditer(r'\b(CMD|OP|NAMED|ALIAS|SETTING_ENUM|SETTING_VALUE|SETTING|SETTING_BITS|FLAG|MENU)\s*\(\s*(\w+)\s*(?:,\s*("(?:[^"\\]|\\.)*"|\w+))?', text):
        kind, ident, arg = m.groups()
        if kind in ('OP', 'NAMED', 'ALIAS', 'SETTING_ENUM', 'SETTING_VALUE'):
            if arg and arg.startswith('"'):
                names.register(ident, extract_c_string(arg), kind != 'ALIAS')
                if kind != 'ALIAS':
                    names.register(ident, ident)
        elif kind == 'FLAG':
            names.register(ident, ident, True)
            if arg:
                names.register(arg, arg, True)
        else:
            names.register(ident, ident, True)
    return names


# ───────────────────────── menu.cc parsing ──────────────────────────────────

def _find_balanced(text, start):
    """Return index of the closing ')' matching the '(' just before *start*."""
    depth = 1
    i     = start
    in_str = esc = False
    while i < len(text) and depth:
        c = text[i]
        if esc:             esc = False
        elif c == '\\' and in_str: esc = True
        elif c == '"':      in_str = not in_str
        elif not in_str:
            if   c == '(':  depth += 1
            elif c == ')':  depth -= 1
        i += 1
    return i - 1   # index of the matching ')'


def parse_menu_items(body):
    """Parse the supported literal menu item forms, rejecting silent omissions."""
    items = []
    tokens = [t.strip() for t in split_top_level(body) if t.strip()]
    i = 0
    while i < len(tokens):
        raw = tokens[i]
        i += 1
        if re.fullmatch(r'ID_\w+', raw):
            items.append((None, raw[3:]))
            continue
        if raw == 'cstring(nullptr)' and i < len(tokens) and tokens[i] == 'object_p(nullptr)':
            items.append(('', ''))
            i += 1
            continue
        if raw.startswith('"'):
            label = extract_c_string(raw)
        elif re.fullmatch(r'\w+::label', raw):
            label = f'[{raw.split("::")[0]}]'
        elif re.fullmatch(r'Settings\.DecimalComma\(\)\s*\?\s*"[^"]*"\s*:\s*"[^"]*"', raw):
            # Preserve both runtime alternatives, not a guessed current state.
            label = ' / '.join(re.findall(r'"([^"]*)"', raw))
        else:
            raise ValueError(f'Unsupported menu item: {raw!r}')
        if i == len(tokens) or not re.fullmatch(r'ID_\w+', tokens[i]):
            raise ValueError(f'Expected command ID after {raw!r}')
        items.append((label, tokens[i][3:]))
        i += 1
    return items


def parse_linear_body(body, name):
    """Handle the literal items_init/items sequence used by OS84 UI modes.

    Reject any control flow or unknown statements; do not approximate a dynamic
    menu as static. Null positions count as ordinary positions in native code.
    """
    init = re.match(r'\s*items_init\(mi,\s*(\d+)\s*\)\s*;', body)
    if not init:
        raise ValueError(f'{name}: unsupported custom menu initialization')
    pos, expected, items = init.end(), int(init[1]), []
    while True:
        rest = body[pos:]
        if re.fullmatch(r'\s*return\s+(?:OK|true)\s*;\s*', rest):
            break
        call = re.match(r'\s*items\(mi,\s*', rest)
        if not call:
            raise ValueError(f'{name}: unsupported custom menu body at {rest[:80]!r}')
        start = pos + call.end()
        end = _find_balanced(body, start)
        items.extend(parse_menu_items(body[start:end]))
        semi = re.match(r'\s*;', body[end+1:])
        if not semi:
            raise ValueError(f'{name}: missing items terminator')
        pos = end + 1 + semi.end()
    if len(items) != expected:
        raise ValueError(f'{name}: expected {expected} items, found {len(items)}')
    return items


def parse_menu_cc(path, color=False):
    """Extract literal MENU and supported MENU_BODY definitions.

    Native monochrome menus are the default. CONFIG_COLOR is the only
    conditional inside the current literal menu region; fail on other forms.
    """
    menus = collections.OrderedDict()
    text = strip_c_comments(path.read_text(encoding=TEXT_ENCODING))
    start = re.search(r'^MENU\(\w+,', text, re.MULTILINE)
    if not start:
        raise ValueError('No literal menus found')
    text = text[start.start():]
    text = re.sub(r'^#ifdef CONFIG_COLOR\s*\n(.*?)^#endif[^\n]*',
                  lambda m: m[1] if color else '', text, flags=re.MULTILINE | re.DOTALL)
    if re.search(r'^\s*#\s*(?:if|else|elif|endif)', text, re.MULTILINE):
        raise ValueError('Unrecognized conditional menu definition')
    for m in re.finditer(r'^(MENU|MENU_BODY)\s*\(\s*(\w+)\s*(,|\))', text, re.MULTILINE):
        kind, name, ending = m.groups()
        if name in menus:
            raise ValueError(f'Duplicate menu definition: {name}')
        if kind == 'MENU' and ending == ',':
            close = _find_balanced(text, m.end())
            menus[name] = parse_menu_items(text[m.end():close])
        elif kind == 'MENU_BODY' and ending == ')':
            opening = re.match(r'\s*\{', text[m.end():])
            if not opening:
                raise ValueError(f'{name}: no body')
            start = m.end() + opening.end()
            # Literal body has no nested braces. Reject nested code explicitly.
            end = text.find('}', start)
            if end < 0 or '{' in text[start:end]:
                raise ValueError(f'{name}: unsupported nested body')
            menus[name] = parse_linear_body(text[start:end], name)
        else:
            raise ValueError(f'Unsupported menu declaration: {name}')
    return menus


# ──────────────────── doc anchor index ──────────────────────────────────────

def _gh_anchor(heading):
    """
    Approximate GitHub Markdown anchor from a heading string.
    Rules: lowercase; keep ASCII letters, digits, spaces, hyphens;
    strip everything else; replace spaces with '-'.
    """
    s = heading.lower()
    # keep alphanumeric, space, hyphen; strip rest
    s = re.sub(r'[^\w\s-]', '', s, flags=re.ASCII)
    s = re.sub(r'\s+', '-', s.strip())
    s = re.sub(r'-+', '-', s)
    return s


def help_sources(doc_root):
    """Match the authored Markdown inputs of Makefile HELP_SOURCES."""
    return [p for pattern in ('*.md', 'calc-help/*.md', 'commands/*.md')
            for p in sorted(doc_root.glob(pattern))
            if not p.name.startswith('8-menus-tree-')]


def build_conflicts(doc_root, menu_names, model='dm32'):
    """Avoid collisions in the assembled help, not unrelated source documents."""
    conflicts = {}
    names = {name.lower(): name for name in menu_names}
    for md in help_sources(doc_root):
        for _, heading in document_headings(md, model):
            if heading.lower() in names:
                conflicts[names[heading.lower()]] = native_anchor(heading)
    return conflicts


def native_anchor(heading):
    """Native help follows topic text, not a GitHub slug.

    Only emit links representable in the existing native 60-byte buffer and
    Markdown link syntax. Preserve non-ASCII bytes and use ASCII case folding.
    """
    if any(c in heading for c in '()#\\') or not heading or len(heading.encode('utf-8')) > 58:
        return None
    return ascii_key(heading).replace(' ', '-')


def document_headings(path, model):
    active, fence = True, None
    model = 'DM42' if model == 'dm42n' else model.upper()
    for line in path.read_text(encoding=TEXT_ENCODING).splitlines():
        marker = re.fullmatch(r'<!--- (\!?DM\w+) --->', line)
        if marker:
            tag = marker[1]
            active = True if tag.startswith('!') else tag == model
            continue
        if not active:
            continue
        fm = re.match(r'^\s*(`{3,}|~{3,})', line)
        if fm:
            mark = fm[1]
            if fence is None:
                fence = mark
            elif mark[0] == fence[0] and len(mark) >= len(fence):
                fence = None
            continue
        if fence is not None:
            continue
        m = re.match(r'^(#{1,6}) (.+)$', line)
        if m:
            yield len(m[1]), m[2].strip()


def build_doc_index(doc_dir, model='dm32'):
    """Index unambiguous native topics and retain heading provenance.

    Exact headings and exact aliases only; no matching by display label. A
    duplicate heading anywhere in the combined help is not a safe direct link.
    Parenthetical heading variants are deliberately not guessed.
    """
    idx = collections.defaultdict(list)
    paths = help_sources(doc_dir.parent)
    all_topics = collections.Counter()
    for path in paths:
        for level, heading in document_headings(path, model):
            anchor = native_anchor(heading)
            if anchor:
                all_topics[anchor] += 1
            if path.parent == doc_dir and level >= 2 and anchor:
                idx[ascii_key(heading)].append((str(path.relative_to(doc_dir.parent)), anchor))
    return {key: entries[0] for key, entries in idx.items()
            if len(entries) == 1 and all_topics[entries[0][1]] == 1}


# ─────────────────────── link resolution ────────────────────────────────────

# IDs whose `do_menu()` body lives in another .cc file (external menus)
EXTERNAL_MENUS = {
    'ConstantsMenu', 'EquationsMenu', 'Library', 'UnitsMenu', 'CharactersMenu',
    'Catalog', 'CustomMenu', 'FinanceSolverMenu', 'SolvingMenu', 'VariablesMenu',
    'ToolsMenu',
}


def check_menu_coverage(src, menus):
    """Every public MENU_BODY must be extracted or explicitly dynamic."""
    internal = {'object', 'character_menu', 'constant_menu', 'equation_menu',
                'library_menu', 'unit_menu', 'SysMenu'}
    bodies = set()
    for path in src.glob('*.cc'):
        bodies.update(re.findall(r'^MENU_BODY\(\s*(\w+)\s*\)',
                                 strip_c_comments(path.read_text(encoding=TEXT_ENCODING)),
                                 re.MULTILINE))
    missing = bodies - internal - set(menus) - EXTERNAL_MENUS
    if missing:
        raise ValueError(f'Unclassified menu bodies: {sorted(missing)}')
    declared = set(re.findall(r'^MENU\(\s*(\w+)\s*\)',
                              strip_c_comments((src / 'ids.tbl').read_text(encoding=TEXT_ENCODING)),
                              re.MULTILINE))
    missing = declared - set(menus) - EXTERNAL_MENUS
    if missing:
        raise ValueError(f'Unclassified menu IDs: {sorted(missing)}')


def resolve(label, id_name, name_map, doc_index, menu_names, conflicts=None):
    """
    Return  (display_text, url_or_None, kind)
    kind ∈ {'menu', 'command', 'unimplemented', 'selfinsert', 'external'}
    """
    if not id_name:
        return '', None, 'empty'
    is_menu = id_name in menu_names

    # Display text
    if label is not None:
        display = label
    elif id_name in name_map:
        display = name_map[id_name]
    else:
        display = id_name

    if not display:
        display = id_name

    # Special IDs
    if id_name == 'Unimplemented':
        return display, None, 'unimplemented'
    if id_name == 'SelfInsert':
        return display, None, 'selfinsert'

    # Menu reference
    if is_menu:
        if conflicts and id_name in conflicts:
            anchor = id_name.lower() + '-reference'
        else:
            anchor = id_name.lower()
        kind = 'external' if id_name in EXTERNAL_MENUS else 'menu'
        return display, f'#{anchor}', kind

    # Source-reviewed compound structures and graphics actions share native
    # parser spellings with other commands/equation sets. An explicit,
    # unique topic link is safe; default native long-press is a separate path.
    contextual_topics = {
        'IfThen': 'if', 'IfThenElse': 'if',
        'Circle': 'graphics circle operation',
        'Ellipse': 'graphics ellipse operation',
        'Rect': 'graphics rectangle operation',
    }
    if id_name in contextual_topics:
        target = contextual_topics[id_name]
        if target not in doc_index:
            raise ValueError(f'Missing or ambiguous reviewed topic for {id_name}: {target}')
        return display, '#' + doc_index[target][1], 'command'

    # Resolve by source command identity, not a context-dependent softkey label.
    spellings = [name_map.get(id_name, id_name), id_name]
    spellings += name_map.aliases.get(id_name, [])
    candidates = set()
    for spelling in spellings:
        key = ascii_key(spelling)
        if name_map.owners.get(key, {id_name}) != {id_name}:
            continue
        if key in doc_index:
            candidates.add(doc_index[key])
    if len(candidates) == 1:
        _path, anchor = candidates.pop()
        return display, f'#{anchor}', 'command'
    # Missing and ambiguous topics remain visible but unlinked for review.
    return display, None, 'command'


# ─────────────────────── button rendering ───────────────────────────────────

def render_button(display, url, kind):
    """
    Return a markdown cell string for one soft-key button.

    Visual conventions (closest achievable in plain Markdown/GitHub):

      Menu button   →  visible brackets     [Label](#anchor) with escaped brackets
      Ext. menu     →  visible brackets     same
      Command       →  link                 [Label](path#anchor)
      No link cmd   →  plain                Label
      Unimplemented →  italic               *Label*
      SelfInsert    →  code                 `Label`
    """
    # Strip [ClassName] placeholder brackets from class::label references
    disp = re.sub(r'^\[(.+)\]$', r'\1', display)
    disp = disp.replace('|', '\\|').strip()
    if not disp:
        return ' '

    if kind == 'selfinsert':
        return f'`{disp}`'
    if kind == 'unimplemented':
        return f'_{disp}_'
    if kind in ('menu', 'external'):
        inner = f'[{disp}]({url})' if url else disp
        return f'\\[{inner}\\]'
    # command
    return f'[{disp}]({url})' if url else disp


# ─────────────────────── table generation ───────────────────────────────────

def menu_table(menu_name, items, name_map, doc_index, menu_names, conflicts=None):
    """Return a markdown table string for one menu."""
    if not items:
        return '*empty*\n'

    buttons = []
    for lbl, idn in items:
        disp, url, kind = resolve(lbl, idn, name_map, doc_index, menu_names, conflicts)
        buttons.append(render_button(disp, url, kind))

    n = len(buttons)

    # Single-page: ≤ 18 items use all 6 columns (no navigation).
    # Multi-page : > 18 items → 15 items/page (5 cols × 3 rows);
    #   F6 is reserved: bottom row = ▶ next, middle row = ◀ prev, top row = empty.
    single_page_max = SOFTKEYS * PLANES          # 18
    multi_page_size = (SOFTKEYS - 1) * PLANES    # 15

    multipage = n > single_page_max
    page_size = multi_page_size if multipage else single_page_max
    cols      = SOFTKEYS - 1   if multipage else SOFTKEYS
    pages     = (n + page_size - 1) // page_size

    lines = []
    if multipage:
        lines.append(f'*{pages} pages · {n} items total*\n')

    hdr = '| ' + ' | '.join(f'F{k+1}' for k in range(SOFTKEYS)) + ' |'
    sep = '|' + '|'.join(':--:' for _ in range(SOFTKEYS)) + '|'

    for page in range(pages):
        if multipage:
            lines.append(f'**Page {page+1}**\n')
        lines.append(hdr)
        lines.append(sep)

        base      = page * page_size
        page_btns = buttons[base : base + page_size]

        # Navigation buttons for F6 (only for multi-page menus).
        # Navigation is cyclic: every page shows both ▶ (next) and ◀ (prev).
        # Plane 0 (bottom): ▶ next, plane 1 (middle): ◀ prev, plane 2 (top): empty.
        nav = [' ', ' ', ' ']
        if multipage:
            nav[0] = '▶'
            nav[1] = '◀'

        # Rows stored bottom-first; display top-to-bottom (plane 2 → 1 → 0).
        for row in reversed(range(PLANES)):
            row_btns = page_btns[row * cols : (row + 1) * cols]
            while len(row_btns) < cols:
                row_btns.append(' ')
            if multipage:
                row_btns.append(nav[row])
            lines.append('| ' + ' | '.join(row_btns) + ' |')
        lines.append('')

    return '\n'.join(lines)


# ────────────────────── keymap parsing ──────────────────────────────────────

def native_key_labels(path):
    """Use the actual native access descriptor, not a guessed DM32 legend."""
    text = path.read_text(encoding=TEXT_ENCODING)
    body = text.split('auto key_label =', 1)[1].split('};', 1)[0]
    labels = dict(re.findall(r'case (KEY_\w+):\s*return "([^"]+)";', body))
    if not labels:
        raise ValueError("Native key labels not found")
    return labels


def parse_keymap(path):
    """
    Parse the three default keymap tables in user_interface.cc.
    Returns dict: id_name → list[(plane, key_const)]
    plane: 0=unshifted, 1=🟨, 2=🟦
    """
    text = path.read_text(encoding=TEXT_ENCODING)
    table_names = [
        'defaultUnshiftedCommand',
        'defaultShiftedCommand',
        'defaultSecondShiftedCommand',
    ]
    result = {}
    for plane, tname in enumerate(table_names):
        start = text.find(tname + '[')
        if start < 0:
            continue
        brace = text.find('{', start)
        end   = text.find('};', brace)
        if brace < 0 or end < 0:
            continue
        block = text[brace:end]
        for m in re.finditer(
            r'OP2BYTES\s*\(\s*(KEY_\w+)\s*,\s*(?:\w+::)?ID_(\w+)\s*\)',
            block
        ):
            result.setdefault(m.group(2), []).append((plane, m.group(1)))
    return result


# ────────────────────── parent map ──────────────────────────────────────────

def build_parents(menus):
    """
    Return dict: child_menu_name → list[(parent_menu_name, item_index)]
    item_index is the 0-based position in the parent's items list.
    """
    parents = {}
    for parent_name, items in menus.items():
        for idx, (_lbl, id_name) in enumerate(items):
            if id_name in menus or id_name in EXTERNAL_MENUS:
                parents.setdefault(id_name, []).append((parent_name, idx))
    return parents


# ────────────────────── access path computation ─────────────────────────────

def item_key_str(idx, total):
    """
    Return the key press string to select item at position *idx* in a
    menu with *total* items: e.g. 'F3', '🟨 F2', '▶ 🟦 F1'.
    """
    multipage = total > SOFTKEYS * PLANES
    cols      = SOFTKEYS - 1 if multipage else SOFTKEYS
    page_size = cols * PLANES
    page   = idx // page_size
    within = idx % page_size
    row    = within // cols   # 0=bottom(unshifted), 1=middle(🟨), 2=top(🟦)
    col    = within % cols
    prefix = '' if page == 0 else ('▶ ' if page == 1 else f'▶×{page} ')
    return f'{prefix}{SHIFT_SYMBOLS[row]}F{col + 1}'


def format_access_line(menu_name, direct_keys, parents, menus,
                       key_labels, conflicts=None, native_labels=False):
    """
    Return the 'Access: …\\n' markdown line, or '' if none found.

    Shows direct keyboard shortcuts first, then immediate parent menus
    as '[ParentMenu] Fk' (no full chain).
    """
    parts = []

    # Direct keyboard shortcuts (shortest first)
    def fmt_key(p, k):
        if k not in key_labels:
            raise ValueError(f'Missing physical label: {k}')
        label = key_labels[k]
        letter = KEY_LETTERS.get(k)
        # Native DM32 labels already include their alpha letters.
        key = label if native_labels else (
            f'{letter} ({label})' if letter else f'({label})')
        return f'{SHIFT_SYMBOLS[p]}{key}'

    direct = sorted(
        {fmt_key(p, k) for p, k in direct_keys.get(menu_name, [])},
        key=lambda s: (s.count(' '), s)
    )
    parts.extend(direct)

    # Immediate parent menus
    for parent_name, idx in sorted(parents.get(menu_name, []),
                                   key=lambda t: t[0].lower()):
        total  = len(menus.get(parent_name, []))
        step   = item_key_str(idx, total)
        anchor = parent_name.lower() + ('-reference' if conflicts and parent_name in conflicts else '')
        parts.append(f'[{parent_name}](#{anchor}) {step}')

    if not parts:
        return ''
    return 'Access: ' + '; '.join(parts) + '\n'


# ─────────────────────────── main ───────────────────────────────────────────

def main():
    parser = argparse.ArgumentParser(
        description='Generate DB48X menu tree documentation')
    parser.add_argument('--check', action='store_true', help='Check without rewriting output')
    parser.add_argument('--color', action='store_true', help='Include color-only entries; write a separate reference')
    parser.add_argument('--model', choices=list(KEY_LABELS), default='dm42',
                        help='Calculator model (default: dm42)')
    args = parser.parse_args()

    model      = args.model
    key_labels = native_key_labels(UI_CC) if model == 'dm32' else KEY_LABELS[model]
    output     = ROOT / 'doc' / f'8-menus-tree-{model}{"-color" if args.color else ""}.md'

    print(f'Reading {IDS_TBL.relative_to(ROOT)} …',  file=sys.stderr)
    name_map = parse_ids_tbl(IDS_TBL)

    print(f'Reading {MENU_CC.relative_to(ROOT)} …',  file=sys.stderr)
    menus    = parse_menu_cc(MENU_CC, color=args.color)
    check_menu_coverage(MENU_CC.parent, menus)
    menu_names = set(menus) | EXTERNAL_MENUS

    print(f'Reading {UI_CC.relative_to(ROOT)} …',    file=sys.stderr)
    direct_keys = parse_keymap(UI_CC)
    parents     = build_parents(menus)

    print(f'Indexing {DOC_CMDS.relative_to(ROOT)}/ …', file=sys.stderr)
    doc_index  = build_doc_index(DOC_CMDS, model)
    conflicts  = build_conflicts(ROOT / 'doc', menu_names, model)

    # ── file header ──────────────────────────────────────────────────────────
    out = []
    out.append('# Soft Menus Tree\n')
    out.append('<!--- DM.WARNING: Auto-generated by tools/gen-menu-doc.py — do not edit manually. --->\n')
    out.append('<!--- !DM.WARNING --->\n')
    out.append(
        f'Soft-menu hierarchy of the DB48X calculator for {model} keyboard\n'
        '\n'
        'Buttons are shown as they appear on the calculator screen:\n'
        '**6 columns** (F1–F6) and **3 rows** per page.\n'
        'This reference describes the standard three-row layout and default DB48X keymap; labels and dynamic menus can vary with settings or custom bindings.\n'
    )
    out.append('**Legend**\n')
    out.append(
        '| Style | Meaning |\n'
        '|:------|:--------|\n'
        '| \\[Menu\\] | Opens a sub-menu (defined in this document) |\n'
        '| [Command](#add) | Executes a command — link leads to the reference doc |\n'
        '| Command | No unambiguous source-identity topic link generated |\n'
        '| _Unimplemented_ | Not yet implemented |\n'
        '| `text` | Inserts literal text in the command line |\n'
        '| 🟨 KEY | Select the yellow shift plane, then press KEY |\n'
        '| 🟦 KEY | Select the blue shift plane, then press KEY |\n'
        '| ▶ Fn | Press unshifted F6 (next page), then select the indicated key |\n'
    )
    out.append('---\n')

    # Sort alphabetically for the document, including external menus
    all_menu_names = set(menus) | EXTERNAL_MENUS
    sorted_menus = dict(sorted(menus.items(), key=lambda x: x[0].lower()))
    sorted_external = sorted(EXTERNAL_MENUS - set(menus), key=str.lower)

    # ── table of contents ────────────────────────────────────────────────────
    out.append('## Contents\n')
    for name in sorted(all_menu_names, key=str.lower):
        anchor = name.lower() + ('-reference' if name in conflicts else '')
        out.append(f'- [{name}](#{anchor})')
    out.append('')
    out.append('---\n')

    # ── one section per menu ─────────────────────────────────────────────────
    for name, items in sorted_menus.items():
        if name in conflicts:
            out.append(f'### {name} Reference\n')
            out.append(f'See also: [{name}](#{conflicts[name]}) user documentation\n')
        else:
            out.append(f'### {name}\n')
        access = format_access_line(name, direct_keys, parents, menus,
                                    key_labels, conflicts, native_labels=model == 'dm32')
        if access:
            out.append(access)
        out.append(menu_table(name, items, name_map, doc_index, menu_names, conflicts))

    # ── placeholder sections for external (dynamically populated) menus ──────
    for name in sorted_external:
        if name in conflicts:
            out.append(f'### {name} Reference\n')
            out.append(f'See also: [{name}](#{conflicts[name]}) user documentation\n')
        else:
            out.append(f'### {name}\n')
        access = format_access_line(name, direct_keys, parents, menus, key_labels, conflicts, native_labels=model == 'dm32')
        if access:
            out.append(access)
        out.append('_Content selected or populated dynamically at runtime; fixed key positions are not asserted._\n')

    result = '\n'.join(out).rstrip() + '\n'
    if args.check:
        if not output.exists() or output.read_text(encoding=TEXT_ENCODING) != result:
            raise SystemExit(f'Stale generated reference: {output.relative_to(ROOT)}')
    else:
        output.write_text(result, encoding=TEXT_ENCODING)
    print(f'→ {output.relative_to(ROOT)}  ({len(menus)} menus)', file=sys.stderr)


if __name__ == '__main__':
    main()
