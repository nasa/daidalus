![](DAIDALUS.jpeg)

Note
====
This documentation concerns version 2 of DAIDALUS. Documentation on
version 1 is available from https://nasa.github.io/WellClear.

Reference Manual - DAIDALUS-v2.0.4a
===

<!--ts-->
* [Note](#note)
* [Reference Manual - DAIDALUS-v2.0.4a](#reference-manual---daidalus-v204a)
* [Introduction](#introduction)
* [Software Library](#software-library)
   * [DAIDALUS v2 vs. DAIDALUS v1](#daidalus-v2-vs-daidalus-v1)
   * [Getting the Code](#getting-the-code)
   * [Compiling the Code](#compiling-the-code)
   * [Example Applications](#example-applications)
* [Preliminaries](#preliminaries)
   * [Packages and Name Space](#packages-and-name-space)
   * [Units](#units)
   * [Earth Projection and Aircraft States](#earth-projection-and-aircraft-states)
   * [Winds](#winds)
   * [Invalid Values](#invalid-values)
* [DAIDALUS Inputs](#daidalus-inputs)
   * [Creating a Daidalus Object](#creating-a-daidalus-object)
   * [Configuring Daidalus Object](#configuring-daidalus-object)
   * [Providing Wind Information](#providing-wind-information)
   * [Adding Aircraft States](#adding-aircraft-states)
      * [Adding Ownship State](#adding-ownship-state)
      * [Adding Traffic State](#adding-traffic-state)
      * [Adding Sensor Uncertainty](#adding-sensor-uncertainty)
   * [Dealing with Asynchronous Inputs](#dealing-with-asynchronous-inputs)
* [DAIDALUS Outputs](#daidalus-outputs)
   * [Detection Logic](#detection-logic)
   * [Alerting Logic](#alerting-logic)
   * [Maneuver Guidance Logic](#maneuver-guidance-logic)
      * [Horizontal Direction Bands](#horizontal-direction-bands)
      * [Horizontal Speed Bands](#horizontal-speed-bands)
      * [Vertical Speed Bands](#vertical-speed-bands)
      * [Altitude Bands](#altitude-bands)
      * [Recovery Bands Information](#recovery-bands-information)
      * [Aircraft Contributing to Bands](#aircraft-contributing-to-bands)
      * [Directive Guidance](#directive-guidance)
   * [DAA Performance Metrics](#daa-performance-metrics)
* [Alerters](#alerters)
   * [Alert Levels and Detectors](#alert-levels-and-detectors)
   * [Assigning Alerters to Aircraft](#assigning-alerters-to-aircraft)
   * [Alerting Time and Early Alerting Time](#alerting-time-and-early-alerting-time)
   * [Corrective Region](#corrective-region)
   * [Configuring Alerters](#configuring-alerters)
* [Sensor Uncertainty Mitigation](#sensor-uncertainty-mitigation)
* [Hysteresis Logic](#hysteresis-logic)
* [DTA Logic](#dta-logic)
* [Configurable Parameters](#configurable-parameters)
   * [Bands Parameters](#bands-parameters)
   * [Relative Bands Parameters](#relative-bands-parameters)
   * [Kinematic Parameters](#kinematic-parameters)
   * [Recovery Bands Parameters](#recovery-bands-parameters)
   * [Collision Avoidance Bands Parameters](#collision-avoidance-bands-parameters)
   * [Horizontal Contour Parameters](#horizontal-contour-parameters)
   * [Alerting Logic Parameters](#alerting-logic-parameters)
   * [Hysteresis Parameters](#hysteresis-parameters)
   * [Sensor Uncertainty Mitigation Parameters](#sensor-uncertainty-mitigation-parameters)
   * [DAA Terminal Area (DTA) Parameters](#daa-terminal-area-dta-parameters)
   * [Low Airspeed Parameters](#low-airspeed-parameters)
   * [Considerations](#considerations)
   * [Recommendations](#recommendations)
   * [Pre-Defined Configurations](#pre-defined-configurations)
* [Batch Simulation and Analysis Tools](#batch-simulation-and-analysis-tools)
   * [Creating DAA Encounters from DAIDALUS Logs with daidalize](#creating-daa-encounters-from-daidalus-logs-with-daidalize)
   * [Generating DAA Encounters with DAAGenerator](#generating-daa-encounters-with-daagenerator)
   * [Computing Alerting and DAA Metrics with DaidalusAlerting](#computing-alerting-and-daa-metrics-with-daidalusalerting)
   * [Running DAIDALUS in Batch Mode with DaidalusBatch](#running-daidalus-in-batch-mode-with-daidalusbatch)
   * [Drawing Bands with DrawMultiBands](#drawing-bands-with-drawmultibands)
   * [Printing Encounters with DAAEcho](#printing-encounters-with-daaecho)
   * [DAA Simulations with DAA-Displays](#daa-simulations-with-daa-displays)
* [References](#references)
* [Contact](#contact)
<!--te-->

# Introduction

DAIDALUS (Detect and AvoID Alerting Logic for Unmanned Systems) is a
reference implementation of the detect and avoid (DAA) functional
requirements  described in RTCA's Minimum Operational Performance
Standards (MOPS) DO-365, DO-365A, and DO-365B developed by RTCA
Special Committee 228 (SC-228).

At the core of the  RTCA SC-228 DAA concept,
there is a mathematical definition of the well-clear concept. Two
aircraft are considered to be *well clear* of each other if
appropriate distance and time variables determined by the relative
aircraft states remain outside a set of predefined threshold
values. These distance and time variables are closely related to
variables used in the Resolution Advisory (RA) logic of the Traffic
Alert and Collision Avoidance System Version II (TCAS II).

DAIDALUS core logic is based on ownship-centric,
state-less algorithms that
* Determine the current pairwise well-clear status between ownship and
  traffic aircraft (**Detection Logic**)
* Compute maneuver guidance for the ownship to maintain or regain well- clear status
(**Maneuver Guidance Logic**)
* Determine pairwise alert level between ownship and
traffic aircraft (**Alerting Logic**)

The following diagram illustrates the high-level architecture of the
DAIDALUS library.

<p/>
<div align="center">
<img src="DAIDALUS_block_diag.png" width="550" />
</div>
<p/>

DAIDALUS' maneuver guidance logic assumes non-maneuvering traffic
aircraft and supports, by configuration, either instantaneous or
kinematic maneuvers by the ownship. Maneuver guidance is provided as
suggestive guidance (i.e., bands) and directive guidance (i.e.,
preferred direction and velocity vector).  Suggestive guidance is
computed in the form of range of track, ground speed, vertical speed,
and altitude values called *bands*. These bands represent ranges of
ownship maneuvers that maintain well-clear status with respect to
traffic aircraft. In the case of a loss of well-clear, or when a
well-clear violation is unavoidable, well-clear recovery bands
represent ranges of ownship maneuvers to regain well-clear status.
Recovery bands are designed so that they improve the distance at
closest point of approach in a timely manner.  DAIDALUS' alerting
logic assumes non-maneuvering ownship and traffic aircraft. It
computes a numerical alert level based on a set of increasingly
larger alert thresholds.

#  Software Library
DAIDALUS is provided as a software library implemented in both Java
and C++. Except for programming language idiosyncrasies, both Java and
C++ application programming interfaces are identical. This document
uses `Java` as example, but differences with the `C++` code are noted.

DAIDALUS code is
available under
[NASA's Open Source Agreement](https://github.com/nasa/daidalus/tree/master/LICENSES/). The
library is highly configurable and configuration can be
done either programmatically or by loading a configuration file. The core algorithms have
been
[formally specified and verified](https://github.com/nasa/daidalus/tree/master/PVS)
in the Prototype Verification System ([PVS](http://pvs.csl.sri.com)).

## DAIDALUS v2 vs. DAIDALUS v1
DAIDALUS v2 and v1 share the same logic and, by design, configuration
files are backward compatible. DAIDALUS v2 application programming
interface differs from DAIDALUS v1 and provides new and enhanced
functionality.  In particular, DAIDALUS v2 implements
* [Multiple and dynamic alerting logic](#alerters)
* [Sensor Uncertainty Mitigation](#sensor-uncertainty-mitigation) (SUM)
* [Hysteresis logic](#hysteresis-logic)
* [DAA Terminal Area (DTA) logic](#dta-logic)
* Early alerting time logic (see [Alerters](#alerters))

The application
[DAA-Displays](https://shemesh.larc.nasa.gov/fm/DAA-Displays) provides
a graphical interface that enables the side-by-side comparison of
(possibly) different versions of DAIDALUS on (possibly) different
configurations on a given encounter. 

## Getting the Code
The source code of DAIDALUS is available at
[GitHub/daidalus](https://github.com/nasa/daidalus). The following
git command gets the development version of DAIDALUS (the dollar sign
`$` represents the prompt of a Unix terminal):

```
$ git clone https://github.com/nasa/daidalus.git
```

The development version is in the branch `master`. Its current
release is v2.0.4a (April 30, 2025). In addition to the development
version, the following releases are available: v1.0.1 (October 11,
2017), v1.0.2 (April 21, 2019), v2.0.1 (August 12, 2020), v2.0.2
(December 11, 2020), v2.0.3 (September 8, 2023), and v2.0.4 (November
30, 2023). These releases are available as branches in the Git
repository, e.g.,

```
$ git checkout v2.0.4
```

The release notes for
[Java](https://github.com/nasa/daidalus/blob/master/Java/RELEASE-NOTES.txt) and
[C++](https://github.com/nasa/daidalus/blob/master/C%2B%2B/RELEASE-NOTES.txt)
list the changes in each release.

This documentation concerns version 2 of DAIDALUS. Documentation on
version 1 is available from https://nasa.github.io/WellClear.

## Compiling the Code
The code is self-contained and does not require any particular
library.

The Java code has been compiled in Mac OSX and Linux using

```
Java version "1.8.0_191"
Java(TM) SE Runtime Environment (build 1.8.0_191-b12)
Java HotSpot(TM) 64-Bit Server VM (build 25.191-b12, mixed mode)
```

The C++ code has been compiled in Mac OSX using

```
Apple clang version 11.0.0 (clang-1100.0.33.17)
Target: x86_64-apple-darwin18.7.0
Thread model: posix
```
and in Linux using:

```
g++ 7.4.0
```

The current release was also compiled with Apple clang 21, GCC 16, and
Java 27 on macOS (arm64).

The library and example applications can be compiled using the Unix utility `make` with the
provided `Makefile` in both the
[Java](https://github.com/nasa/daidalus/blob/master/Java/Makefile) and
[C++](https://github.com/nasa/daidalus/blob/master/C%2B%2B/Makefile)
directories. In Java, the `make` command will produce the jar file
`lib/DAIDALUSv2.X.x.jar`, where `X.x` are the minor and patch release
numbers, e.g., `lib/DAIDALUSv2.0.4.jar` for the current release:

```
$ make
** Building library lib/DAIDALUSv2.X.x.jar
javac src/gov/nasa/larcfm/IO/*.java src/gov/nasa/larcfm/Util/*.java src/gov/nasa/larcfm/ACCoRD/*.java
...
** Building example applications
javac -cp lib/DAIDALUSv2.X.x.jar src/*.java
```
In C++, the `make` command will generate the static library
`lib/DAIDALUSv2.X.x.a`, e.g., `lib/DAIDALUSv2.0.4.a`.

The C++ `Makefile` compiles with the option `-ffp-contract=off`. If you
use another build system, add this option for GCC and clang. Without
it, some results can be different from the Java results.

## Example Applications
In addition to Jar and library files, the `make` command compiles
several example applications.
The applications `DaidalusExample`, whose
source code is available in
[Java](https://github.com/nasa/daidalus/blob/master/Java/src/DaidalusExample.java) and
[C++](https://github.com/nasa/daidalus/blob/master/C%2B%2B/examples/DaidalusExample.cpp), illustrates the main
functionalities provided by DAIDALUS including reading/writing
configuration files, detection logic, alerting logic, maneuver
guidance logic, and computation of loss of well-clear contours for 
hard coded ownship and traffic states.
To run this program in a Unix environment, type

```
$ <dir>/DaidalusExample
```
This very simple program can be executed with several
configurations. For a list of options, type

```
$ <dir>/DaidalusExample --help
```

More sophisticated applications are also provided in the DAIDALUS
distribution (see  [Batch Simulation and Analysis Tools](#batch-simulation-and-analysis-tools)).

# Preliminaries

## Packages and Name Space
In Java, DAIDALUS consists of three packages in the hierarchy
`gov.nasa.larcfm`: `IO`, `Util`, and `ACCoRD`. In C++, the DAIDALUS
code is provided under the name space `larcfm`.
This document
will refer to classes in these packages and name space through unqualified
names.  The following table lists the main
DAIDALUS classes (including interfaces and enumerations) and, in the
case of Java, the package under which the class is defined. 

| Java Class | Java Package | C++ Header | C++ Code |
|--|--|--|--|
| [`Alerter.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/Alerter.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Alerter.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Alerter.cpp) | 
| [`AlertThresholds.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/AlertThresholds.java) | `ACCoRD` |  [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/AlertThresholds.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/AlertThresholds.cpp) | 
| [`BandsRange.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/BandsRange.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/BandsRange.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/BandsRange.cpp) | 
| [`BandsRegion.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/BandsRegion.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/BandsRegion.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/BandsRegion.cpp) |
| [`CDCylinder.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/CDCylinder.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/CDCylinder.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/CDCylinder.cpp) |
| [`ConflictData.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/ConflictData.java)  | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/ConflictData.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/ConflictData.cpp)|
| [`Daidalus.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/Daidalus.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Daidalus.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Daidalus.cpp) |
| [`DaidalusFileWalker.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/DaidalusFileWalker.java)  | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/DaidalusFileWalker.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/DaidalusFileWalker.cpp) |
| [`DaidalusParameters.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/DaidalusParameters.java) |  `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/DaidalusParameters.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/DaidalusParameters.cpp) |
| [`Detection3D.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/Detection3D.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Detection3D.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Detection3D.cpp) |
| [`Horizontal.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/Horizontal.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Horizontal.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Horizontal.cpp) |
| [`RecoveryInformation.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/RecoveryInformation.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/RecoveryInformation.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/RecoveryInformation.cpp) |
| [`TCASTable.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/TCASTable.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/TCASTable.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/TCASTable.cpp) |
| [`TCAS3D.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/TCAS3D.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/TCAS3D.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/TCAS3D.cpp) |
| [`TrafficState.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/TrafficState.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/TrafficState.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/TrafficState.cpp) |
| [`Vertical.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/Vertical.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Vertical.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Vertical.cpp) |
| [`WCVTable.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/WCVTable.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/WCVTable.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/WCVTable.cpp) |
| [`WCV_TAUMOD.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/WCV_TAUMOD.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/WCV_TAUMOD.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/WCV_TAUMOD.cpp) |
| [`WCV_TAUMOD_SUM.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/WCV_TAUMOD_SUM.java) |  `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/WCV_TAUMOD_SUM.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/WCV_TAUMOD_SUM.cpp) |
| [`WCV_TCPA.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/WCV_TCPA.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/WCV_TCPA.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/WCV_TCPA.cpp) |
| [`WCV_TEP.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/ACCoRD/WCV_TEP.java) | `ACCoRD` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/WCV_TEP.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/WCV_TEP.cpp) |
| [`Interval.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/Util/Interval.java) | `Util` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Interval.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Interval.cpp) |
| [`Position.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/Util/Position.java) |  `Util` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Position.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Position.cpp) |
| [`Units.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/Util/Units.java) |  `Util` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Units.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Units.cpp) |
| [`Vect2.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/Util/Vect2.java) | `Util` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Vect2.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Vect2.cpp) |
| [`Vect3.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/Util/Vect3.java) | `Util` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Vect3.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Vect3.cpp) |
| [`Velocity.java`](https://github.com/nasa/daidalus/blob/master/Java/src/gov/nasa/larcfm/Util/Velocity.java) |  `Util` | [`.h`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/include/Velocity.h) |  [`.cpp`](https://github.com/nasa/daidalus/blob/master/C%2B%2B/src/Velocity.cpp) |

## Units
DAIDALUS core algorithms use as internal units meters, seconds, and
radians. However,  interface methods that set or get a value have a string argument, where the units are
explicitly specified. The following table provides a list of symbols and the corresponding
string representation supported by DAIDALUS.

| Units  | String |
| --|-- |
| milliseconds | `"ms"` |
| seconds | `"s"`, `"sec"` |
| minutes | `"min"` |
| hours | `"h"`, `"hr"` |
| meters | `"m"` |
| kilometers | `"km"` |
| nautical miles | `"NM"`, `"nmi"` |
| feet | `"ft"` |
|  knots | `"knot"`, `"kn"`, `"kts"` |
|  meters per second | `"m/s"` |
|  kilometers per hour | `"kph"`, `"km/h"` |
| feet per minute | `"fpm"`, `"ft/min"` |
|  meters per second<sup>2</sup>|`"m/s^2"` |
| 9.80665 m/s<sup>2</sup> | `"G"` |
|  degrees | `"deg"` |
| radians | `"rad"` |
| degrees per second | `"deg/s"` |
| radians per second | `"rad/s"` |

The table lists the most common names. The class `Units` knows other
names, and it knows the same names in Java and C++. Configuration
files written by DAIDALUS use the name `"nmi"` for nautical miles.

The class `Units` provides the following static methods for converting
to/from internal units and  from one unit into another one.

 * `static double to(String unit, double value)`: Converts `value` to the units indicated by
  the parameter `unit` from internal units.
 * `static double from(String unit, double value)`: Converts `value` from the units indicated by
  the parameter `unit` to internal units.
* `static double convert(String fromUnit, String toUnit, double
value)`: Converts `value` from the units indicated by the parameter `fromUnit` to the units indicated by the parameter
`toUnit`. This method is available in Java only.
  
## Earth Projection and Aircraft States
The main DAIDALUS interface methods support inputs
in geodesic coordinates (latitude, longitude, and altitude) and this
is the preferred way to provide inputs to DAIDALUS.
Internally, the core algorithms use a Euclidean local East, North, Up (ENU)
Cartesian coordinate system. DAIDALUS uses an
orthogonal projection of the ownship and traffic geodesic coordinates
onto a plane tangent to the projected ownship position on the surface
of the earth. The vertical component is not transformed.

Aircraft positions are represented by the class
`Position`. Positions are specified in geodesic
coordinates using
the following static method, where  northern latitudes and eastern longitudes are positive. 

* `static Position makeLatLonAlt(double lat, String lat_unit, double
  lon, String lon_unit, double alt, String alt_unit) `: Creates geodesic position at latitude `lat`, longitude `lon`, and altitude
  `alt` given in `lat_unit`, `lon_unit`, and `alt_unit` units, respectively.

Aircraft velocities are represented by the class
`Velocity`. Velocities are specified relative to the ground in
polar coordinates using the following static
method, where track is given in true north clockwise convention.

* `static Velocity makeTrkGsVs(double trk, String trk_unit, double gs, String gs_unit,
      double vs, String vs_unit)`: Creates velocity with track`trk`,
      ground speed `gs`, and vertical speed `vs` given in
	  `trk_unit`, `gs_unit`, and `vs_unit` units, respectively.

For testing and debugging purposes, position and velocities can
alternatively be given using a Euclidean local ENU Cartesian coordinate system. In
this case, DAIDALUS assumes that 
all traffic aircraft states are provided using the same coordinate
system as the one used by the ownship . The static methods to create `Position`
and `Velocity` objects using a Cartesian system are:

* `static Position makeXYZ(double x, double x_unit, double y, double 
  y_unit, double z, double z_unit)`: Creates  ENU position with 
  Euclidean coordinates (`x`,`y`,`z`) given in 
  `x_unit`, `y_unit`, and `z_unit` units, respectively. 

* `static Velocity makeVxyz(double vx,
	  double vy, String
      vxy_unit, double vz, String vz_unit)`: Creates ENU velocity
      with Euclidean coordinates (`vx`,`vy`,`vz`) given in `vxy_unit`,
      `vxy_unit`, and `vz_unit` units respectively.

## Winds
DAIDALUS implements a simple wind model that is globally applied using
a velocity vector. When a wind vector is provided, DAIDALUS uniformly
applies the wind vector to all current and future aircraft states
until another vector (possibly zero, i.e., "no-wind") is set.  This
vector can be provided using either a "TO" (wind blowing direction) or
a "FROM" (direction wind source from ownship's point of view) convention.
The method `setWindVelocityTo` of the class `Daidalus` sets the wind
vector in the "TO" convention, and the method `setWindVelocityFrom`
sets it in the "FROM" convention. The methods `getWindVelocityTo` and
`getWindVelocityFrom` return the current wind vector in each
convention, and the method `setNoWind` sets the zero wind vector. The
section [Providing Wind Information](#providing-wind-information)
gives examples. An
important consequence of setting a wind vector is that all
computations and outputs become relative to the wind.

## Invalid Values
Methods in DAIDALUS fail silently and return invalid values when
called with invalid parameters. The following tables list methods that
check the validity of values in DAIDALUS classes.

| Class/Type | Validity Check (Java) | Invalidity Check (Java) | 
| -- | -- | -- |
| `double d;` | `Double.isFinite(d)`, `Double.isInfinite(d)`| `Double.isNaN(d)` |
|`AlertThresholds athr` | `athr.isValid()` |
| `Alerter a;` | `a.isValid()` |
| `BandsRegion r;` | `r.isValidBand()` |
| `Interval i;` | | `i.isEmpty()` |
| `Velocity v;` | | `v.isInvalid()` |
| `Position p;` | |`p.isInvalid()` |
| `TrafficState s;` | `s.isValid()` |

In C++, the methods are the same except in the following cases.

| Class/Type | Validity Check (C++) | Invalidity Check (C++) | 
| -- | -- |--|
| `double d;` | `ISFINITE(d)`, `ISINF(d)` | `ISNAN(d)` |
| `BandsRegion r;` | `BandsRegion::isValidBand(r)` |

Furthermore, a negative integer value is returned as an invalid value
in methods that under normal conditions return a natural number, e.g.,
`int aircraftIndex(String name)` returns the index of an aircraft state given an aircraft identifier, e.g., `name`. The
index is `0` if `name` is the ownship identifier and a positive number if `name` is the identifier of a traffic state. A negative value `-1` is returned when there is no aircraft identified with the string `name`.

# DAIDALUS Inputs

The DAIDALUS software library is ownship
centric. Its main functional features are provided through the class
`Daidalus`, which maintains the global configuration, the wind configuration, and the current ownship and traffic aircraft states. In a multi-threaded application, there should only a
`Daidalus` object per ownship and it should not be simultaneously written by different threads.

Except for the configuration maintained in a `Daidalus` object,
DAIDALUS functions are memoryless, i.e., they compute information
using the current aircraft states and do not keep memory of
previous aircraft states. However, DAIDALUS uses an eager computational
approach, where some information is pre-computed and cached, and then
reused when needed. The cache memory is
conservatively cleared by methods that modify the configuration of the `Daidalus`
object.

DAIDALUS assumes that there is a notion of time-step that is provide
by the host application using the DAIDALUS library. At every time step
the ownship state is first set and then traffic aircraft states are
provided. DAIDALUS does not provide any functionality to filter, fuse,
or pre-process aircraft state information. If needed, any
pre-processing has to be implemented by the host application.  Within
the same time-step, alerting and guidance information is computed. A
typical DAIDALUS application has the following steps:

1. [Create a `Daidalus` object](#creating-a-daidalus-object), e.g., `daa`, to provide DAA functionality to the ownship.
1. [Configure `daa`](#configuring-daidalus-object). This object can
be reconfigured at any time. However, in a typical application, a `Daidalus` object is
configured at the beginning of the application and the configuration
remains invariant through the execution of the program.
1. At every time-step:
   1. Provide Inputs
	  1. If available,
         [set wind vector](#providing-wind-information). This wind
         vector is applied to current and future aircraft states (ownship and traffic) until another wind vector is set. 
	  1. [Set ground-based state information for ownship](#adding-ownship-state)
         into `daa`. If available,
         [set standard and co-standard deviations](#adding-sensor-uncertainty)
         for ownship position and velocity information. 
	  1. Set ground-based state information for all traffic aircraft
         into `daa`. If available, [set standard and co-standard
         deviations](#adding-sensor-uncertainty) for traffic position
         and velocity information.
   1. Compute Outputs
	  1. Get [detection](#detection-logic), [alerting](#alerting-logic), and [guidance](#maneuver-guidance-logic) information from `daa`.
	  1. Use output information as appropriate. DAIDALUS does not provide any functionality to
display or post-process its outputs. If needed, any
post-processing has to be implemented by the host application.

Because of the eager computational approach used by DAIDALUS, the
steps above are the *preferred* way to use DAIDALUS: at each
time step there is a first phase where all inputs for a given
time-step  are provided and then a
second phase where all outputs for the given time-step are computed
and processed. If outputs are computed before all inputs are provided,
cache memory may be clear resulting in a sound but more inefficient
computation. Furthermore, if hysteresis logic is enabled clearing the
cache memory will also result in clearing hysteresis information.

In a real DAA application, not every input is available at the same
time. Different sensors may have different frequencies and 
traffic information is available in an asynchronous way.  In that
case, synchrony could be introduced by the host application, for
example by running a process that executes at a given frequency (e.g., 1hz).

## Creating a `Daidalus` Object
In Java, a `Daidalus` object is created through the call
```java
Daidalus daa = new Daidalus();
```
The same can be accomplished in C++, using stack memory:

```C++
Daidalus daa;
```
In both cases, the variable `daa` is initialized to an empty DAA logic.

## Configuring `Daidalus` Object
A `Daidalus` object can be configured either programmatically or via a
configuration file. For instance,
```java
daa.set_DO_365A();
```
set `daa` to DO 365A default values, i.e.,
- Alerting logic for two alerters using, respectively, Phase I and Phase II, thresholds is enabled
- Alerting logic is intruder-centric (see [Alerters](#alerters))
- Maneuver guidance logic is set to kinematic maneuvers
- Turn rate is set to 3 deg/s
- Sensor Uncertainty Mitigation (SUM) is enabled
- Recovery bands are enabled and maneuver guidance is set such that bands do not saturate until NMAC
- Hysteresis logic is enabled
- DAA Terminal Area (DTA) parameters are set (radius 4.2 NM,
  height 2000 ft, and alerter 2), but the [DTA logic](#dta-logic) is
  disabled (`dta_logic = 0`)

The same configuration can be achieved by loading the configuration file [`DO_365A_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365A_SUM.conf) provided in the distribution, e.g.,
```java
daa.loadFromFile("DO_365A_SUM.conf");
```

The more general method call
```java
daa.set_DO_365A(type,sum);
```
where both `type` and `sum` are boolean variables, set `daa` to DO 365A default values but
- turn rate is set to 3 deg/s when `type` is `true` and to 1.5 deg/s when `type` is `false`
- SUM is enabled when `sum` is `true` and disabled when `sum` is `false`.

For instance, the call
```java
daa. set_DO_365A(true,false);
```
is equivalent to loading the configuration file [`DO_365A_no_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365A_no_SUM.conf) provided in the distribution, e.g.,
```java
daa.loadFromFile("DO_365A_no_SUM.conf");
```

The methods `set_DO_365B()` and `set_DO_365B(type,sum)` work in the
same way. They configure the same alerters as `set_DO_365A` and add a
third alerter for non-cooperative aircraft, as defined in
DO-365B. The configuration files
[`DO_365B_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365B_SUM.conf) and
[`DO_365B_no_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365B_no_SUM.conf)
are equivalent to `set_DO_365B(true,true)` and
`set_DO_365B(true,false)`, respectively.

DAIDALUS supports a large set of
[configurable parameters](#configurable-parameters)
that
govern the behavior of the detection, alerting, and
maneuver guidance logics. The simplest way to configure a
`Daidalus` object is through a configuration file. Examples of
configuration files are provided in the directory
[`Configurations`](https://github.com/nasa/daidalus/blob/master/Configurations/). These  configurations and programatic methods to achieve them are 
explained in the Section
[Pre-Defined Configurations](#pre-defined-configurations).

As seen in previous examples, the method call
```java
daa.loadFromFile(filename);
```
loads a configuration file, whose name is indicated by 
`filename`, into the `Daidalus` object `daa`.
Generally, a configuration file set values to all configurable parameters. However,
a configuration file may only provide values to the parameters that change with respect
to the current configuration in `daa`.  At any time, the current configurations can be written
into a file using the method call
```java
daa.saveToFile(filename);
```

The methods
`loadFromFile` and `saveToFile` of the class `Daidalus` return a boolean value. The value
`false` indicates that an input/output error has occurred, e.g., a file
cannot be read because it does not exist or a file cannot be written because
of insufficient permissions.

## Providing Wind Information
If available, a wind vector can be provided to a `Daidalus` object
`daa` using the method call
```java
daa.setWindVelocityTo(wind_to);
```

or, alternatively,
```java
daa.setWindVelocityFrom(wind_from);
```

where `wind_to` and `wind_from` are `Velocity` objects. The vector `wind_to` specifies the clockwise true north direction the wind blows. The vector `wind_from` specifies the  clockwise  true north direction of the wind source from the point of view of the ownship. The wind vector is applied to current and future aircraft states (ownship and traffic) until another wind vector is set.

The method call `daa.setNoWind()` disables wind computations for current and future aircraft states (ownship and traffic) until a wind vector is configured.

## Adding Aircraft States
A `Daidalus` object `daa` maintains the ownship state and a list of traffic aircraft states at a
given time of applicability, which is the time of the ownship state.
Aircraft identifiers are assumed to be unique within a `daa`
object. The order in which traffic aircraft are added is
relevant. Indeed, several `Daidalus` methods use the index of an
aircraft in the list of aircraft as a reference to the aircraft. The
index `0` is reserved for the ownship. It should be noted that
aircraft indices may change from time-step to time-step. 
The following methods are provided by the class 
`Daidalus`. 

* `int aircraftIndex(String id)`: Returns the index of the aircraft
identified by the string value of `id`.
The returned value is negative if the list of aircraft does not
include an aircraft identified by the string value of `id`.
* `int numberOfAircraft()`: Returns the number of aircraft in the list
of aircraft, including the ownship.
* `int lastTrafficIndex()`: Returns the index of the last
aircraft added to the list of aircraft.
* `double getCurrentTime()`: Returns the time of applicability in seconds.

### Adding Ownship State

The ownship state
can be added into a `Daidalus` object `daa`  using the method call
```java
daa.setOwnshipState(ido,so,vo,to);
```
where `ido` is the ownship identifier (string), `so` is a
`Position` object that indicates ownship position, `vo` is a
`Velocity` object that indicates ownship velocity, and `to` is an absolute time
stamp in seconds of the ownship state, i.e., the time of applicability. Setting the ownship state into
a `daa` object clear the list of traffic aircraft states. Thus, for a given time of
applicability, the ownship state has to be added before any other
aircraft state.

### Adding Traffic State

Traffic states can be added into `daa` using the method call
```java
aci_idx = daa.addTrafficState(idi,si,vi);
```
where `idi`, `si`, and `vi` are the traffic identifier, position, and
velocity, respectively.  Traffic states do not require a time stamp since it is
assumed to be the same the ownship's. If a time stamp is 
provided, e.g.,
```java
daa.addTrafficState(idi,si,vi,ti);
```
the position of the traffic aircraft is linearly projected (forwards or
backwards in time) from `ti` to `to`, the time stamp of the ownship, so that
all traffic states are synchronized in time with the ownship.
The returned value `aci_idx` is the index of an aircraft `idi` after
it has been added
to the list
of aircraft. If the list already has a traffic aircraft with the
identifier `idi`, the new state replaces the old state. The returned
value is negative when `idi` is the ownship identifier, or when the
aircraft is outside the configured `distance_filter` or
`altitude_filter` (see [Bands Parameters](#bands-parameters)). In
that case, the aircraft is not added.

### Adding Sensor Uncertainty
If a SUM configuration is enabled and sensor uncertainties for the
ownship/traffic aircraft are available, they can be set as follows.
```java
daa.setHorizontalPositionUncertainty(ac_idx, s_EW, s_NS, s_EN, xy_units);
daa.setVerticalPositionUncertainty(ac_idx, sz, z_units);
daa.setHorizontalVelocityUncertainty(ac_idx, v_EW, v_NS, v_EN, vxy_units);
daa.setVerticalSpeedUncertainty(ac_idx, vz, vz_units);
```
where
* `ac_idx` is the index of the aircraft related to the
  uncertainties. The index `0` represents the ownship.
* `s_EW`, `s_NS` are the East-West and North-South
standard deviations of the horizontal position in `xy_units` [units](#units).
`s_EN` is the signed East-North co-standard deviation, i.e., sign(c)·sqrt(|c|),
where c is the covariance of the East and North components.
* `sz` is the altitude uncertainty in `z_units` [units](#units).
* `v_EW`, `v_NS` are the East-West and North-South
standard deviations of the horizontal velocity in `vxy_units`
[units](#units). `v_EN` is the signed East-North co-standard
deviation of the horizontal velocity.
* `vz` is the vertical speed uncertainty in `vz_units` [units](#units).

## Dealing with Asynchronous Inputs

The following figure illustrates a hypothetical situation where sensors for
different aircraft are providing information in an asynchronous way.

<p/>
<div align="center">
<img src="asynchronous-inputs.png" width="550" />
</div>
<p/>

In this case, synchrony can be introduced by having a process that
executes at a given frequency (e.g., 1hz). The execution of that
process is represented by the blue markers in the picture above. The time between two
consecutive executions of this process represents a time step (the gray
area on the time line in the figure). For example, during
the current time step, ownship information is received at time t<sub>own</sub>, state
information for traffic aircraft A is received at time t<sub>A</sub> and for
traffic aircraft C at time t<sub>C</sub>. In this example, there is a traffic
aircraft B, whose last state information was received at time t<sub>B</sub>, but
no information was not received during the current time step.
At the end of the current time step, when the synchronous process executes, the following can be done:

```java
daa.setOwnshipState(own,...,t_own);
daa.addTrafficState(A,...,t_A); 
daa.addTrafficState(C,...,t_C); 
```
DAIDALUS will project forwards the state of A (t<sub>own</sub> -
t<sub>A</sub>) seconds and the state of C (t<sub>C</sub> - t<sub>own</sub>)
to synchronize with ownship time, the time of applicability of the
current time step. The synchronous process could just ignore aircraft
B for the current time step. However, if B is still relevant, but the
frequency of its sensor works at a slower rate, the synchronous
process could provide the old state information and DAIDALUS will project that state information forward
(t<sub>own</sub>-t<sub>B</sub>) seconds, e.g., 

```java
daa.addTrafficState(B,...,t_B); 
```

For this schema to work, the host application is responsible for
queueing the state information that is received during a time step and
to provide this information to DAIDALUS as needed. As explained
before, DAIDALUS does not keep aircraft state information from one
time-step to the next. Furthermore, this schema assumes that ownship
information is always available during a time step. If that is not
true, the synchronous process could either skip the current time step
or, alternatively, project the previous ownship information to current
time. DAIDALUS utility code provides functions to project aircraft
states forward and backward in time.

# DAIDALUS Outputs
The class `Daidalus` is the main interface to the core DAA capabilities provided by
DAIDALUS: detection, alerting, and maneuver guidance. As in previous
example, the following examples assume that `daa`  is an object of type `Daidalus`.
These outputs depend on the configuration of the `daa` object and in particular the configuration of the alerting logic. An important element of this configuration is the *corrective volume*, which is defined by a set of distance and time thresholds. Most of the detection and maneuver guidance functionality in DAIDALUS are computed with  respect to
this volume.

## Detection Logic
The time, in seconds, to violation of the corrective volume between
the ownship and the traffic aircraft at index `ac_idx` can be computed as
follows
```java
double t2v = daa.timeToCorrectiveVolume(ac_idx);
```
If `t2v` is zero, the aircraft are in violation at current time. It
`t2v` is positive, it is the time to violation of the corrective volume
relative to ownship's time. 

The time returned by `timeToCorrectiveVolume` is positive infinity when the
aircraft are not in conflict within the lookahead time. It returns
the Not-A-Number (NaN) value when `ac_idx` is not a valid aircraft index.

## Alerting Logic
The alert level between the ownship and the traffic aircraft at
index `ac_idx` can be computed as follows
```java
int alert_level = daa.alertLevel(ac_idx);
```

The value of `alert_level` is negative when `ac_idx` is not a valid
aircraft index in `daa`. If `alert_level` is zero, no alert is issued
for the ownship and the traffic aircraft at index `ac_idx` at
time of applicability. Otherwise, `alert_level` is a positive
numerical value that indicates an alert level, which for DO-365A
configurations is defined as follows.

| `alert_level` | DO-365A Alert Level |
| -- | -- |
| `1` | Preventive |
| `2` | Corrective |
| `3` | Warning |

The following method, in the class `Daidalus`,
```java
ConflictData violationOfAlertThresholds(int ac_idx, int alert_level);
```
computes the time interval of
violation, with respect to aircraft at index `ac_idx`, to the volume defined by `alert_level`. 
It returns an object of type `ConflictData`, which
provides, among others, the following functions.
* `boolean conflict()`: Returns `true` if the time interval is
  non-empty and `false` otherwise.
* `double getTimeIn()`: When the time interval is non-empty, returns
time to first loss relative to ownship's time.
* `double getTimeOut()`: When the time interval is non-empty, returns
time to last loss relative to ownship's time.

The following code uses these functions to print for each traffic
aircraft alert level, the predicted time to violation of the corrective volume, and
for each alert level the time to loss of the corresponding alert thresholds.

```java
 for (int ac_idx=1; ac_idx <= daa.lastTrafficIndex(); ++ac_idx) {
	TrafficState intruder = daa.getAircraftStateAt(ac_idx);
	int alert = daa.alertLevel(ac_idx);
	if (alert > 0) {
		System.out.println("Alert Level "+alert+" with "+intruder.getId());
	}
	double t2los = daa.timeToCorrectiveVolume(ac_idx);
	if (Double.isFinite(t2los)) {
		System.out.println("Predicted Time to Violation of Corrective Volume with "
		+intruder.getId()+": "+f.Fm2(t2los)+" [s]");
	}
 	for (int alert_level=1;alert_level <= daa.mostSevereAlertLevel(ac_idx);++alert_level) {
		ConflictData det = daa.violationOfAlertThresholds(ac_idx, alert_level);
		if (det.conflict()) {
			System.out.println("Predicted Time to Violation of Alert Thresholds at Level "
			+alert_level+" with "+intruder.getId()+": "+f.Fm2(det.getTimeIn())+" [s]");
	    }	
	}
}
```
		
The `Daidalus` object `daa` can be configured to an arbitrary number
of alert levels and the [alert logic](#alerters) is highly configurable.

## Maneuver Guidance Logic
DAIDALUS provides suggestive maneuver guidance in the form of ranges of ownship
maneuvers called *bands*.
Four independent dimensions of bands are computed by DAIDALUS:
1. Horizontal Direction: ranges of track or heading maneuvers, depending on configuration
   of wind vector.
1. Horizontal Speed: ranges of ground speed or airspeed maneuvers, depending on configuration
   of wind vector.
1. Vertical Speed: ranges of vertical speed maneuvers.
1. Altitude: ranges of altitude maneuvers.

In each dimension, bands are represented by an ordered list of
intervals that are disjoint except at the boundaries.
These intervals completely partition a range of values from a configurable minimum
value to a configurable maximum value. Each interval is associated
with a `BandsRegion`, which is defined as an enumerated type
consisting of the following values.

* `NONE`: Maneuvers indicated by intervals of this type are conflict free.
* `FAR`: This type of intervals is not configured in DO-365A
  configurations. However, it could be configured to indicate
  maneuvers that lead to a preventive alert.
* `MID`: The maneuvers indicated by intervals of this type lead to a corrective
alert.
* ` NEAR`: The maneuvers indicated by intervals of this type lead to a warning
alert.
* ` RECOVERY`: The maneuvers indicated by intervals of this type regain
well-clear status in a timely manner and without violating
configurable separation minima. By definition of the maneuver guidance logic, intervals of type
`RECOVERY` are computed only when there are no intervals of type
`NONE`. 
*  `UNKNOWN`: This type of intervals signals an unexpected result, i.e., values that are outside the configured minimum/maximum values.

 Ownship performance limits and other [parameters](#configurable-parameters) that govern the
 maneuver guidance logic can be configured  in the `Daidalus` object. 

### Horizontal Direction Bands
The computation of horizontal direction bands (track or, when [wind
information is provided](#providing-wind-information), heading maneuvers)
uses either turn rate or bank angle, which are provided by [configuration](#kinematic-parameters). If both the turn rate
and the bank angle are zero, horizontal direction bands are computed assuming
instantaneous maneuvers.  The following loop iterates the list of
intervals in the horizontal direction bands and for each interval gets its upper and
lower bounds and its type.
```java
  for (int i = 0; i < daa.horizontalDirectionBandsLength(); ++i ) {  
    Interval iv = daa.horizontalDirectionIntervalAt(i,"deg"); //i-th interval in degrees
    double lower_trk = iv.low; //[deg]
    double upper_trk = iv.up;  //[deg]
    BandsRegion regionType = daa.horizontalDirectionRegionAt(i);
	...
  } 
```

### Horizontal Speed Bands
The computation of horizontal speed bands (ground speed or, when  [wind
information is provided](#providing-wind-information), air speed maneuvers) uses horizontal acceleration, which is provided by [configuration](#kinematic-parameters). If this
acceleration is zero, horizontal speed bands are computed
assuming instantaneous maneuvers.  The following loop iterates the list of
intervals in the horizontal speed  bands and for each interval gets its upper and
lower bounds and its type.
```java
  for (int i = 0; i < daa.horizontalSpeedBandsLength(); ++i ) {  
    Interval iv = daa.horizontalSpeedIntervalAt(i,"knot"); //i-th interval in knots
    double lower_hs = iv.low; //[knot]
    double upper_hs = iv.up;  //[knot]
    BandsRegion regionType = daa.horizontalSpeedRegionAt(i);
    ... 
  } 
```

### Vertical Speed Bands
The computation of vertical speed bands uses vertical acceleration, which is provided by [configuration](#kinematic-parameters). If this
acceleration is zero, vertical speed bands are computed
assuming instantaneous maneuvers.  The following loop iterates the list of
intervals in the vertical speed  bands and for each interval gets its upper and
lower bounds and its type.
```java
  for (int i = 0; i < daa.verticalSpeedBandsLength(); i++ ) {  
    Interval iv = daa.verticalSpeedIntervalAt(i,"fpm"); //i-th interval in fpm
    double lower_vs = iv.low; //[fpm]
    double upper_vs = iv.up;  //[fpm]
    BandsRegion regionType = daa.verticalSpeedRegionAt(i);
    ... 
  } 
```

### Altitude Bands
The computation of altitude bands uses vertical acceleration and
vertical rate, which are provided by [configuration](#kinematic-parameters). If either the vertical acceleration or the vertical
rate is zero, altitude bands are computed
assuming instantaneous maneuvers.  The following loop iterates the list of
intervals in the altitude bands and for each interval gets its upper and
lower bounds and its type.

```java
  for (int i = 0; i < daa.altitudeBandsLength(); i++ ) {  
    Interval iv = daa.altitudeIntervalAt(i,"ft"); //i-th interval in ft
    double lower_alt = iv.low; //[ft]
    double upper_alt = iv.up;  //[ft]
    BandsRegion regionType = daa.altitudeRegionAt(i);
    ... 
  } 
  ```

### Recovery Bands Information
When a loss of a the corrective volume cannot be avoided, the maneuver
guidance logic turns from maintaining well-clear into regaining
well-clear. The method interfaces that provide bands do not change,
but the bands algorithms compute recovery bands instead of well-clear
bands. The types of regions that can be returned by the recovery bands
algorithms, depending on configuration, are `RECOVERY`, `FAR`, `MID`,
`NEAR`, and `UNKNOWN`.

The regain well-clear logic attempts to recover from well-clear by
maximizing a recovery volume and minimizing the time to recovery.  The
original size of the recovery volume is provided by configuration.
The size of the computed recovery volume and the time to recovery can
be accessed through the class `RecoveryInformation`. The code below
returns an object `RecoveryInformation` for each dimension of
suggestive maneuver guidance.

```
RecoveryInformation recovery_hdir = daa.horizontalDirectionRecoveryInformation();
RecoveryInformation recovery_hs = daa.horizontalSpeedRecoveryInformation();
RecoveryInformation recovery_vs = daa.verticalSpeedRecoveryInformation();
RecoveryInformation recovery_alt = daa.altitudeRecoveryInformation();
```

The following methods are available in the class
`RecoveryInformation`. Times and distance are returned in `u`
[units](#units). If units are not provided, the values are returned in
internal units, i.e., meters, seconds, etc.

* `boolean recoveryBandsComputed()`: Returns `true` if the recovery bands
algorithm, as opposed to well-clear bands algorithm, was used.
* `boolean recoveryBandsSaturated()`: Returns `true` if recovery bands
  saturate. This may happen if recovery bands are disabled or
  well-clear recovery is not possible according to the configuration parameters.
* `double timeToRecovery(String u)`: Returns upper bound to time to
  recover violation of corrective volume. 
* `double recoveryHorizontalDistance(String u)`: Returns lower bound
  to horizontal distance at time of closest approach during recovery  maneuver. 
* `double recoveryVerticalDistance(String u)`: Returns lower bound to
  vertical distance at time of closest approach during recovery
  maneuver.
* `int nFactor()`: Returns number of times the configured recovery volume was reduced in
  order to compute recovery maneuvers. The greater this number, the
  smaller the separation that can be maintained during recovery.

### Aircraft Contributing to Bands
Bands that are in the current path of the ownship are called 
conflict bands. Conflict bands simultaneously  appear for all type of
maneuvers, e.g., horizontal direction, horizontal speed, vertical
speed, and altitude. The list of identifiers of aircraft contributing to conflict
bands for a particular region can be obtained as follows.
```java
List<String> acs = new ArrayList<String>();
daa.conflictBandsAircraft(acs,region);
```
The list  of strings `acs` is passed by reference. The variable `region` has the type `BandsRegion` and is one of `FAR`, `MID`, or `NEAR`.

Bands that are not in the current path of the ownship are called 
peripheral bands. Peripheral bands are different for different type
of maneuvers. The list of aircraft contributing to each type of 
peripheral bands for a particular region can be obtained as follows:
```java
List<String> acs = new ArrayList<String>();
daa.peripheralHorizontalDirectionBandsAircraft(acs,region);
daa.peripheralHorizontalSpeedBandsAircraft(acs,region);
daa.peripheralVerticalSpeedBandsAircraft(acs,region);
daa.peripheralAltitudeBandsAircraft(acs,region);
```

### Directive Guidance
In addition to suggestive guidance, i.e., bands, DAIDALUS computes
directive guidance, e.g, velocity vectors that solve an impending
conflict or that recover from a loss of separation. These velocity
vectors are computed from the maneuver bands and, unless [persistence
logic](#hysteresis-logic) is enabled, they correspond to the maneuvers that are free of
conflict for the lookahead time and that are geometrically closest to
the current velocity of the ownship for the given dimension
(horizontal direction, horizontal speed, vertical speed, and altitude).

Directive guidance is provided by the following `Daidalus` methods.
* `double horizontalDirectionResolution(boolean dir, String u)`:
  Returns horizontal direction resolution maneuver for a given
  Boolean value `dir` and [unit](#units) `u`. When `dir` is `true`
  (resp. `false`),
 resolution maneuver is right (resp. left) relative to ownship
 horizontal direction. When a
  [wind vector is configured](#providing-wind-information) this method
  returns heading; otherwise, it returns track.
 * `double horizontalSpeedResolution(boolean dir, String u)`:
  Returns horizontal speed resolution maneuver for a given
  Boolean value  `dir` and [unit](#units) `u`. When `dir` is `true`
  (resp. `false`),
 resolution maneuver is up (resp. down) relative to ownship horizontal
  speed. When a
  [wind vector is configured](#providing-wind-information) this method
  returns airspeed; otherwise, it returns ground speed.
* `double verticalSpeedResolution(boolean dir, String u)`:
  Returns vertical speed resolution maneuver for a given
  Boolean value  `dir` and [unit](#units) `u`. When `dir` is `true`
  (resp. `false`),
 resolution maneuver is up (resp. down) relative to ownship vertical speed.
* `double altitudeResolution(boolean dir, String u)`:
  Returns altitude resolution maneuver for a given
  Boolean value  `dir` and [unit](#units) `u`. When `dir` is `true`
  (resp. `false`),
 resolution maneuver is up (resp. down) relative to ownship altitude.

The resolution maneuvers returned by these methods are conflict free
with respect to all aircraft at least until lookahead time. They
return the Not-A-Number (NaN) value
when the ownship is not in conflict and an infinite value (either
positive or negative infinite) if a resolution in the `dir` is not
available (for example, because of performance limits of the ownship).

DAIDALUS also computes a preferred resolution for each dimension that
can be used to provide a value to the `dir` parameter in the
methods above. For instance, the following code computes preferred
resolution maneuvers for horizontal direction in degrees, horizontal
speed in knots, vertical speed in feet per minute, and altitude in feet. 

```
double hdir_deg = daa.horizontalDirectionResolution(daa.preferredHorizontalDirectionRightOrLeft(),"deg"); 
double hs_knot = daa. horizontalSpeedResolution(daa.preferredHorizontalSpeedUpOrDown(),"knot"); 
double vs_fpm = daa. verticalSpeedResolution(daa.preferredVerticalSpeedUpOrDown(),"fpm");
double alt_ft = daa.altitudeResolution(daa.preferredAltitudeUpOrDown(),"ft");
```

## DAA Performance Metrics

Assuming `daa` is an object of type `Daidalus`,  the following methods
compute DAA performance metrics between ownship and aircraft
at index `ac_idx` in `u` [units](#units). These methods return the
Not-A-Number (NaN) value if `ac_idx` is not a valid index. If the
unit parameters are  not provided the returned values are in internal
units, i.e., meters, seconds, etc.

* `daa.currentHorizontalSeparation(ac_idx,u)`: Returns current
  horizontal separation.
* `daa.currentVerticalSeparation(ac_idx,u)`: Returns current
  vertical separation.
* `daa.horizontalClosureRate(ac_idx,u)`: Returns current
  horizontal closure rate. 
* `daa.verticalClosureRate(ac_idx,u)`: Returns current
  vertical closure rate.
* `daa.horizontalRelativeSpeed(ac_idx,u)`: Returns the norm of the
  current horizontal relative velocity.
* `daa.predictedHorizontalMissDistance(ac_idx,u)`: Returns predicted
  horizontal miss distance, within lookahead time.
* `daa.predictedVerticalMissDistance(ac_idx,u)`: Returns predicted
  vertical miss distance, within lookahead time. 
* `daa.timeToHorizontalClosestPointOfApproach(ac_idx,u)`: Returns time
to horizontal closest point of approach, relative to ownship time. The
returned time is 0 when aircraft are horizontally divergent or parallel.
* `daa.distanceAtHorizontalClosestPointOfApproach(ac_idx,u)`: Returns
distance at horizontal closest point of approach. The returned value
is current horizontal range when aircraft are diverging or parallel.
* `daa.timeToCoAltitude(ac_idx,u)`: Returns time to co-altitude. The
  returned time is negative if aircraft are diverging. Negative
  infinity is returned when vertical closure rate is zero.
* `daa.modifiedTau(ac_idx,DMOD,DMODu,u)`: Returns modified Tau with
  respect to a modified distance `DMOD` provided in `DMODu` [units](#units).

For each type of maneuver,
the following methods  return the last time to maneuver, relative to
current time, before a loss of the corrective volume cannot avoided according to
aircraft performance limits. These methods return Not-A-Number (NaN)
value if `ac_idx` is not a valid index. They return positive infinity
if the aircraft are not in conflict  and return negative infinity if
there is no time to maneuver.

* `daa.lastTimeToHorizontalDirectionManeuver(ac_idx,u)`
* `daa.lastTimeToHorizontalSpeedManeuver(ac_idx,u)`
* `daa.lastTimeToVerticalSpeedManeuver(ac_idx,u)`
* `daa.lastTimeToAltitudeManeuver(ac_idx,u)`

# Alerters

DAIDALUS v2 can hold several alerters at the same time, and it can use
a different alerter for each aircraft. The paper
[Sensor Uncertainty Mitigation and Dynamic Well Clear Volumes in DAIDALUS](#references)
(DASC 2018) calls this concept *dynamic well-clear volumes*. An
alerter is an alerting logic: it defines the alert levels and the
volumes that the alerting logic and the maneuver guidance logic use.

## Alert Levels and Detectors

An alert level, which is an object of the class `AlertThresholds`, has
four elements:
* A *detector*, that is, a volume that is defined by distance and time
  thresholds.
* An *alerting time*.
* An *early alerting time*, which is greater than or equal to the
  alerting time (see
  [Alerting Time and Early Alerting Time](#alerting-time-and-early-alerting-time)).
* A *region* of type `BandsRegion`, that is, `NONE`, `FAR`, `MID`, or
  `NEAR`, for the maneuver guidance logic.

An alerter, which is an object of the class `Alerter`, has an
identifier and a list of alert levels in increasing order of
severity. The first level is 1. The alert level of a traffic aircraft
is the most severe level whose detector predicts a violation within
the alerting time of that level. When no level predicts a violation,
the alert level is 0.

The region of a level connects the alerting logic with the
maneuver guidance logic. A band of region `FAR`, `MID`, or `NEAR`
indicates that the maneuvers in the band lead to a violation of the
volume of the level with that region, within the alerting time of that
level. The regions `FAR`, `MID`, and `NEAR` should be assigned to
levels of increasing severity. The region `NONE` can be assigned to
any level. A level with region `NONE` contributes to the alerting
logic, but not to the bands.

DAIDALUS provides the following detectors. The configuration keys of
each detector are given in parentheses.
* `WCV_TAUMOD` (`WCV_DTHR`, `WCV_ZTHR`, `WCV_TTHR`, `WCV_TCOA`):
  Well-clear volume with modified tau. DO-365 defines well clear with
  this detector.
* `WCV_TAUMOD_SUM`: `WCV_TAUMOD` with
  [sensor uncertainty mitigation](#sensor-uncertainty-mitigation).
* `WCV_TCPA` and `WCV_TEP` (`WCV_DTHR`, `WCV_ZTHR`, `WCV_TTHR`,
  `WCV_TCOA`): Well-clear volumes with time to closest point of
  approach and time to entry point, respectively.
* `CDCylinder` (`D`, `H`): Cylinder with horizontal distance `D` and
  vertical distance `H`.
* `TCAS3D` (`TCAS_*` tables): TCAS II Traffic Advisory (TA) or
  Resolution Advisory (RA) thresholds.

The following table lists the alerters that DO-365B defines. In Java,
these alerters are the static fields `Alerter.DWC_Phase_I`,
`Alerter.DWC_Phase_II`, and `Alerter.DWC_Non_Coop`. In C++, they are
the static functions `Alerter::DWC_Phase_I()`,
`Alerter::DWC_Phase_II()`, and `Alerter::DWC_Non_Coop()`. All
detectors are `WCV_TAUMOD` with `WCV_TCOA = 0 [s]`. The alerters
`DWC_Phase_I_SUM`, `DWC_Phase_II_SUM`, and `DWC_Non_Coop_SUM` use the
same thresholds with `WCV_TAUMOD_SUM` detectors and the alerting times
in the last column. The three levels of `DWC_Phase_II` have the same
detector and the same alerting times, because the standard defines one
alert level for terminal area operations. The alerter repeats it so
that all alerters have the same number of levels (see
[Recommendations](#recommendations)).

| Alerter | Level | Region | `WCV_DTHR` | `WCV_ZTHR` | `WCV_TTHR` | Alerting / early alerting time | With SUM |
| -- | -- | -- | -- | -- | -- | -- | -- |
| `DWC_Phase_I` | 1 (Preventive) | `NONE` | 0.66 NM | 700 ft | 35 s | 55 s / 75 s | 50 s / 75 s |
| | 2 (Corrective) | `MID` | 0.66 NM | 450 ft | 35 s | 55 s / 75 s | 50 s / 75 s |
| | 3 (Warning) | `NEAR` | 0.66 NM | 450 ft | 35 s | 25 s / 55 s | 25 s / 55 s |
| `DWC_Phase_II` | 1 (Preventive) | `NONE` | 1500 ft | 450 ft | 0 s | 45 s / 75 s | 40 s / 75 s |
| | 2 (Corrective) | `MID` | 1500 ft | 450 ft | 0 s | 45 s / 75 s | 40 s / 75 s |
| | 3 (Warning) | `NEAR` | 1500 ft | 450 ft | 0 s | 45 s / 75 s | 40 s / 75 s |
| `DWC_Non_Coop` | 1 (Preventive) | `NONE` | 2200 ft | 450 ft | 0 s | 55 s / 110 s | 50 s / 110 s |
| | 2 (Corrective) | `MID` | 2200 ft | 450 ft | 0 s | 55 s / 110 s | 50 s / 110 s |
| | 3 (Warning) | `NEAR` | 2200 ft | 450 ft | 0 s | 25 s / 90 s | 20 s / 90 s |

## Assigning Alerters to Aircraft

A `Daidalus` object keeps a list of alerters. The first alerter has the
index 1. The following methods of the class `Daidalus` manage this
list.
* `int addAlerter(Alerter alerter)`: Adds `alerter` to the list and
  returns its index. If the list already has an alerter with the same
  identifier, the new alerter replaces it.
* `void clearAlerters()`: Removes all alerters.
* `int numberOfAlerters()`: Returns the number of alerters.
* `Alerter getAlerterAt(int i)`: Returns the alerter at index `i`.
* `int getAlerterIndex(String id)`: Returns the index of the alerter
  with identifier `id`, or 0 if there is no such alerter.

Each aircraft state has an alerter index. When an aircraft state is
set or added, its alerter index is 1. The index 0 means no alerter.
The following methods change the alerter of the aircraft at index
`ac_idx`.
* `void setAlerter(int ac_idx, String id)`: Sets the alerter of the
  aircraft to the alerter with identifier `id`.
* `void setAlerterIndex(int ac_idx, int alerter_idx)`: Sets the alerter
  of the aircraft to the alerter at index `alerter_idx`.

Every call to `setOwnshipState` or `addTrafficState` sets the alerter
index of that aircraft to 1 again. Thus, if an aircraft uses another
alerter, set its alerter after its state is added, at each time
step. DAIDALUS does not decide which alerter applies to an aircraft,
except in the [DTA logic](#dta-logic). The host application makes this
decision.

The parameter `ownship_centric_alerting` selects how DAIDALUS uses
these indices.
* *Ownship-centric* alerting (`ownship_centric_alerting = true`): The
  alerter of the ownship is used for every traffic aircraft. For
  example, the ownship can use one alerter en route and another
  alerter in a terminal area.
* *Intruder-centric* alerting (`ownship_centric_alerting = false`): The
  alerter of each traffic aircraft is used for that aircraft. For
  example, large aircraft can use one alerter, and slow and light
  aircraft can use another alerter with smaller volumes.

The methods `setOwnshipCentricAlertingLogic()`,
`setIntruderCentricAlertingLogic()`, and `setAlertingLogic(boolean
ownship_centric)` set this parameter. The method
`alerterIndexBasedOnAlertingLogic(ac_idx)` returns the index of the
alerter that is used for the traffic aircraft at index `ac_idx`. The
default value of `ownship_centric_alerting` is `true`. The DO-365A and
DO-365B configurations use intruder-centric alerting.

## Alerting Time and Early Alerting Time

The alerting time of a level is the threshold to issue an alert at
that level. When a traffic aircraft had alert level *L* at the
previous time step, DAIDALUS uses the early alerting time of level *L*,
instead of its alerting time, to decide whether the aircraft keeps
level *L*. As a result, an alert does not stop only because the
predicted time to violation becomes greater than the alerting time,
for example, after the ownship maneuvers. DAIDALUS uses the same rule
to decide which aircraft contribute to conflict bands. This logic is
the *early alerting time logic* of DAIDALUS v2.

## Corrective Region

The global parameter `corrective_region` (one of `FAR`, `MID`, or
`NEAR`) applies to all alerters. In each alerter, the *corrective
level* is the first level whose region is `corrective_region`, and its
volume is the *corrective volume*. The method `timeToCorrectiveVolume`
uses the corrective volume (see [Detection Logic](#detection-logic)).
The maneuver guidance logic computes recovery bands when the bands of
this region saturate, that is, when no maneuver avoids the corrective
volume of some traffic aircraft (see
[Recovery Bands Information](#recovery-bands-information)). The
default value is `NEAR`. The DO-365A and DO-365B configurations use
`MID`.

## Configuring Alerters

In a configuration file, the parameter `alerters` lists the
identifiers of the alerters. The position of an identifier in the list
is the index of the alerter. The parameters of each alerter have the
identifier of the alerter as prefix. For example, the following lines
of
[`DO_365B_no_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365B_no_SUM.conf)
define the first level of the alerter `DWC_Phase_I`.

```
alerters = DWC_Phase_I,DWC_Phase_II,DWC_Non_Coop
DWC_Phase_I_alert_1_region = NONE
DWC_Phase_I_alert_1_alerting_time = 55.0 [s]
DWC_Phase_I_alert_1_early_alerting_time = 75.0 [s]
DWC_Phase_I_alert_1_detector = det_1
DWC_Phase_I_det_1_WCV_DTHR = 0.66 [nmi]
DWC_Phase_I_det_1_WCV_ZTHR = 700.0 [ft]
DWC_Phase_I_det_1_WCV_TTHR = 35.0 [s]
DWC_Phase_I_det_1_WCV_TCOA = 0.0 [s]
DWC_Phase_I_load_core_detection_det_1 = gov.nasa.larcfm.ACCoRD.WCV_TAUMOD
```

The key `load_core_detection_<det>` gives the class of the detector
`<det>`. The same class names are used in C++.

The following Java code adds an alerter with one level to a
`Daidalus` object `daa`, and assigns it to the traffic aircraft at
index `ac_idx`. The level uses a cylinder of 5 NM and 1000 ft, an
alerting time and an early alerting time of 180 s, and the region
`NEAR`.

```java
Alerter alerter = new Alerter("CD3D_5NM");
alerter.addLevel(new AlertThresholds(new CDCylinder(5,"NM",1000,"ft"),180,180,BandsRegion.NEAR));
daa.addAlerter(alerter);
daa.setAlerter(ac_idx,"CD3D_5NM");
```

The section [Recommendations](#recommendations) gives rules to
configure alerters.

# Sensor Uncertainty Mitigation

Sensor Uncertainty Mitigation (SUM) gives alerts and guidance that
consider the uncertainty of the aircraft states. In DAIDALUS v2, SUM is
a detector: `WCV_TAUMOD_SUM`. The paper
[Sensor Uncertainty Mitigation and Dynamic Well Clear Volumes in DAIDALUS](#references)
(DASC 2018), Section V, explains the mathematics of this detector.

The inputs of SUM are the standard deviations of the position and
velocity of each aircraft, including the ownship (see
[Adding Sensor Uncertainty](#adding-sensor-uncertainty)). For each pair
of ownship and traffic aircraft, the detector computes four error
bounds:
* a horizontal position error,
* a vertical position error,
* a horizontal velocity error, and
* a vertical velocity error.

Each bound is the sum of the bound of the ownship and the bound of the
traffic aircraft. The bound of one aircraft is a number of standard
deviations, that is, a z-score, multiplied by an uncertainty. For a
horizontal bound, the uncertainty is the square root of the largest
eigenvalue of the covariance matrix of the East and North components,
that is, the size of the error ellipse. For a vertical bound, the
uncertainty is the standard deviation of the vertical component. The
detector reports a violation when a violation of the `WCV_TAUMOD`
volume is possible for some position and velocity within these bounds.
When all four bounds are zero, `WCV_TAUMOD_SUM` gives the same results
as `WCV_TAUMOD`.

The vertical position bound uses `v_pos_z_score`, and the vertical
speed bound uses `v_vel_z_score`. In the paper
[Sensor Uncertainty Mitigation and Dynamic Well Clear Volumes in DAIDALUS](#references),
the formula for the vertical speed error uses `v_pos_z`. This is a
typo. DAIDALUS uses `v_vel_z_score`.

The z-score of the horizontal velocity changes with the distance
between the aircraft. A small velocity error can give large position
errors when it is projected over a long time. If the same z-score is
used at all distances, scenarios with large distances can dominate the
selection of the parameters. For that reason, the z-score of the
horizontal velocity is `h_vel_z_score_min` when the aircraft are far
apart and grows to `h_vel_z_score_max` when they come close. Let *r*
be the current horizontal distance between the aircraft minus the
horizontal position error, but not less than 0, and let *D* be
`h_vel_z_distance`. The z-score of the horizontal velocity is:
* `h_vel_z_score_min`, if *r* ≥ *D*,
* (1 − *r*/*D*) · `h_vel_z_score_max` + (*r*/*D*) · `h_vel_z_score_min`,
  if *r* < *D*.

The SUM parameters are listed in
[Sensor Uncertainty Mitigation Parameters](#sensor-uncertainty-mitigation-parameters).
They are global parameters. A `WCV_TAUMOD_SUM` detector can set its own
values with the same keys. These values override the global values for
that detector.

To use SUM, do these steps:
1. Configure alerters with `WCV_TAUMOD_SUM` detectors, for example with
   `set_DO_365B()` or with the configuration file
   [`DO_365B_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365B_SUM.conf).
1. Set the SUM parameters. The DO-365A and DO-365B configurations set
   them to the values in the
   [parameter table](#sensor-uncertainty-mitigation-parameters).
1. At each time step, set the uncertainties of each aircraft after its
   state is added. A new aircraft state has no uncertainty.

# Hysteresis Logic

The hysteresis logic uses previous outputs of DAIDALUS to reduce
jitter in alerts and guidance. DAIDALUS does not keep previous
aircraft states. When the hysteresis logic is enabled, DAIDALUS keeps
previous alert levels, bands, and preferred resolutions. The
hysteresis logic is enabled when `hysteresis_time` is greater than 0.

DAIDALUS clears the hysteresis information in the following cases:
* The time of the new ownship state is more than `hysteresis_time`
  after the time of the previous ownship state.
* The time of the new ownship state is before the time of the
  previous ownship state.
* The identifier of the new ownship is different from the identifier
  of the previous ownship.
* The configuration changes through methods such as `loadFromFile`,
  `set_DO_365A`, `set_DO_365B`, or `disableHysteresis`. The method
  `clearHysteresis()` also clears this information.

The hysteresis logic has three parts:
* **M of N logic** (`alerting_m`, `alerting_n`): The output is the
  highest value that occurs at least M times in the last N values,
  including the current one. A value counts as an occurrence of every
  lower value. The logic is applied to alert levels, to bands regions,
  and to the DTA status of each aircraft. It is enabled when 0 <
  `alerting_m` ≤ `alerting_n`.
* **Time-based persistence** (`persistence_time`): When the alert level
  of an aircraft goes down, DAIDALUS keeps the previous level until
  `persistence_time` has passed since that level first appeared. This
  logic is applied after the M of N logic. It is applied to alert
  levels. It is also applied to conflict bands when
  `bands_persistence` is `true`.
* **Value-based persistence** (`persistence_preferred_hdir`,
  `persistence_preferred_hs`, `persistence_preferred_vs`,
  `persistence_preferred_alt`): DAIDALUS keeps the previous preferred
  direction and the previous resolution of a dimension while they are
  still valid and one of these conditions is true:
  `persistence_time` has not passed since the direction was selected,
  or the new value differs from the previous value by less than the
  parameter of that dimension.

The method `disableHysteresis()` of the class `Daidalus` sets all
hysteresis parameters to 0. The method `clearHysteresis()` clears the
hysteresis information and keeps the parameters.

# DTA Logic

The DAA Terminal Area (DTA) logic switches an aircraft automatically
to a DTA alerter when the aircraft is in a terminal area. It also
gives special maneuver guidance when the alert is more severe than
corrective (DO-365A, Sections 2.2.4.3.6.2 and 2.2.4.4.2).

The DTA is a cylinder. Its center is at `dta_latitude` and
`dta_longitude`, its radius is `dta_radius`, and its height is
`dta_height`. The floor of the DTA is at altitude 0. An aircraft is
inside the DTA when its horizontal distance to the center is less than
or equal to `dta_radius` and its altitude is less than or equal to
`dta_height`. When aircraft states are given in Euclidean coordinates,
`dta_longitude` is the x coordinate and `dta_latitude` is the y
coordinate of the center. In that case, give both values in distance
units.

The DTA logic is active when `dta_logic` is not 0, `dta_alerter` is
not 0, and both `dta_radius` and `dta_height` are greater than 0. When
the DTA logic is active, DAIDALUS selects the alerter as follows:
* Ownship-centric alerting: If the ownship is inside the DTA, the
  alerter at index `dta_alerter` is used for every traffic aircraft.
* Intruder-centric alerting: If a traffic aircraft is inside the DTA,
  the alerter at index `dta_alerter` is used for that aircraft.

The [hysteresis logic](#hysteresis-logic) also applies to the inside or
outside status of each aircraft.

The special maneuver guidance starts when the DTA alerter is in use
and an aircraft contributes to conflict bands of a region more severe
than `corrective_region`, for example, `NEAR` when `corrective_region`
is `MID`. Then:
* Vertical speed bands and altitude bands do not give values below the
  current value of the ownship, that is, there is no downward guidance.
* If `dta_logic` is `-1`, horizontal direction bands saturate, that
  is, there is no horizontal direction guidance.

Use `dta_logic = 1` for departures: DAIDALUS keeps the horizontal
direction guidance. Use `dta_logic = -1` for landings: the horizontal
direction bands saturate. The slides [DAIDALUS v2](DAIDALUSv2.pdf)
give this use of the two values.

The following methods of the class `Daidalus` configure the DTA logic:
`enableDTALogicWithHorizontalDirRecovery()` (sets `dta_logic = 1`),
`enableDTALogicWithoutHorizontalDirRecovery()` (sets `dta_logic =
-1`), `disableDTALogic()` (sets `dta_logic = 0`), `setDTALatitude`,
`setDTALongitude`, `setDTARadius`, `setDTAHeight`, and
`setDTAAlerter`. The method `isActiveDTALogic()` returns `true` when
the DTA alerter is in use at the current time. The method
`isActiveDTASpecialManeuverGuidance()` returns `true` when the special
maneuver guidance is active.

The DO-365A and DO-365B configurations set `dta_radius = 4.2 [nmi]`,
`dta_height = 2000 [ft]`, and `dta_alerter = 2` (the Phase II
alerter), but they set `dta_logic = 0`. Thus, to use the DTA logic
with these configurations, enable it and set the center of the DTA.

# Configurable Parameters

DAIDALUS DAA capabilities can be configured either programmatically, i.e.,  using getter/setter methods in the class `Daidalus` or
via a configuration file, using the method `loadFromFile` in the class `Daidalus`.

In the following tables, the column "Default" gives the value in a new
`Daidalus` object. The files in the directory
[`Configurations`](https://github.com/nasa/daidalus/tree/master/Configurations)
give the values of other configurations. DAIDALUS also accepts the
parameter names of earlier versions, which are given in parentheses
in the first column.

## Bands Parameters

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default |
| -- | -- | -- | -- |
| `lookahead_time` | `get/setLookaheadTime` | Time horizon of all DAIDALUS functions (Time) | 180 s |
| `distance_filter` | `get/setDistanceFilter` | Traffic aircraft farther than this horizontal distance from the ownship are not added. Zero means no filter (Distance) | 0 NM |
| `altitude_filter` | `get/setAltitudeFilter` | Traffic aircraft farther than this vertical distance from the ownship are not added. Zero means no filter (Distance) | 0 ft |
| `left_hdir` (`left_trk`) | `get/setLeftHorizontalDirection` | Relative maximum horizontal direction maneuver to the left of current ownship direction (Angle) | 180 deg |
| `right_hdir` (`right_trk`) | `get/setRightHorizontalDirection` | Relative maximum horizontal direction maneuver to the right of current ownship direction (Angle)| 180 deg |
| `min_hs` (`min_gs`) | `get/setMinHorizontalSpeed` |Absolute minimum horizontal speed maneuver  (Speed)| 10 knot |
| `max_hs` (`max_gs`) | `get/setMaxHorizontalSpeed` |Absolute maximum horizontal speed maneuver (Speed) | 700 knot |
| `min_vs` | `get/setMinVerticalSpeed` | Absolute minimum vertical speed maneuver (Speed)| -6000 fpm |
| `max_vs` | `get/setMaxVerticalSpeed` | Absolute maximum vertical speed maneuver (Speed)| 6000 fpm |
| `min_alt` | `get/setMinAltitude` | Absolute minimum altitude maneuver (Altitude)| 100 ft |
| `max_alt` | `get/setMaxAltitude` | Absolute maximum altitude maneuver (Altitude) | 50000 ft |

## Relative Bands Parameters

These parameters compute bands relative to the current value *v* of
the ownship. Let *b* be the `below` value and *a* be the `above` value
of a dimension. If *b* ≥ 0 and *a* ≥ 0, the range of the bands is
[*v* − *b*, *v* + *a*]. If *b* < 0 and *a* ≥ 0, the range is
[minimum, *v* + *a*]. If *b* ≥ 0 and *a* < 0, the range is
[*v* − *b*, maximum]. If *b* = 0 and *a* = 0, the range is
[minimum, maximum], that is, the bands are not relative.

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default |
| -- | -- | -- | -- |
| `below_relative_hs` | `get/setBelowRelativeHorizontalSpeed` | Horizontal speed below the current value (Speed) | 0 knot |
| `above_relative_hs` | `get/setAboveRelativeHorizontalSpeed` | Horizontal speed above the current value (Speed) | 0 knot |
| `below_relative_vs` | `get/setBelowRelativeVerticalSpeed` | Vertical speed below the current value (Speed) | 0 fpm |
| `above_relative_vs` | `get/setAboveRelativeVerticalSpeed` | Vertical speed above the current value (Speed) | 0 fpm |
| `below_relative_alt` | `get/setBelowRelativeAltitude` | Altitude below the current value (Altitude) | 0 ft |
| `above_relative_alt` | `get/setAboveRelativeAltitude` | Altitude above the current value (Altitude) | 0 ft |

## Kinematic Parameters

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default |
| -- | -- | -- | -- |
| `step_hdir` (`trk_step`) | `get/setHorizontalDirectionStep` | Granularity of horizontal direction maneuvers (Angle)| 1 deg |
| `step_hs` (`gs_step`) | `get/setHorizontalSpeedStep` | Granularity of horizontal speed maneuvers (Speed)| 5 knot |
| `step_vs` (`vs_step`) | `get/setVerticalSpeedStep` | Granularity of vertical speed maneuvers (Speed)| 100 fpm |
| `step_alt` (`alt_step`) | `get/setAltitudeStep` | Granularity of altitude maneuvers (Altitude)| 100 ft |
| `horizontal_accel` | `get/setHorizontalAcceleration` | Horizontal acceleration used in the computation of horizontal speed maneuvers (Acceleration)| 2 m/s<sup>2</sup> |
| `vertical_accel` | `get/setVerticalAcceleration` | Vertical acceleration used in the computation of vertical speed and altitude maneuvers (Acceleration)| 0.25 G |
| `turn_rate` | `get/setTurnRate` | Turn rate used in the computation of horizontal direction maneuvers (Angle/Time)| 3 deg/s |
| `bank_angle` | `get/setBankAngle` | Bank angle used in the computation of horizontal direction maneuvers (Angle)| 0 deg |
| `vertical_rate` | `get/setVerticalRate` | Vertical rate used in the computation of altitude maneuvers (Speed)| 500 fpm |

The method `setKinematicBands(type)` sets `turn_rate` to 3 deg/s when
`type` is `true` and to 1.5 deg/s when `type` is `false`. It also sets
`horizontal_accel`, `vertical_accel`, and `vertical_rate` to the
default values above.

## Recovery Bands Parameters

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default |
| -- | -- | -- | -- |
| `min_horizontal_recovery` | `get/setMinHorizontalRecovery` | Minimum horizontal separation used in the computation of recovery maneuvers (Distance)| 0 NM |
| `min_vertical_recovery` | `get/setMinVerticalRecovery` | Minimum vertical separation used in the computation of recovery maneuvers (Distance)| 0 ft |
| `recovery_hdir` (`recovery_trk`) | `isEnabledRecoveryHorizontalDirectionBands/setRecoveryHorizontalDirectionBands` | Enable computation of horizontal direction recovery maneuvers (Boolean)| `true` |
| `recovery_hs` (`recovery_gs`) | `isEnabledRecoveryHorizontalSpeedBands/setRecoveryHorizontalSpeedBands` | Enable computation of horizontal speed recovery maneuvers (Boolean)| `true` |
| `recovery_vs` | `isEnabledRecoveryVerticalSpeedBands/setRecoveryVerticalSpeedBands` | Enable computation of vertical speed recovery maneuvers (Boolean)| `true` |
| `recovery_alt` | `isEnabledRecoveryAltitudeBands/setRecoveryAltitudeBands` | Enable computation of altitude recovery maneuvers (Boolean)| `true` |

## Collision Avoidance Bands Parameters

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default |
| -- | -- | -- | -- |
| `ca_bands` | `isEnabledCollisionAvoidanceBands/setCollisionAvoidanceBands` | Enable computation of collision avoidance maneuvers (Boolean)| `false` |
| `ca_factor` | `get/setCollisionAvoidanceBandsFactor` | Factor to reduce min horizontal/vertical recovery separation when computing collision avoidance maneuvers (Scalar in [0,1))| 0.1 |
| `horizontal_nmac` | `get/setHorizontalNMAC` | Horizontal NMAC (Distance) | 500 ft |
| `vertical_nmac` | `get/setVerticalNMAC` | Vertical NMAC (Distance)| 100 ft |

## Horizontal Contour Parameters

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default |
| -- | -- | -- | -- |
| `contour_thr` | `get/setHorizontalContourThreshold` | Threshold relative to ownship horizontal direction for the computation of horizontal contours, a.k.a. "blobs" (Angle) | 180 deg |

## Alerting Logic Parameters

The section [Alerters](#alerters) explains these parameters.

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default |
| -- | -- | -- | -- |
| `alerters` | `addAlerter`, `clearAlerters`, `getAlerterAt` | List of alerter identifiers. Each alerter has its own parameters (see [Configuring Alerters](#configuring-alerters)) (List of strings) | none |
| `ownship_centric_alerting` | `isAlertingLogicOwnshipCentric/setAlertingLogic` | If `true`, the alerter of the ownship is used for all traffic aircraft. If `false`, the alerter of each traffic aircraft is used (Boolean) | `true` |
| `corrective_region` | `get/setCorrectiveRegion` | Region that defines the corrective level of every alerter (`FAR`, `MID`, or `NEAR`) | `NEAR` |
| `bands_add_time_to_maneuver` | `isEnabledBandsAddTimeToManeuver/setBandsAddTimeToManeuver` | If `true`, the time to maneuver is considered against the alerting time when peripheral bands are computed. This was the behavior of v1 and v2.0.1 (Boolean) | `false` |

## Hysteresis Parameters

The section [Hysteresis Logic](#hysteresis-logic) explains these
parameters.

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default |
| -- | -- | -- | -- |
| `recovery_stability_time` | `get/setRecoveryStabilityTime` | Time delay to stabilize recovery maneuvers (Time) | 3 s |
| `hysteresis_time` (`resolution_hysteresis_time`) | `get/setHysteresisTime` | Hysteresis logic is enabled when this value is greater than 0. Previous outputs older than this time are cleared (Time) | 0 s |
| `persistence_time` | `get/setPersistenceTime` | Time that an alert level, and a conflict band when `bands_persistence` is `true`, persists after it first appears (Time) | 0 s |
| `bands_persistence` | `isEnabledBandsPersistence/setBandsPersistence` | Enable time-based persistence of conflict bands (Boolean) | `false` |
| `persistence_preferred_hdir` (`max_delta_resolution_hdir`) | `get/setPersistencePreferredHorizontalDirectionResolution` | Persistence of the preferred horizontal direction resolution (Angle) | 0 deg |
| `persistence_preferred_hs` (`max_delta_resolution_hs`) | `get/setPersistencePreferredHorizontalSpeedResolution` | Persistence of the preferred horizontal speed resolution (Speed) | 0 knot |
| `persistence_preferred_vs` (`max_delta_resolution_vs`) | `get/setPersistencePreferredVerticalSpeedResolution` | Persistence of the preferred vertical speed resolution (Speed) | 0 fpm |
| `persistence_preferred_alt` (`max_delta_resolution_alt`) | `get/setPersistencePreferredAltitudeResolution` | Persistence of the preferred altitude resolution (Altitude) | 0 ft |
| `alerting_m` | `getAlertingParameterM/setAlertingMofN` | Parameter M of the M of N logic (Integer) | 0 |
| `alerting_n` | `getAlertingParameterN/setAlertingMofN` | Parameter N of the M of N logic (Integer) | 0 |

The DO-365A and DO-365B configurations set `hysteresis_time = 5 [s]`,
`persistence_time = 4 [s]`, `bands_persistence = true`,
`persistence_preferred_hdir = 15 [deg]`, `persistence_preferred_hs =
100 [knot]`, `persistence_preferred_vs = 250 [fpm]`,
`persistence_preferred_alt = 250 [ft]`, `alerting_m = 2`, and
`alerting_n = 4`.

## Sensor Uncertainty Mitigation Parameters

The section [Sensor Uncertainty Mitigation](#sensor-uncertainty-mitigation)
explains these parameters. The z-scores have no units. The column
"DO-365A/B" gives the values in the DO-365A and DO-365B
configurations.

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default | DO-365A/B |
| -- | -- | -- | -- | -- |
| `h_pos_z_score` | `get/setHorizontalPositionZScore` | Number of standard deviations of the horizontal position (Scalar) | 0 | 1.5 |
| `h_vel_z_score_min` | `get/setHorizontalVelocityZScoreMin` | Number of standard deviations of the horizontal velocity when the aircraft are far apart (Scalar) | 0 | 0.5 |
| `h_vel_z_score_max` | `get/setHorizontalVelocityZScoreMax` | Number of standard deviations of the horizontal velocity when the aircraft are close together (Scalar) | 0 | 1.0 |
| `h_vel_z_distance` | `get/setHorizontalVelocityZDistance` | Distance at which the z-score of the horizontal velocity starts to change from `h_vel_z_score_min` to `h_vel_z_score_max` (Distance) | 0 NM | 5 NM |
| `v_pos_z_score` | `get/setVerticalPositionZScore` | Number of standard deviations of the vertical position (Scalar) | 0 | 0.75 |
| `v_vel_z_score` | `get/setVerticalSpeedZScore` | Number of standard deviations of the vertical speed (Scalar) | 0 | 1.5 |

## DAA Terminal Area (DTA) Parameters

The section [DTA Logic](#dta-logic) explains these parameters.

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default |
| -- | -- | -- | -- |
| `dta_logic` | `enableDTALogicWithHorizontalDirRecovery`, `enableDTALogicWithoutHorizontalDirRecovery`, `disableDTALogic` | 0: DTA logic disabled. 1: DTA logic enabled, horizontal direction guidance kept (for departures). -1: DTA logic enabled, horizontal direction bands saturate (for landings) (Integer) | 0 |
| `dta_latitude` | `getDTAPosition/setDTALatitude` | Latitude of the center of the DTA, or y coordinate in Euclidean coordinates (Angle or Distance) | 0 deg |
| `dta_longitude` | `getDTAPosition/setDTALongitude` | Longitude of the center of the DTA, or x coordinate in Euclidean coordinates (Angle or Distance) | 0 deg |
| `dta_radius` | `get/setDTARadius` | Radius of the DTA (Distance) | 0 NM |
| `dta_height` | `get/setDTAHeight` | Height of the DTA (Altitude) | 0 ft |
| `dta_alerter` | `get/setDTAAlerter` | Index of the alerter that is used inside the DTA (Integer) | 0 |

## Low Airspeed Parameters

These parameters change the computation of horizontal direction bands
when the airspeed of the ownship is less than `airspeed_thr`. In that
case, the horizontal direction bands are computed with a horizontal
speed of `airspeed_thr`. The [hysteresis logic](#hysteresis-logic) also
applies to the decision whether the airspeed is below the threshold.

| Configuration Parameter | Programatic Getter/Setter | Description (Type) | Default |
| -- | -- | -- | -- |
| `airspeed_thr` (`min_airspeed`) | `get/setAirspeedThreshold` | Airspeed threshold (Speed) | 0 knot |
| `hdir_bands_below_as_thr` (`hdir_bands_below_min_as`) | `get/setHorizontalDirBandsBelowAirspeedThr` | Horizontal direction bands when the airspeed is below `airspeed_thr`. 0: Special logic disabled. 1: Instantaneous bands. -1: Kinematic bands (Integer) | 0 |

## Considerations

The following restrictions apply to these parameters.
* `lookahead_time` is positive.
* `distance_filter` and `altitude_filter` are non-negative.
* `left_hdir` and `right_hdir` are non-negative and less than or
  equal to 180 degrees.
* `min_hs` is non-negative and strictly less than `max_hs`.
* `min_vs` is strictly less than `max_vs`. Typically, `min_vs` is negative and
`max_vs` is positive.
* `min_alt` is non-negative and strictly less than `max_alt`.
* `step_hdir`, `step_hs`, `step_vs`, and `step_alt` are strictly
positive small values. `step_hdir` is less than 180 degrees.
*  `horizontal_accel` is non-negative. If zero, horizontal speed maneuvers are computed
   assuming instantaneous speed changes.
*  `vertical_accel` is non-negative. If zero, vertical speed and
   altitude maneuvers are computed assuming instantaneous changes.
* `turn_rate` and `bank_angle` are non-negative, but only one
  of them can be non-zero. The setter of one of them sets the other
  one to zero. If both are zero, horizontal direction
  maneuvers are computed assuming instantaneous direction changes.
* `vertical_rate` is non-negative. If zero, altitude maneuvers are
computed assuming instantaneous altitude changes.
* `recovery_stability_time` is a small non-negative value.
* `min_horizontal_recovery` and `min_vertical_recovery` are
  non-negative. If `min_horizontal_recovery` is zero, DAIDALUS uses
  the horizontal miss distance of the TCAS II RA thresholds at the
  altitude of the ownship. If `min_vertical_recovery` is zero, DAIDALUS
  uses the vertical threshold of the TCAS II RA thresholds at the
  altitude of the ownship.
* `ca_factor` is a non-negative number less than 1. When computing
  collision avoidance maneuvers, the volume defined by
  `min_horizontal_recovery` and `min_vertical_recovery` is iteratively
  reduced by this factor until either a recovery maneuver that avoid this
  volume is found or the NMAC volume (as defined by `horizontal_nmac`
  and `vertical_nmac`) is reached. In the later case, no recovery
  maneuver exists and recovery bands saturate. 
* `contour_thr` is a non-negative angle less than or equal to 180
degrees.  This threshold limits the search of contours relative to
the ownship current direction.  If zero, only contours that are in the current ownship
trajectory are computed. If 180, all contours are
computed. 
* `hysteresis_time` and `persistence_time` are non-negative.
* `alerting_m` and `alerting_n` are non-negative. The M of N logic is
  enabled when 0 < `alerting_m` ≤ `alerting_n`.
* `corrective_region` is `FAR`, `MID`, or `NEAR`.

When appropriate, explicit units can be provided when configuring these parameters
either using a file or programmatically.  For example,  in a configuration file,
units can be provided as follows:
```java
max_hs = 700.0 [knot]
```
The following configuration can also be achieved using the method
```java
daa.setMaxHorizontalSpeed(700.0,"knot");
```
If no units are provided, internal units are assumed, i.e., meters for
distance, seconds for time, radians for angles, and so on.

## Recommendations

The following rules give a consistent configuration. DAIDALUS does not
check them.
1. In each alert level, `lookahead_time` ≥ `early_alerting_time` ≥
   `alerting_time`. DAIDALUS predicts violations only up to
   `lookahead_time`. Thus, a longer alerting time has no effect.
1. All alerters have the same number of alert levels. When a standard
   defines fewer levels for one alerter, repeat the configuration of a
   level so that the alerter has the same number of levels as the
   others. For example, DO-365A and DO-365B define three alert levels
   (preventive, corrective, and warning) for en-route operations
   (Phase I), but one alert level for terminal area operations
   (Phase II). Thus, `DWC_Phase_II` repeats the same detector and the
   same alerting times in three levels, with the regions `NONE`, `MID`,
   and `NEAR`. For the same reason, all alerters of DO-365A and DO-365B
   have three levels.
1. In each alerter, the alert levels are given in order from the
   greatest volume to the smallest volume. Level 1 has the greatest
   volume, and the volume of each level includes the volumes of the
   levels with higher numbers. The alerting logic assumes that a
   violation of a level implies a violation of every level with a
   lower number.
1. In each alerter, one alert level has the region given by
   `corrective_region`. This level defines the corrective volume of
   the alerter.
1. For each alerter, find its smallest alert volume, that is, the
   volume of its most severe level. The recovery volume, which
   `min_horizontal_recovery` and `min_vertical_recovery` define, is
   the same as the greatest of these smallest volumes over all
   alerters. For example, in the DO-365B configurations, the most
   severe levels have the horizontal thresholds 0.66 NM, 1500 ft, and
   2200 ft, and the vertical threshold 450 ft. Thus, these
   configurations set `min_horizontal_recovery = 0.66 [nmi]` and
   `min_vertical_recovery = 450 [ft]`. If one of these parameters is
   0, DAIDALUS uses the TCAS II RA thresholds at the altitude of the
   ownship (see [Considerations](#considerations)).
1. The NMAC (Near Midair Collision) volume, which `horizontal_nmac`
   and `vertical_nmac` define, is smaller than the recovery volume and
   the volumes of all alert levels of all alerters, and is included in
   them. The NMAC volume is typically defined as 500 ft horizontally
   and 100 ft vertically, which are the default values. DAIDALUS lets
   you define a different NMAC volume, as appropriate for the type of
   aircraft, for example, small or medium-size UAVs.

## Pre-Defined Configurations
The directory [`Configurations`](https://github.com/nasa/daidalus/tree/master/Configurations) includes the following configuration files.
Each file can be loaded with `loadFromFile`. The text below also gives
the method that achieves the same configuration programmatically.

* [`DO_365B_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365B_SUM.conf):
  This configuration implements the alerting and maneuver guidance
  logics of DO-365B with SUM. It configures the alerters
  `DWC_Phase_I_SUM`, `DWC_Phase_II_SUM`, and `DWC_Non_Coop_SUM` (see
  [Alerters](#alerters)) with intruder-centric alerting, kinematic
  maneuvers with a turn rate of 3 deg/s, recovery bands until NMAC,
  the [hysteresis logic](#hysteresis-logic), and the
  [SUM parameters](#sensor-uncertainty-mitigation-parameters). This
  configuration can be obtained as follows.
  ```java
  Daidalus daa  = new Daidalus();
  daa.set_DO_365B();
  ```

* [`DO_365B_no_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365B_no_SUM.conf):
  This configuration is the same as `DO_365B_SUM.conf`, but its
  alerters, `DWC_Phase_I`, `DWC_Phase_II`, and `DWC_Non_Coop`, do not
  use SUM. This configuration can be obtained as follows.
  ```java
  Daidalus daa  = new Daidalus();
  daa.set_DO_365B(true,false);
  ```

* [`DO_365A_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365A_SUM.conf) and
  [`DO_365A_no_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365A_no_SUM.conf):
  These configurations implement DO-365A with and without SUM,
  respectively. They are the same as the DO-365B configurations, but
  without the non-cooperative alerter (see
  [Configuring `Daidalus` Object](#configuring-daidalus-object)). They
  can be obtained with `set_DO_365A()` and `set_DO_365A(true,false)`,
  respectively. The only difference is that these files set
  `airspeed_thr = 10 [knot]`, while the methods set it to 0. This
  parameter has no effect in these configurations, because
  `hdir_bands_below_as_thr = 0`.

* [`Buffered_DWC_SC_228_nom_a.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/Buffered_DWC_SC_228_nom_a.conf): This
  configuration corresponds to a nominal instantiation of DAIDALUS for
  the class of aircraft that are able to perform a turn rate of 1.5
  deg/s.
  In this configuration, the alerting and maneuvering guidance logics
  use the buffered alerter `Buffered_DWC_Phase_I`. Its thresholds are
  larger than the thresholds of `DWC_Phase_I` (`WCV_DTHR = 1.0 [nmi]`
  in all levels and `WCV_ZTHR = 750 [ft]` in the preventive level) to
  accommodate for certain types of sensor uncertainty. Alerting is
  ownship-centric. The maneuver guidance logic assumes kinematic
  maneuvers. Furthermore, recovery bands are computed until NMAC.
  The only difference between configurations `Buffered_DWC_SC_228_nom_a.conf` and
  `Buffered_DWC_SC_228_nom_b.conf` is the turn rate.
  This configuration can be obtained as follows. 
  ```java
  Daidalus daa  = new Daidalus();
  daa.set_Buffered_WC_DO_365(false);
  ```

* [`Buffered_DWC_SC_228_nom_b.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/Buffered_DWC_SC_228_nom_b.conf): This
  configuration is the same as `Buffered_DWC_SC_228_nom_a.conf`, but
  for the class of aircraft that are able to perform a turn rate of 3.0
  deg/s.
  This configuration can be obtained as follows. 
  ```java
  Daidalus daa  = new Daidalus();
  daa.set_Buffered_WC_DO_365(true);
  ```

* [`CD3D.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/CD3D.conf):
  This configuration has one alert level. Its detector is a cylinder
  (`CDCylinder`) with `D = 5 [nmi]` and `H = 1000 [ft]`, its alerting
  time is 180 s, and its region is `NEAR`. The maneuver guidance logic
  assumes instantaneous maneuvers. This configuration can be obtained
  as follows.
  ```java
  Daidalus daa  = new Daidalus();
  daa.set_CD3D();
  ```

* [`TCAS3D.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/TCAS3D.conf):
  This configuration corresponds to an ideal TCAS II logic. It has two
  alert levels: the TCAS II TA thresholds with region `NONE` and the
  TCAS II RA thresholds with region `NEAR`. The lookahead time is
  60 s, and the maneuver guidance logic assumes kinematic maneuvers
  with a vertical rate of 1500 fpm. This configuration can be obtained
  as follows.
  ```java
  Daidalus daa  = new Daidalus();
  daa.set_TCASII();
  ```

# Batch Simulation and Analysis Tools
DAIDALUS includes utilities for batch simulation and for
computing alerting and maneuver guidance from pre-defined
encounters.

## Creating DAA Encounters from DAIDALUS Logs with `daidalize`
DAIDALUS' batch utilities work with two text files: a DAIDALUS configuration file `name.conf`
such as [`DO_365B_no_SUM.conf`](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365B_no_SUM.conf)
and an encounter file `name.daa` such as
[`H1.daa`](https://github.com/nasa/daidalus/blob/master/Scenarios/H1.daa). The
encounter file may list multiple aircraft; the first one is considered
to be the ownship. Aircraft states can also be given in local Euclidean
coordinates, e.g.,
[`H0_0_120a.xyz`](https://github.com/nasa/daidalus/blob/master/Scenarios/H0_0_120a.xyz). The
extensions `.daa` and `.xyz` for geodesic vs Euclidean coordinates, respectively, is
just a convention. 

Configuration and encounter files can be generated from a Daidalus
log file. A Daidalus log file is produced by writing into a text file
the string `daa.toString()`, where `daa` is a `Daidalus` object.
The script
[`daidalize`](https://github.com/nasa/daidalus/blob/master/Scripts/daidalize.pl)
can be used to generate the configuration and encounter file from a Daidalus log
file, i.e., `name.log`, e.g.,
```
$ <DAIDALUS_DIR>/Scripts/daidalize.pl name.log 
Processing name.log
Writing traffic file: name.daa
Writing configuration file: name.conf 
```

The script `daidalize` assumes that the time of the aircraft states
strictly increases at every time step. If this this is not the case,
the script fails. The option `--fixtimes` forces the script to fix the
problem by artificially increasing the time of contiguous time steps so
that the time column of the generated encounter strictly increases at
every time step.

## Generating DAA Encounters with `DAAGenerator`
The application `DAAGenerator`, which is available in
[Java](https://github.com/nasa/daidalus/blob/master/Java/src/DAAGenerator.java),
can be used to generate simple encounters by applying forward and
backward projections to aircraft states. The initial aircraft states can be
provided directly from a DAA encounter file. For example, to create a
90 degree collision scenario, one could write a simple DAA file with
the ownship and intruder aircraft at the collision state and project
the state backward in time. 

For example, the file
[`C0.txt`](https://github.com/nasa/daidalus/blob/master/Scenarios/C0.txt)
specifies a collision state between two aircraft at the location
40.67233 [deg] (latitude), -74.04466 [deg] (longitude), 15000 [ft]
(altitude). At the collision state, the ownship has a ground speed of 150 [knot] and ground
track of 0 [deg] (with respect to true north) and the intruder has a
ground speed of 120 [knot] and ground track of 90 [deg] (clockwise
with respect to true north). The command
```
$ <DAIDALUS_DIR>/Java/DAAGenerator --backward 120 --out C0_0_120.daa C0.txt 
```
linearly projects the aircraft states at time 0, from  [`C0.txt`](https://github.com/nasa/daidalus/blob/master/Scenarios/C0.txt), 120 seconds
backward in time and generates the encounter file [C0_0_120.daa](https://github.com/nasa/daidalus/blob/master/Scenarios/C0_0_120.daa).

The initial state could also be provided in Euclidean local
coordinates. For example, to create a head-on encounter with a closest
approach of 0.5 [nmi], one could linearly project the state
at the time of closest point of approach forward and backward in time. For example,
the file
[`H0.txt`](https://github.com/nasa/daidalus/blob/master/Scenarios/H0.txt)
specifies, in local Euclidean coordinates, a head-on encounter with a closest approach of 0.5
[nmi]. The command 
```
$ <DAIDALUS_DIR>/Java/DAAGenerator --backward 100 --forward 20 --out H0_0_120a.xyz H0.txt
```
linearly projects the aircraft states at time 0, from [`H0.txt`](https://github.com/nasa/daidalus/blob/master/Scenarios/H0.txt), 100 seconds
backward and 20 seconds forward in time, and generates the encounter
file
[`H0_0_120a.xyz`](https://github.com/nasa/daidalus/blob/master/Scenarios/H0_0_120a.xyz). Since
the input is in local Euclidean coordinates, the output scenario is
also in Euclidean coordinates. However, for convenience, the output
scenario can be generated in geodesic coordinates if a latitude and
longitude for the origin of the Euclidean coordinate system is
provided. For example, the command
```
$ <DAIDALUS_DIR>/Java/DAAGenerator --backward 100 --forward 20 --lat 40.67233 --lon -74.04466 --out H0_0_120.daa H0.txt
```
 generates the encounter file
[`H0_0_120.daa`](https://github.com/nasa/daidalus/blob/master/Scenarios/H0_0_120.daa),
where local Euclidean coordinates have been translated to geodesic
coordinates using the provided latitude and longitude as origin of
the local Euclidean coordinate system.

Wind can be added to generated scenarios. The command
```
$ <DAIDALUS_DIR>/Java/DAAGenerator --backward 100 --forward 20 --loc NY.loc --wind_speed='40[kn]' --wind_from='170[deg]' --out C1_0_120_W.daa C1.txt
```
generates the file
[`C1_0_120_W.daa`](https://github.com/nasa/daidalus/blob/master/Scenarios/C1_0_120_W.daa)
from
[`C1.txt`](https://github.com/nasa/daidalus/blob/master/Scenarios/C1.txt),
where the states at time 0 are projected 100 seconds backward and 20 seconds forward with a southerly
wind blowing from 170 degrees at 40 knots. The file
[`NY.loc`](https://github.com/nasa/daidalus/blob/master/Scenarios/NY.loc)
gives the latitude and longitude of the origin of the local Euclidean
coordinate system.

A complete list of options accepted by `DAAGenerator` is provided
using the option '--help'.

## Computing Alerting and DAA Metrics with `DaidalusAlerting`
The application `DaidalusAlerting`, which is available in
[Java](https://github.com/nasa/daidalus/blob/master/Java/src/DaidalusAlerting.java) and
[C++](https://github.com/nasa/daidalus/blob/master/C%2B%2B/examples/DaidalusAlerting.cpp), 
computes alerting and DAA metrics in a comma separated value
(CSV) format, for given encounter and 
configuration files. For example,
```
$ <DAIDALUS_DIR>/Java/DaidalusAlerting --config Configurations/DO_365B_no_SUM.conf Scenarios/H1.daa 
Processing DAIDALUS file Scenarios/H1.daa
Generating CSV file H1_DO_365B_no_SUM.csv
```
generates the file `H1_DO_365B_no_SUM.csv` with  alerting information computed by DAIDALUS 
for the encounter
[H1.daa](https://github.com/nasa/daidalus/blob/master/Scenarios/H1.daa)
assuming [DO-365B (without Sensor Uncertainty Mitigation)](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365B_no_SUM.conf ) configuration. 

## Running DAIDALUS in Batch Mode with `DaidalusBatch`
The program `DaidalusBatch`, which is available in
[Java](https://github.com/nasa/daidalus/blob/master/Java/src/DaidalusBatch.java) and
[C++](https://github.com/nasa/daidalus/blob/master/C%2B%2B/examples/DaidalusBatch.cpp),
runs DAIDALUS on a given encounter using a specified configuration and
prints time-step by time-step alerting and banding information
computed by DAIDALUS. For example,
```
$ <DAIDALUS_DIR>/Java/DaidalusBatch --config Configurations/DO_365B_no_SUM.conf Scenarios/H1.daa

```
runs DAIDALUS on the encounter [`H1.daa`](https://github.com/nasa/daidalus/blob/master/Scenarios/H1.daa)
assuming [DO-365B (without Sensor Uncertainty Mitigation)](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365B_no_SUM.conf)
configuration and prints second-by-second information computed by DAIDALUS.

## Drawing Bands with `DrawMultiBands`
The program `DrawMultiBands`, which is available in
[Java](https://github.com/nasa/daidalus/blob/master/Java/src/DrawMultiBands.java),
produces guidance and alerting 
information in a graphical form. For example, 
```
<DAIDALUS_DIR>/Java/DrawMultiBands --config Configurations/DO_365B_no_SUM.conf Scenarios/H1.daa 
Writing file H1_DO_365B_no_SUM.draw, which can be processed with the Python script drawmultibands.py
```
produces the file `H1_DO_365B_no_SUM.draw`, which can be processed with the Python 
script
[`drawmultibands.py`](https://github.com/nasa/daidalus/blob/master/Scripts/drawmultibands.py),
e.g.,
```
<DAIDALUS_DIR>/Scripts/drawmultibands.py H1_DO_365B_no_SUM.draw
Reading H1_DO_365B_no_SUM.draw
Writing PDF file H1.pdf
```
to generate a PDF file displaying maneuver 
guidance information for the encounter [`H1.daa`](https://github.com/nasa/daidalus/blob/master/Scenarios/H1.daa)
assuming [DO-365B (without Sensor Uncertainty Mitigation)](https://github.com/nasa/daidalus/blob/master/Configurations/DO_365B_no_SUM.conf)
configuration.

## Printing Encounters with `DAAEcho`
The program `DAAEcho`, which is available in
[Java](https://github.com/nasa/daidalus/blob/master/Java/src/DAAEcho.java),
prints back a configuration and an encounter file. If the option
`--config` is given, the program prints the configuration first. If
the encounter is in local Euclidean coordinates and a location is
given, for example, with the option `--loc`, the program prints the
encounter in geodesic coordinates. The option `--out` writes the output
to a file. A complete list of options is provided using the option
`--help`.

## DAA Simulations with `DAA-Displays`
For better visualization of DAIDALUS encounters, the utility
[`DAA-Displays`](https://shemesh.larc.nasa.gov/fm/DAA-Displays)
provides graphical simulation tools designed to support DAA configuration and
analysis. `DAA-Displays` 
is available under NASA Open Source Agreement at [GitHub](https://github.com/nasa/daa-displays).

# References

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

# Contact

[Cesar A. Munoz](http://shemesh.larc.nasa.gov/people/cam) (cesar.a.munoz@nasa.gov)



