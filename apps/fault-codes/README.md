<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- scope, operation and build instructions for fault memory -->
# Fault memory

Open **Vehicle information → Fault memory** and select **Read fault memory**. The app reads the stored faults of every
control unit of the car: engine, gearbox, brakes, airbag, body, climate, instrument cluster and the rest. It asks through
the head unit's MOST diagnostic tunnel, and the head unit itself through its local diagnostic port. No adapter is needed.
The ignition has to be on; with it off most control units sleep.

![Fault memory with faults in six control units](../../docs/images/fault-codes.png)

- The first read asks the central gateway which control units the car was built with, then asks each of them. That takes
  about half a minute. The units that answered are remembered, and later reads ask only those.
- When the gateway gives no list, and with **Search every address**, the app tries all 76 addresses that F-series cars
  use. That takes about two minutes.
- Units with faults that are present now come first, then those with stored faults. Units without faults share one row.
  A unit that gives no answer or refuses is named as such and never counted as free of faults.
- The lights on the car show roughly where the units are: red for a fault that is present now, amber for stored ones. The
  car is the head unit's own picture of the F10 and looks the same in every model.
- Select a unit for its faults, each marked **Present** or **Stored**, and a fault for its description and status. Up to
  64 faults of a unit and 512 in total are listed. A code without a description shows **Description unavailable**.

Reading stops when you leave the page for more than five seconds, so that other apps can reach the control units.

## Clearing fault memory

Clearing affects the selected unit and erases stored faults and freeze-frame data. It cannot be undone. A fault that is
still present comes back. Note the codes first: they are the evidence a workshop needs.

The app does not clear restraints (airbag, belts), steering, the parking brake, keys and immobiliser, and high-voltage
units. Their faults are shown with **Have these cleared by a workshop**.

**Clear now** requires a confirmation visit less than 60 seconds old and an explicit button press on that visit. The
permission is used at most once. The selected unit needs an OK read of the identified unit from this page process that
started less than five minutes ago. Engine and vehicle speed must both be zero in CDS samples at most five seconds old,
with no nonzero sample in the last ten seconds. The reader must be idle, at least 30 seconds must have passed since
startup, 60 seconds since a clear of the same unit and ten since one of another. An unavailable speed or RPM blocks
clearing. Focusing a restored result screen without a new button press cannot launch a clear. The reader sends the clear
only within two seconds of the press and while both readings are still fresh; the page stops it at once when the engine
runs, the car moves, a reading is lost or the page closes. The reader reports the clear outcome and reads the selected
unit again.

Read and clear output is published through the versioned RAM records described in [exchange.md](exchange.md).

## Build and installation

Build the page with QNX SDP 6.5 and the Classic HMI framework libraries, then build the
[reader](reader/README.md). The package has eight files: `libFaultCodes.so`, `FaultCodes.xml`,
`FaultCodes.manifest`, `FaultCodes_ALL_Texts.zip`, `FaultCodes_ALL_Images.zip`, `dtc-texts.txt`, `nbt_faults`
and `nbt_log`.
The Apps Manager verifies their framework symbols and installs them into the `FaultCodes` plugin directory.
The page shares the startup guard used by the existing iDrive apps. The reader adds the file `units` with the addresses
that answered; uninstalling removes it.

## Vehicle verification

Which control units answer through the tunnel, whether the gateway gives its list there and how long a read takes can
only be seen in a car. **Save logs** in the Manager collects the reader's log with every question and answer.
