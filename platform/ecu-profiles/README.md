<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what a DID profile holds and how the profiles are generated -->

# DID profiles

The same reading has another DID, length or scale in another control unit. Boost pressure is DID 4205 at
0.078125 hPa per unit in the N55's MEVD17.2, 4A2C at 0.0390625 hPa in the Siemens MSD87 and 4841 in the diesels, at
0.091554 or 0.15259 hPa. One DID also has several meanings: 4201 is the ambient pressure of a petrol engine and the
battery voltage of a diesel. A profile names these per diagnostic table, so an app asks for `boost_abs` and the
Manager finds the DID for the car it is connected to.

- `values.json` lists the logical values, the control unit each one comes from and its `signals`: the names the control
  unit itself gives the reading, such as `pvd_w` or `RailP_pCurr`. They stay the same across a family of units, while
  the German descriptions change. Gearbox tables have no such names, so `results` lists their result names.
- A value with `inside` stands at a place in the long reply of a job, which every table describes with its limits: the
  battery sensor's voltage, current and temperature in `402B`. The generator compares the limits with the scale. Units
  that answer only through the temporary list give the same values by their `signals`, one by one.
- A value with `block` is a named result in a long reply whose parts the table lists one after another, such as the oil
  sump of the double-clutch gearbox in `DE30`. Its place is the width of all the results before it.
- `tables.json` lists the tables the profiles are made from. `absent` gives the reason when a table lacks a value,
  `unlisted` when a unit that detection can name has no profile, `chosen` the DID where one signal has several, and
  `indirect` the units that give their values only through the [temporary list](../diagnostic-list/README.md).
- `values.json` marks what only an engine with a particulate filter has; `filter` in `tables.json` names those engines.
- `profiles.json` is generated: per table, each value with its DID, reply length, sign, MUL, DIV, ADD and unit, and
  `at` for its place in a longer reply.

The generator converts units (bar to MPa) and stops when a table lacks a value without a reason, or when the row it
finds has another unit or a type the reader cannot decode. It never takes the next row instead. A test checks that every
engine and gearbox unit of `../ecu-identify/variants.json` has its values or a reason.

Regenerate after changing `values.json` or `tables.json`, from a folder with the tables' descriptions as
`<table>.md` files (the format of the EdiabasX SGBD reference):

```sh
python tools/profiles/make_profiles.py <folder>
```

The descriptions come from the diagnostic tables, so a profile says what the table defines, not what a given car
answers. The MEVD17.2 profile gives the same boost DIDs and scales as the Boost and torque defaults.
