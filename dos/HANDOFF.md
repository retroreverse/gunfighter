# GunFighter ("Brawl!") for Worldgroup 3 DOS, 1998-10-25: HANDOFF (2026-12-22)

**Status: byte-identical.** `INFGF.DLL` is TLINK's own output, 45,060 bytes, `cmp -s` exit 0.
SHA-256, built and released: `8f8e7cf39872f0f8db6e0bea0fe8ab08bbe872906ef6c2a30b8f2917aba4a2d5`.

    python3 build.py        # deletes build/, ref/ and the DLL, rebuilds everything, compares; exit 0 = identical
    python3 compare.py      # whole file against a fresh extraction, then segment by segment

## Files

- `SRC/INFGF.C`, `SRC/INFGF.H`: the game, 95 functions (code segment 2, data segment 4).
- `SRC/ACTVCODE.C`: the vendor's activation check, 3 functions (segments 3 and 5). It is the unit Cybertank 2.0 has, with
  the same table. **Do not publish or commit it.** The same goes for `INFGF.DLL`, `ref/` and `build/` (vendor files).
- `prepare.py` (staging), `dos.py` (DOSBox runner), `ne.py` (NE reader). `build/` holds the last build and the link map.

The message numbers come from the archive's `INFGFMSG.MSG`, through the SDK's `WGSMSX.EXE`.

## Toolchain

| Tool | Version | SHA-256 starts |
|---|---|---|
| `BCC.EXE` | Borland C++ 5.01 (its banner says 5.0) | `538956c320d6835f` |
| `TLINK.EXE` | 7.1.32.2, same kit | `56119244595b4568` |
| `MATHH.LIB` | Borland C++ 5.01 | `147253ccf4a88be1` |
| `FPDMY.OBJ`, `PHAPI.LIB` | Phar Lap 286 3.12, BC4 set | `a06d4598b3090723`, `9a3858381611d55b` |
| `TASM.EXE` | 4.0, start-up object only | `30b5dd70bb8d9770` |

Headers, `.DEF` files and `WGSMSX.EXE` are the Worldgroup 3.00 DOS SDK's. The flags are its `GCRULES.MAK` (`OS=DOS MODEL=P`):
`-2 -DGCDOS -DGCDOSP -DPACSOFT -P-c -d -DTSC_C -mh! -h -Tt -K -c -Ob -Oe -Os -k- -Ol -Op`; only warning switches were added.
Link: `C0WGDLL FPDMY INFGF ACTVCODE`, `PHAPI WGSERVER GALGSBL GALME MATHH`, `/m /n /s /Twd`, `NODEF.DEF`.
Other Borland versions were not tried.

**Reconstructed input:** the SDK links `bc5\lib\c0phdll.obj`, and no copy is known here. `C0WGDLL.OBJ` is assembled from
`research/dos-gsbl-wg3/src96/c0wgdll.asm` plus an empty `FARORDER` segment. It is the only assembly in the build.

## What is certain and what is not

The match proves code and data, not names, comments or layout. Two spots are guesses that only explain a jump:

- `holster_allowed`: the variable `empty` is set and never used (BCC warns about it).
- `add_item`: `item = 0` in the `for` header has no effect.

## Found in the original, and kept

- `DRAW` with an unknown weapon prints `BBDRWFMT`; the fitting message, `BBDRWNTF`, is never used.
- "is still aiming at you!" is not cleared when the aimer has no target.
- `bury_player` tests `item <= 9`, one more than there are items.
- `called_out` is counted down nowhere, and a new brawl does not clear it. It goes when another user logs on to the channel.
- The DLL announces itself as "5.0" and warns with "Brawl - DEMO" when it is not registered.

Not done: the DLL was not run on a BBS. Nothing outside this directory was changed, and nothing was committed.
