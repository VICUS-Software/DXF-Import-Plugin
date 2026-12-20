# Pretty-print the Qt Creator dumper GDB/MI output: name, type, decoded value (tree)
import re, sys
s = open(sys.argv[1], encoding='utf-8', errors='replace').read()
i = s.find('result={token="2"')
if i < 0:
    print(s[-3000:]); sys.exit(1)
s = s[i:]
for m in re.finditer(r"CAUGHT EXCEPTION", s): pass
# tokenizer for MI-ish syntax
pos = 0
def parse_value():
    global pos
    c = s[pos]
    if c == '"':
        pos += 1; out = []
        while s[pos] != '"':
            if s[pos] == '\\': out.append(s[pos+1]); pos += 2
            else: out.append(s[pos]); pos += 1
        pos += 1; return ''.join(out)
    if c in '{[':
        close = '}' if c == '{' else ']'
        pos += 1; d = []; 
        while s[pos] != close:
            if s[pos] == ',': pos += 1; continue
            m = re.match(r'[A-Za-z_]+=', s[pos:])
            if m:
                k = m.group(0)[:-1]; pos += len(m.group(0)); d.append((k, parse_value()))
            else:
                d.append((None, parse_value()))
        pos += 1; return d
    raise ValueError(s[pos:pos+50])
pos = len('result=')
res = parse_value()
def get(d, k):
    for kk, v in d:
        if kk == k: return v
    return None
def dec(item):
    v = get(item, 'value') or ''
    enc = get(item, 'valueencoded')
    if enc in ('utf8', 'utf8:1:1') or (enc and enc.startswith('utf8')):
        try: v = bytes.fromhex(v).decode('utf-8', 'replace')
        except Exception: pass
    elif enc: v = '%s [%s]' % (v, enc)
    return v
def show(items, ind=0, filt=None):
    for _, it in items:
        name = get(it, 'name'); typ = get(it, 'type') or ''
        if ind == 0 and filt and not any(f in name for f in filt): continue
        print('%s%-22s %-28s %s' % ('  '*ind, name, typ[:28], dec(it)))
        ch = get(it, 'children')
        if ch: show(ch, ind+1)
show(get(res, 'data'), 0, sys.argv[2:] or None)
