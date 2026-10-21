# Pick the upload port by the board's USB serial number instead of a COM
# number, so each env always flashes the same physical board no matter
# which USB socket it is plugged into.
#
# Per env in platformio.ini:
#   custom_usb_serial = 02E4BBC2
# Find the serial with `pio device list` (the SER=... part of the hwid).
# An explicit upload_port in the env, or --upload-port on the command line,
# always wins.
Import("env")  # noqa: F821  (provided by PlatformIO/SCons)

from serial.tools import list_ports

UPLOAD_TARGETS = {"upload", "uploadfs", "uploadfsota", "monitor"}


def find_port(serial):
    for port in list_ports.comports():
        if port.serial_number and port.serial_number.upper() == serial.upper():
            return port.device
    return None


serial = env.GetProjectOption("custom_usb_serial", "").strip()  # noqa: F821
wants_port = bool(UPLOAD_TARGETS & set(COMMAND_LINE_TARGETS))  # noqa: F821

if serial and not env.subst("$UPLOAD_PORT"):  # noqa: F821
    port = find_port(serial)
    if port:
        env.Replace(UPLOAD_PORT=port)  # noqa: F821
        print("Board SER=%s -> %s" % (serial, port))
    elif wants_port:
        present = ", ".join(
            "%s (SER=%s)" % (p.device, p.serial_number)
            for p in list_ports.comports()
            if p.serial_number
        ) or "none"
        print("Error: no board with USB serial %s connected. Present: %s" % (serial, present))
        env.Exit(1)  # noqa: F821
