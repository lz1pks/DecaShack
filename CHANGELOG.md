# Version history

The version number is in the window title and in the file properties of `DecaShack.exe`. Dates are UTC.

## 3.2 (1 January 2027)
* First public version with **Stork FM**; 3.0 and 3.1 below were test versions. Stork FM has only been simulated: not yet tested with real radios.
* Stork FM is faster with very weak signals: the two lowest QPSK levels have longer blocks, and QPSK 3/8 replaces QPSK 1/4. In simulation wide at -120 dBm gives 3600 bit/s (3.1: 2900, 3.0: 3200), and narrow at -124 dBm 1400 (3.1: 720, 3.0: 1080). Speeds with stronger signals are unchanged.
* Stork FM needs 3.2 at both stations; the program says so if one is older. Stork HF is unchanged.

## 3.1 (1 January 2027)
* **Stork FM is much faster**: in simulation with the filters and distortion of real radios about 15 000 bit/s narrow (was 9000) and 31 000 wide (was 18 000), acknowledgements included. Also faster with weak signals, except at the very limit in wide.
* New for this: a shorter guard interval, 69 carriers, longer blocks, 1024QAM, more power for the upper tones, and the receiver follows the difference of the two sound card clocks.
* Stork FM of 3.0 and 3.1 cannot connect to each other; the program says so. Stork HF is unchanged.
* Stork starts faster on old PCs: its tables are made about seven times quicker, and in the background.

## 3.0 (1 January 2027)
* New mode **Stork FM**: messages and files over FM radios on 2 m and 70 cm. Narrow for every FM radio, wide (twice as fast) for radios with a 9600 data socket. In simulation up to about 9000 and 18 000 bit/s. Not yet tested with real radios.
* The program selects FM by radio control, and goes back to USB when you leave the mode.
* 70 cm added to the bands, with the usual FT8 frequency.
* The signal of Stork HF is unchanged: it connects to all earlier versions.

## 2.12 (30 December 2026)
* Texts, pictures and tests brought up to date. Functions and signals are those of 2.11.

## 2.11 (30 December 2026)
* **Radio power**: a fourth slider sets the transmit power of the radio itself by CAT, in watts (Kenwood, Yaesu) or per cent (Icom). It shows what is set on the radio, follows its knob, and never changes it on its own.
* Works for 42 radios, among them the TS-570D. The IC-706 family, the FT-817 to FT-897 and the ALT-512 have no known command for it; the slider then shows "not by CAT".
* A new value is sent when the mouse is released, and never during a transmission.
* WSPR: the list "Radio power" is now called "Power in text", because it only goes into the beacon.
* Reported by LZ1PKS: works with a real TS-570D.

## 2.10 (30 December 2026)
* **Speed and SNR**: a chart of your own contacts, how fast the data came at which SNR, with the mean for each 5 dB. For every mode, best for Stork and Olivia types.
* **Course of a contact**: data rate and SNR over time, to see the fading. Double-click a contact in the contact data.
* **Repeats** of Stork: the share of blocks that had to be sent again or arrived unreadable, in the line under the waterfall, the contact data and the statistics.
* **Power and SWR** in each record: the highest the radio reported by CAT while sending.
* Contact data of 2.9 are kept. The file gets eight new columns; a copy of the old file is put into `log-copies` first.

## 2.9 (30 December 2026)
* **SNR in PSK31, RTTY, Olivia and CW**, measured against the noise beside the signal, in dB in 2500 Hz as in FT8. `{SNR}` can be used in the F1 to F5 texts of these modes.
* **Data rate**: a line under the waterfall shows the user data per second now, and the average, lowest and highest of the contact.
* **Contact data**: a new window, separate from the log, with what each contact achieved: time, rates, SNR, data sent and received, band, distance and more. With search, statistics by mode, type, band, SNR, distance, country, station, hour or month, and export to a table.
* Stork: the SNR shown is now that of the peak power in 2500 Hz. Before, it was the mean power in 3000 Hz, so it fell when the speed rose.
* Reported by LZ1PKS: works well on the air.

## 2.8 (29 December 2026)
* **Mark on the character being sent** in PSK31, RTTY, Olivia, CW and JS8: a line over the waterfall shows the text, what is on the air now, what is still to come, and the time left. In Olivia and JS8 the characters that go out together are marked together.
* **Awards**: "Import old log..." is now also in the awards window.
* Help corrected: FT2 has worked on the air with other FT2 programs.
* Tried by LZ1PKS before the release: works well.
* Reported by LZ1PKS after the release: uploads to QRZ.com and LoTW, reports to WSPRnet, keying by RTS or DTR and the sound level sliders work.

## 2.7 (28 December 2026)
* **Reports to WSPRnet** of the WSPR stations you hear. Off until you tick it in Settings, "Online services...".
* **Help** in the program: a "Help" button opens a window with how to use every mode, first steps, privacy and what to do if something does not work.
* **Copyright and licences**: shown in the help window and in the file properties, a notice in every source file, and the new file `THIRD-PARTY.txt` with the notices of all work by others. Some of these were missing before.
* The source code was compared with 14 other projects; nothing was found that the licences do not allow.
* Reported by LZ1PKS after the release: all modes except Stork HF work reliably with a real TS-570D and IC-706MKIIG, FT2 also with stations that use other programs. The automatic SWR stop works with the TS-570D. Uploads to eQSL.cc and reports to PSK Reporter work too.

## 2.6 (28 December 2026)
* **Olivia**, a keyboard mode for weak and fading signals: 4/125, 4/250, 8/250, 8/500, 16/500, 16/1000 and 32/1000, with its own F1 to F5 texts and automatic tuning.
* **WSPR**: receives and decodes every 2-minute slot, with distance, country and map. Beacon with chosen power, share of slots and automatic end, or one single transmission. This version does not report to WSPRnet yet.
* The button row is narrower to make room. The window is at least 1024 pixels wide.
* Usual frequencies for both modes. Olivia contacts are logged, exported and uploaded under their ADIF names.

## 2.5.1 (26 December 2026)
* **Clearer meter while transmitting**, for example "TX 40 W  SWR ~1.6". The TS-570D showed the steps of its own scale before, such as "SWR 2/8"; now it shows the SWR, with "~" because that scale is an estimate.
* Power is in watts for the Kenwoods and the newer Yaesus, in per cent of full power for the others.

## 2.5 (26 December 2026)
* **Radio control for 89 more radios** from Yaesu, Kenwood and Icom, among them the **FT-897**. The list is in the README, with those left out and why. Not tried on real radios: use a dummy load and low power first.
* SWR and power display with automatic stop also for the newer Yaesu, Kenwood and Icom radios.
* The radio list in Settings is sorted by maker and number.
* Radios that cannot report their frequency are supported: the program sends it and says so.
* Speeds from 1200 baud, and longer waiting times for slow radios.

## 2.4 (26 December 2026)
* **Clock correction.** The program asks an internet time server and corrects its own time. The Windows clock is not touched. Without internet it uses received FT8 or FT4 signals. The status line shows the error, for example "(PC -7.3 s)". Switch it off or choose a server in Settings.
* **SWR and power while transmitting**, read over CAT, with an **automatic stop** when the SWR is too high (3.0 unless changed). Not for IC-706MKIIG and ALT-512; the FT-857 gives only a high-SWR warning. Tune is not stopped.
* **Edit and delete contacts** in the log window. The log is copied to the folder `log-copies` before each change. Contacts waiting for upload are changed too; those already sent online are not.
* **Log export** as ADIF for other programs or CSV for a spreadsheet: all contacts, those found by the search, or those you select.

## 2.3 (26 December 2026)
* **RTTY**, a new mode: 45.45 baud, 170 Hz shift, with "Reverse" and automatic tuning.
* **New-country alert.** Magenta line, sound and a note in the status line for a country never worked; orange for one not yet worked on this band. Choose in Settings. No alert while the log is empty.
* **Log import.** "Import..." in the log window reads ADIF files of other programs. Contacts already there are skipped, and the present log is saved first. Imported contacts are never uploaded.
* **Awards window.** Countries (DXCC) and locators per band: worked, confirmed, missing.
* **LoTW upload** through ARRL's own program TQSL, which you need with your certificate.
* **Link to other programs** such as GridTracker, with the messages of WSJT-X. Off until you tick it.
* Corrected: a message with an unknown callsign, shown as "<...>", now shows the sender's country.
* Computer sounds of the program are silent with VOX keying and while transmitting, so they cannot go on the air.

## 2.2 (26 December 2026)
* Map: button "Hide callsigns" / "Show callsigns". Without callsigns only the dots are drawn; point at one to see its callsign. The choice is remembered.

## 2.1 (26 December 2026)
* Map: a list to hide stations not heard for 5 minutes to 24 hours. Applies to heard and worked stations, band by band. A hidden station comes back when it is heard again. The choice is remembered.
* Message lists and log: dark title line, and lines in two alternating shades.
* Message lists: every message from a worked station is grey now, not only its CQ.
* The author's callsign LZ1PKS is in the window title.

## 2.0 (25 December 2026)
Stork modem, all figures simulated, equal peak power, compared with 1.9:
* The speed drop around 0 dB is gone: 4 to 7 times faster at 0 dB, 1.7 to 2.4 times at 5 dB, 1.5 to 2.9 times at -5 dB.
* On disturbed channels (Poor) 30 to 70 % faster from 10 to 40 dB. The fast levels failed there before, however strong the signal.
* Slow speeds are sent with up to 2.4 dB more average power at the same peak. The bandwidth stays the same.
* Two new speeds, QPSK 1/16 and 16QAM 3/8, and a new choice of speed that counts how often each speed would have to repeat.
* Slightly slower (2 to 11 %) at a few points: steady noise at 15, 19, 30 and 35 dB, Good channel at 35 dB. On the Poor channel at -8 and -10 dB: about 10 to 25 % slower.
* Corrected: the bit/s shown during a Stork connection could be up to twice the true value on short transfers.
* Works with 1.x stations. **Both stations need 2.0 for the full gain.** A "Stork top speed" chosen in Settings is kept.

## 1.9 (25 December 2026)
* Point at a callsign and its country appears beside the mouse: on the map, in the message lists (every callsign of a message, not only the sender), in received text, in the call boxes and in the log.
* Corrected: "RR73" or a locator in an unusual message could have been put on the map as a station.

## 1.8 (25 December 2026)
* "Map" button: a separate window with a zoomable world map of all stations heard and worked since the program was started, with callsign and band. Heard is blue, worked is red.
* Choice of heard, worked and band; the mouse on a station shows its country, locator, distance, bearing, bands and time.

## 1.7 (25 December 2026)
* The TX level slider now also works during a transmission and Tune, within about half a second. Before, it took effect only at the next transmission.
* The three level sliders are side by side, each with its percentage.
* New radio: Aerial-51 ALT-512 (TS-2000 commands, RTS and DTR kept low, the mode is left as set on the radio).

## 1.6 (25 December 2026)
* Two sliders in the main window: "Mic / Line in" and "Speaker / Line out". They are the Windows levels of the sound devices chosen in Settings.
* All three programs, Windows XP included, now have the same version.

## 1.5 for Windows XP (25 December 2026)
* `DecaShack-XP.exe`: the same program for Windows XP SP3. Uses only functions and fonts that exist there. The status line also shows how long each FT8, FT4 and FT2 decoding took.
* `DecaShack.exe` and `DecaShack-x64.exe` are unchanged.

## 1.5 (24 December 2026)
* Reports the stations you hear to PSK Reporter (FT8, FT4, FT2, JS8). Off until you switch it on.
* "Online logbooks..." in Settings is now "Online services...".
* Version number in the window title. This version history.

## 1.4 (24 December 2026)
* "View log": window with all logged contacts, search, band and mode filter, sorting.
* Country of the sending station in the received list; in CW and PSK31 beside "His locator".

## 1.3 (24 December 2026)
* New modes FT4 and JS8.
* "Auto: call CQ" and "Auto: answer CQ" in FT8, FT4 and FT2. They stop when nobody touches the PC.
* Upload of logged contacts to QRZ.com and eQSL.cc.
* Radios: IC-746, IC-746PRO/7400, IC-756PRO, PROII and PROIII, TS-480.
* The program as a whole is now under the GNU GPL version 3, because of the JS8 word list.

## 1.2 (24 December 2026)
* Distance and bearing from the locators, also in the log.
* Separate F1 to F5 texts for CW, PSK31 and Stork.

## 1.1 (24 December 2026)
* New mode CW, sending and receiving.
* Radios: FT-857, IC-706MKIIG, IC-7000, IC-7300, TS-2000.
* Usual frequencies per band and mode, with "Store" for your own.
* Time bar in FT8 and FT2, PC clock warning, clearer buttons, worked stations in grey.
* F1 to F5 texts and logging in CW and PSK31. Esc stops transmitting.

## 1.0 (23 December 2026)
* First version: FT8, FT2, PSK31 and Stork HF, with control of the TS-570D.
* Same day, second build: the CAT command became the standard way to transmit, for audio through the mic socket.
