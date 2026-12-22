"""Read and write the states of iZotope plug-ins as saved by spectrair_bench_host --state-out.

JUCE's VST3 host wraps the IComponent state in 'VC2!' + XML with JUCE's own base-64; iZotope's payload is a 16-byte
header (magic, version, compressed size + 4, JSON size) followed by zlib-compressed JSON. Used to switch modes that the
products do not expose as parameters (Ozone 12 Stabilizer: Mode)."""
import re, sys, zlib, json, struct

ALPHABET = ".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+"

def juce_b64_decode(s):
    dot = s.index('.'); size = int(s[:dot]); data = s[dot + 1:]
    out = bytearray(size); pos = 0
    for ch in data:
        v = ALPHABET.index(ch)
        for b in range(6):
            if pos < size * 8 and v & (1 << b):
                out[pos >> 3] |= 1 << (pos & 7)
            pos += 1
    return bytes(out)

def juce_b64_encode(b):
    bits = len(b) * 8; chars = []
    for i in range(0, bits, 6):
        v = 0
        for k in range(6):
            p = i + k
            if p < bits and b[p >> 3] & (1 << (p & 7)):
                v |= 1 << k
        chars.append(ALPHABET[v])
    return f"{len(b)}." + ''.join(chars)

def load(path):
    raw = open(path, 'rb').read()
    head = raw[:raw.find(b'<?xml')]
    txt = raw[raw.find(b'<?xml'):].decode('utf-8')
    m = re.search(r'<IComponent>(.*?)</IComponent>', txt, re.S)
    comp = juce_b64_decode(m.group(1).strip())
    off = next(i for i in range(64) if comp[i] == 0x78 and comp[i + 1] in (0x01, 0x5e, 0x9c, 0xda))
    doc = json.loads(zlib.decompress(comp[off:]).decode('utf-8'))
    delta = struct.unpack_from('<I', comp, 8)[0] - (len(comp) - off) if off >= 16 else 0
    return {'head': head, 'txt': txt, 'prefix': comp[:off], 'doc': doc, 'delta': delta}

def save(st, path):
    payload = zlib.compress(json.dumps(st['doc'], indent=3).encode('utf-8'), 9)
    prefix = bytearray(st['prefix'])
    # prefix layout seen: 4 bytes magic, 4 bytes version, 4 bytes compressed size, 4 bytes uncompressed size
    if len(prefix) >= 16:
        raw_json = json.dumps(st['doc'], indent=3).encode('utf-8')
        delta = st.get('delta', 0)
        struct.pack_into('<I', prefix, 8, len(payload) + delta)
        struct.pack_into('<I', prefix, 12, len(raw_json))
    comp = bytes(prefix) + payload
    txt = re.sub(r'<IComponent>.*?</IComponent>', '<IComponent>' + juce_b64_encode(comp) + '</IComponent>', st['txt'], flags=re.S)
    body = txt.encode('utf-8')
    head = bytearray(st['head'])
    if head[:4] == b'VC2!' and len(head) >= 8:
        struct.pack_into('<I', head, 4, len(body))
    open(path, 'wb').write(bytes(head) + body)

def find(node, pred, path=''):
    if isinstance(node, dict):
        for k, v in node.items():
            p = f"{path}/{k}"
            if pred(k, v):
                yield p, v
            yield from find(v, pred, p)

if __name__ == '__main__':  # print the keys that match a pattern
    st = load(sys.argv[1])
    pat = re.compile(sys.argv[2], re.I) if len(sys.argv) > 2 else re.compile('mode', re.I)
    for p, v in find(st['doc'], lambda k, v: bool(pat.search(k))):
        print(p, json.dumps(v)[:160])
