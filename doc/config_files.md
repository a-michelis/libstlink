# RM and chip files

The library learns how to talk to a target from two kinds of text files:

- **RM files** (`*.rm`) describe what a reference manual says about a family of chips: the memory map, the flash controller and the trace port.
- **Chip files** (`*.chip`) name one chip: its name, its chip id, its RM, and the values where this chip differs from its RM.

At connect the library reads the chip id from the target, finds the chip with that id, and copies the chip's RM (with the chip's overrides) into the handle (`stlink_t::rm`). A chip id without a chip file is not supported: the connect fails.


## Where the files are

A configuration directory holds two subdirectories:

```text
config/
  rm/     *.rm
  chip/   *.chip
```

`stlink_init(dir)` reads `dir` only. `stlink_init(NULL)` uses the first of these directories whose files load:

1. the `config` directory of the source tree (debug builds only)
2. the directory in the environment variable `STLINK_CONFIG_DIR`
3. `../share/stlink/config`, relative to the directory of the executable
4. `config`, relative to the directory of the executable

The installed files are in `share/stlink/config`. To try a changed or new file without installing, copy the whole `config` directory, change it, and point `STLINK_CONFIG_DIR` at the copy.

All files of a directory must load. One bad file and the directory is not used: the error names the file and line, and the next directory of the list is tried.


## Common syntax

Both kinds of file have one `key value` per line.

```text
# a comment line
key        value        // a comment after the value
```

- `#` starts a comment line; `//` starts a comment anywhere.
- Blank lines and the amount of white space do not matter.
- The order of the lines does not matter.
- A key may appear only once in a file.
- The file name does not matter, only its extension. By convention an RM file is named after its RM (`rm0008.rm`) and a chip file after its chip (`F1xx_XLD.chip`).

Numbers are decimal, or hexadecimal with `0x`.


## RM files

An RM file starts with its RM number:

```text
rm                                  0008
```

The number is the one of the reference manual (RM0008), 1 to 9999, and must be unique in the directory. It is the only mandatory key.

Every other key is optional. A key that is left out, or written as `-`, does not apply: it reads as 0, as no bit, or as the "none" value of its kind. By convention the files of `config/rm` list every key, with `-` where it does not apply, so that they are easy to compare.

### Inheritance

An RM can take values from another RM instead of repeating them. There are three forms:

```text
inherit 0090                        # everything
flash inherit 0090                  # one section: every key under flash.
flash.lock.kind inherit 0090        # one key
```

For each key the most specific line wins:

1. a value written for the key itself
2. `<key> inherit NNNN`
3. the nearest section that inherits: `flash.lock inherit` before `flash inherit` before `inherit`

So this file takes `flash.*` from RM0090, except `flash.lock.*`, which comes from RM0008, and `flash.lock.kind`, which it sets itself:

```text
rm                  9999
flash inherit       0090
flash.lock inherit  0008
flash.lock.kind     keyr
```

The value taken is the one the other RM ends up with, so inheritance can chain. A cycle (A inherits from B, B from A) is an error. The `rm` number itself cannot be inherited.

### Value kinds

| Kind | Written as | `-` means |
|---|---|---|
| number | `0x40022010`, `2048` | 0 |
| bit | a bit number, 0 to 31 | the bit does not exist |
| field | `position width`, e.g. `3 8` for bits 10:3 | the field does not exist |
| bool | `true` or `false` | false |
| flash type | one of the names below | unknown flash type |
| select | `address`, `sector` or `page` | no select |
| unlock | `none`, `keyr` or `pecr` | none |
| procedure | only `-` for now | not implemented yet |

The flash types are the controller families the code branches on: `C0`, `F0_F1_F3`, `F1_XL`, `F2_F4`, `F7`, `G0`, `G4`, `H7`, `L0_L1`, `L4`, `L5`, `U3`, `U5`, `WB_WL`, `WB0`, `H5`, `C5`.

Register addresses are absolute addresses, also on STM32L0/L1, where the base of the flash registers differs between the chips of one RM.

### Keys

**device**: the memory map

| Key | Kind | Meaning |
|---|---|---|
| `device.flash_size_reg` | number | address of the flash size register |
| `device.flash_pagesize` | number | page (or smallest sector) size in bytes; 0 makes the flash unusable |
| `device.sram_size` | number | SRAM size in bytes |
| `device.bootrom_base` | number | address of the system memory (bootloader) |
| `device.bootrom_size` | number | size of the system memory |
| `device.option_base` | number | address of the option bytes |
| `device.option_size` | number | size of the option bytes |
| `device.otp_base` | number | address of the OTP area |
| `device.otp_size` | number | size of the OTP area |
| `device.dualbank` | bool | the flash has two banks |

**flash**: the flash controller

| Key | Kind | Meaning |
|---|---|---|
| `flash.type` | flash type | the controller family |
| `flash.bank1.cr` | number | control register (PECR on L0/L1, COMMAND on WB0) |
| `flash.bank1.sr` | number | status register |
| `flash.bank1.keyr` | number | key register (PEKEYR on L0/L1) |
| `flash.bank1.ar` | number | address register (F0/F1/F3, WB0) |
| `flash.bank1.ccr` | number | register that clears the error flags, if not the status register |
| `flash.bank2.*` | | the same five registers for bank 2, if it has its own; `-` if not |
| `flash.status.busy_mask` | number | status bits set while busy |
| `flash.status.ready_mask` | number | status bits set when done |
| `flash.status.error_mask` | number | status error flags |
| `flash.status.wrperr_mask` | number | write protection error |
| `flash.status.progerr_mask` | number | programming error (location not erased) |
| `flash.status.pgaerr_mask` | number | alignment error |
| `flash.lock.kind` | unlock | how the flash is unlocked |
| `flash.lock.key1` | number | first unlock key |
| `flash.lock.key2` | number | second unlock key |
| `flash.lock.prgkeyr` | number | L0/L1: program memory key register |
| `flash.lock.prgkey1` | number | L0/L1: its first key |
| `flash.lock.prgkey2` | number | L0/L1: its second key |
| `flash.lock.lock_bit` | bit | LOCK bit in the control register |
| `flash.lock.per_bank` | bool | bank 2 has its own key register and LOCK bit |
| `flash.option.cr` | number | register with the option lock bit |
| `flash.option.keyr` | number | option key register |
| `flash.option.lock_bit` | bit | the option lock bit |
| `flash.option.write_enable` | bool | the bit enables writing instead of locking (F0/F1/F3 OPTWRE) |
| `flash.secure.cr` | number | L5/U3/U5: secure control register |
| `flash.secure.sr` | number | L5/U3/U5: secure status register |
| `flash.secure.keyr` | number | L5/U3/U5: secure key register |
| `flash.secure.error_mask` | number | L5/U3/U5: error flags of the secure status register |
| `flash.erase_page.impl` | procedure | the page erase procedure |
| `flash.erase_page.select` | select | how the page or sector is chosen |
| `flash.erase_page.enable_bit` | bit | PER or SER |
| `flash.erase_page.index` | field | PNB or SNB |
| `flash.erase_page.bank_bit` | bit | BKER, NSBKER or BKSEL |
| `flash.erase_page.clear_with_select` | number | control bits cleared in the same write |
| `flash.erase_page.enable_first` | bool | PER is written on its own before the page number |
| `flash.erase_page.start_bit` | bit | STRT or START |
| `flash.erase_page.command` | number | WB0: the erase command |
| `flash.erase_page.clear_after` | number | control bits cleared after the erase |
| `flash.erase_page.map` | procedure | address to bank and page |
| `flash.program.pg_bit` | bit | PG |
| `flash.mass_erase.mask` | number | control bits that start a mass erase |

**trace**: the SWO trace port

| Key | Kind | Meaning |
|---|---|---|
| `trace.port.impl` | procedure | the trace port setup |
| `trace.port.base` | number | TPIU, or SWO on H7; `-`: no SWO trace |
| `trace.port.funnel` | number | SWTF on H7 |
| `trace.dbgmcu.cr` | number | DBGMCU_CR |
| `trace.dbgmcu.set` | number | bits set to enable trace |
| `trace.dbgmcu.clear` | number | bits cleared first |

The `impl` and `map` keys accept only `-` for now. The existing code picks the procedure by `flash.type`.


## Chip files

```text
dev_type                            STM32F1xx_XLD
chip_id                             0x430
rm                                  0008

rm.device.sram_size                 0x18000
rm.flash.bank2.cr                   0x40022050
rm.flash.type                       F1_XL
```

| Key | Meaning |
|---|---|
| `dev_type` | the name of the chip, unique, at most 31 characters |
| `chip_id` | the 12 bit device id (DEV_ID) the target reports |
| `rm` | the RM number; that RM must be in the `rm` directory |
| `rm.<key>` | the value of an RM key for this chip, any number of them |

`dev_type`, `chip_id` and `rm` are mandatory. Any key of the RM can be overridden with `rm.` in front of it, with the same kinds of value as in an RM file, `-` included. `inherit` is not accepted in a chip file: to share values between chips, write an RM that inherits.

Several chips can have the same chip id. The first one loaded is used.


## Adding a chip

1. Find the reference manual of the chip.
2. If an RM file for it exists, write a chip file with `dev_type`, `chip_id` and `rm`. Add an `rm.` line for each value that differs from the RM, typically the SRAM size and the system memory.
3. If not, write an RM file. When the flash controller is the same as in an existing RM, inherit it (`flash inherit NNNN`) and write only the keys that differ.
4. Point `STLINK_CONFIG_DIR` at the directory and run `st-info --probe`. A file that does not load is reported with its name and line.

An application can also add an RM or a chip at run time, without files, with `rm_table_add(stlink_rm_table(), ...)` and `chip_table_add(stlink_chip_table(), ...)` after `stlink_init()`.


## Error messages

| Message | Cause |
|---|---|
| `<file>:<line>: unknown key <key>` | a misspelled key, or a key of another file kind |
| `<file>:<line>: <key>: "<text>" is not <kind>` | a value of the wrong kind |
| `<file>:<line>: set twice: <key>` | the key appears twice |
| `<file>:<line>: no value for <key>` | a key without a value |
| `<file>:<line>: bad RM number: <text>` / `bad rm number: <text>` | an RM number that is not 1 to 9999 |
| `<file>:<line>: bad chip_id: <text>` | a chip id that is not a number |
| `<file>:<line>: dev_type too long: <name>` | a `dev_type` of more than 31 characters |
| `<file>:<line>: the same rm as <other file>` | two RM files with the same number |
| `<file>:0: cannot open: <reason>` | the file cannot be read |
| `<file>:<line>: a section accepts only inherit: <name>` | a section name (`flash`) given a value |
| `<file>:<line>: the rm number cannot be inherited` | `rm inherit NNNN` |
| `<file>:<line>: inherit: no such RM file: NNNN` | the inherited RM is not in the directory |
| `<file>:<line>: inherit cycle at <key>` | RMs that inherit from each other |
| `<file>:0: no rm line` / `no dev_type line` / `no chip_id line` | a mandatory key is missing |
| `<file>:<line>: rm not in the RM table: NNNN` | a chip file names an RM that is not loaded |
| `<file>: dev_type <name> is already loaded` | two chip files with the same `dev_type` |
| `<dir>: cannot read the directory` | the `rm` or `chip` directory is missing or unreadable |
| `Can't find the RM and chip files ...` | no directory of the search list loaded |
| `unknown chip id! 0x...` | the target's chip id has no chip file |
