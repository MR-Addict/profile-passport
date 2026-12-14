#!/usr/bin/env python3
"""Check local Markdown links both inside Git and in the extracted release."""
import argparse
from pathlib import Path
import re
import subprocess
import sys
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
# Inline links/images, bare Markdown reference definitions and local HTML media.
LINKS = re.compile(r'''(?:\]\(\s*|^\s*\[[^\]]+\]:\s*|\b(?:href|src|poster)=["'])(?:<([^>]+)>|((?:[^\s()"'<>]|\([^()\s]*\))+))''', re.M)
IGNORED = {'out', '.git', '.tools', 'build', '.build', 'managed_components', '__pycache__'}


def markdown(path):
    return re.sub(r'^```.*?^```', lambda m: '\n'*m[0].count('\n'), path.read_text(), flags=re.M | re.S)


def anchors(raw):
    result = set(re.findall(r'''<(?:a|h[1-6])\b[^>]*\b(?:name|id)=["']([^"']+)["']''', raw))
    for heading in re.findall(r'^#{1,6}[ \t]+(.+)$', raw, re.M):
        base = re.sub(r'[^\w -]', '', heading.strip().lower()).replace(' ', '-')
        name, n = base, 0
        while name in result:
            n += 1
            name = f'{base}-{n}'
        result.add(name)
    return result


def check(root):
    git = (root / '.git').exists()
    if git:
        available = set(subprocess.check_output(['git', 'ls-files', '-z', '--cached', '--others',
                                                   '--exclude-standard'], cwd=root).decode().split('\0'))
        sources = [root/p for p in available if p.endswith('.md') and (root/p).is_file()]
    else:
        sources = [p for p in root.rglob('*.md') if not IGNORED.intersection(p.relative_to(root).parts)]
        available = None
    folders = {p for f in available for p in Path(f).parents} if git else set()
    documents = {path: markdown(path) for path in sorted(sources)}
    headings = {path: anchors(raw) for path, raw in documents.items()}
    failures, count = [], 0
    for path, raw in documents.items():
        for match in LINKS.finditer(raw):
            target = (match[1] or match[2]).replace('\\(', '(').replace('\\)', ')')
            uri = urlsplit(target)
            if uri.scheme in {'https', 'http', 'mailto', 'tel'} or target.startswith('//'):
                continue
            count += 1
            destination = (path.parent/unquote(uri.path)).resolve() if uri.path else path
            relative = destination.relative_to(root) if destination.is_relative_to(root) else None
            why = None
            if relative is None or uri.scheme:
                why = 'outside project'
            elif not destination.exists():
                why = 'missing'
            elif (IGNORED.intersection(relative.parts) or
                  (git and relative not in folders and relative.as_posix() not in available)):
                why = 'ignored or build-only'
            elif uri.fragment and destination in headings and unquote(uri.fragment) not in headings[destination]:
                why = 'missing heading'
            if why:
                failures.append(f"{path.relative_to(root)}:{raw.count(chr(10),0,match.start())+1} {target} [{why}]")
    if not sources or not count:
        failures.append('No documentation or links found.')
    if failures:
        print(*failures, sep='\n', file=sys.stderr)
        return 1
    print(f'PASS {count} local links across {len(sources)} Markdown files')
    return 0


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',type=Path,default=ROOT)
    sys.exit(check(parser.parse_args().root.resolve()))
