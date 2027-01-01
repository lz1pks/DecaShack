# DecaShack

By LZ1PKS, with Claude (the AI of Anthropic) as co-author.

**Website:** [lz1pks.github.io/DecaShack](https://lz1pks.github.io/DecaShack/), with pictures, the sound of each mode and a radio search.

Copyright (C) 2026 LZ1PKS. Free software under the GNU General Public License, version 3, without any warranty. See "Licences" at the end.

One Windows program for FT8, FT4, FT2, JS8, PSK31, RTTY, Olivia, CW, WSPR, Stork HF (a new data mode for messages and files) and Stork FM (the same over FM radios on 2 m and 70 cm). Radio control for 102 radios: nearly all Yaesu, Kenwood and Icom HF transceivers with a control socket (see "Other radios"), and the Aerial-51 ALT-512.

**Tested with real radios.** LZ1PKS has used all modes except Stork HF and Stork FM with both a TS-570D and an IC-706MKIIG, and they work reliably. Stork HF, Stork FM and the other radios have not been reported yet. Do your first tests into a dummy load.

## Download

Ready programs are under [Releases](https://github.com/lz1pks/DecaShack/releases): one zip for Windows 7 and later, one for Windows XP SP3, and the full package with source and the 64-bit program. The version history is in [CHANGELOG.md](CHANGELOG.md). Found an error? Write an [issue](https://github.com/lz1pks/DecaShack/issues) with version, Windows version, radio and mode.

**Help** is built in: the "Help" button at the right, with how to use each mode, what to do if something does not work, and the copyright notices.

## Install

Copy `DecaShack.exe` anywhere and start it. There is nothing to install. It is a 32-bit program that needs only SSE2, so E8200 and Q9300 are fine, on Windows 7 or later. `DecaShack-x64.exe` is the same program for 64-bit Windows.

**Windows XP SP3:** use `DecaShack-XP.exe`; the other two do not start there. It needs a processor with SSE2 (Pentium 4, Pentium M or later) and has the same functions. The status line shows the decoding time, for example "18 decoded in 1.7 s". In FT8, up to about 4 s is in time for an automatic reply. A user has reported that receiving works on a real PC with a Pentium M; transmitting on Windows XP has not been reported yet. XP sets its clock from the internet only once a week; the program's own clock correction makes up for that (see Settings). XP gets no security updates: use that PC online as little as possible.

Windows may warn that the publisher is unknown, because the file is not signed.

## Connect the TS-570D

### Audio through the mic socket (default setting)

| From | To |
|---|---|
| Radio COM socket | PC COM port: frequency, mode and transmit |
| PC sound output | Mic input, **through an attenuator** |
| Radio headphone or speaker output | PC sound input |

* The mic input expects a few millivolts and a sound card gives up to about a volt. Without an attenuator (roughly 100:1, for example 10 kΩ in series and 100 Ω across the mic input) it will overload. These are typical values, not measured on a TS-570D.
* Use an isolating transformer in each audio line if you can. It prevents hum and RF trouble.
* Take the mic socket pin numbers from your radio's manual. Check there whether any pin carries a DC supply, and keep the PC away from it.
* In Settings, leave "Transmit keying" on "CAT command TX; / RX;" and choose the CAT port. No second COM port is needed.
* Unplug the hand microphone. Turn VOX and the speech processor off.
* Volume control: if you use the headphone or speaker output, the AF knob sets the level into the PC.

### Audio through the ACC2 socket (alternative)

| ACC2 pin | Name | To |
|---|---|---|
| 3 | ANO | PC sound input |
| 11 | PKD | PC sound output |
| 9 | PKS | Transmit keying: RTS of a **second** COM port through a transistor |
| ground | GND | Ground (find the pin in the radio's manual) |

Users report that the `TX;` command uses the microphone audio and mutes ACC2, while PKS selects ACC2. So this wiring needs RTS keying. RTS on the CAT port itself does not work, as the radio uses it for flow control.

**Check all pin numbers in your TS-570D manual before you solder.** The ones here come from user reports and search extracts; the manual itself could not be opened while this was written.

## Other radios

Choose the radio in Settings. The program then fills in its usual speed and Icom address; they must match the radio's own menu.

| Radio | Control socket | Speed set by the program | Transmit by CAT |
|---|---|---|---|
| TS-2000 | COM, straight 9-pin cable | 9600 | Yes |
| TS-480HX/SAT | COM, straight 9-pin cable | 9600 | Yes |
| IC-746 | REMOTE, CI-V interface, address 56 | 9600 | Yes, according to Hamlib. Try it first |
| IC-746PRO / IC-7400 | REMOTE, CI-V interface, address 66 | 9600 | Yes |
| IC-756PRO / PROII / PROIII | REMOTE, CI-V interface, address 5C / 64 / 6E | 9600 | Yes |
| FT-857 / 857D | CAT/LINEAR, CT-62 type cable. Menu CAT/LIN/TUN = CAT | 4800 | Yes |
| IC-706MKIIG | REMOTE, CI-V interface, address 58 | 9600 | **No. Use RTS, DTR or VOX** |
| IC-7000 | REMOTE, CI-V interface, address 70 | 9600 | Yes |
| IC-7300 | USB, address 94 | 19200 | Yes |
| ALT-512 | USB | 9600 | Yes, as TS-2000. Try it first |

**Added in version 2.5.** Settings shows for each radio which socket and what to set.

| Maker | Radios | Transmit by CAT |
|---|---|---|
| Yaesu | FT-817, 818, 897 (like the FT-857); FT-847, 736R, 100, 600, 747GX, 840, 890, 900, 920, 990, 1000/1000D, 1000MP, MARK-V, MARK-V Field; FT-450, 950, 2000, 891, 991/991A, 710, FTX-1; FTDX10, 101, 1200, 3000, 5000, 9000 | Yes |
| Yaesu | FT-757GX, FT-757GXII | **No. Use RTS, DTR or VOX** |
| Kenwood | TS-50S, 140S/680S, 440S, 450S, 690S, 711, 790, 811, 850S, 870S, 940S, 950S, 590S, 590SG, 890S, 990S | Yes |
| Icom | IC-703, 705, 7100, 7200, 7300MK2, 7410, 7600, 7610, 7700, 7760, 7800, 7850/7851, 905, 910H, 9100, 9700 | Yes |
| Icom | IC-706, 706MKII, 707, 718, 725, 726, 728, 729, 735, 736, 737, 738, 751, 756, 761, 765, 775, 78, 781, 970, 271, 275, 471, 475, 575 | **No. Use RTS, DTR or VOX** |

* **Only the TS-570D and the IC-706MKIIG have been tried as real radios**; both work reliably (reported by LZ1PKS). For all others, the program and Hamlib's own `rigctl` were run against the same emulated radios and their commands compared. Make the first transmission into a dummy load at low power, and check that the radio goes back to receive.
* **Less certain than the rest**, because Hamlib itself marks them as new or little tested: FTX-1, IC-7300MK2, 7410, 7760, 728, 736, 737, 738, 775, 78, 271, 471, 970, TS-711, TS-811.
* **FT-757GX and FT-736R** only listen: the program sets the frequency but cannot read it. **FT-747GX** needs 0.8 s for each answer.
* For FT-450 to FTX-1, use VFO A.
* **Radios with several receivers or bands** (FT-847, IC-9700, TS-790 and so on): only the main VFO is controlled, no satellite operation. Nothing above 450 MHz.
* **Not included:** FT-767GX, FT-980 and IC-820H/821H (sources contradict each other or need a special protocol), FT-650 (one source only), TS-930 (needs an add-on interface), IC-375, 1275 and ID-1 (bands this program does not have), receivers, FM handhelds and FM mobile radios.

* The commands were taken from the source code of [Hamlib](https://github.com/Hamlib/Hamlib), since version 2.5 also compared with [flrig](https://github.com/w1hkj/flrig), and tested against emulators written for this project; of the real radios, only the TS-570D and the IC-706MKIIG have been tried. Socket and menu names are from memory: check your manuals.
* **IC-706MKIIG:** Hamlib lists no transmit command for it. For RTS or DTR keying the PTT port may be the CAT port, if your interface is wired that way.
* **Icom and Yaesu:** the program keeps RTS and DTR off, because some interfaces key the transmitter with them. If your cable takes its power from those lines, tick "CAT cable is powered from RTS and DTR".
* **IC-7300 and FT-857, "Radio's data mode":** tick this if the audio goes through USB (IC-7300) or the data jack (FT-857), not through the mic socket. The radio's own data-mode menu must be set to upper sideband.
* **ALT-512:** the maker says it understands the TS-2000 commands; the program was tested only against an emulator. Choose the radio's own USB sound device in Settings. Select DIGI and filter Fil-1 on the radio yourself: the program sets only the frequency. RTS and DTR stay low, as the maker asks. Make the first test into a dummy load at low power; if it transmits by itself, unplug the USB cable.
* **TS-480, "Radio's data mode":** ticked, the program keys with `TX1;` (audio from the DATA socket); not ticked, with `TX0;` (mic socket).

## Settings

1. Callsign and locator.
2. Sound input and output.
3. CAT port and speed. The speed must match the radio's menu.
4. Transmit keying: RTS, DTR, CAT command, or VOX.
5. PTT port (for RTS or DTR).

The top line shows, for example, "TS-570D connected" when control works.

**Audio level.** Press Tune on a dummy load. Leave "TX level" at 50 % and raise "Speaker / Line out" from a low setting until the ALC meter just starts to move, then go back a little. If that slider shows "no control", use "TX level". Both work while transmitting. Speech processor off. Too much drive ruins Stork's fast speeds and causes splatter. With the mic socket, the MIC gain knob also sets the drive: start low. With ACC2, forum posts name menus 33 and 34 for input and output level; check that too.

**Clock.** FT8, FT4, FT2 and JS8 need the time right to within about 0.5 s, WSPR about 1 s. The program corrects this itself:

* About every 30 minutes it asks time.cloudflare.com, time.google.com and time.windows.com. It needs two answers that agree. Only a time question is sent, without callsign or other details. You can enter another server in Settings.
* Without an answer it uses the received FT8 or FT4 signals, if several stations agree that the clock is 0.4 s or more wrong. This is less exact, and useless if the error is so large that nothing is decoded.
* Only the program's own time changes, not the Windows clock. The log uses the corrected time.
* The status line shows the error: "(PC -7.3 s)" means the PC clock is 7.3 s slow. Settings shows the source. Untick "Correct the time" to switch it off.

**Radio power** (from version 2.11). The slider "Radio power" sets the transmit power of the radio itself by CAT. It shows what is set on the radio and follows its knob within a few seconds. The program never changes it on its own; a new value is sent when you release the mouse, or after a running transmission. If the radio does not accept a value, the slider goes back to what the radio reports.

| Radio | Slider |
|---|---|
| TS-570, TS-2000, TS-480, TS-590S/SG, TS-870S, TS-890S; FT-950, 891, 991, 710, FTDX10, 101, 1200, 3000 | 5 to 100 W. TS-480HX and FTDX101MP: up to 200 W once the radio itself has been set above 100 W |
| TS-990S; FTDX5000 | 5 or 10 to 200 W |
| FTX-1 | 1 to 10 W, with the amplifier 5 to 100 W |
| IC-703, 705, 718, 746, 746PRO, 756PRO family, 7000, 7100, 7200, 7300, 7300MK2, 7410, 7600, 7610, 7700, 7760, 7800, 7850/7851, 905, 910, 9100, 9700 | 0 to 100 % of the radio's range |
| All others, also **IC-706 family, FT-817 to FT-897, ALT-512** | "not by CAT": no command is known. Use the radio's menu |

* The commands and ranges are those of Hamlib and flrig. For the FT-450, FT-2000 and FTDX9000 the two disagree about the scale, so the slider is off there.
* Reported to work with a real TS-570D; all other radios were tested only against emulators. Check the first change on the radio's display or with a power meter, into a dummy load. With an amplifier, check first what drive it allows.

**SWR and power.** While transmitting, the program reads the radio's meters over CAT and shows them where the RX meter stands. If the SWR stays above the limit in Settings (3.0 at first) for three readings, it stops the transmission and automatic operation. Example: "TX 40 W  SWR 1.6". The orange bar shows the power too. All power values are approximate.

| Radio | Shown | Automatic stop |
|---|---|---|
| TS-570, TS-2000 | SWR, power in W | Yes, SWR value is rough. For the TS-570 it is an estimate, marked "~" |
| TS-480 | SWR, power in W | Yes |
| IC-7000, IC-7300, IC-746, IC-746PRO, IC-756PRO family | SWR, power in % | Yes, if the radio answers. Unconfirmed for the IC-746 and IC-756PRO |
| FT-857, 897, 817, 818 | High-SWR warning, power in % | Yes, at the radio's own limit |
| FT-450, 950, 2000, 891, 991, 710, FTX-1 and all FTDX | SWR, power in W (not FTX-1) | Yes. The power scale of the FT-2000, FTDX5000 and FTDX9000 is approximate |
| TS-590S/SG, 890S, 990S; TS-450S, 690S, 850S, 870S, 950S | SWR | Yes. For the older five the SWR scale is rough |
| IC-703, 705, 7100, 7200, 7300MK2, 7410, 7600, 7610, 7700, 7760, 7800, 7850/7851, 905, 9100, 9700 | SWR, power in % | Yes, if the radio answers |
| All others | Nothing, "no meter" | **No** |

* **Test it before you rely on it**, at low power. The SWR display and the automatic stop have been reported to work with a real TS-570D; all other radios were tested only against emulators. The SWR scale of the TS-570 is an estimate: no published one was found.
* It is a help, not a replacement for the radio's own protection. It needs working radio control; "no meter" means the radio does not answer and **there is no protection**.
* **Tune is not stopped**, so that you can adjust an antenna tuner. The SWR is shown in red.
* TS-570 and TS-2000: the program switches the radio's own meter to SWR at each transmission. If you switch it to ALC meanwhile, for the level setting, "(ALC)" is shown and there is no SWR protection until the next transmission.

## Frequencies

At start, and when you change mode or band, the usual frequency for that mode is loaded and sent to the radio. **These are habits, not rules. Check your band plan.**

Dial frequency in kHz, USB. For CW it is the frequency of the signal; the program sets the dial lower by the tone (700 Hz).

| Band | FT8 | FT2 | PSK31 | CW (QRP centre) | Stork (my suggestion) |
|---|---|---|---|---|---|
| 160 m | 1840 | 1843 | 1838 | 1836 | – |
| 80 m | 3573 | 3578 | 3580 | 3560 | 3605 |
| 60 m | – | 5360 | – | – | – |
| 40 m | 7074 | 7052 | 7040 | 7030 | 7054 |
| 30 m | 10136 | 10144 | 10142 | 10116 | – |
| 20 m | 14074 | 14084 | 14070 | 14060 | 14107 |
| 17 m | 18100 | 18108 | 18097 | 18086 | 18113 |
| 15 m | 21074 | 21144 | 21070 | 21060 | 21112 |
| 12 m | 24915 | 24923 | 24920 | 24906 | 24932 |
| 10 m | 28074 | 28184 | 28120 | 28060 | 28305 |
| 6 m | 50313 | – | 50290 | 50060 | – |
| 2 m | 144174 | – | – | 144060 | – |
| 70 cm | 432174 | – | – | – | – |

Stork FM: 144.925 MHz (2 m, narrow), 433.700 MHz (70 cm, narrow) and 433.650 MHz (70 cm, wide), my suggestions. They lie in the segments for digital communications of the [IARU Region 1 VHF handbook 11.01](https://www.iaru-r1.org/wp-content/uploads/2026/12/IARU-VHF-11.01.pdf), sections 7.4 and 7.5. Your country may differ.

| | **FT4** | **JS8** |
|---|---|---|
| 160 / 80 / 60 m | – / 3575 / 5357 | 1842 / 3578 / – |
| 40 / 30 / 20 m | 7047.5 / 10140 / 14080 | 7078 / 10130 / 14078 |
| 17 / 15 / 12 m | 18104 / 21140 / 24919 | 18104 / 21078 / 24922 |
| 10 / 6 / 2 m | 28180 / 50318 / 144170 | 28078 / 50318 / 144178 |

RTTY: 7040, 10146, 14086, 21085 and 28085 (40, 30, 20, 15 and 10 m); other bands have no preset.

Olivia (for 8/250, signal in the middle at 1500 Hz): 3581.5, 7071.5, 10141.5, 14071.5, 18101.5, 21071.5 and 28121.5; other bands have no preset.

WSPR: 1836.6, 3568.6, 5364.7, 7038.6, 10138.7, 14095.6, 18104.6, 21094.6, 24924.6, 28124.6, 50293 and 144489.

* RTTY: starting points inside the segments usually named for RTTY, not official channels. Tune around, and check your band plan.
* Olivia: the 2020 list of the [Olivia group](https://groups.io/g/Olivia/guidelines), read only as a search result. Other lists differ by some kHz, above all on 80 m, and the group has a newer one. The wide 32/1000 and 16/1000 need more room: look for a free place higher up.
* WSPR: the list inside [WSJT-X](https://github.com/saitohirga/WSJT-X/blob/master/models/FrequencyList.cpp). It has no 60 m; there [two frequencies are in use](https://www.sites.google.com/site/g4zfqradio/setting_wspr_power), 5287.2 and the newer 5364.7. 60 m is not allowed everywhere.
* FT4 and JS8: the lists inside WSJT-X and JS8Call.
* FT8: [WSJT-X list](https://sources.debian.org/src/wsjtx/2.3.0%2Brepack-2/models/FrequencyList.cpp). FT2: test calling points in [ew2ww's list](https://www.qsl.net/ew2ww/infoham/digi_en.html), still changing. CW: [G-QRP club](https://www.gqrp.com/freq.htm); 6 m and 2 m come from a third-party guide.
* PSK31: no official list exists. 40 m differs most: other sources give 7035, 7070 or 7080. On 17 m PSK31 is [reported to have moved](https://casperarc.net/wiki/index.php/Psk-31) from 18100 to 18097.
* Stork has **no** agreed frequencies. The suggestions aim at the 2.7 kHz digital segments of the IARU Region 1 plan. The 12 m and 10 m values rest on old or incomplete sources.
* To use your own value, set the frequency and press **Store**. It is kept for that mode and band. "Restore standard freqs" in Settings removes yours. The automatic loading can be switched off there too.

## Use

Type a frequency in MHz, choose USB or LSB, press "Set radio". All modes here normally use USB on every band (for RTTY see below), Stork FM uses FM. Both Stork stations must use the same sideband.

* **FT8 / FT4 / FT2.** Press "Call CQ", or double-click a decoded line to answer. The rest is automatic. Contacts are saved in `log.adi`.
* **Auto: call CQ.** Calls CQ, answers the stations that call you, finishes and logs each contact, then takes the next caller. Of callers heard in the same slot the strongest goes first; the others wait their turn. With nobody waiting it calls CQ again.
* **Auto: answer CQ.** Calls the strongest station calling CQ that you have not worked on this band and mode, finishes and logs the contact, then takes the next. After 4 calls without an answer, or when he answers somebody else, it moves on. "CQ DX" is answered only beyond 4000 km; "CQ TEST" and calls to other regions are left alone. If somebody calls you, he is served first.
* Both stop with STOP TX, Esc, a change of mode or band, high SWR or an error, and when **nobody touches the PC** for the time in Settings (5 to 60 minutes, normally 15). This cannot be switched off.
* **JS8.** Compatible with JS8Call: speeds Normal, Fast, Turbo and Slow. All four are received at once; "My speed" is for sending. Double-click a message to take over the callsign, report and frequency. Your text goes to "His call"; with that box empty it goes to everybody. A tick box lets the program answer SNR?, GRID?, INFO? and HEARING? addressed to you. Not included: message store and relay, automatic heartbeats, APRS.
* **New countries.** A country you have never worked is marked magenta, one not yet worked on this band orange. Once per country and band in a session there is also a sound and a note in the status line. **Import your old logs first**, otherwise nearly everything counts as new; with an empty log there is no alert. Change or switch it off in Settings, "Mark new countries". The sound goes to the Windows default sound device. It is silent with VOX keying, while transmitting and while FT8, FT4 or FT2 is armed. If the sound card that feeds the radio is also the default device, switch the sound off to be safe.
* **Import of other logs.** "View log", then "Import...", and choose an ADIF file (`.adi`, `.adif`). The program shows what it found and asks before it adds anything. The same callsign, band and mode within 30 minutes counts as the same contact. Your present log is first copied to `log-before-import-....adi`. A LoTW or QSL confirmation for a contact you already have goes to `confirmed.adi`. Imported contacts are never uploaded by this program: they are usually online already.
* **Awards.** "Import old log..." in this window adds the contacts of another program (ADIF file) and they count at once. Countries or locators, band by band: W = worked, C = confirmed by card or LoTW. The lists choose all, worked, missing or not confirmed, for one band or any. Confirmations are known only from imported files, for example the report you download from LoTW. The country is guessed from the callsign: a guide, not the official count.
* **LoTW (Settings, "Online services...").** Needs ARRL's free program TQSL on the same PC, with your certificate and a station location. Without a location chosen, TQSL uses the only one it has. Contacts go in one batch about a minute after the last one. If TQSL reports a problem, the contacts wait and the status line shows its message. A contact TQSL refuses goes to `upload-refused.txt`. FT2, JS8 and Stork are sent as "DATA", because LoTW does not know them. If TQSL asks for a password, it opens its own window.
* **Link to other programs (Settings, "Online services...").** Sends received FT8, FT4 and FT2 messages, the frequency and every logged contact in the format of WSJT-X, normally to 127.0.0.1 port 2237. Such programs may stop your transmission, ask for the list again, and fill in a station you choose there. They can start a transmission only if you also tick "They may start my answer to a station". The address must be numbers, not a name. If the other program also uploads to LoTW, QRZ or eQSL, let only one of the two do it.
* **Online logbooks (Settings, "Online services...").** After a contact is logged it is sent to QRZ.com and/or eQSL.cc in the background. FT8, FT4 and FT2 contacts are logged by themselves; in the other modes press "Log QSO". Without a network the contacts wait in `upload-pending.txt` and are tried again every 5 minutes. A refused contact goes to `upload-refused.txt` with the reason. "Upload whole log" sends older contacts. QRZ needs the API key of your logbook and a paid subscription (XML level or higher).
* **PSK Reporter (Settings, "Online services...").** Reports the stations you hear in FT8, FT4, FT2 and JS8 to pskreporter.info. Off until you tick it. Your callsign, locator and radio model become public there. Only a CQ or a message with the sender's locator is reported (in JS8 every complete message with a callsign), each station once per 20 minutes on a band and mode. Reports go out about every 5 minutes; those not yet sent when you close the program are lost. The status line shows "PSKR 12 sent": the site gives no receipt, so look at its map to see that they arrived.
* **WSPRnet (Settings, "Online services...").** Reports the stations you hear in WSPR to wsprnet.org: report, time, frequency, drift, callsign, locator and power, with your callsign and locator. Off until you tick it. Reports go out a few seconds after each decoding, one by one. The status line shows "WSPRnet 5 sent"; the site confirms each one. Without a network the program tries again every 2 minutes for 2 hours; what is not sent when you close it is lost. It tries a secure connection first and falls back to the plain one that WSJT-X uses. Not reported: callsigns that were not decoded in full and callsigns of no known country.
* **PSK Reporter and WSPRnet need the true frequency.** With radio control, nothing is reported while the radio does not answer, is not in USB or LSB, or was retuned during the signal. **Without radio control the program believes the frequency at the top left**, so keep it equal to the radio. CW, PSK31, RTTY, Olivia and Stork are not reported: a callsign picked out of free text is wrong too often.
* **Sound level sliders.** "Mic / Line in" and "Speaker / Line out" move the levels of Windows itself, for the devices chosen in Settings, so other programs that use the same device are affected too. The program never changes them on its own; if you move the Windows volume control, the sliders follow. On Windows XP the input slider belongs to the source ticked in the Windows recording control (microphone or line in). To receive, set the input so that the RX meter stays green, about -40 to -10 dB on a normal band; red means overload. To transmit, set the output and "TX level" so that ALC stays at or just below zero. "no control" means the sound device offers no level; "mute" ends when you move the slider. "Microphone boost" stays in the Windows settings.
* **Time bar (FT8 / FT4 / FT2 / JS8 / WSPR).** Shows the seconds inside the slot, in FT8, FT4 and FT2 also even or odd, the transmit period (darker), the decoding moment (blue line) and the time to your next transmission. A yellow warning appears if the received signals suggest that the time is still wrong.
* **Country of any callsign.** Point at a callsign with the mouse and its country appears beside it: in the message lists, received text, call boxes, the log and on the map. It is the country the callsign belongs to; the operator may be elsewhere.
* **Map.** Opens a separate window with a world map of all stations heard and worked since the program was started, each with callsign and band ("LZ2BBB 20m", several bands if heard on several). Red and bold = worked (logged), blue = heard. The mouse wheel or + and - zoom, dragging moves, "World" shows everything, "Show all" fits the stations. The boxes and the list choose heard, worked and one band. Point at a station for country, locator, distance, bearing, bands and time. The second list hides stations not heard for 5 minutes to 24 hours; they return when heard again. "Hide callsigns" leaves only the dots; point at a dot to see its callsign.
  * A filled dot is placed from the locator. A ring means the locator is not known: it stands in the middle of the country the callsign belongs to, which can be far off in large countries.
  * FT8, FT4, FT2 and JS8 stations and Stork partners appear by themselves. WSPR stations too. In PSK31, RTTY, Olivia and CW a station appears when you log it, because callsigns in free text are not reliable.
  * The band is that of the frequency shown in the program. Without radio control, set it by hand. What was received while the band was changed is left out.
  * Where stations are crowded, names move aside with a thin line to their dot. Names without room are counted below the map: zoom in. The list is not saved: a restart begins a new one.
* **View log.** Opens a window with all contacts in `log.adi`, newest first. Type in "Search": callsign, country, locator, date (`2026-12`), band or mode, whole or in part. Several words narrow it down: `germany ft8`. The lists beside it choose one band or mode. Click a column title to sort, again to reverse. New contacts appear at once.
  * **Edit...** or a double-click changes a contact. **Delete...** or the Del key removes the selected ones, after a question; select several with Ctrl or Shift. Before each change the log is copied to the folder `log-copies`, beside `log.adi`. To go back, close the program and put a copy in place of `log.adi`. The copies are never deleted.
  * A contact still waiting for upload is changed or removed there too. One already sent to QRZ, eQSL or LoTW stays there as it was: correct it on the web site.
  * **Export...** writes the contacts shown, or the selected ones if you select two or more. ADIF (`.adi`) keeps everything and suits other logging programs and web sites. CSV (`.csv`) opens in a spreadsheet and holds only the columns of the window and the comment. The log itself does not change.
* **Country.** The received list in FT8, FT4, FT2, JS8 and WSPR shows the country of the sending station; in CW, RTTY, Olivia and PSK31 it stands beside "His locator". It comes from the **callsign**, not from the position: LZ1ABC on holiday in Greece shows Bulgaria unless he signs SV/LZ1ABC. "/MM" shows "At sea". The country list is built in and dated 15 January 2025; special callsigns issued later can be wrong or missing.
* **Colours of the message lists:** green = CQ from a new station, grey = station already worked on any band (with "(worked)" after its CQ), red = message to you, magenta = new country, orange = country new on this band, white or light blue = other. Each colour has two shades that alternate from line to line. Worked stations come from `log.adi`.
* **What is being sent.** While you transmit in PSK31, RTTY, Olivia, CW or JS8, a white line at the bottom of the waterfall shows your text: red is on the air now, grey is sent, black is still to come. At the right: characters sent and time left. Olivia (2 to 5 characters) and JS8 (one frame) send several characters at the same time; these are red together. FT8, FT4, FT2, WSPR and Stork send a message as a whole and have no mark.
* **Data rate and SNR.** The line under the waterfall shows the SNR of the other station (dB in 2500 Hz, as in FT8), the user data per second now, and for the contact its time, average, lowest and highest rate. One character counts as 8 bits, an FT8, FT4 or FT2 message as 77. The average includes all pauses; lowest and highest are measured only while data flows. Stork counts only data that arrived without errors, after compression; the other modes cannot check the text. "~" before the SNR: only roughly, because a narrow radio filter or another signal is close.
* **Contact data** opens a list of what each contact achieved: time, rates, SNR, data sent and received, band, distance and more. It is separate from the log. "Statistics by" groups the contacts shown by mode, type, band, SNR, distance, country, station, hour or month; "Export..." writes a table for Excel. A contact is recorded when you log it, change or clear the callsign, or disconnect (Stork), if something went both ways. Fill in "His call" early: counting begins there. The data are in `contacts.csv` in the save folder. Contacts made before version 2.9 have no such data.
* **Course of a contact** (double-click it in the contact data): data rate and SNR over time, so you see the fading. **Speed and SNR** shows how fast the data came at which SNR, from your own contacts, with the mean for each 5 dB. Best for Stork and Olivia.
* Contact data also keep, from version 2.10, the **repeats** of Stork (share of blocks sent again or unreadable) and the highest **power** and **SWR** the radio reported by CAT.
* **PSK31.** Click a signal in the waterfall. Type and press Send. Shift+Enter starts a new line.
* **RTTY.** Works as PSK31. 45.45 baud, 170 Hz shift, capital letters, figures and a few signs; the program leaves out what RTTY does not have. Leave the radio in USB or LSB, not in its RTTY or FSK mode. The program follows the USB/LSB setting. If a strong signal gives only nonsense, tick "Reverse". Full duty: reduce the power.
* **CW.** Works the same way, with your sending speed in wpm. "Match received" copies the other station's speed. The program sends a keyed tone through SSB, so **leave the radio in USB, not CW**, and keep the speech processor off and the drive low: any overdrive puts extra signals on the air. Prosigns: `<AR> <SK> <BT> <KN> <AS> <SN>`.
* **Olivia.** Works as PSK31, but is much slower and reads much weaker or fading signals. Choose "Tones / bandwidth"; **both stations must use the same**. 8/250 and 16/500 are common for calling, 32/1000 where there is room. Speed in characters per second: 8/250 1.5, 16/500 2.0, 16/1000 3.9, 32/1000 2.4. A click in the waterfall sets the middle of the signal; the program finds signals up to two tone distances away. Text appears in blocks, up to 4 seconds late. Plain Latin letters, figures and signs only. The log uses the ADIF names, for example OLIVIA 8/250. Full duty: reduce the power.
* **WSPR** shows how far your signal gets at low power. It is a beacon, not a contact mode, and nothing goes into the log.
  * *Receiving* is automatic: leave the program in WSPR for some time. Each slot lasts 2 minutes. The list shows report, frequency, drift, callsign, locator, power, distance and country; the map shows the stations too.
  * *Transmitting:* choose under "Power in text" what the **radio** is set to. This only goes into the beacon text; it does not set the radio (the slider "Radio power" does). "Send once, next slot" sends one beacon. "Beacon" sends in about the chosen share of the slots, by chance and never twice in a row, and switches itself off after the chosen time. It also stops with STOP TX, Esc, a change of band or mode, and high SWR.
  * *Who heard you* is shown on [wsprnet.org](https://www.wsprnet.org), because other stations report there. To report the stations **you** hear, tick it in Settings, "Online services...".
  * The clock must be right within about 1 second. Callsigns like LZ1AAA/P need two beacons, which take turns.
* **Buttons F1 to F5** send ready texts at once. CW, PSK31, RTTY, Olivia, JS8 and Stork each have their own set. Right-click a button with an empty text box to edit its text, then right-click again to store it. `{MY}`, `{HIS}`, `{GRID}` and `{RIG}` (radio model) are filled in when sending, also `{SNR}`, and `{RST}` in CW, RTTY, Olivia and PSK31. In Stork, F1 is a broadcast; the others need a connection.
* **Distance and bearing** are shown when both locators are known. FT8, FT4, FT2 and JS8: the "km" column; in FT8, FT4 and FT2 also the line under "DX call". JS8, CW, RTTY, Olivia and PSK31: type the locator in "His locator", or double-click it in the received text; double-clicking a callsign fills "His call". Stork: shown when the other station sends its locator in a CQ or report. Locators are remembered by callsign and read back from `log.adi`. The distance is also logged. With 4-character locators it can be wrong by about 100 km, so enter your own with 6 characters.
* **Stork HF.** Enter the other callsign, press Connect. Choose **Message** or **File** below, then Send. You can also drop a file on the window. Received files are checked and saved in the folder in Settings. "Broadcast" sends up to 86 characters to everyone, without acknowledgement.
* **Stork FM.** Used like Stork HF, but over FM radios. **Both stations must choose the same width:**

| | Narrow | Wide |
|---|---|---|
| Radio connection | any, also microphone and speaker sockets | data socket set to 9600, on both radios |
| Sound | 340 to 2890 Hz | 680 to 5780 Hz |
| On the air, calculated | about 11 kHz at 2.5 kHz deviation | about 20 kHz at 4 kHz deviation |
| Speed, strong signal, simulated | about 15 000 bit/s | about 32 000 bit/s |
| Suggested frequency | 144.925 and 433.700 MHz | 433.650 MHz. Not for 2 m, where the band plan allows 12 kHz |

  Open the squelch fully. Keep the sound level to the radio low: too much makes the signal too wide. With a deviation meter, press Tune and set 2.5 or 4 kHz. Without one, raise "TX level" in small steps until the SNR at the other station stops rising, then go back one step. With radio control the program selects FM by itself; with "data mode" ticked in Settings it selects the FM data mode of radios that have one. The frequencies are suggestions, not agreed ones: check the band plan of your country.

**STOP TX** or the **Esc** key ends any transmission at once.

If the PC freezes while transmitting with CAT keying, the radio stays in transmit until you press its own button. Do not leave it unattended.

## Before you transmit

* **Automatic operation.** Stay at the radio, and check what your licence says about automatic stations. Since 2019 [ARRL does not accept fully automated contacts](https://www.arrl.org/news/arrl-contest-and-dxcc-rules-now-prohibit-automated-contacts) for DXCC and its contests: the operator must start each contact. Other awards may have similar rules.
* **WSPR** transmits for almost 2 minutes at full duty: use low power, 5 W or less is usual. A beacon without you near the radio may need a special permission in your country; check your licence.
* Stork HF is about 2.4 kHz wide, Stork FM about 11 or 20 kHz. Both connect automatically. All versions connect to each other, but both stations need 2.0 or later for its full speed. Check your licence for allowed bandwidth and segments, and pick a clear frequency.
* The waveform is published in `docs/STORK_SPEC.md`, since many administrations require that for new modes. Ask yours if unsure.
* Nothing on the air is encrypted.
* FT2 is a young mode. This version follows its published structure. LZ1PKS reports that it works reliably on the air, also with stations that use other FT2 programs.
* Start at 20–30 W. These modes run the transmitter at full duty.

## What was tested

| Test | Result |
|---|---|
| **Real radios, TS-570D and IC-706MKIIG, all modes except Stork HF** (reported by LZ1PKS, December 2026) | Works reliably |
| FT2 contacts on the air with stations using other FT2 programs (reported by LZ1PKS, December 2026) | Worked |
| SWR display and automatic SWR stop with a real TS-570D (reported by LZ1PKS, December 2026) | Worked |
| Version 2.8 with the mark on the character being sent (reported by LZ1PKS, December 2026) | Works well |
| Version 2.11 with a real TS-570D, with the radio power slider (reported by LZ1PKS, December 2026) | Worked |
| Real eQSL.cc, QRZ.com, LoTW, PSK Reporter and WSPRnet (reported by LZ1PKS, December 2026) | Worked |
| Transmit keying by RTS or DTR on a real port, and the sound level sliders with a real sound card (reported by LZ1PKS, December 2026) | Worked |
| Two copies of the program over virtual sound cards (Wine on Linux): FT8, FT2, PSK31 and CW contacts, Stork messages | Worked |
| Same, 20 000-byte file over Stork, Windows XP program and 64-bit program (version 2.0) | File identical |
| CAT control against emulators of the TS-570D (version 1.0), TS-2000, FT-857, IC-7000 and IC-7300: frequency, mode, transmit | Worked. Lost "stop transmitting" commands are repeated; closing the program ends transmission at once |
| ALT-512 entry against a TS-2000 emulator: frequency, transmit, a whole FT4 contact | Worked. No mode command is sent |
| TX level moved during Tune, sound output recorded | Followed within 0.4 s, no gap or click |
| IC-706MKIIG emulator: frequency and mode | Worked |
| CW decoder, simulated: 8 to 45 wpm, clean | No errors |
| CW, 18 wpm at -3 dB / -6 dB (noise in 3 kHz) | 0 % / 14 % wrong characters |
| CW, 20 wpm at 10 dB, good / moderate / poor fading | 6.5 % / 7.8 % / 18 % wrong characters |
| FT4 against WSJT-X 2.7 | WSJT-X read 6 of 6 of our signals at -12 dB. We read 56 of 60 of its signals (-8 to -14 dB, ten at once); WSJT-X read all 60 |
| JS8 against the JS8Call source code: 6000 texts packed, 20 000 random frames unpacked | Same result, except 2 texts with accented letters under a checksum (the computer of the sender decides there; both forms are accepted) |
| JS8 signals against the JS8Call decoder, all four speeds, both directions | All read at -15 / -13 / -10 / -18 dB (Normal / Fast / Turbo / Slow) |
| Automatic operation, simulated band with 20 % of messages lost | 300 of 300 contacts completed, both sides agree |
| Automatic CQ against automatic answer, two copies over virtual sound cards, FT4 | Worked, logged on both sides |
| RTTY simulated: clean / -3 / -6 / -8 dB (noise in 3 kHz) | 0 / 0.1 / 6.3 / 21.4 % wrong characters |
| RTTY, 10 dB, good / moderate / poor fading | 0.3 / 1.7 / 3.3 % wrong characters |
| RTTY against the program minimodem, both directions, normal and reversed | Read correctly |
| Olivia against the modem code of fldigi, both directions, all seven kinds, normal and reversed | Read correctly |
| Olivia simulated, noise in 2.5 kHz: 8/250 at -13 dB, 16/500 at -13 dB, 32/1000 at -12 dB | No errors in 10 texts each. fldigi's receiver had 22 to 44 % wrong characters on the same signals, but up to 20 % of that is stray text before and after the message |
| Olivia, 45 minutes of noise for each kind | Nothing printed |
| WSPR: 140 messages of all three types against `wsprcode` of WSJT-X 2.7 | Same symbols |
| WSPR against `wsprd` of WSJT-X 2.7 on the same simulated recordings | -30 to -27 dB: 85 and 83 of 96 decoded. Moderate fading, -28 to -18 dB: 172 and 175 of 192. No false decodes, also none in 90 recordings with only noise or carriers |
| Two copies of the program over virtual sound cards, Windows XP and Windows 7 versions: Olivia messages, WSPR beacons with a plain and a portable callsign | Worked |
| WSPRnet reports from two copies of the program to a stand-in server on the same PC: secure connection, fallback to the plain one, server not working, refused report | Worked. The fields are those of the source code of WSJT-X |
| LoTW: contacts in the eight modes of version 2.5 through the real TQSL 2.7.2 for Linux, invented certificate, local imitation of the server | Accepted. Duplicate, refusal, no network and wrong location also tried |
| Same from inside the program, FT8 contact | Signed, sent and marked as sent |
| Link to other programs: 83 packets of a session read by the packet code of GridTracker | All read correctly. Stop, repeat and "answer this station" worked; an invented station was refused |
| SNR in PSK31, RTTY, Olivia and CW (2.9): simulated signals of known strength, up to 30 dB (`make test-contacts`, `build/native/t_contacts show` prints the table) | Steady signals: mean error at most 1.2 dB. Fading: up to 1.6 dB, and single readings vary by about 2 dB. Through a 200 Hz filter PSK31 read 6 dB too high and was marked "~" |
| Data rate, SNR and contact data (2.9): contacts between two copies of the program in PSK31, RTTY, Olivia, CW, FT8, JS8 and Stork, with noise added; delete, export, statistics | Worked. Both copies recorded nearly the same time, rates and SNR; FT8 5.13 bps, as calculated (77 bits in 15 s) |
| Version 2.9 on the air (reported by LZ1PKS, December 2026) | Works well |
| Course, repeats, power and SWR, speed against SNR (2.10): calculations and file format (`make test-contacts`); Stork over simulated channels; in the program between two copies, with an emulated TS-2000 | Passed. The repeat counts of both sides agree: steady 15 dB 7 of 42 blocks sent again, 8 of 43 unreadable; fading 8 dB 51 of 94 and 53 of 96 |
| Mark on the character being sent (2.8), PSK31, RTTY, CW and all seven Olivia kinds: another character at any place must change the signal at the marked time (`make test-send`) | Passed |
| Same in the program: PSK31 mark compared with the text a second copy received; RTTY, CW, Olivia and JS8 watched (Wine on Linux) | Right |
| "Import old log..." in the awards window, 5 invented contacts | Counts of worked, confirmed and missing right |
| Import of 400 contacts, awards, new-country colours and sound with real busy-band recordings | Worked. Import of 50 000 contacts takes 0.2 s here |
| Upload to QRZ and eQSL | Against a local imitation of both sites, written from their documentation and other loggers. Includes wrong password, duplicate, outage, false certificate |
| TS-480, IC-746 and IC-746PRO emulators: frequency, mode, transmit | Worked. IC-756PRO family: command bytes checked only |
| Country of 55 callsigns and odd texts; search and sorting of the log, up to 50 000 contacts | Passed |
| Log window open during an automatic FT8 contact; keys typed in it | Contact appeared at once; no key started a transmission |
| PSK Reporter packets against the packet code of WSJT-X, 300 reports | Identical, byte for byte |
| PSK Reporter with two copies of the program, FT8 and JS8 | Right station, frequency, locator and time, **at a receiver on the test machine only** |
| World map: country positions, coastline data against known places, zoom and move, no label over another (`make test-map`) | 40,899 checks, all correct |
| Windows XP program: every system function it calls, against the lists of the ReactOS project | All 389 exist in Windows XP |
| Clock correction: PC clock 2 to 7.3 s wrong, local time server, Windows clock corrected meanwhile; then no server, only real busy-band recordings | Time right, transmission on the slot. By signals alone, most messages then showed a DT within 0.1 to 0.2 s of zero |
| Radio power slider (2.11): commands of every radio (`make test-rigs`); in the program with emulated TS-2000, TS-570 and IC-7000 | Nothing sent at the start or while dragging. One command on release, after the transmission if one was running. The knob of the radio was followed |
| Meters and SWR stop: TS-570, TS-2000, TS-480, FT-857 and IC-7000 emulators | Stopped 0.3 to 0.6 s after the SWR rose. No stop, as intended, with the limit off or no answer |
| Commands of the 89 new radios compared with Hamlib's `rigctl`, both on the same emulated radio (version 2.5) | Same commands for frequency, sideband and transmit in 66. In the other 23 Hamlib uses an equivalent command or refused to run here; those were compared with the source code |
| Whole program with FT-897, 450, 990, 747GX, 847, 757GX, TS-890S, IC-735 and IC-7410 emulators | Frequency and mode set, transmit and release worked. SWR stop after 0.3 to 0.6 s where the radio reports SWR |
| Edit, delete and export in the log window, with invalid entries and `log.adi` as the export target | Other contacts unchanged byte for byte, copies complete, target refused |
| Windows XP program under Wine posing as Windows XP SP3: automatic FT8 contact, radio emulator, encrypted upload, PSK Reporter | Worked |
| Same, held to 15 to 20 % of one core of a 2.1 GHz server, with real busy-band recordings | 13 to 20 messages decoded in 1.3 to 1.8 s; the automatic call started on time |
| Sound level sliders, Windows XP mixer and Windows 7 endpoint | Against simulated sound cards: 221 checks passed, and moved by mouse and keyboard in the program |
| FT8 on 60 real off-air recordings (version 1.0, decoder unchanged) | 1018 of 1289 messages listed in the reference files were decoded (79 %) |
| Stork over simulated HF channels, 628 runs | No corrupted data. See `docs/COMPARISON.md` |
| Stork FM, narrow and wide, over a simulated FM radio path (`make test-fm0` to `test-fm4` and single runs, -120 to -70 dBm at the receiver) | No corrupted data. Also with the audio filters of real radios, 1 % distortion and sound card clocks up to 150 ppm apart. Fast fading of a moving station costs half the speed or more |
| Stork FM between two copies of the program, with an emulated TS-2000: messages and files in both widths | Files identical: 100 000 bytes in wide with 3.2; with the test version 3.1 also in narrow, and 300 000 bytes in wide in 80 s without noise. The radio was switched to FM and back to USB |
| Stork 2.0 with the modem of 1.9, simulated, both directions, -5 to 30 dB | Messages and files identical |
| ±100 ppm sound card error, ±80 Hz tuning error, radio filter, interfering carrier | Passed |

**Not tested, or not reported yet:** the radio power slider on radios other than the TS-570D, real radios other than the TS-570D and IC-706MKIIG, the automatic SWR stop on radios other than the TS-570D, Stork HF and Stork FM with real radios and on the air, the real time servers, GridTracker itself, FT2 contacts on QRZ.com and eQSL.cc (they may refuse this young mode), CW from a hand key, real Windows 7, a real E8200 or Q9300, VARA side by side.

## Build

Linux with mingw-w64 (posix threads) and its static zlib: `make win`, and `make xp` for Windows XP. `tests/xp_imports.py` checks the XP program against the .spec files of ReactOS. Tests: `make -j4 test` (the HTTPS test needs python3 and openssl), and `make test-levels` with Wine.

## Licences

**DecaShack is Copyright (C) 2026 LZ1PKS** and under the GNU GPL version 3 (`LICENSE`). It has to be, because the JS8 part uses the word list, tables and message format of [JS8Call](https://github.com/js8call/js8call), which is under that licence.

**If you give the program to others**, give them the source too: `DecaShack-VERSION-full.zip`. Keep the notices, and mark changes as such. You may not put it under other terms.

**Work of others** is listed in `THIRD-PARTY.txt` with all notices, and in the program under "Help":

| Work | Used for | Licence |
|---|---|---|
| JS8Call | JS8 word list, tables, message format | GPL 3 |
| [ft8_lib](https://github.com/kgoba/ft8_lib) by Karlis Goba, with KISS FFT by Mark Borgerding | FT8 and FT4 coding | MIT, BSD |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 3.6.8 | Secure connections | Apache 2.0 or GPL 2 or later |
| zlib | Compression | zlib |
| Country list by Jim Reisert AD1C, [country-files.com](https://www.country-files.com) | Countries | MIT |
| [Natural Earth](https://www.naturalearthdata.com), through world-atlas | World map | Public domain, ISC |
| Mozilla's certificate list | Secure connections | MPL 2.0 |
| MinGW-w64, winpthreads, GCC runtime | Parts of every program built with them | Permissive; GPL 3 with exception |

WSPR was designed by Joe Taylor K1JT, Olivia by Pawel Jalocha SP9VRC, PSK31 by Peter Martinez G3PLX. Those parts are written anew here and checked against WSJT-X and [fldigi](https://sourceforge.net/projects/fldigi/); radio commands were learned from Hamlib and flrig.

WSJT-X and JS8Call ask for this notice: "The algorithms, source code, look-and-feel of WSJT-X and related programs, and protocol specifications for the modes FSK441, FST4, FST4W, FT4, FT8, JT4, JT6M, JT9, JT44, JT65, JTMS, Q65, QRA64, ISCAT, and MSK144 are Copyright (C) 2001-2021 by one or more of the following authors: Joseph Taylor, K1JT; Bill Somerville, G4WJS; Steven Franke, K9AN; Nico Palermo, IV3NWV; Greg Beam, KI7MT; Michael Black, W9MDB; Edson Pereira, PY2SDR; Philip Karn, KA9Q; and other members of the WSJT Development Group. Further, the source code of JS8Call contains material Copyright (C) 2018-2019 by Jordan Sherer, KN4CRD."

DecaShack is not connected with or endorsed by any of them. Names of radios, programs and web sites belong to their owners and only say what DecaShack works with.

**How this was checked (28 December 2026).** The source was compared piece by piece with the source code of 14 other projects, among them JS8Call, fldigi, a WSPR decoder with the WSJT-X code, Hamlib, flrig, FreeDATA, ARDOP and GridTracker. Matches were only tables fixed by the protocols (Morse, PSK31 characters, WSPR synchronisation), the JS8Call parts named above and everyday program phrases. This is a technical comparison, not legal advice.
