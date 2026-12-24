#!/usr/bin/env python3
"""Build the WaveAurora page from web/src, web/fonts and web/baked (the pictures of the panel).

- plugin/Resources/waveaurora.html  the interface embedded in the plug-ins: pure ASCII. The engine's script is there for
                                       its tables and drawings (voices, arpeggios, EQ curve); it never plays
- web/WaveAurora.html                  the browser edition (engine in an AudioWorklet), UTF-8
The build fails on CSS/JS features that the old WebKit of macOS 10.13-10.15 does not support.
Never edit the generated files by hand. Both are committed; CI rebuilds them and fails if they differ.
"""
import base64, pathlib, re, sys

root = pathlib.Path(__file__).resolve().parent.parent
src, fonts, baked = root / 'web/src', root / 'web/fonts', root / 'web/baked'
b64 = lambda p: base64.b64encode(p.read_bytes()).decode()


def to_ascii(html):
    """Non-ASCII characters become \\uXXXX in scripts, \\HHHHHH in styles and &#xH; in the HTML."""
    def js(m):
        u = m.group(0).encode('utf-16-be')
        return ''.join('\\u%04x' % (u[i] << 8 | u[i + 1]) for i in range(0, len(u), 2))
    out = []
    for part in re.split(r'(<script\b[^>]*>.*?</script>|<style\b[^>]*>.*?</style>)', html, flags=re.S):
        if part.startswith('<script'):
            out.append(re.sub(r'[^\x00-\x7f]+', js, part))
        elif part.startswith('<style'):
            out.append(re.sub(r'[^\x00-\x7f]', lambda m: '\\%06x' % ord(m.group(0)), part))
        else:
            out.append(re.sub(r'[^\x00-\x7f]', lambda m: '&#x%x;' % ord(m.group(0)), part))
    return ''.join(out)


def old_webkit_check(html):
    s = re.sub(r"'(?:[^'\\\n]|\\.)*'", "''", html)   # string literals (shader sources, texts) are not code
    bad = [p for p in [r'color-mix\(', r':has\(', r'@container', r'aspect-ratio', r'(?<![-\w])inset:', r'structuredClone',
                       r'\.at\(', r'replaceAll\(', r'\?\.[A-Za-z_$\[(]', r'\?\?', r'\balert\(', r'\bconfirm\(', r'\bprompt\(',
                       r'roundRect\(', r'conic', r'=>'] if re.search(p, s)]
    css = ''.join(re.findall(r'<style>(.*?)</style>', html, re.S))
    bad += ['gap: ' + r.strip()[:80] for r in re.findall(r'[^{}]+\{[^}]*\}', css) if re.search(r'(^|[;{])gap:', r)]
    if re.search(r'<script>\s*\{', html):
        bad.append('page script wrapped in a bare { } block (use an IIFE)')
    return bad


def main():
    rd = lambda n: (src / n).read_text(encoding='utf-8')
    faces = ''.join("@font-face{font-family:'%s';font-weight:%s;font-display:block;src:url(data:font/woff2;base64,%s) format('woff2')}\n"
                    % (f.stem.split('-')[0], f.stem.split('-')[1], b64(f)) for f in sorted(fonts.glob('*.woff2')))
    h = rd('ui.html').replace('/*PRESETS*/', rd('presets.js'))
    h = h.replace('/*DSP*/', rd('wavetape.js') + rd('wavesky.js') + rd('dsp.js'))
    bad = old_webkit_check(h)
    if bad:
        sys.exit('Old WebKit check failed: %s' % bad)
    pic = lambda m: 'data:image/%s;base64,%s' % ('jpeg' if m[1].endswith('jpg') else 'png', b64(baked / m[1]))
    ver = re.search(r'project\(WAVEAURORA VERSION ([0-9.]+)', (root / 'CMakeLists.txt').read_text()).group(1)
    # the version is in the page itself: CI looks for it in the plug-in binaries
    h = re.sub(r'/\*IMG:([\w.]+)\*/', pic, h).replace('/*FONTS*/', faces).replace('</head>', "<script>window.WA_VERSION='%s'</script></head>" % ver, 1)
    (root / 'web/WaveAurora.html').write_text(h, encoding='utf-8')
    page = to_ascii(h)
    (root / 'plugin/Resources/waveaurora.html').write_text(page, encoding='ascii')
    print('wrote web/WaveAurora.html and plugin/Resources/waveaurora.html (%d KB)' % (len(page) // 1024))


if __name__ == '__main__':
    main()
