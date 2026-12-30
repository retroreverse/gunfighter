# GunFighter ("Brawl!") for Worldgroup NT, 1998-10-25: HANDOFF (2026-12-23)

**Status: byte-identical.** `out/infgf.DLL` is TLINK32's own output, 32,768 bytes, `cmp -s` exit 0.
SHA-256, built and released: `e2e12621529ee41ad1bf97298a7928c69d31dc8d841a7228e1e53e3e55816071`.

    python3 build.py        # deletes ref/, obj/, out/ and .wine/, rebuilds everything, compares; exit 0 = identical
    python3 compare.py -r   # whole file against a fresh extraction, then section by section, with the ranges that differ

## Reference

`INFGF.Z` in `GunFighter unknown (1996-11-06) NT [f9a4c2].zip`; the DLL in it is dated 1998-10-25 14:24:58.
`[3f40be].zip` has the same `INFGF.Z`. `[eaf216].zip` has an older DLL (1998-06-04 20:31:12, SHA-256 `237e8693...`).

## Files

- `src/INFGF.C`, `src/INFGF.H`: the game, 95 functions.
- `src/ACTVCODE.C`: the vendor's activation check, 3 functions. **Do not publish or commit it.** The same goes for the
  DLL, `ref/`, `obj/` and `out/` (vendor files).
- `vendor/inc` (Worldgroup headers), `vendor/lib` (import libraries made by Borland's IMPLIB): copies of `../foodfight-nt/vendor`.
- `tools/iszextract.py`: InstallShield 3 extractor, copied from `utilities/hvs-autoval-nt`.

The message numbers are generated from the archive's `INFGFMSG.MSG`.

## Toolchain

Borland C++ 5.0, files of 8 August 1996, `research/nt-gsbl/toolchain/BC5`, under Wine; `build.py` checks the hashes.

- `BCC32 -c -w -w-pro -w-sig -w-par -3 -a8 -WM -D_RTLDLL -DGCWINNT -d -K -k- -N- -Ob -Oe -Ot -Ol -Oc -Z -Om`
- `TLIB /C` puts `ACTVCODE.OBJ` in a library: in the original it comes after the C runtime's objects.
- `TLINK32 -Tpd -ap -c -m -V3.10`, no `.DEF` file: `C0D32.OBJ INFGF.OBJ`, then
  `CW32MTI IMPORT32 wgserver galgsbl galme ACTVCODE`.
- With `galme` before `galgsbl`, two imports of the C runtime trade places. Nothing else changes.
- libfaketime holds 1998-10-25 14:24:58 (UTC) for the compiler and linker. TimeDateStamp `731d2559` is Borland's: DOS date
  in the low word, DOS time in the high word. Tools that read it as Unix time show 2031.
- Wine: prefix `.wine/` here, `winemenubuilder.exe=d`; `wineserver -k` runs only with that prefix. A Wine helper process
  reports "Unhandled division by zero" in the logs under libfaketime; the compiler and linker are not affected.

## Differences from the DOS source (`../gunfighter-dos/SRC`)

The game, its texts and its tables are the same. What differs:

- `int` is 32 bits, structures are aligned: `Player` 168 bytes (DOS 128), `DemoRecord` 112 (107).
- `PlayerRecord` and `Holster` have `SHORT` fields, so an `INFGF.DAT` record is 50 bytes on both systems.
- `joined`, `in_teleconference` and `in_brawl` are `GBOOL`, which is 16 bits.
- Uninitialized instead of zero: `decoded_activation`, `empty_record`, `found_record`.
- Same logic, other form, because BCC32 compiles the forms differently: `teleconference_name`, `chat_packet`, `cmd_brawl`,
  `cmd_view`, `in_teleconference`, `show_results`, `check_activation`.
- The two dead assignments that the DOS build needs (`empty` in `holster_allowed`, `item = 0` in `add_item`) are not in
  this DLL.

The oddities listed in the DOS handoff are in this DLL too.

The match proves code and data, not names, comments or layout. The DLL was not run on a BBS. Nothing outside this
directory was changed, and nothing was committed.
