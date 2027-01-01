# DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
# Stork FM over a simulated FM radio path: must connect, deliver without errors and reach a minimum speed
import re, subprocess, sys

# fm0 and fm1: strong signal, real radio filters, 1 % distortion: must beat 12 750 and 25 210 bit/s. fm2: sound cards 150 ppm apart. fm3: weak, microphone path
CASES = {"fm0": ("narrow -80 160 4 2.5 real 0 30", 12751), "fm1": ("wide -80 160 5 4 real 0 -30", 25211),
         "fm2": ("wide -80 80 6 4 real 0 150", 25211), "fm4": ("wide -121.5 150 1 4", 2200), "fm3": ("narrow -114 120 7 2.5 mic1", 3800)}
args, least = CASES[sys.argv[2]]
out = subprocess.run([sys.argv[1]] + args.split(), capture_output=True, text=True).stdout.strip()
bps = int(re.search(r": (\d+) bps", out).group(1))
ok = out.endswith("clean") and bps >= least
print(out, "- ok" if ok else "- FAIL, at least %d bps expected" % least)
sys.exit(0 if ok else 1)
