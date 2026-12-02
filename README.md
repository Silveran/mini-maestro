# Mini Maestro

**[▶ Play the FM-1 simulator in your browser](https://silveran.github.io/mini-maestro/)**

Mini Maestro turns the M-VAVE SMK-37 Elite or FM-1 into a piano tutor. Pick one of 16 familiar melodies, listen to it, then try it one phrase at a time. The interface starts in English and can switch to French.

[![Mini Maestro on the virtual FM-1, with Jingle Bells selected and the E key lit in Fireflies mode.](media/fm1-simulator.png)](https://silveran.github.io/mini-maestro/)

Select **Start playing** and follow the glowing keys on the virtual FM-1. Drag **SELECT** to change tunes, tap **SCL** to change modes, or press **PLAY/STOP** to hear the tune in a loop.

## Download version 0.5

Choose the firmware for the exact model printed on your instrument. Back up your current firmware before installing. Mini Maestro replaces the factory playing modes.

| Instrument | Firmware | Source and build instructions | Testing |
| --- | --- | --- | --- |
| SMK-37 Elite (37 keys) | [Download firmware](https://github.com/Silveran/mini-maestro/raw/refs/heads/main/mini-maestro-0.5-smk37-elite.fwsc) | [Elite source archive](https://github.com/Silveran/mini-maestro/raw/refs/heads/main/Mini-Maestro-0.5-Elite-sources.zip) | Version 0.5 was tested on a physical SMK-37 Elite, including switching back to another firmware. |
| FM-1 (27 keys) | [Download firmware](https://github.com/Silveran/mini-maestro/raw/refs/heads/main/mini-maestro-0.5-fm1.fwsc) | [FM-1 Studio project](https://github.com/Silveran/mini-maestro/raw/refs/heads/main/Mini%20Maestro.zip) | Tested in the FM-1 Studio simulator. Physical FM-1 testing is pending. |

Each package was checked with the M-Flasher package reader. The Elite package identifies as `SMK-37 Elite_58105` and the FM-1 package as `FM-1_58100`. To edit and recompile the FM-1 project yourself, load **Mini Maestro.zip** in the Project panel of [FM-1 Studio](https://fm1studio.com/) and select **Compile**.

## Install on the SMK-37 Elite

Download the SMK-37 Elite .fwsc from the table above and load it in M-Flasher for your SMK-37 Elite. You can browse the [Elite sources](smk37-elite/) and [FM-1 sources](fm1/) here.

## Play your first tune

The first tune is *Are You Sleeping?* (*Frère Jacques*), in **Fireflies** mode. On the Elite, follow the green key on the screen. On the FM-1, follow the illuminated key on the instrument. PLAY demonstrates the tune on repeat and ARP plays the current phrase.

![SMK-37 Elite display showing Jingle Bells in Fireflies mode, the note E, and the next key highlighted on the on-screen keyboard.](docs/mini-maestro-elite.png)

| Mode | How it works |
| --- | --- |
| Free Play | Play from memory. Every key sounds as played. |
| By Ear | Hear every attempt. The tune waits for the correct note and the screen shows a retry prompt after a miss. |
| Fireflies | Follow the indicated key. Other keys stay silent until you find it. |
| In Rhythm | Tap any key to play the next melody note. You set the rhythm. |

Try **In Rhythm** with *Jingle Bells*. Tap C4 eleven times to play the opening phrase. Watch how the melody changes while your finger stays on the same key.

[![Eleven taps on C4 play E E E, E E E, then E G C D E in the first phrase of Jingle Bells.](media/jingle-bells-one-key.gif)](https://silveran.github.io/mini-maestro/)

On the Elite, **K2** selects a tune, **K5** sets the tempo, **SCALE** selects a mode, and **GLOBE** switches language. On the FM-1, use **SELECT**, **K1**, **SCL**, and **GLO** respectively. One click to the left from the first tune selects *Flight of the Bumblebee*, the four-star challenge.

## Music, sources and credits

Both source archives contain the 16-song catalogue, credits for the arrangements and build instructions. Mini Maestro is an independent project distributed under [GPL-3.0-only](LICENSE). Third-party components retain their own licenses. The FM-1 archive includes THIRD-PARTY.txt. The Elite archive includes the JieLi and Terminus notices.

The Elite uses the Felucca/SLOOP hardware platform and the OberVave SMK-37 port. The updater in the Elite archive comes from [this exact OberVave revision](https://github.com/zvenson/obervave/tree/3d7a9c28784d10eced5b33732ff8c2ba61a67a0f). Its [loader build script](https://github.com/zvenson/obervave/blob/3d7a9c28784d10eced5b33732ff8c2ba61a67a0f/tools/build.py) and [platform credits](Elite-platform-credits.md) document how to rebuild it and who contributed the hardware support.

## Rebuild the browser demo

The static player in `docs/` runs the C firmware in `fm1/` compiled to WebAssembly, with the front panel, audio processor and simulator runtime from [FM-1 Studio by Tim Samshuijzen](https://github.com/TimSamshuijzen/fm1studiocom/tree/04ea4e57fdf708c5b25a0d41f879902d4e05c779). The compiler runs only at build time. The FM-1 Studio components retain their GPL-3.0-only license.

With Node.js 22 or later, from the Mini Maestro checkout:

```sh
git clone https://github.com/TimSamshuijzen/fm1studiocom.git ../fm1studiocom
git -C ../fm1studiocom checkout 04ea4e57fdf708c5b25a0d41f879902d4e05c779
node tools/build-demo.cjs ../fm1studiocom
python3 -m http.server 8000 --directory docs
```

Open `http://localhost:8000/` to play locally. GitHub Pages serves the same files from `main`, in `/docs`.
