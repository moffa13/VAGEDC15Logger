# VAGEDC15Logger

A fast cross-platform C++ logging tool for capturing and analyzing live diagnostic data on VAG EDC15 ECUs.

It reads many RAM variables at once, at a decent refresh rate (plenty of room left for
optimization), and logs everything to a plain CSV file.

This is achieved through a **custom KWP2000 service (`0x28`)**: C code compiled for the C166
architecture and grafted into the ECU's KWP2000 dispatcher. Standard KWP1281 and KWP2000
connections work on any stock ECU, but **anything past that requires the ECU to be flashed
with the custom handler, see [VAGEDC15LoggerPatcher](https://github.com/moffa13/VAGEDC15LoggerPatcher).**

The code relies almost exclusively on the C++ standard library. The only external dependencies are the FTDI D2XX library, libusb-1.0, and the Win32 API; plus GoogleTest for the unit tests.

This is NOT a vibe-coded project. Some AI was used, but the research, the C code for the patch, the patcher and the logger were mostly done by hand.
The project is released publicly so that anyone who needs it can benefit from it.

---

## Building

```bash
git clone https://github.com/moffa13/VAGEDC15Logger.git
cd VAGEDC15Logger
cmake -S . -B build
cmake --build build
```

Requires a compiler with `<format>` support: **GCC 13+**, Clang 17+, or MSVC 19.29+.
Note that setting the C++ standard to 20 is not enough on GCC 11/12 — the standard is
supported, the header is not.

To select a specific compiler (only works on a fresh build directory, as the choice is
cached at first configure):

```bash
rm -rf build
cmake -S . -B build -DCMAKE_CXX_COMPILER=g++-14
```

The library lands in `build/src/` and the application in `build/app/`.

### Architecture

The library does not depend on any transport layer — it talks through a generic `ITransport`
interface, and the FTDI D2XX implementation lives in the application. This split keeps the
protocol code unit-testable without hardware, and makes it easy to build several front-ends
on top of the same core.

---

## Linux permissions

Rather than running as root:

The user should be allowed to communicate with the ftdi vendor.
For that, a rule needs to be added to /etc/udev/rules.d.

You can run the script below to automatically add the rule

```bash
sudo ./apply_usb_rights.sh
```

Then unplug/replug. Make sure your user is in `plugdev` (`groups`), and log out and back in
if you had to add it.

---

## Usage

```
Commands:
  list                                          List all connected FTDI interfaces
  list-pid [alias-only]                         List all usable pids with their descriptions
  log <serial> [--file <file>] [variable...]    Log variables
  write-ecu-config <binary-file>                Write ecu-specific config
```

### 1. Generate the ECU configuration

Every EDC15 software version stores its measurement variables at different RAM addresses, so
the tool has to learn your specific ECU's layout first. It extracts this from your ROM dump:

```bash
./VAGEDC15Logger write-ecu-config 038906019NJ.bin
```

This produces **`ecu_message_ram_mapping.txt`**, the measurement number to RAM address table
read straight out of the binary. It is what lets the logger ask the custom `0x28` handler for
the right addresses — without it, the tool has no idea where anything lives in your ECU's
memory.

The file is specific to the binary it was generated from. Flash a different software version
and you need to regenerate it.

### 2. Find your interface

```bash
./VAGEDC15Logger list
```

Lists every connected FTDI device with its serial number. You will need that serial for the
`log` command.

### 3. See what you can log

```bash
./VAGEDC15Logger list-pid              # Bosch numbers with their descriptions
./VAGEDC15Logger list-pid --alias-only   # just the friendly aliases
```

Both the aliases and the descriptions come from `message_numbers.txt`. That file is written
out from a default catalogue embedded in the executable, but **only if it does not already
exist** — after that it is yours to edit. Rename an alias, reword a description, add your own:
the tool reads whatever is in the file.

Two rules apply when it is loaded:

- An alias may not be named after a Bosch short name. Doing so is an error rather than a
  silent override, so a variable always resolves to exactly one thing.
- Two aliases can not point to two different Bosch short names.
- Names are normalised, so matching is case-insensitive — `dzmNmit`, `dzmnmit` and `DZMNMIT`
  are the same variable.

Variables can therefore be referenced either by their Bosch short name (`dzmnmit`, `anmWTF`)
or by an alias. The defaults are:

| Alias | Bosch | Description |
|---|---|---|
| `rpm`, `engine-speed` | dzmNmit | Engine speed |
| `coolant-temp` | anmWTF | Coolant temperature |
| `oil-temp` | anmOTF | Oil temperature sensor |
| `iat` | anmLTF | Intake air temperature |
| `ambient-temp`, `outside-temp` | anmUTF | Ambient temperature |
| `boost-value` | ldmP_Llin | Boost / intake manifold pressure — actual value |
| `boost-request` | ldmP_Lsoll | Setpoint for turbocharger / throttle |
| `n75-actual` | ehmFLD_DK | Boost pressure / throttle actuator |
| `ambient-pressure` | anmADF | Atmospheric pressure |
| `battery-voltage` | anmUBATT | Battery voltage |
| `vehicle-speed` | fgmFGAKT | Current vehicle speed — actual value |
| `vehicle-acceleration` | fgmBESCH | Acceleration |
| `throttle-value` | anmPWG | Accelerator pedal sensor analogue value |
| `iq` | mrmM_EAKT | Current injection quantity |
| `driver-wish` | mrmM_EPWG | Requested quantity — pedal |
| `final-limiter` | mrmM_EBEGR | Limiting quantity |
| `smoke-limiter` | mrmBM_ERAU | Smoke limit quantity |
| `torque-limiter` | mrmBM_EMOM | Torque limiting quantity |
| `soi`, `start-of-injection` | zmmFBsoll | Start of delivery angle setpoint |
| `doi`, `injection-duration` | zmmFDsoll | Delivery duration angle setpoint |

### 4. Log

```bash
./VAGEDC15Logger log --interface A6000001 dzmnmit anmWTF
./VAGEDC15Logger log --interface A6000001 rpm coolant-temp
./VAGEDC15Logger log --interface A6000001 --file test.csv rpm coolant-temp
```

The first argument is the FTDI serial from `list`.

**`--file` is what creates the CSV.** Without it, the tool warns you that nothing will be
written and logs to the console only.

Two things worth knowing about the CSV:

- **Session events are recorded in the log itself.** If the ECU drops the connection, or a log
  is resumed, it is written into the file — so a gap in the data always has a visible cause.
- **Changing the logged variables starts a new file.** If you point `--file` at an existing log
  but ask for a different set of variables, the tool creates a separate file with the date
  appended to the original name, rather than writing mismatched columns into the same CSV.

### Generated files

Two files are created next to the executable on first launch if they are not already present:

- **`message_numbers.txt`** — the measurement catalogue: Bosch short names, aliases and
  descriptions. Extracted from the defaults built into the executable on first run, then fully
  user-editable. Delete it to get the stock version back.
- **`VAGEDC15Logger.cfg`** — the application's own settings.

---

## License

GNU General Public License v3.0

## Author

Moffa13 — `moffa13@moffa13.com`

Made with Love for the VAG Community <3
