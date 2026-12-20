![](docs/DAIDALUS.jpeg "")

Detect and AvoID Alerting Logic for Unmanned Systems
========

**Contents**

* [Overview](#overview)
* [Documentation](#documentation)
* [Repository Contents](#repository-contents)
* [Software Library](#software-library)
* [Example Applications](#example-applications)
* [Regression Tests](#regression-tests)
* [Formal Verification](#formal-verification)
* [References](#references)
* [Current Release](#current-release)
* [License](#license)
* [Contact](#contact)
* [Logo](#logo)
* [Copyright Notice](#copyright-notice)

Detect and Avoid Alerting Logic for Unmanned Systems (DAIDALUS) is a
software library that implements a configurable detect and avoid (DAA)
concept intended to support the integration of Unmanned Aircraft
Systems into civil airspace.  DAIDALUS serves as a reference
implementation of the functional requirements specified in DO-365, the
Minimum Operational Performance Standards (MOPS) for Unmanned Aircraft
Systems (UAS) developed by RTCA Special Committee 228 (SC-228).

This repository includes implementations of DAIDALUS in Java and C++.
Except for language differences, the Java and C++ application
programming interfaces are the same. The repository also includes
the formal specification of the DAIDALUS core algorithms written in the
Prototype Verification System ([PVS](http://pvs.csl.sri.com)).

### Overview

At the core of the RTCA SC-228 DAA concept is a mathematical
definition of *well clear*. Two aircraft are well clear of each other
if distance and time variables determined by the relative aircraft
states remain outside a set of predefined threshold values. These
variables are closely related to the variables used in the Resolution
Advisory (RA) logic of the Traffic Alert and Collision Avoidance System
Version II (TCAS II).

The DAIDALUS core logic uses ownship-centric, state-less algorithms
for

*  **detection logic**: the current pairwise well-clear status between the ownship
   and each traffic aircraft,
*  **alerting logic**: the alert level of each traffic aircraft, based on hazard and
   non-hazard volumes, and
*  **maneuver guidance logic**: instantaneous or kinematic maneuver
   guidance in the form of suggestive guidance (bands) and directive
   guidance (preferred direction and velocity vector).

Bands are ranges of horizontal direction (track, or heading when wind
information is given), horizontal speed (ground speed, or airspeed when
wind information is given), vertical speed, and altitude. When a loss
of well clear has occurred or cannot be avoided, recovery bands give the
ranges of ownship maneuvers that regain well-clear status.

The [block diagram](docs/DAIDALUS_block_diag.png) shows the
architecture of the library. The inputs are the ownship and traffic
states (position, velocity, and optional sensor uncertainty), wind
information, and the configuration parameters.

Version 2 of DAIDALUS keeps the logic of version 1, and it reads
version 1 configuration files. It adds

*  multiple and dynamic alerters, which can be assigned to each aircraft,
*  sensor uncertainty mitigation (SUM),
*  hysteresis logic (M of N filtering and persistence of alerts, bands,
   and preferred resolutions),
*  DAA terminal area (DTA) logic, and
*  early alerting time logic.

### Documentation

* The DAIDALUS user guide is available at
  https://nasa.github.io/daidalus. Its source is
  [`docs/index.md`](docs/index.md).
* The slides [DAIDALUS v2](docs/DAIDALUSv2.pdf) (RTCA SC-228, August
  2020) explain the concepts of version 2: alerters, SUM, hysteresis,
  DTA logic, alerting times, and recovery bands.
* For technical information about the definitions and algorithms in this
  repository, visit https://shemesh.larc.nasa.gov/fm/DAIDALUS.

### Repository Contents

* [`Java`](Java/README.md): Java library, example applications, and
  `DAAGenerator`.
* [`C++`](C++/README.md): C++ library and example applications.
* [`Configurations`](Configurations): Configuration files, for
  example [`DO_365B_no_SUM.conf`](Configurations/DO_365B_no_SUM.conf)
  and [`DO_365B_SUM.conf`](Configurations/DO_365B_SUM.conf) (DO-365B
  without and with SUM),
  [`DO_365A_no_SUM.conf`](Configurations/DO_365A_no_SUM.conf) and
  [`DO_365A_SUM.conf`](Configurations/DO_365A_SUM.conf) (DO-365A),
  `Buffered_DWC_SC_228_nom_a.conf` and `Buffered_DWC_SC_228_nom_b.conf`
  (buffered well clear),
  [`CD3D.conf`](Configurations/CD3D.conf) (cylinder), and
  [`TCAS3D.conf`](Configurations/TCAS3D.conf) (TCAS II thresholds).
* [`Scenarios`](Scenarios): Encounter files (`.daa` in geodesic
  coordinates, `.xyz` in local Euclidean coordinates) and the seed
  files (`C0.txt`, `C1.txt`, `H0.txt`) from which
  [`Scenarios/Makefile`](Scenarios/Makefile) generates some of them.
* [`Scripts`](Scripts): The Perl script `daidalize.pl`, which makes
  configuration and encounter files from a DAIDALUS log; the Python 3
  script `drawmultibands.py` (needs `matplotlib` and `numpy`), which
  draws the output of `DrawMultiBands`; and the Bash scripts `strest`
  and `make-gold.sh`, which run the regression tests.
* [`Regression`](Regression/Makefile): Regression tests, which compare
  the outputs of the Java and C++ applications with the expected
  outputs in `Regression/gold`.
* [`PVS`](PVS/README.md): Formal specification and proofs of the
  DAIDALUS core algorithms.
* [`docs`](docs): Source of the user guide and the slides.

### Software Library

The library can be compiled with the Unix utility `make` and the
provided `Makefile` in the [Java](Java/Makefile) and
[C++](C++/Makefile) directories. The library does not depend on
other libraries. In each directory, `make` builds the library and the
example applications:

* In `Java`, `make` produces the jar file `lib/DAIDALUSv2.0.4.jar`.
* In `C++`, `make` produces the static library `lib/DAIDALUSv2.0.4.a`.

The C++ `Makefile` compiles with `-ffp-contract=off`. If you use
another build system, add this option for GCC and clang. Without it,
some results can be different from the Java results.

### Example Applications

The sample application `DaidalusExample`, which is available in
[Java](Java/src/DaidalusExample.java) and
[C++](C++/examples/DaidalusExample.cpp), illustrates the main
functionalities provided by DAIDALUS including reading/writing
configuration files, detection logic, alerting logic, maneuver
guidance logic, and computation of loss of well-clear contours.
To run the example application in a Unix environment, type from the
directory Java (or C++):

```
$ make # To compile (run only once)
$ ./DaidalusExample
```

The other applications read a configuration file and an encounter
file. In each of them, the option `--help` gives the list of options.

| Application | Java | C++ | Description |
|---|---|---|---|
| `DaidalusAlerting` | yes | yes | Writes alerting information and DAA metrics in CSV format. |
| `DaidalusBatch` | yes | yes | Prints alerting and banding information at each time step. |
| `DAAEcho` | yes | yes | Prints the configuration and the encounter back, for example with other units or with wind. |
| `DrawMultiBands` | yes | no | Writes bands to a file that `Scripts/drawmultibands.py` draws. |
| `DAAGenerator` | yes | no | Generates an encounter from aircraft states. |

For example, from the directory Java (or C++):

```
$ ./DaidalusAlerting --config ../Configurations/DO_365B_no_SUM.conf ../Scenarios/H1.daa
$ ./DaidalusBatch --config ../Configurations/DO_365B_SUM.conf ../Scenarios/H1_SUM.daa
```

The first command writes the file `H1_DO_365B_no_SUM.csv`.

`DAAGenerator` projects the aircraft states of a file, for example a
collision state, backward and forward in time. It can also make the
aircraft turn (`--turn_rate`, `--bank_angle`), change speed
(`--horizontal_accel`), climb or descend (`--vertical_accel`,
`--slope`), and fly in wind (`--wind_speed`, `--wind_from`,
`--wind_to`). An option applies to the ownship, or to the aircraft
`<id>` when it is written `--<id>@<option>`. For example, from the
directory Scenarios:

```
$ ../Java/DAAGenerator --backward 100 --forward 20 --location NY.loc --Intruder@turn_rate='3[deg/s]' -o H0_turn.daa H0.txt
```

The user guide describes these applications and the scripts in the
section "Batch Simulation and Analysis Tools". The application
[DAA-Displays](https://github.com/nasa/daa-displays) shows DAIDALUS
encounters, alerts, and bands in a graphical interface.

### Regression Tests

From the directory `Regression`, `make java` and `make cpp` run the
Java and C++ applications on the encounters and configurations of the
repository, and compare the outputs with the expected outputs in
`Regression/gold`. Build the library and the example applications
first.

### Formal Verification

The DAIDALUS core algorithms are formally specified and verified in
PVS. The PVS libraries `TCASII`, `WellClear`, and `DAIDALUS` in the
directory [`PVS`](PVS/README.md) hold 991 proofs. The Java and C++
code implements these algorithms, but the code is not generated from
the PVS specification.

### References

* C. Muñoz, A. Narkawicz, G. Hagen, J. Upchurch, A. Dutle,
  M. Consiglio, and J. Chamberlain,
  "[DAIDALUS: Detect and Avoid Alerting Logic for Unmanned Systems](https://shemesh.larc.nasa.gov/fm/papers/dasc2015-munoz.pdf),"
  in *Proceedings of the 34th Digital Avionics Systems Conference
  (DASC 2015)*, Prague, Czech Republic, 2015
  ([BibTeX](https://shemesh.larc.nasa.gov/fm/papers/DASC2015.bib)).
  This paper describes version 1 of DAIDALUS.
* A. Narkawicz, C. Muñoz, and A. Dutle,
  "[Sensor Uncertainty Mitigation and Dynamic Well Clear Volumes in DAIDALUS](https://shemesh.larc.nasa.gov/fm/papers/DASC2018-DAIDALUS-draft.pdf),"
  in *Proceedings of the 37th Digital Avionics Systems Conference
  (DASC 2018)*, London, England, UK, 2018
  ([BibTeX](https://shemesh.larc.nasa.gov/fm/papers/DASC2018-DAIDALUS.bib)).
  This paper describes version 2 of DAIDALUS.

The [DAIDALUS web page](https://shemesh.larc.nasa.gov/fm/DAIDALUS/)
lists other publications about DAIDALUS, well clear, and detect and
avoid.

### Current Release

v2.0.4a, April-30-2025. See the release notes for
[Java](Java/RELEASE-NOTES.txt) and [C++](C++/RELEASE-NOTES.txt).

### License

The code in this repository is released under NASA's Open Source
Agreement.  See the directory [`LICENSES`](LICENSES); see also the copyright notice at the end of this file. 

### Contact

[Cesar A. Munoz](http://shemesh.larc.nasa.gov/people/cam) (cesar.a.munoz@nasa.gov), NASA Langley Research Center.

### Logo

The DAIDALUS logo was designed by 
[Mahyar Malekpour](http://shemesh.larc.nasa.gov/people/mrm/publications.htm#ETC), NASA Langley Research Center.

### Copyright Notice

Copyright 2021 United States Government as represented by the Administrator of the National Aeronautics and Space Administration. All Rights Reserved.

No Warranty: THE SUBJECT SOFTWARE IS PROVIDED "AS IS" WITHOUT ANY WARRANTY OF ANY KIND, EITHER EXPRESSED, IMPLIED, OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, ANY WARRANTY THAT THE SUBJECT SOFTWARE WILL CONFORM TO SPECIFICATIONS, ANY IMPLIED WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, OR FREEDOM FROM INFRINGEMENT, ANY WARRANTY THAT THE SUBJECT SOFTWARE WILL BE ERROR FREE, OR ANY WARRANTY THAT DOCUMENTATION, IF PROVIDED, WILL CONFORM TO THE SUBJECT SOFTWARE. THIS AGREEMENT DOES NOT, IN ANY MANNER, CONSTITUTE AN ENDORSEMENT BY GOVERNMENT AGENCY OR ANY PRIOR RECIPIENT OF ANY RESULTS, RESULTING DESIGNS, HARDWARE, SOFTWARE PRODUCTS OR ANY OTHER APPLICATIONS RESULTING FROM USE OF THE SUBJECT SOFTWARE.  FURTHER, GOVERNMENT AGENCY DISCLAIMS ALL WARRANTIES AND LIABILITIES REGARDING THIRD-PARTY SOFTWARE, IF PRESENT IN THE ORIGINAL SOFTWARE, AND DISTRIBUTES IT "AS IS."

Waiver and Indemnity: RECIPIENT AGREES TO WAIVE ANY AND ALL CLAIMS AGAINST THE UNITED STATES GOVERNMENT, ITS CONTRACTORS AND SUBCONTRACTORS, AS WELL AS ANY PRIOR RECIPIENT.  IF RECIPIENT'S USE OF THE SUBJECT SOFTWARE RESULTS IN ANY LIABILITIES, DEMANDS, DAMAGES, EXPENSES OR LOSSES ARISING FROM SUCH USE, INCLUDING ANY DAMAGES FROM PRODUCTS BASED ON, OR RESULTING FROM, RECIPIENT'S USE OF THE SUBJECT SOFTWARE, RECIPIENT SHALL INDEMNIFY AND HOLD HARMLESS THE UNITED STATES GOVERNMENT, ITS CONTRACTORS AND SUBCONTRACTORS, AS WELL AS ANY PRIOR RECIPIENT, TO THE EXTENT PERMITTED BY LAW.  RECIPIENT'S SOLE REMEDY FOR ANY SUCH MATTER SHALL BE THE IMMEDIATE, UNILATERAL TERMINATION OF THIS AGREEMENT.
