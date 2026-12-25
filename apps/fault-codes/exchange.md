<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- the records the fault memory page and its reader exchange -->
# Fault memory: exchange between page and reader

The page (`libFaultCodes.so`, inside the iDrive process) never talks to a control unit. For every operation it starts
the short-lived reader `nbt_faults` and shows what the reader publishes. Paths are in [ram_files.h](ram_files.h).

## Starting the reader

```
nbt_faults <app folder> read <op>
nbt_faults <app folder> search <op>
nbt_faults <app folder> clear <unit> <until> <op>
```

- `<app folder>`: the installed app folder. The reader loads `dtc-texts.txt` from it and keeps the file `units` there.
- `<op>`: a decimal number the page chooses, different for every operation of one page process.
- `<unit>`: two hex digits. A unit that [units.hpp](units.hpp) keeps read-only is refused with `end failed unit`.
- `<until>`: the monotonic time in ms (CLOCK_MONOTONIC, as the page reads it) after which the clear must not be
  sent: 2 s after the driver pressed Clear now, earlier when a stationary engine or vehicle speed reading goes stale.
- `read` asks the units in `units`. Without that file it asks the gateway for its list, and without a list every known
  address. `search` asks the gateway's units and every known address, and writes `units` anew.
- `clear` sends at most one clear request and then reads that unit again when the transport is available. The reader sends
  the clear only before `<until>` and within 2 s of its own start, and skips it if the diagnostic lock is held. The page
  stops a clear reader at once when the engine runs, the car moves, a reading is lost or the page closes.
- The page offers a clear only after a complete read of an identified unit in the last 5 minutes.

The page starts at most one reader at a time. It ends a read or a search 5 s after its last screen lost the focus, never a
clear, and gives up waiting after 290 s.

## The units file

`units 1`, then one address per line as two hex digits. The page never reads it. A missing or damaged file means that the
car is asked again.

## Progress

`fault-codes.progress` holds one line, replaced as a whole (write a temporary file, then rename):

```
op <op> <unit or -> <step> <done> <total>
```

`<step>` is one of `waiting-lock`, `listing`, `identifying`, `reading`, `clearing`, `rereading`. `<total>` is the number of
units to ask, or 0 while it is not known.

## Result

`fault-codes.result` is written once per operation, as a whole (temporary file, then rename). ASCII text, LF line
ends, one record per line, single spaces between fields:

```
fault-codes 2
op <op> <read|search|clear> <unit or all>
unit <unit> <state> <count> <present> <mask> <variant> <name>
fault <unit> <code> <status> <text>
more <unit> <n>
clear <unit> <outcome>
end <done|busy|failed <reason>>
```

- `unit`: one line per unit, before that unit's `fault` lines. An address of a search that stayed silent has none.
  - `<state>`: `ok`, `no-reply`, `refused-XX` (the unit's negative response code in hex), `incomplete` (the reply was
    cut, malformed, or offered neither pending nor confirmed status) or `busy`.
  - `<count>`: the number of `fault` lines that follow for this unit, at most 64.
  - `<present>`: how many of all the unit's faults are present now, also of those not listed.
  - `<mask>`: the status bits the unit supports, as two hex digits. The page says nothing about the others.
  - `<variant>`: the unit's diagnostic index from `22 F1 50` as six hex digits, or `-`.
  - `<name>`: the unit's name from `dtc-texts.txt`, or `Unit XX`.
- `fault`: `<code>` six hex digits, `<status>` the ISO 14229 status byte as two hex digits, `<text>` the rest of the
  line, at most 120 bytes, possibly empty when no description is known.
- `more`: written when a unit reported more than 64 faults; `<n>` faults were not listed.
- `clear`: only for `clear`, before the unit's lines of the reading that follows. When nothing was sent there is no reading,
  and what the page knows of the unit still stands. `<outcome>` is `cleared`,
  `refused-XX`, `unknown` or `blocked-<reason>`. `unknown` means the request may have reached the unit and no
  definitive reply arrived. `blocked-late` means the send window expired before the request was sent.
  `blocked-busy` means the diagnostic lock was held when the reader tried to acquire it.
- `end`: always the last line. A file without it is incomplete and must not be shown as a result. `failed link` means that
  the head unit has no diagnostic route to the other units, or lost it on the way. The units read before are still there, and
  the file `units` stays as it was.

A unit with state `ok` and count `0` is the only way to say "no faults". Every failure is reported as such and never
as an empty fault list.
