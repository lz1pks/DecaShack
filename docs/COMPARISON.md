# Stork HF compared with other HF modems

This first part covers Data2G, ARDOP Burst, PACTOR 4, VARA HF, FreeDATA and Hush (December 2026). The older, more detailed VARA comparison follows it.

**Result.** In simulation Stork 2.0 is faster than VARA HF 2300 at all 30 points below (one is a draw). It is about level with Data2G: faster from 0 to 10 dB, 2 to 21 % slower at 11 other points. It is faster than PACTOR 4 except on steady noise at 10 to 20 dB and on Good at 15 dB. Stork has never been on the air; all the others except Hush have been, or have been run on a hardware channel simulator.

## Same channels, same message sizes

Bit/s of user data. SNR is peak power over noise in 3 kHz. Message sizes 9.7 to 205 kB, as in the Winlink IONOS tests. Good = 0.5 ms / 0.1 Hz, Poor = 2 ms / 1 Hz.

### Steady noise

| SNR, dB | Stork 2.0 | Stork 1.9 | Data2G | PACTOR 4 | VARA 4.8.9 | VARA 4.0 |
|---|---|---|---|---|---|---|
| 40 | 8640 | 8640 | 6652 | 5377 | 5621 | 6164 |
| 35 | 7974 | 8135 | 6652 | 5355 | 5592 | 6141 |
| 30 | 6208 | 6844 | 6652 | 5378 | 5606 | 6161 |
| 25 | 6024 | 5994 | 6489 | 5371 | 3990 | 4999 |
| 20 | 4845 | 3820 | 4178 | 5367 | 2671 | 3135 |
| 15 | 2653 | 2745 | 3366 | 3235 | 1147 | 1526 |
| 10 | 2065 | 1683 | 1702 | 2116 | 613 | 727 |
| 5 | 1093 | 656 | 828 | 533 | 240 | 311 |
| 0 | 545 | 72 | 377 | 218 | 149 | 154 |
| -5 | 154 | 72 | 160 | 83 | 46 | 69 |

### Good

| SNR, dB | Stork 2.0 | Stork 1.9 | Data2G | PACTOR 4 | VARA 4.8.9 | VARA 4.0 |
|---|---|---|---|---|---|---|
| 40 | 7239 | 6915 | 6652 | 5302 | 3472 | 4154 |
| 35 | 5534 | 5886 | 6635 | 5383 | 3413 | 4171 |
| 30 | 5224 | 4706 | 6028 | 5010 | 2742 | 3863 |
| 25 | 4265 | 3553 | 4195 | 3804 | 2068 | 2571 |
| 20 | 3155 | 2583 | 3144 | 2856 | 1147 | 1566 |
| 15 | 1855 | 1552 | 1993 | 2087 | 554 | 911 |
| 10 | 1384 | 987 | 1086 | 1009 | 253 | 408 |
| 5 | 767 | 456 | 477 | 298 | 120 | 198 |
| 0 | 378 | 62 | 190 | 181 | 44 | 112 |
| -5 | 111 | 38 | 85 | 61 | 12 | 29 |

### Poor

| SNR, dB | Stork 2.0 | Stork 1.9 | Data2G | PACTOR 4 | VARA 4.8.9 | VARA 4.0 |
|---|---|---|---|---|---|---|
| 40 | 6547 | 4022 | 6365 | 5135 | 3399 | 2628 |
| 35 | 5933 | 3898 | 6037 | 4769 | 3033 | 2804 |
| 30 | 5267 | 3273 | 5501 | 4557 | 2745 | 2388 |
| 25 | 4784 | 2810 | 4733 | 3208 | 1996 | 2359 |
| 20 | 3415 | 2584 | 3361 | 2944 | 1223 | 1459 |
| 15 | 2356 | 1633 | 2445 | 2021 | 735 | 962 |
| 10 | 1387 | 1061 | 1265 | 1351 | 267 | 490 |
| 5 | 768 | 323 | 648 | 368 | 143 | 189 |
| 0 | 293 | 70 | 215 | 149 | 62 | 132 |
| -5 | 84 | 57 | 101 | 57 | 16 | 43 |

* Stork: simulated for this document with `tools/xfer_sim.cpp`, 0.43 s delay each way, mean of the middle 3 of 5 runs. Three of these 5 random sequences were also used while tuning 2.0, so its figures may be slightly flattering. All 150 transfers completed with no wrong byte. Raw data: `transfer_results.txt`. The 1.9 column comes from the same program and the same messages with the older modem. Connect time is not included.
* Data2G: simulated by its own author with the same delay. VARA 4.8.9: run by Data2G's author through an audio loop. At -5 dB fading, VARA 4.8.9 rests on 1 or 2 runs.
* PACTOR 4 (SCS DR-7800) and VARA 4.0: Winlink's IONOS hardware simulator, 2021 spreadsheet, as copied in the Data2G repository.
* All VARA figures are the 2300 Hz version. **No test of VARA HF Tactical (2750 Hz) was found.**
* The channel programs differ, so read gaps under about 20 % as a draw.

## Independent hardware test (without Stork)

hf-modem-bench ran two Winlink Express stations through an IONOS simulator. Whole-session bit/s on the Poor channel, median of 2 runs, with the measured average-power SNR in brackets:

| IONOS setting | Data2G 0.5.1 | ARDOP 1.0.3.587 Burst | ARDOP 1.9.0.594 Burst | VARA HF 4.9.1 |
|---|---|---|---|---|
| 30 | 4236 (23.7) | 3446 (22.2) | 4115 (22.3) | 1382 (24.6) |
| 25 | 3875 (20.8) | 3470 (19.1) | 3989 (18.9) | 1346 (21.5) |
| 20 | 3221 (17.8) | 2291 (15.4) | 2655 (15.5) | 1259 (17.5) |
| 15 | 1567 (14.3) | 1359 (11.0) | not run | 773 (13.0) |
| 10 | 1148 (10.2) | 766 (6.7) | not run | 575 (9.1) |
| 5 | 616 (5.3) | 472 (2.2) | not run | 233 (5.9) |
| 0 | 353 (0.3) | 189 (-2.5) | not run | 136 (not measured) |

Stork 2.0 simulated at average-power SNR on Poor, connect time included: 22 dB 4929, 19 dB 4957, 15 dB 3959, 10 dB 1888, 5 dB 1330, 0 dB 574 (median of 5). This is not a like-for-like comparison: no sound cards, no Winlink overhead, 512 kB or 51 kB sent in one piece. Both ARDOP builds were development builds.

## Other facts

| | Bandwidth | Top speed, uncompressed | Open source | Works with Winlink |
|---|---|---|---|---|
| Stork HF | about 2350 Hz | 8640 bit/s simulated (steady, 40 dB peak) | Yes | No |
| VARA HF Tactical | 2750 Hz; its guide asks for a 100–2900 Hz transmit filter | 8489 bit/s claimed | No | Yes (VARA HF) |
| PACTOR 4 | 2400 Hz | 5500 bit/s claimed | No, needs an SCS modem | Yes |
| Data2G | 2400 Hz, also 500 Hz | about 6400 bit/s claimed; 6652 in its own simulation | Yes | Yes |
| ARDOP Burst | 2400 Hz | 6280 bit/s on hf-modem-bench | not checked | Yes |
| FreeDATA | 250 to 2438 Hz | about 1870 bit/s, calculated here from its settings, before start-up and replies | Yes | not checked |
| Hush | up to about 2400 Hz, read from its code | not published | Yes | nothing found |

Hush is one commit from March 2026. Its code calls its settings "conservative starter profiles", and it waits for a reply after every frame. No speed, SNR or on-air result was found.

## Sources for this part

* [Data2G speed tests](https://github.com/arodland/Data2G/blob/master/docs/speedtests/vara-2300.md)
* [hf-modem-bench fading report](https://github.com/jjones9527/hf-modem-bench/blob/main/docs/fading-report.md) and [white-noise report](https://github.com/jjones9527/hf-modem-bench/blob/main/docs/wgn-report.md)
* [FreeDATA](https://github.com/DJ2LS/FreeDATA), `freedata_server/codec2.py`; [codec2 data modes](https://github.com/drowe67/codec2/blob/main/README_data.md)
* [Hush](https://github.com/kc1wzq/Hush)
* VARA HF Tactical, from search extracts only, not opened: [speeds](https://hamradio.my/varac-hf-digital-chat-emcomm/), [filter, VARA 4.7 quick guide](https://www.scribd.com/document/670719680/VARA-4-7-quick-guide)
* [PACTOR 4, SCS](https://www.scs-ptc.com/pactor-4.html)

---

# Stork HF and VARA HF in detail

**Result.** On a steady channel at equal average power Stork is about 10 % slower than VARA's published speeds near 16 dB, faster at 30 dB, and slower than one VARA figure that probably belongs to the wider 2750 Hz version. For fading and weak channels see the tables above, found later.

**This is not a side-by-side test.** Stork was measured in a computer simulation. VARA is closed software and was not run. The VARA figures are its author's and Winlink's. Only a test of both on the same radios or the same channel simulator would settle it.

![Speed against SNR](comparison.png)

## Where both have a number (steady noise)

User data in bit/s, no compression. SNR in 3 kHz bandwidth.

| SNR, dB | Stork, simulated | VARA, published | Stork is | VARA source |
|---|---|---|---|---|
| 15.75 | 5176 | 5629 | -8 % | EA5HVK, 14.5 dB in 4 kHz |
| 16.25 | 5176 | 5802 | -11 % | EA5HVK, 15 dB in 4 kHz |
| 17.25 | 6116 | 8489 | -28 % | EA5HVK, 16 dB in 4 kHz; probably the 2750 Hz version |
| 30 | 9849 | 5920 | +66 % | Winlink test, July 2020: 44.4 kB/min |

Three cautions:

* The author's VARA figures use a 4 kHz noise bandwidth. They were converted to 3 kHz by adding 1.25 dB (10·log10(4/3)).
* The source PDFs could not be opened from here. The figures come from search-engine extracts of them and need checking against the originals before you quote them.
* The link to the 2750 Hz version is an inference from its speed, not something a source stated.

## Features

| | Stork HF | VARA HF |
|---|---|---|
| Audio bandwidth | 318–2682 Hz | 2300 Hz standard, 500 and 2750 Hz versions |
| Carriers | 63, 37.5 Hz apart | 52 (2018 specification, 2300 Hz) |
| Speed levels | 16 | 11 (2018 specification) |
| Error correction | Turbo code, repeats combined | Turbo code |
| 500 Hz mode | No | Yes |
| Published waveform | Yes, `STORK_SPEC.md` | Partly |
| Cost | Free, source included | Full speed needs a paid licence |
| On-air record | None | Years of use |
| Works with Winlink / VarAC | No | Yes |

The VARA versions, licence terms and Winlink/VarAC rows are general knowledge, not checked against a source for this document.

VARA is the safer choice today for Winlink or for reaching other stations. Stork only talks to DecaShack.

## All Stork results

Two complete simulated stations, both directions, with acknowledgements, 0.2 s switching delay, 11.3 Hz tuning error. Average of 4 runs of 4 minutes each, after a 40 s start-up. Nothing was received corrupted in any of the 358 runs. The seeds were not used to tune the program.
Fading: Good 0.5 ms / 0.1 Hz, Moderate 1 ms / 0.5 Hz, Poor 2 ms / 1 Hz (Watterson two-path model). Four runs is few for slow fading, so expect those columns to move by some 10–20 % from one set to another.

| SNR, dB | Steady | Good | Moderate | Poor |
|---|---|---|---|---|
| -14 | 9 | 1 (3 of 4 no link) | 0 (4 of 4 no link) | 0 (4 of 4 no link) |
| -12 | 32 | 5 (1 of 4 no link) | 4 | 2 (1 of 4 no link) |
| -10 | 80 | 35 | 22 | 8 |
| -8 | 158 | 57 | 58 | 66 |
| -5 | 312 | 184 | 182 | 174 |
| -2 | 671 | 413 | 438 | 353 |
| 0 | 733 | 546 | 679 | 568 |
| 3 | 1665 | 936 | 1022 | 1038 |
| 6 | 2080 | 1503 | 1778 | 1841 |
| 9 | 3690 | 1863 | 2338 | 2264 |
| 12 | 3266 | 3003 | 3068 | 3322 |
| 14.5 | 5220 | 3693 | 3484 | 3590 |
| 15.75 | 5176 | 4230 | 4696 | 4946 |
| 16.25 | 5176 | 4409 | 4799 | 4824 |
| 17.25 | 6116 | 4468 | 4910 | 4764 |
| 20 | 7069 | 4421 | 5174 | 5197 |
| 23 | 8743 | 4342 | 5684 | 5332 |
| 26 | 9862 | 5528 | 6073 | 6105 |
| 30 | 9849 | 7700 | 7805 | 6477 |

### At equal peak power

The table above gives every speed the same average power. A transmitter is limited by peak power, and the fast levels have 2.5 to 9.4 dB less average power for the same peak. For the same reason 2.0 looks weaker here than it is: its slow levels gain average power at equal peak, which this first table does not count, and it is 5 to 20 % slower than 1.9 was at some points (steady noise at 3, 6, 12, 16 and 17 dB, Good and Moderate at 23 and 26 dB). The next table has SNR set by a full-power carrier instead (3 runs each).

| Carrier SNR, dB | Steady | Poor |
|---|---|---|
| -10 | 32 | 17 |
| -5 | 160 | 90 |
| 0 | 569 | 312 |
| 5 | 1137 | 823 |
| 10 | 2145 | 1345 |
| 15 | 2865 | 2371 |
| 20 | 5197 | 3683 |
| 25 | 6513 | 5104 |
| 30 | 6836 | 5338 |

## Weak points of Stork

* At a few points it is slower than its own version 1.9: steady noise at 15, 30 and 35 dB, Good at 35 dB (2 to 9 %; a separate run in 1 dB steps found 11 % at 19 dB), Poor at −8 and −10 dB (about 10 to 25 % over all runs, few and scattered).
* Below about −12 dB it may not connect.
* It always uses the full bandwidth. There is no 500 Hz mode.

Raw results: `sweep_results.txt`. To repeat a run: `make build/native/link_sim`, then `build/native/link_sim 3 14.5 240 101 avg 0.2` (channel 0–3, SNR, seconds, seed).

## Sources

* [VARA specification, 2018](https://sbcara.org/wp-content/uploads/2025/08/VARA-Specification.pdf)
* [VARA HF modem presentation, EA5HVK](https://nmbcares.net/wp-content/uploads/2022/11/vara-hf-modem.pdf)
* [Winlink mode comparison, July 2020](https://winlink.org/sites/default/files/a_winlink_digital_mode_performance_comparison_based_on_the_ionis_sim_hf_vhf_channel_simulator_-_july_5_2020_0.pdf)
* [VARA, presentation by AD4CJ](https://wcares.org/vara-a-presentation-by-tim-ad4cj/)
