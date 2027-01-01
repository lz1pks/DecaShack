# Stork HF waveform and protocol, version 2

Used in DecaShack from version 2.0 on. Version 1 (program versions 1.0 to 1.9) lacks levels 3 and 8. Both versions connect to each other; section 14 tells how.

Written from the source: `core/stork_phy.cpp`, `core/turbo.cpp`, `core/stork_link.cpp`. Where this text and the source differ, the source is right and this text has a bug.

**Nothing here was measured on air. On-air performance is untested.** Every figure is marked:

| Mark | Meaning |
|---|---|
| **From the code** | A constant in the source, or arithmetic on such constants |
| **Calculated** | Worked out from the signal the modulator produces, or from the frame format |
| **Simulated** | Result of a run through a simulated channel, which is named |
| **Untested** | No result exists |

## 1. Purpose

Stork carries text messages and files between two amateur stations over HF, through the audio input and output of an SSB radio. It connects, adapts its speed to the channel, repeats what was lost and checks what arrived. A short text can also be broadcast to everyone, without acknowledgement.

It is half duplex: one station sends data, the other acknowledges. Nothing is encrypted. The purpose of this document is that anyone can decode it.

## 2. Summary

| Item | Value | Basis |
|---|---|---|
| Modulation | Levels 0–2: 32-FSK, continuous phase, one tone at a time. Levels 3–15: OFDM with QPSK, 16QAM, 64QAM or 256QAM. Preamble, header and acknowledgements: always 32-FSK | From the code |
| Symbol | 368 samples at 12 000 Hz = 30.67 ms: 320 useful + 48 cyclic prefix (4 ms) | From the code |
| Symbol rate | 32.61 baud, all levels | From the code |
| Tones (32-FSK) | 32, 75 Hz apart, 337.5 to 2662.5 Hz | From the code |
| Carriers (OFDM) | 63, 37.5 Hz apart, 337.5 to 2662.5 Hz. Carrier *c* (0..62) is at (9 + *c*) × 37.5 Hz | From the code |
| Pilots (OFDM) | On average 5.25 of the 63 carriers in each symbol | From the code |
| Occupied bandwidth | About 2345 Hz (99 % of the power), about 328 to 2672 Hz. See section 3 | Calculated |
| FEC | Turbo code, mother rate 1/3, two 8-state encoders; sent at rates 0.062 to 0.850; repeats are combined | From the code |
| Error check | CRC-24 per block, CRC-32 per message or file | From the code |
| User bits per block | 184 to 14 088, 1 to 8 blocks per frame | From the code |
| Frame duration | 0.859 s (acknowledgement) to 9.752 s | From the code |
| Sync | 13-tone preamble, then training symbols and pilots. See section 5 | From the code |
| Net speed | 19 to 11 557 bit/s within a frame. With acknowledgements 16 to 9964 calculated; 32 to about 9850 simulated on steady noise | See section 6 |
| SNR for 50 % and 90 % | Table in section 7 | Simulated |
| Radio mode | USB on both sides. Both on LSB should work too | LSB untested |

## 3. Bandwidth

All calculated from the modulator's output, longest frames, random data. A radio's own filter and non-linearity change them on air: untested.

| | 32-FSK levels | OFDM levels |
|---|---|---|
| 99 % of the power | 2341–2347 Hz | 2338–2344 Hz |
| Down 26 dB from the mean in-band level (62 Hz averaging) | about 2650–2680 Hz | about 2950–2990 Hz |
| Level at 3000 Hz audio | −35 to −37 dB | −26 to −27 dB |
| Level at 3500 Hz audio | −54 to −56 dB | −40 to −41 dB |

The OFDM skirts are wide because the symbol edges overlap by only 1 ms. An SSB transmit filter cuts them; the program itself does not filter them. If a band limit is given as a −26 dB width instead of a 99 % width, use the larger figures.

## 4. Speed levels: FEC and payload

All from the code. Levels are numbered in order of speed; the "header code" is the number sent. "User bits" are the block without its 7 bytes of offset, length and CRC-24.

| Level | Header code | Modulation | Info bits per block | User bits per block | Coded bits per block | Exact code rate | Blocks per frame, most | Longest frame, s |
|---|---|---|---|---|---|---|---|---|
| 0 | 0 | 32-FSK | 240 | 184 | 1440 | 0.167 | 1 | 9.691 |
| 1 | 1 | 32-FSK | 240 | 184 | 720 | 0.333 | 2 | 9.691 |
| 2 | 2 | 32-FSK | 480 | 424 | 720 | 0.667 | 2 | 9.691 |
| 3 | 14 | QPSK | 512 | 456 | 8316 | 0.062 | 4 | 9.752 |
| 4 | 3 | QPSK | 512 | 456 | 4158 | 0.123 | 8 | 9.752 |
| 5 | 4 | QPSK | 1024 | 968 | 4158 | 0.246 | 8 | 9.752 |
| 6 | 5 | QPSK | 1680 | 1624 | 4158 | 0.404 | 8 | 9.752 |
| 7 | 6 | QPSK | 2560 | 2504 | 4158 | 0.616 | 8 | 9.752 |
| 8 | 15 | 16QAM | 3120 | 3064 | 8316 | 0.375 | 8 | 9.752 |
| 9 | 7 | 16QAM | 4160 | 4104 | 8316 | 0.500 | 8 | 9.752 |
| 10 | 8 | 16QAM | 5760 | 5704 | 8316 | 0.693 | 8 | 9.752 |
| 11 | 9 | 64QAM | 7480 | 7424 | 12474 | 0.600 | 8 | 9.752 |
| 12 | 10 | 64QAM | 9360 | 9304 | 12474 | 0.750 | 8 | 9.752 |
| 13 | 11 | 64QAM | 10600 | 10544 | 12474 | 0.850 | 8 | 9.752 |
| 14 | 12 | 256QAM | 12640 | 12584 | 16632 | 0.760 | 8 | 9.752 |
| 15 | 13 | 256QAM | 14144 | 14088 | 16632 | 0.850 | 8 | 9.752 |

Where the exact rate is below 1/3, coded bits are repeated. Level 3 is level 4 with every block twice as long. The names in the program round the rate ("QPSK 1/8" is 0.123).

Frame duration = 30.67 ms × (28 + symbols), where symbols = 288 per block at level 0, 144 per block at levels 1 and 2, 2 + 72 per block at level 3, and 2 + 36 per block at levels 4 to 15. An OFDM frame with one block takes 2.024 s (level 3: 3.128 s). Acknowledgements have no payload: 0.859 s.

## 5. Synchronisation

From the code, unless marked.

1. **Search.** Every 46 samples (3.8 ms) the receiver takes a spectrum of 320 samples and compares the last 13 symbol positions with the preamble pattern, at 11 tuning errors from −93.75 to +93.75 Hz in steps of 18.75 Hz.
2. **Fine time and frequency** from the same 13 tones: the middle of the correlation peak, then steps of 6.25 and 1.5 Hz.
3. **Header check.** All 32 768 header words are compared. The best must stand clear of the second best and be a valid word, otherwise the search goes on.
4. **OFDM levels.** Two training symbols give frequency and a first channel estimate. The receiver then measures the delay profile from the pilots of the whole frame, places its 320-sample window by it, and fits its smoothing to the delays and the Doppler spread it finds. On weak QPSK signals it also checks frequency errors of ±8.15 and ±16.3 Hz, which pilots alone cannot tell apart. None of this is part of the standard: another receiver may do it differently.

| Condition | Result | Basis |
|---|---|---|
| Tuning error, random within ±50 Hz | Included in every figure of section 7 | Simulated |
| Tuning error +80 Hz (level 10, 14 dB) | All blocks decoded | Simulated, steady noise |
| Tuning error −80 Hz (level 1, −9 dB) | All blocks decoded | Simulated, steady noise |
| Tuning error above 80 Hz | – | Untested |
| Sound-card clock error of 100 ppm (levels 0, 10, 12) | All blocks decoded | Simulated, steady noise |
| 300–2700 Hz filter at both ends, −6 dB at the edges (levels 6 and 11) | All blocks decoded | Simulated, steady noise |
| False headers in 30 minutes of noise | None | Simulated, noise only |

The last six results come from `tests/t_robust.cpp`, which uses few frames per case. They show that the case works, not where the limit is. Its SNR values count noise in 3000 Hz.

## 6. Speed

In bit/s, with the most blocks per frame, before any gain from compression.

* **Gross**: calculated, information bits over payload symbols only.
* **Net within a frame**: calculated, user bits over the whole frame including preamble, header and training.
* **Net with acknowledgements**: calculated, one frame, one acknowledgement, 0.15 s pause before each and 0.2 s audio delay each way, no errors.
* **Simulated**: two complete stations, steady noise, same pauses and delays, 240 s each. Mean of the runs that ended at this level without a failed block.

| Level | Gross in payload | Net within a frame | Net with acknowledgements | Net with acknowledgements, **simulated** |
|---|---|---|---|---|
| 0 | 27 | 19 | 16 | untested alone |
| 1 | 54 | 38 | 33 | 32 (3 runs) |
| 2 | 109 | 88 | 75 | untested alone |
| 3 | 232 | 187 | 161 | 160 (1 run) |
| 4 | 464 | 374 | 323 | 319 (1 run) |
| 5 | 928 | 794 | 685 | untested alone |
| 6 | 1522 | 1332 | 1149 | untested alone |
| 7 | 2319 | 2054 | 1771 | untested alone |
| 8 | 2826 | 2514 | 2167 | 2145 (1 run) |
| 9 | 3768 | 3367 | 2903 | untested alone |
| 10 | 5217 | 4679 | 4034 | untested alone |
| 11 | 6775 | 6090 | 5251 | 5197 (4 runs) |
| 12 | 8478 | 7632 | 6581 | untested alone |
| 13 | 9601 | 8650 | 7458 | untested alone |
| 14 | 11449 | 10323 | 8901 | untested alone |
| 15 | 12812 | 11557 | 9964 | 9849 (4 runs) |

Simulated speeds against SNR, also for fading channels, are in `COMPARISON.md`. They count noise in **3000 Hz**: add 0.8 dB to compare with section 7. Speed on air: untested.

## 7. SNR for 50 % and 90 % decoding

**All simulated. None measured on air.**

* **SNR** in dB is the average signal power during the frame over the noise power in **2500 Hz**. The simulator counts noise in 3000 Hz; 10·log₁₀(3000/2500) = 0.79 dB was added.
* **Decoded** means the share of blocks received without error from **one transmission**, including failures of preamble and header. Longest frames. Random tuning error within ±50 Hz.
* **Channels**: Steady = noise only. The others are the two-path Watterson model with equal paths: Good 0.5 ms and 0.1 Hz, Moderate 1 ms and 0.5 Hz, Poor 2 ms and 1 Hz (delay between paths, Doppler spread). On fading channels the SNR is the long-term average.

| Part or level | Steady 50 % | Steady 90 % | Good 50 % | Good 90 % | Moderate 50 % | Moderate 90 % | Poor 50 % | Poor 90 % |
|---|---|---|---|---|---|---|---|---|
| Preamble and header | −14.0 | −12.9 | −12.6 | −7.6 | −12.6 | −7.4 | −12.3 | −8.5 |
| 0: 32-FSK 1/6 | −13.4 | −12.8 | −11.9 | −7.2 | −11.8 | −7.9 | −11.9 | −7.9 |
| 1: 32-FSK 1/3 | −12.0 | −11.5 | −10.4 | −6.8 | −10.1 | −7.2 | −10.2 | −8.1 |
| 2: 32-FSK 2/3 | −9.7 | −9.2 | −6.1 | −2.1 | −5.7 | −3.7 | −5.6 | −3.8 |
| 3: QPSK 1/16 | −8.0 | −7.5 | −7.2 | −4.1 | −6.9 | −4.8 | −6.5 | −5.0 |
| 4: QPSK 1/8 | −5.0 | −4.6 | −4.0 | −1.3 | −3.9 | −2.3 | −3.7 | −2.4 |
| 5: QPSK 1/4 | −1.9 | −1.5 | −0.7 | 2.7 | −0.5 | 1.1 | −0.3 | 0.9 |
| 6: QPSK 2/5 | 0.4 | 0.7 | 1.9 | 5.0 | 2.3 | 3.7 | 2.6 | 3.7 |
| 7: QPSK 5/8 | 3.4 | 3.7 | 6.0 | 9.5 | 6.4 | 8.2 | 6.6 | 7.9 |
| 8: 16QAM 3/8 | 4.7 | 4.9 | 6.5 | 9.7 | 6.6 | 8.3 | 6.8 | 7.9 |
| 9: 16QAM 1/2 | 7.1 | 7.4 | 9.5 | 12.5 | 9.7 | 11.4 | 9.9 | 11.3 |
| 10: 16QAM 7/10 | 10.5 | 10.9 | 14.0 | 17.2 | 14.1 | 15.9 | 14.3 | 15.8 |
| 11: 64QAM 3/5 | 13.8 | 14.1 | 16.3 | 20.2 | 17.0 | 18.8 | 17.3 | 18.8 |
| 12: 64QAM 3/4 | 17.0 | 17.4 | 20.2 | 24.1 | 21.1 | 23.2 | 21.8 | 23.6 |
| 13: 64QAM 17/20 | 18.9 | 19.5 | 23.5 | 28.2 | 24.6 | 27.2 | 26.2 | 29.1 |
| 14: 256QAM 3/4 | 22.0 | 22.7 | 25.6 | 29.8 | 26.6 | 30.1 | 28.1 | 33.3 |
| 15: 256QAM 17/20 | 24.5 | 25.8 | 29.8 | not reached | 32.6 | not reached | not reached | not reached |

"not reached" = at least one batch stayed below that share at any SNR up to the highest tried:

| Channel, level | Share decoded at the highest SNR tried | Highest SNR tried |
|---|---|---|
| Good, 15 | 89 to 90 % | 61 dB |
| Moderate, 15 | 77 to 83 % | 61 dB |
| Poor, 15 | 44 to 45 % | 61 dB |

**The fastest levels do not work reliably on disturbed channels, however strong the signal.** At 60 dB noise plays no part; the changes in the channel are the limit. The connection notices the failed blocks and chooses a slower level.

**Accuracy.** Each figure is the mean of three independent batches. The batches differed by up to 0.4 dB on steady noise and up to 2.2 dB on fading channels. Steady noise: 300 frames per point for the header and levels 0–2, 120 frames (960 blocks) for the others. Fading: 300 frames per point. Between points the curve was taken as a straight line.

**Repeats.** A connection repeats failed blocks and combines them, so it works below these figures, only slower. The gain of that combining, level by level: untested.

**Peak power.** The table gives every level the same average power. A transmitter is limited by peak power, and OFDM has less average power for the same peak. To get the SNR a full-power steady carrier would need, add this (calculated from the modulator's output; it applies to the payload, the header is always sent at full power):

| Level | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Mean below peak, dB | 2.5 | 2.5 | 2.7 | 3.0 | 3.3 | 4.8 | 4.9 | 5.3 | 6.1 | 6.6 | 7.2 | 8.8 | 8.7 |

Levels 0 to 2 need no addition.

**Untested:** any real HF path, real radios and their filters and ALC, shorter frames on fading channels (they have less time to average out a fade), Doppler spread above 1 Hz, more than two paths, impulsive noise such as lightning.

To repeat: `make build/native/phy_sim`, then `python3 tools/thresholds.py`. Raw results: `threshold_results.txt`.

## 8. Test status

| Test | Status |
|---|---|
| Speed and decoding over simulated channels | Done, sections 6 and 7 |
| Two simulated stations exchanging messages and files on all four channels | Done, contents identical (`tools/link_sim.cpp`) |
| Two copies of the program over virtual sound cards | Done, a message and a 20 000-byte file |
| Connections between version 2.0 and the modem of 1.9, both directions, four channels | Done in simulation, contents identical |
| Two real radios, on a cable or on air | **Untested** |
| Transmit signal rebuilt from sections 9 to 13 by a separate encoder, compared with the program at all 16 levels | Done: all tones equal, pilots and data points equal apart from the peak clipping |
| Acknowledgements, connection and byte stream (sections 9.1, 14, 15) | Compared with the source by reading only |
| A receiver or a second program written by someone else from this document | **Untested** |

## 9. Definitions and frame

"xorshift32(seed)" below is: `s^=s<<13; s^=s>>17; s^=s<<5; return s` on an unsigned 32-bit state, seed 0 replaced by 1.
"shuffle(seed)" is: p = 0..n-1; for i = n-1 down to 1, swap p[i] with p[r mod (i+1)], r from xorshift32(seed).

`preamble (13 symbols) | header (15 symbols) | payload (0 or more symbols)`

Preamble and header (0.859 s together) are continuous-phase 32-FSK. Tone *i* (0..31) is at (9 + 2*i*) × 37.5 Hz. Each tone change is smoothed over 24 samples with a raised cosine. The first 48 samples of the frame fade in and the last 48 samples of the 32-FSK part fade out, also with a raised cosine.

Preamble tones: `4 19 11 28 0 22 7 31 14 25 2 17 9`.

### 9.1 Header

The header is a 15-bit word *w*, sent as three 5-bit symbols a = w>>10, b = (w>>5)&31, c = w&31, in a (15,3) Reed-Solomon code over GF(32), polynomial x^5+x^2+1, generator α = 2.
For i = 0..14: x = α^(2i mod 31), tone = (a + b·x + c·x²) XOR ((r >> 9) & 31), where r comes from xorshift32(0x4B455354 XOR (mask × 0x9E3779B1)).
*mask* is 0 for calls and broadcasts and the 16-bit session number otherwise.

| Bits | 14–13 | 12–0 |
|---|---|---|
| Data | 0 | header code of the level (4), log2 of block count (2), repeat code (2), sequence (2), control flag (1), `01` |
| ACK | 1 | bitmap (8), header code of the recommended level (4), sequence low bit (1) |
| ACK, wants to send | 2 | as ACK |
| Short | 3 | code (4), `0x0A5` (9 bits) |

Short codes: 1 idle, 2 turn over to you, 3 disconnect, 4 disconnect confirmed.

Repeat code: 3 = new receive buffers for every block. 2 = repeat of a frame sent with code 3. 0 = failed blocks move to the front and keep their buffers, new blocks follow. 1 = repeat of a frame sent with code 0.

## 10. Block

`offset (2 bytes) | length (2) | data | filler | CRC-24 (3)`, high byte first.

Offset is the low 16 bits of the position in the byte stream. The CRC is polynomial 0x864CFB, initial value 0xB704CE, over all earlier bytes, XORed with (mask × 0x101) AND 0xFFFFFF. Receivers ignore the filler.

## 11. Coding

Rate-1/3 turbo code. Two 8-state recursive encoders, feedback 1+D²+D³, parity 1+D+D³, both ended in state 0 with 3 tail steps (6 bits each: input then parity, encoder 1 first). Encoder 1 reads the bits in order; encoder 2 reads bit π[i] at step i, where π is the interleaver below.

Interleaver for K bits: S-random with S = floor(floor(√(K/2)) × 2 / 3). For attempt = 0, 1, 2…: pool = shuffle(K × 2654435761 + attempt); repeatedly take the last pool entry *v* that differs by at least S from each of the last S accepted values; if none fits, go to the next attempt. S drops by 1 after every 8 failed attempts.

Circular buffer (3K+12 bits): 12 tail bits; the K information bits in order shuffle(0x51+K); then, for i = 0..K-1, parity-1 bit q[i] and parity-2 bit q[(i + K/2) mod K], with q = shuffle(0xA7+K).
Version *v* starts at floor((3K+12) × v / 4) and wraps. A block's transmissions use versions 0, 2, 3, 1, then repeat.

E coded bits are taken per block (E = 1440 or 720 at the FSK levels, 4158 × bits per carrier at level 3, 2079 × bits per carrier at the others), reordered with shuffle(0x1234567+E), and block number *s* is XORed with bit 11 of successive xorshift32(0xC0DE + s) outputs.

## 12. Payload, levels 0 to 2

Each symbol carries 5 bits *v*, first bit highest. Tone = (v XOR v>>1) XOR ((r >> 9) & 31), r from xorshift32(0x46534B), one output per symbol. Symbols go to the blocks in turn. The phase continues from the header.

## 13. Payload, levels 3 to 15

OFDM. Two training symbols, then 36 symbols per block (level 3: 72).

* Training: carrier *c* = exp(jπc²/63).
* Pilots: in payload symbol *t*, carriers with c mod 12 = 1, 7, 4, 10 for t mod 4 = 0, 1, 2, 3. Value ±1 ± j (3 dB above data). With *n* = 63t + c and r_n the n-th output (from 0) of xorshift32(0x50494C54), q = (r_n >> 7) & 3: real part + if q bit 0, imaginary part + if q bit 1.
* Data: remaining carriers in rising order, symbol by symbol, given to the blocks in turn. The first half of the bits sets the real axis, the second half the imaginary axis, Gray coded (binary value = running XOR of the bits, amplitude = 2 × value − (M−1)), scaled to unit mean power.
* Each symbol has a 48-sample cyclic prefix and a 12-sample raised-cosine overlap with the previous one.
* Peaks of the training and payload symbols are reduced by 16 to 32 passes of clipping and filtering, each taking off up to 1.2 times the excess, at −2 to 9.3 dB relative to mean power depending on level. The slow levels are clipped hardest: they bear the distortion, and gain up to 2.4 dB of mean power against version 1. This only affects transmit quality. Receivers need not know it.
* The OFDM part is scaled to the same peak as the FSK part.

## 14. Connection

**Call** (mask 0, control flag, one block, level 1; level 0 from the third try, six tries at most): `1, 2, caller (8 bytes), called (8), nonce (2)`. The second byte is the protocol version: 2 from program version 2.0, 1 before.
Callsigns are 10 characters, 6 bits each, in a 64-bit number; codes 0..38 are space, A–Z, 0–9, `/`, `-`.
Session number = low 16 bits of CRC-32 of the text `CALLER>CALLED:nonce` (nonce in decimal); 0 becomes 1.

**Answer** (mask = session number, control flag, same level): `2, header code of the recommended level, 2`. The third byte is the protocol version; it is missing in answers from version 1.

**Versions.** Header codes 14 and 15 are used only when both stations have said version 2 or higher. A version 1 station ignores the changed bytes.

The caller then sends first. The receiver acknowledges each data frame with a bitmap of good blocks and the level it recommends. It uses the second ACK type when it has data waiting; the sender then finishes, sends "turn", and the roles swap. An idle sender sends "idle", which is acknowledged with bitmap 255.

**Broadcast** (mask 0, control flag, level 2, 1 or 2 blocks): `3, callsign (8), part<<4 | parts, text`. Nobody acknowledges it.

**Identification.** The callsigns are in the call. In a long session the operator must identify as the licence requires; a plain text message with the callsign does that.

## 15. Byte stream

`0xA5 | 'T' or 'F' | 1 if compressed | original length (4) | sent length (4) | CRC-32 of the original (4) | content`

Compression is zlib, used only when it makes the content smaller. 'T' is UTF-8 text. 'F' is: name length (1), name, file bytes.

## 16. Stork FM

Used from program version 3.2 on. Call, header, acknowledgements, levels 0 to 2, turbo code and protocol are those of sections 1 to 15. This differs:

| Item | Narrow | Wide | Basis |
|---|---|---|---|
| Sample clock of the modem | 12 000 Hz | 24 000 Hz | From the code |
| Symbol of levels 3 to 15 | 344 samples = 28.67 ms: 320 useful + 24 cyclic prefix | the same samples = 14.33 ms | From the code |
| Overlap of the symbols | 8 samples | 8 samples | From the code |
| Carriers | 69, 37.5 Hz apart, 337.5 to 2887.5 Hz | 69, 75 Hz apart, 675 to 5775 Hz | From the code |
| Longest frame | 17.4 s | 8.7 s | From the code |
| All times of the protocol | as in HF | half | From the code |
| Transmitter on before the signal | 250 ms or more | 250 ms or more | From the code |
| Peak deviation, recommended | 2.5 kHz | 4 kHz | Choice |
| Width on the air, 2 × (deviation + highest tone) | 10.8 kHz | 19.6 kHz | Calculated |

Wide is the whole signal played at twice the speed. Narrow and wide cannot read each other.

**Carrier power.** The power of carrier *c* (0..68) is proportional to the square root of its frequency, with the same total. Training symbols and pilots have this shape too. Reason: the noise of an FM receiver grows with the audio frequency.

**Training and pilots.** Training symbol: exp(j·π·c²/69). Pilot places as in HF (*c* mod 12 = 1, 7, 4, 10 in turn), 23 pilot places in four symbols. Pilot signs: the xorshift32 generator of HF, seed 0x464D3639, one value for each of 69 carriers in each symbol.

**Levels.** The code in the header is the level number. 8 blocks in a frame at most.

| Level | Name | Symbols per block | User bits per block |
|---|---|---|---|
| 3 | QPSK 3/8 | 72 | 3416 |
| 4 | QPSK 1/2 | 72 | 4552 |
| 5 | 16QAM 3/8 | 72 | 6832 |
| 6 | 16QAM 1/2 | 72 | 9104 |
| 7 | 16QAM 7/10 | 72 | 12 752 |
| 8 | 64QAM 3/5 | 72 | 16 392 |
| 9 | 64QAM 3/4 | 72 | 20 488 |
| 10 | 64QAM 17/20 | 72 | 23 224 |
| 11 | 256QAM 3/4 | 72 | 27 320 |
| 12 | 256QAM 17/20 | 72 | 30 968 |
| 13 | 256QAM 9/10 | 72 | 32 784 |
| 14 | 1024QAM 5/6 | 72 | 37 952 |
| 15 | 1024QAM 9/10 | 72 | 40 984 |

**Interleaver of the turbo code.** As in section 11, but the distance S is 60 at most.

**Block.** The offset has 19 bits: the lower 16 in the first two bytes, the upper 3 in the top bits of the length. The length has 13 bits.

**Version.** The version number in the call and its answer is 4. A station with a lower number is refused with a message.

**Clock difference.** The receiver measures from the pilots how the two sound cards drift apart, and moves its window along.

Net speed in bit/s, one direction with acknowledgements, steady signal. Path: FM modulator, receiver with a noise figure of 6 dB, filter of 11 kHz (narrow) or 17 kHz (wide), discriminator. Mean of two runs of 160 s, at -122 dBm and below in narrow 250 s (`tools/fm_sim.cpp`, seeds 1 and 2); no wrong data in any run. **Simulated. On the air: untested.**

| Signal at the receiver | Narrow, data socket | Narrow, microphone path | Wide, data socket |
|---|---|---|---|
| -70 dBm | 15 218 | – | 32 164 |
| -90 dBm | 15 370 | – | 21 791 |
| -100 dBm | 9658 | 10 496 | 18 107 |
| -105 dBm | 8994 | – | 13 068 |
| -110 dBm | 6038 | – | 10 156 |
| -114 dBm | 5078 | 4634 | 7238 |
| -117 dBm | 4856 | – | 5420 |
| -120 dBm | 3619 | – | 3597 |
| -121.5 dBm | – | – | 2632 |
| -122 dBm | 2633 | – | – |
| -123 dBm | – | – | 1344 |
| -124 dBm | 1398 | – | – |
| -126 dBm | 753 | – | – |

Below this only the 32-FSK levels work. One run each: narrow 72 at -128 dBm, wide 136 at -125 dBm.

The microphone path has pre-emphasis, limiter and de-emphasis, and like the next lines also audio filters in both radios and 1 % distortion.

At -80 dBm with audio filters, 1 % distortion and sound card clocks 50 ppm apart, one run each: narrow 15 005 through the data socket and 15 005 through the microphone path, wide 32 240.

With the fading signal of a moving station (flutter 10 Hz, mean -95 dBm, three runs): narrow about 5100, wide about 9200.
