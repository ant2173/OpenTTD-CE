# Credits and distribution notices

OpenTTD-CE 0.3.0-alpha1 ARM build A02, modified on 2026-12-24 for Jornada 720, Jornada 820 and Sigmarion III. Based on the Stage10 SH-3 port. Additional ARM runtime support from Zig 0.13.0, see ZIG-LICENSE.TXT.

## Original game and engine

- Transport Tycoon Deluxe was created by Chris Sawyer, with graphics by Simon Foster and music by John Broomhall, published by MicroProse. All original commercial game content remains the property of its respective rights holders. Obtain the Windows graphics from your own copy. No original TTD GRFs, sound samples or music are distributed here.
- [OpenTTD](https://www.openttd.org/) 0.4.8 by Ludvig Strigeus and the OpenTTD team provides the game engine, English language source, title world and supplemental graphics. Thanks also to Josef Drexler and the TTDPatch community for pioneering work and documentation.
- The device bundle includes OpenTTD's autorail, canalsw, dosdummy, nsignalsw (as NSIGNAL), openttd and trkfoundw (as TRKFOUND) GRFs. TITLE.DAT is converted from OpenTTD's opntitle.dat. ENGLISH.LNG is compiled with the upstream string generator.
- miniLZO by Markus Franz Xaver Johannes Oberhumer, copyright 1996–2002. Its license and original notices are retained in the upstream source, including minilzo.c.

## Handheld port

- [ant2173](https://github.com/ant2173) — project direction, testing on physical hardware and [HP 620LX VRAM Lab](https://github.com/ant2173/hp620lx-vram-lab). The port builds on that project's direct framebuffer access and display calibration work.
- [CERF](https://github.com/gweslab/cerf) by GWES Lab and contributors — Windows CE emulation used during port development. No emulator or system ROM is bundled.
- Linux framebuffer contributors (hitfb.c and asm/hd64461.h) and NetBSD hpcsh contributors (hd64461videoreg.h) — register definitions and hardware references. Thanks to the HP and Hitachi engineers behind the 620LX, SH7709 and HD64461.
- GNU GCC, Binutils and the GNU SH simulator contributors — cross-compilation, linking and assembly checks.
- OpenAI ChatGPT assisted with port implementation, debugging, optimization and release preparation under human direction.

## License

OpenTTD and this modified port are distributed under the GNU General Public License version 2, without warranty. See COPYING in the source or COPYING.TXT in the device package. Individual upstream notices remain in force. The port changes cover Windows CE startup, runtime, input, video, user interface, file handling and build tools. The corresponding source is OpenTTD-CE-v0.3.0-alpha1-ARM-A02-source.zip alongside the device ZIP for this build. Keep both available together when mirroring.

The code license grants no rights to commercial TTD assets or Windows CE ROMs. This independent port is unaffiliated with the original publishers and is not an official OpenTTD release.

## Original OpenTTD 0.4.8 credits

Reproduced from the upstream readme.txt.

    The OpenTTD team (in alphabetical order):
      Bjarni Corfitzen (Bjarni)      - Mac OS X port, coder
      Victor Fischer (Celestar)      - Programming everywhere you need him to
      Tamás Faragó (Darkvater)       - Lead programmer
      Kerekes Miham (MiHaMiX)        - Maintainer of translator service, and host of nightlies
      Owen Rudge (orudge)            - Contributor, forum host, master server host, OS/2 port
      Peter Nelson (peter1138)       - NewGRF support wizard, OpenTTD addict
      Christoph Mallon (Tron)        - Programmer, code correctness police
      Patric Stout (TrueLight)       - Programmer, network guru, SVN-repository and website host

    Retired Developers:
      Dominik Scherer (dominik81)    - Lead programmer, GUI expert (0.3.0 - 0.3.6)
      Ludvig Strigeus (ludde)        - OpenTTD author, main coder (0.1 - 0.3.3)
      Serge Paquet (vurlix)          - Assistant project manager, coder (0.1 - 0.3.3)

    Thanks to:
      Josef Drexler - For his great work on TTDPatch.
      Marcin Grzegorczyk - For his TTDPatch work and documentation of TTD internals and graphics (signals and track foundations)
      Matthijs Kooijman (blathijs) - For his many patches, suggestions and major work on maprewrite
      Petr Baudis (pasky) - Many patches, newgrf support, etc.
      Simon Sasburg (HackyKid) - For the many bugfixes he has blessed us with (and future PBS)
      Stefan Meißner (sign_de) - For his work on the console
      Mike Ragsdale - OpenTTD installer
      Cian Duffy (MYOB) - BeOS port / manual writing
      Christian Rosentreter (tokai) - MorphOS / AmigaOS port
      Michael Blunck - For revolutionizing TTD with awesome graphics
      George - Canal graphics
      All Translators - For their support to make OpenTTD a truly international game
      Bug Reporters - Thanks for all bug reports
      Chris Sawyer - For an amazing game!
