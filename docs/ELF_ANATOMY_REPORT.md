# PS2 MIPS R5900 ELF Anatomy Report — `SLES_530.73`

- **SHA-256:** `d2018b931d0542c50ed1c1b2773460b0620dedebe938be649cf5d4d190ba1cad`
- **File Size:** `1,405,104` bytes
- **Entry Point (`e_entry`):** `0x00100008`
- **Global Pointer (`$gp`):** `0x0025eb70` *(via .reginfo (ri_gp_value))*
- **ELF Flags (`e_flags`):** `0x20924000`
- **Embedded Symbol Table:** `Stripped retail ELF`
- **Fast MIPS Stack-Prologue Count (`addiu $sp, $sp, -N`):** `~1,811` functions

## 1. Loadable Program Segments (`PT_LOAD`)

| # | Virtual Address | File Offset | File Size | Mem Size | Perms |
| :---: | :---: | :---: | ---: | ---: | :---: |
| 0 | `0x00100000` | `0x00000080` | `1,404,544` | `2,724,352` | `RWX` |
| 1 | `0x00399200` | `0x00156f00` | `0` | `0` | `RW-` |

## 2. ELF Section Headers

| # | Name | Virtual Address | File Offset | Size (Bytes) |
| :---: | :--- | :---: | :---: | ---: |
| 1 | `.shstrtab` | `0x00000000` | `0x00156f00` | `45` |
| 2 | `.strtab` | `0x00000000` | `0x00000000` | `0` |
| 3 | `.symtab` | `0x00000000` | `0x00000000` | `0` |
| 4 | `` | `0x00100000` | `0x00000080` | `1,404,544` |
| 6 | `.comment` | `0x00000000` | `0x00156f2d` | `43` |
| 7 | `.reginfo` | `0x00000000` | `0x00156f58` | `24` |

## 3. Detected Sony EE SDK & Middleware Quarantine Markers

`_start`, `cri`, `printf`, `sceCd`, `sceGs`, `sceMc`, `sceMpeg`, `sceSd`, `sceSif`

## 4. Sample Disc & Asset Reference Strings

- `[libpad.a = %d.%d, padman.irx = %d.%d]`
- `libmc: too old release of mcserv.irx`
- `libmc: too old release of mcman.irx`
- `cdrom0:\IOPRP300.IMG;1`
- `cdrom0:\SIO2MAN.IRX;1`
- `cdrom0:\PADMAN.IRX;1`
- `cdrom0:\MCMAN.IRX;1`
- `cdrom0:\MCSERV.IRX;1`
- `cdrom0:\CDVDSTM.IRX;1`
- `cdrom0:\LIBSD.IRX;1`
- `cdrom0:\SDRDRV.IRX;1`
- `cdrom0:\MODMIDI.IRX;1`
- `cdrom0:\MODHSYN.IRX;1`
- `cdrom0:\MODSEIN.IRX;1`
- `cdrom0:\STRADPCM.IRX;1`
- `cdrom0:\SKSOUND.IRX;1`
- `cdrom0:\SKSADPCM.IRX;1`
- `cdrom0:\GHMSOUND.IRX;1`
