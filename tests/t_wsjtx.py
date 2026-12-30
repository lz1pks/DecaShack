# DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
# Reads the messages with a reader written separately, from the message list in WSJT-X's NetworkMessage.hpp
import struct, subprocess, sys, datetime
class R:
    def __init__(s, b): s.b, s.k = b, 0
    def g(s, f):
        n = struct.calcsize(f); v = struct.unpack(f, s.b[s.k:s.k + n])[0]; s.k += n; return v
    def u(s):
        n = s.g('>I')
        if n == 0xffffffff: return None
        t = s.b[s.k:s.k + n]; assert len(t) == n; s.k += n; return t.decode()
    def t(s):
        d, ms, z = s.g('>q'), s.g('>I'), s.g('>B'); assert z == 1
        return str(datetime.datetime(1970, 1, 1) + datetime.timedelta(days=d - 2440588, milliseconds=ms))
L = {0: 'Iuu', 1: 'QuuuubbbIIuuububBIIuu', 2: 'bTidIuubb', 3: '', 5: 'tuuQuuuuuutuuuuuu', 6: '', 12: 'u'}
F = {'I': '>I', 'Q': '>Q', 'b': '>?', 'B': '>B', 'T': '>I', 'i': '>i', 'd': '>d'}
want = [(0, [3, '2.3', '']), (1, [14074000, 'FT8', 'LZ2BBB', '-07', 'FT8', True, False, True, 1500, 1234, 'LZ1AAA', 'KN12', 'KN22', False, '', False, 0, 0xffffffff, 15, 'Default', 'LZ2BBB LZ1AAA -07']),
        (2, [True, 36915000, -12, -0.25, 1777, '~', 'CQ LZ2BBB KN22', True, False]), (3, []),
        (5, ['2026-12-25 10:16:00', 'LZ2BBB', 'KN22', 14074000, 'FT8', '-07', '+03', '', '', '', '2026-12-25 10:15:00', '', 'LZ1AAA', 'KN12', '', '', '']),
        (12, ['\n<adif_ver:5>3.1.0\n<programid:9>DecaShack\n<EOH>\n<CALL:6>LZ2BBB <EOR>']), (6, [])]
def read(b):
    r = R(b); assert r.g('>I') == 0xadbccbda and r.g('>I') == 2; t = r.g('>I'); assert r.u() == 'DecaShack'
    v = [r.u() if c == 'u' else r.t() if c == 't' else r.g(F[c]) for c in L[t]]; assert r.k == len(b), 'bytes left over'; return t, v
if __name__ == '__main__':
    bad = 0; got = [read(bytes.fromhex(l)) for l in subprocess.check_output([sys.argv[1], 'wsjtx'], text=True).split()]
    for g, w in zip(got, want):
        if g != w: bad += 1; print('FAIL', g, w)
    bad += len(got) != len(want); print('WSJTX FAIL' if bad else 'WSJTX PASS'); sys.exit(bad != 0)
