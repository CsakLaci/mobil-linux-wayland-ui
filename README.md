# Mobil Linux 1.0 – ARM64 Wayland/Weston Indítófelület (C & Buildroot) 🚧 *(Work in Progress)*

> **Állapot / Status:** Aktív fejlesztés alatt (Work in Progress). Az ARM64 (AArch64) Buildroot rendszer Weston Wayland compositorral és az automatikus boot-indítással (`S99mobilui`) már teljes értékűen működik QEMU környezetben.

Külső grafikus keretrendszerek (GTK/Qt) nélkül, **közvetlenül a Wayland kliens protokollra (`wayland-client`, `xdg-shell`, `wl_shm`)** és Linux memória-leképezésre (`mmap`) épülő **natív C nyelvű mobil operációs rendszer felület (launcher)**, saját **Buildroot (ARM64 / AArch64)** alaprendszerbe és **Weston** környezetbe integrálva.

![Mobil OS Főmenü](screenshots/02-launcher.png)

---

## Elkészült funkciók és rendszerintegráció (Features & Architecture)

* **Közvetlen Wayland & Shared Memory (`wl_shm`) megjelenítés (`mobil_ui.c`):** Saját ablakkezelés (`xdg_wm_base`, `xdg_toplevel`), memória-leképezett (`mmap`) framebuffer kirajzolás.
* **Bemeneti eszközök natív kezelése:** Érintőképernyő (`wl_touch`), egérmutató (`wl_pointer`, `wayland-cursor`) és Linux input események (`linux/input-event-codes.h`) feldolgozása.
* **Saját grafikai és betűtípus-motor (`gfx.h`, `font.h`):** Alacsony szintű pixelrajzoló primitívek és beépített bittérképes karakterkészlet a 6 csempés mobil felülethez.
* **Beépített alkalmazásmodulok:**
  * **Képernyőzár (`lock.h`):** Valós idejű óra és dátum kijelzés érintőbarát *FELOLDÁS* gombbal.
  * **Beépített Terminál:** Közvetlenül a mobil felületen belül elindítható parancssori terminál.
  * **Rendszerfigyelő (`sysinfo.h`):** Valós idejű RAM-használat vizuális állapotjelzővel (progress bar) és rendszer-futási idő (`uptime`) kijelzéssel a Linux `/proc` fájlrendszerből.
  * **Hálózati állapot & Kapcsolat teszt:** Aktív hálózati interfész, IP-cím kiolvasás és élő válaszidő-mérés (`ms`).
  * **Energia- és rendszervezérlés:** Közvetlen *Újraindítás*, *Kikapcsolás* és *Képernyőzár* vezérlés.
  * **Beépített Számológép (`calc.h`):** Teljes érintőgombos alapműveleti számológép.
  * **Rendszerinformáció (`INFO`):** Architektúra (`ARM64 AArch64`) és grafikai motor (`Natív C Wayland`) adatok megjelenítése.
* **Buildroot RootFS Overlay & Weston Integráció (`overlay/`):**
  * `etc/init.d/S99mobilui` & `etc/profile`: Rendszerindításkor automatikusan elindítja a grafikus környezetet és a *Mobil Linux UI* alkalmazást.
  * `etc/xdg/weston/weston.ini`: Testreszabott Weston Wayland compositor konfiguráció mobil kijelzőhöz.

---

## Képernyőképek a futó ARM64 QEMU rendszerről (Screenshots)

| Képernyőzár | Rendszerfigyelő | Hálózati állapot |
| :---: | :---: | :---: |
| ![Képernyőzár](screenshots/01-lockscreen.png) | ![Rendszerfigyelő](screenshots/03-sysinfo.png) | ![Hálózat](screenshots/04-network.png) |

| Számológép | Energia és rendszer | Rendszerinfo |
| :---: | :---: | :---: |
| ![Számológép](screenshots/05-calc.png) | ![Energia](screenshots/06-power.png) | ![Info](screenshots/07-info.png) |

---

## Projekt felépítése (Repository Structure)
```text
mobile-linux-wayland-ui/
├── src/
│   ├── mobil_ui.c                   # Főprogram, Wayland eseményhurok és UI állapotgép
│   ├── gfx.h                        # Alacsony szintű grafikai rajzolófüggvények (wl_shm)
│   ├── font.h                       # Saját bittérképes betűtípus-renderelő
│   ├── sysinfo.h                    # Linux rendszer- és memóriaadatok kiolvasása
│   ├── calc.h                       # Beépített számológép modul
│   ├── lock.h                       # Képernyőzár modul
│   ├── xdg-shell-client-protocol.h  # Wayland XDG-shell protokoll fejléc
│   └── xdg-shell-protocol.c         # Wayland XDG-shell protokoll implementáció
├── overlay/
│   ├── etc/
│   │   ├── init.d/S99mobilui        # Automatikus indítóscript (SysVinit)
│   │   ├── xdg/weston/weston.ini    # Weston Wayland compositor konfiguráció
│   │   └── profile                  # Rendszerszintű környezeti változók
│   ├── root/.profile                # Root felhasználói indítási beállítások
│   └── usr/bin/                     # Célrendszer bináris könyvtár
├── screenshots/                     # Képernyőképek a futó ARM64 QEMU rendszerről
├── Makefile                         # Fordítási és futtatási szabályok
├── run.sh                           # QEMU ARM64 indítóscript
└── make_release.sh                  # Release csomagoló script
```

## Használt technológiák (Tech Stack)
* **Nyelv & Rendszerhívások:** C (C99/C11), POSIX API, `mmap` (`sys/mman.h`), Linux Input Subsystem, `/proc` & `/sys`
* **Grafika & Ablakkezelés:** Natív Wayland Client API (`wayland-client`, `wayland-cursor`, `xdg-shell`, `wl_shm`), Weston Compositor
* **Rendszerépítés & Emuláció:** Buildroot (ARM64 / AArch64), Linux Kernel, BusyBox, QEMU, Shell scripting

## Fejlesztési megközelítés (Development Approach)
A projekt célja a gyakorlati tanulás és a rendszerszintű szemlélet fejlesztése. Az alacsony szintű Wayland kliens sablonkódok (`wl_shm`, `xdg-shell` protokollkezelés) és egyes segédmodulok gyors prototípus-készítéséhez AI-alapú fejlesztői eszközöket használtam, míg a modulok integrálását, a Buildroot ARM64 környezet és a Weston/SysVinit boot folyamat automatizálását, valamint a QEMU környezetben történő tesztelést önállóan végeztem.
