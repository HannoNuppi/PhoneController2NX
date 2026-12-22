"""Prüft den QR-Encoder mit unabhängigen Decodern (ZXing, OpenCV).

Voraussetzung: pip install zxing-cpp opencv-python-headless numpy
Aufruf (im Repo-Root):  make -C host qr_dump && python3 tools/verify_qr.py
Hinweis: OpenCV liest einzelne große Codes (Version 4+) unzuverlässig; maßgeblich ist ZXing.
"""
import subprocess, random, string, sys
import numpy as np, cv2, zxingcpp

def render(text):
    out = subprocess.run(['host/qr_dump', text], capture_output=True, text=True)
    if out.returncode != 0:
        return None
    lines = out.stdout.split('\n')
    w, h = map(int, lines[1].split())
    pix = np.array([[int(c) for c in lines[2 + y]] for y in range(h)], dtype=np.uint8)
    return ((1 - pix) * 255).astype(np.uint8)  # 1 = dunkel -> 0

det = cv2.QRCodeDetector()
cases = ["http://192.168.178.23:8080", "http://10.0.0.2:8080", "http://192.168.1.100:8080",
         "http://255.255.255.255:65535", "http://172.16.254.1:9090", "a", "A" * 14, "x" * 106]
random.seed(7)
for n in (1, 5, 16, 17, 26, 27, 32, 42, 43, 62, 63, 86, 87, 100, 106):   # Grenzen der Versionen
    cases.append(''.join(random.choice(string.ascii_letters + string.digits + ':/.-_') for _ in range(n)))
for _ in range(40):
    cases.append(''.join(random.choice(string.ascii_letters + string.digits + ':/.-_ ') for _ in range(random.randint(1, 106))))

fails_z = fails_c = 0
bad = []
for t in cases:
    img = render(t)
    z = zxingcpp.read_barcodes(img)
    okz = bool(z) and z[0].text == t
    okc = det.detectAndDecode(img)[0] == t
    fails_z += not okz; fails_c += not okc
    if not (okz and okc):
        bad.append((len(t), okz, okc, t))
print("ZXing  : %d/%d korrekt" % (len(cases) - fails_z, len(cases)))
print("OpenCV : %d/%d korrekt" % (len(cases) - fails_c, len(cases)))
for n, okz, okc, t in bad:
    print("  len=%d zxing=%s opencv=%s %r" % (n, okz, okc, t))
r = subprocess.run(['host/qr_dump', 'x' * 107], capture_output=True)
print("107 Zeichen werden abgelehnt:", r.returncode == 1)
sys.exit(1 if fails_z else 0)
