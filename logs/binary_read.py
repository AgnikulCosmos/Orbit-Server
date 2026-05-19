"""
inspect_bin.py
──────────────────────────────────────────────────────────────────
Reads the .bin file written by testbench.py and prints every field
of every packet in a human-readable table.

Usage
-----
  python inspect_bin.py                        # reads sent_packets.bin
  python inspect_bin.py selftest_packets.bin   # any other bin file
  python inspect_bin.py --hex                  # also dump raw hex
  python inspect_bin.py --csv out.csv          # export to CSV
"""

import struct
import sys
import os
import csv as csv_mod
from datetime import datetime

# ── CLI args ──────────────────────────────────────────────────────
args      = sys.argv[1:]
BIN_FILE  = "sequencer_5000_20260429_095946.bin"
SHOW_HEX  = "--hex" in args
CSV_OUT   = None

clean = []
i = 0
while i < len(args):
    if args[i] == "--hex":
        i += 1
    elif args[i] == "--csv" and i + 1 < len(args):
        CSV_OUT = args[i + 1]
        i += 2
    elif not args[i].startswith("--"):
        BIN_FILE = args[i]
        i += 1
    else:
        i += 1

MAX_ENGINE_IDS = 8

# ── Colours (terminal) ────────────────────────────────────────────
RESET  = "\033[0m"
BOLD   = "\033[1m"
GREEN  = "\033[92m"
RED    = "\033[91m"
YELLOW = "\033[93m"
CYAN   = "\033[96m"
GREY   = "\033[90m"
WHITE  = "\033[97m"

# ── Bin file reader ───────────────────────────────────────────────
def read_records(path):
    records = []
    with open(path, "rb") as fh:
        while True:
            hdr = fh.read(4)
            if not hdr:
                break
            name_len = struct.unpack("<I", hdr)[0]
            name     = fh.read(name_len).decode()
            pay_len  = struct.unpack("<I", fh.read(4))[0]
            payload  = fh.read(pay_len)
            records.append((name, payload))
    return records

# ── Hex dump helper ───────────────────────────────────────────────
def hex_dump(data, indent=4):
    lines = []
    for i in range(0, len(data), 16):
        chunk = data[i:i+16]
        hex_part  = " ".join(f"{b:02X}" for b in chunk)
        ascii_part = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
        lines.append(f"{' '*indent}{i:04X}  {hex_part:<47}  {ascii_part}")
    return "\n".join(lines)

# ── Field row printer ─────────────────────────────────────────────
def row(label, value, unit="", ok=None):
    status = ""
    if ok is True:
        status = f"  {GREEN}✓{RESET}"
    elif ok is False:
        status = f"  {RED}✗{RESET}"
    val_str = f"{CYAN}{value}{RESET}"
    unit_str = f"  {GREY}{unit}{RESET}" if unit else ""
    print(f"    {YELLOW}{label:<38}{RESET} {val_str}{unit_str}{status}")

def section(title):
    print(f"\n  {BOLD}{WHITE}{title}{RESET}")
    print(f"  {'─'*54}")

def ts_human(ts):
    try:
        return datetime.utcfromtimestamp(ts).strftime("%Y-%m-%d %H:%M:%S UTC")
    except Exception:
        return "n/a"

# ── Per-packet decoders ───────────────────────────────────────────

def decode_sequencer(b):
    section("SEQUENCER")
    ts         = struct.unpack_from("<I", b, 0)[0]
    phase_id   = b[4]
    cmd_src    = b[5]
    seq_id     = b[6]
    cmd_id     = struct.unpack_from("<H", b, 7)[0]
    checksum   = b[9]
    exec_comp  = b[10]
    cmd_cat    = b[11]
    module     = b[12]
    submodule  = b[13]
    valve_fn   = b[14]
    cmd_state  = b[15]
    engines    = list(b[16:16+MAX_ENGINE_IDS])
    eng_count  = b[16+MAX_ENGINE_IDS]

    row("timestamp",          ts,         ts_human(ts))
    row("phase_id",           f"0x{phase_id:02X}")
    row("cmd_source",         cmd_src)
    row("sequence_id",        seq_id)
    row("command_id",         f"0x{cmd_id:04X}")
    row("checksum",           f"0x{checksum:02X}")
    row("execution_computer", exec_comp)
    row("command_category",   cmd_cat)
    row("module",             module)
    row("submodule",          submodule)
    row("valve_function",     valve_fn)
    row("command_state",      cmd_state)
    row("engine_ids",         engines)
    row("engine_count",       eng_count, ok=(eng_count == MAX_ENGINE_IDS))
    return {"name": "sequencer", "timestamp": ts, "engine_count": eng_count,
            "pass": eng_count == MAX_ENGINE_IDS}


def decode_imu(b):
    section("IMU")
    ph  = b[0]
    ts  = struct.unpack_from("<I", b, 1)[0]
    row("ph (header)",   f"0x{ph:02X}", ok=(ph == 0xA1))
    row("timestamp",     ts, ts_human(ts))
    for i in range(12):
        pid   = b[5 + i*5]
        pdata = struct.unpack_from("<I", b, 6 + i*5)[0]
        row(f"  body[{i}]  pid=0x{pid:02X}", f"0x{pdata:08X}  ({pdata})")
    return {"name": "imu", "timestamp": ts, "ph": ph, "pass": ph == 0xA1}


def decode_navigation(b):
    section("NAVIGATION")
    ph = b[0]
    ts = struct.unpack_from("<I", b, 1)[0]
    row("ph (header)", f"0x{ph:02X}", ok=(ph == 0xA2))
    row("timestamp",   ts, ts_human(ts))
    for i in range(13):
        pid   = b[5 + i*5]
        pdata = struct.unpack_from("<I", b, 6 + i*5)[0]
        row(f"  body[{i}]  pid=0x{pid:02X}", f"0x{pdata:08X}  ({pdata})")
    return {"name": "navigation", "timestamp": ts, "ph": ph, "pass": ph == 0xA2}


def decode_control(b):
    section("CONTROL")
    ph    = b[0]
    ts    = struct.unpack_from("<I", b, 1)[0]
    pid1  = b[5];  pitch = struct.unpack_from("<H", b, 6)[0]
    pid2  = b[8];  yaw   = struct.unpack_from("<H", b, 9)[0]
    pid3  = b[11]; rcs   = struct.unpack_from("<H", b, 12)[0]
    row("ph (header)",      f"0x{ph:02X}", ok=(ph == 0xA3))
    row("timestamp",        ts, ts_human(ts))
    row(f"pid1=0x{pid1:02X}  pitch_data",  pitch)
    row(f"pid2=0x{pid2:02X}  yaw_data",    yaw)
    row(f"pid3=0x{pid3:02X}  rcs_cmd",     rcs)
    return {"name": "control", "timestamp": ts, "ph": ph,
            "pitch": pitch, "yaw": yaw, "rcs": rcs, "pass": ph == 0xA3}


def decode_guidance(b):
    section("GUIDANCE")
    ph = b[0]
    ts = struct.unpack_from("<I", b, 1)[0]
    row("ph (header)", f"0x{ph:02X}", ok=(ph == 0xA4))
    row("timestamp",   ts, ts_human(ts))
    for i in range(7):
        pid   = b[5 + i*5]
        pdata = struct.unpack_from("<I", b, 6 + i*5)[0]
        row(f"  body[{i}]  pid=0x{pid:02X}", f"0x{pdata:08X}  ({pdata})")
    return {"name": "guidance", "timestamp": ts, "ph": ph, "pass": ph == 0xA4}


def decode_gnss(b):
    section("GNSS")
    ph = b[0]
    ts = struct.unpack_from("<I", b, 1)[0]
    row("ph (header)",   f"0x{ph:02X}", ok=(ph == 0xA5))
    row("timestamp",     ts, ts_human(ts))
    row("total bytes",   len(b), ok=(len(b) == 181))

    off = 5
    row("── body8[3] (pid+u8 × 3)", "")
    for i in range(3):
        pid = b[off]; val = b[off+1]; off += 2
        row(f"  [{i}] pid=0x{pid:02X}", val)

    row("── body32[2] (pid+u32 × 2)", "")
    for i in range(2):
        pid = b[off]; val = struct.unpack_from("<I", b, off+1)[0]; off += 5
        row(f"  [{i}] pid=0x{pid:02X}", f"0x{val:08X}  ({val})")

    pid = b[off]; gga_ind = struct.unpack_from("<H", b, off+1)[0]; off += 3
    row(f"GGA_indicator  pid=0x{pid:02X}", gga_ind)
    pid = b[off]; gga_alt = struct.unpack_from("<I", b, off+1)[0]; off += 5
    row(f"GGA_altitude   pid=0x{pid:02X}", gga_alt)
    pid = b[off]; gga_sep = struct.unpack_from("<H", b, off+1)[0]; off += 3
    row(f"GGA_separation pid=0x{pid:02X}", gga_sep)

    row("── body32_1[4]", "")
    for i in range(4):
        pid = b[off]; val = struct.unpack_from("<I", b, off+1)[0]; off += 5
        row(f"  [{i}] pid=0x{pid:02X}", f"0x{val:08X}")

    row("── body8_1[2]", "")
    for i in range(2):
        pid = b[off]; val = b[off+1]; off += 2
        row(f"  [{i}] pid=0x{pid:02X}", val)

    row("── body32_2[25]", "")
    for i in range(25):
        pid = b[off]; val = struct.unpack_from("<I", b, off+1)[0]; off += 5
        row(f"  [{i}] pid=0x{pid:02X}", f"0x{val:08X}  ({val})")

    return {"name": "gnss", "timestamp": ts, "ph": ph,
            "size": len(b), "pass": ph == 0xA5 and len(b) == 181}


def decode_fcfault(b):
    section("FC FAULT")
    ph           = b[0]
    ts           = struct.unpack_from("<I", b, 1)[0]
    pid1         = b[5];  fault_status = b[6]
    pid2         = b[7];  status       = struct.unpack_from("<I", b, 8)[0]
    pid3         = b[12]; data         = struct.unpack_from("<q", b, 13)[0]
    row("ph (header)",   f"0x{ph:02X}", ok=(ph == 0xA6))
    row("timestamp",     ts, ts_human(ts))
    row(f"pid1=0x{pid1:02X}  fault_status",  f"0x{fault_status:02X}  ({fault_status})")
    row(f"pid2=0x{pid2:02X}  status",        f"0x{status:08X}  ({status})")
    row(f"pid3=0x{pid3:02X}  data (int64)",  data)
    return {"name": "fcfault", "timestamp": ts, "ph": ph,
            "fault_status": fault_status, "pass": ph == 0xA6}


def decode_fchealth(b):
    section("FC HEALTH")
    ph = b[0]
    ts = struct.unpack_from("<I", b, 1)[0]
    row("ph (header)", f"0x{ph:02X}", ok=(ph == 0xA7))
    row("timestamp",   ts, ts_human(ts))
    for i in range(3):
        pid = b[5+i*2]; val = b[6+i*2]
        row(f"  body[{i}]  pid=0x{pid:02X}", f"0x{val:02X}  ({val})")
    return {"name": "fchealth", "timestamp": ts, "ph": ph, "pass": ph == 0xA7}


def decode_gimbal(b):
    section("GIMBAL")
    size  = b[0]
    ids   = b[1]
    src   = ids & 0xF
    des   = (ids >> 4) & 0xF
    param = b[2]
    ts    = struct.unpack_from("<I", b, 3)[0]
    off   = 7
    row("size",          f"0x{size:02X}  ({size})", ok=(size == 0x1F))
    row("src_id",        src)
    row("des_id",        des)
    row("parameter_count", param, ok=(param == 11))
    row("timestamp",     ts, ts_human(ts))

    fields_u16 = [("pitch_gimbal_stroke_length",          0x01),
                  ("yaw_gimbal_stroke_length",            0x02),
                  ("pitch_gimbal_stroke_length_feedback", 0x03),
                  ("yaw_gimbal_stroke_length_feedback",   0x04)]
    for label, expected_pid in fields_u16:
        pid = b[off]; val = struct.unpack_from("<H", b, off+1)[0]; off += 3
        row(f"pid=0x{pid:02X}  {label}", val, ok=(pid == expected_pid))

    fields_u8 = [("pitch_gimbal_voltage",      0x05),
                 ("pitch_gimbal_current",       0x06),
                 ("pitch_gimbal_temperature",   0x07),
                 ("yaw_gimbal_voltage",         0x08),
                 ("yaw_gimbal_current",         0x09),
                 ("yaw_gimbal_temperature",     0x0A)]
    for label, expected_pid in fields_u8:
        pid = b[off]; val = b[off+1]; off += 2
        row(f"pid=0x{pid:02X}  {label}", val, ok=(pid == expected_pid))

    pid = b[off]; health = struct.unpack_from("<I", b, off+1)[0]; off += 5
    row(f"pid=0x{pid:02X}  gimbal_health_status_and_error",
        f"0x{health:08X}  ({health})", ok=(pid == 0x0B))

    return {"name": "gimbal", "timestamp": ts, "size": size, "pass": size == 0x1F}


def decode_ecfault(b):
    section("EC FAULT")
    size  = b[0]
    ids   = b[1]
    src   = ids & 0xF
    des   = (ids >> 4) & 0xF
    param = b[2]
    ts    = struct.unpack_from("<I", b, 3)[0]
    pid1  = b[7];  fault_id = b[8]
    pid2  = b[9];  ec_stat  = struct.unpack_from("<I", b, 10)[0]
    row("size",          f"0x{size:02X}  ({size})", ok=(size == 0x0A))
    row("src_id",        src)
    row("des_id",        des)
    row("parameter_count", param, ok=(param == 2))
    row("timestamp",     ts, ts_human(ts))
    row(f"pid1=0x{pid1:02X}  fault_id",             f"0x{fault_id:02X}  ({fault_id})")
    row(f"pid2=0x{pid2:02X}  engine_computer_status", f"0x{ec_stat:08X}  ({ec_stat})")
    return {"name": "ecfault", "timestamp": ts, "size": size, "pass": size == 0x0A}


def decode_motor(b):
    section("MOTOR")
    size  = b[0]
    ids   = b[1]
    src   = ids & 0xF
    des   = (ids >> 4) & 0xF
    param = b[2]
    ts    = struct.unpack_from("<I", b, 3)[0]
    row("size",            f"0x{size:02X}  ({size})", ok=(size == 0x20))
    row("src_id",          src)
    row("des_id",          des)
    row("parameter_count", param, ok=(param == 16))
    row("timestamp",       ts, ts_human(ts))

    labels = ["start_of_frame", "Packet_id", "motor_run_ack", "run_duty_ratio",
              "gspeed_gui", "gspeed_uc", "vspeed_gui", "vspeed_uc",
              "Idc_gui", "Idc_uc", "Vdc_gui", "Vdc_uc",
              "zero1", "zero2", "m_state", "checksum"]
    off = 7
    for idx, label in enumerate(labels):
        pid = b[off]; val = b[off+1]; off += 2
        extra = ""
        if label in ("zero1", "zero2"):
            extra = ok=(val == 0x55)
        row(f"pid=0x{pid:02X}  {label}", f"0x{val:02X}  ({val})")

    return {"name": "motor", "timestamp": ts, "size": size, "pass": size == 0x20}


def decode_spi(b):
    section("SPI")
    size = struct.unpack_from("<H", b, 0)[0]
    ids  = struct.unpack_from("<H", b, 2)[0]
    src  = ids & 0xF
    des  = (ids >> 4) & 0xF
    ts   = struct.unpack_from("<Q", b, 4)[0]
    row("size",      f"0x{size:04X}  ({size})", ok=(size == 0x0050))
    row("src_id",    src)
    row("des_id",    des)
    row("timestamp", ts, f"({ts} ms)")
    for i in range(8):
        pid = struct.unpack_from("<H", b, 12+i*6)[0]
        val = struct.unpack_from("<I", b, 14+i*6)[0]
        row(f"  body[{i}]  pid=0x{pid:04X}", f"0x{val:08X}  ({val})")
    return {"name": "spi", "timestamp": ts, "size": size, "pass": size == 0x0050}


DECODERS = {
    "sequencer":  decode_sequencer,
    "imu":        decode_imu,
    "navigation": decode_navigation,
    "control":    decode_control,
    "guidance":   decode_guidance,
    "gnss":       decode_gnss,
    "fcfault":    decode_fcfault,
    "fchealth":   decode_fchealth,
    "gimbal":     decode_gimbal,
    "ecfault":    decode_ecfault,
    "motor":      decode_motor,
    "spi":        decode_spi,
}

# ── Main ──────────────────────────────────────────────────────────

def main():
    if not os.path.exists(BIN_FILE):
        print(f"\n{RED}  ERROR: '{BIN_FILE}' not found.{RESET}")
        print(f"  Run testbench.py first to generate it.\n")
        sys.exit(1)

    size = os.path.getsize(BIN_FILE)
    records = read_records(BIN_FILE)

    print(f"\n{BOLD}{'═'*62}{RESET}")
    print(f"{BOLD}  BIN FILE INSPECTOR{RESET}")
    print(f"  File   : {CYAN}{BIN_FILE}{RESET}  ({size} bytes)")
    print(f"  Records: {CYAN}{len(records)}{RESET}")
    print(f"{BOLD}{'═'*62}{RESET}")

    results  = []
    csv_rows = []
    passed = failed = 0

    for idx, (name, payload) in enumerate(records):
        print(f"\n{BOLD}{'─'*62}{RESET}")
        print(f"  {BOLD}[{idx+1}/{len(records)}]  {WHITE}{name.upper()}{RESET}"
              f"  {GREY}({len(payload)} bytes){RESET}")
        print(f"{BOLD}{'─'*62}{RESET}")

        decoder = DECODERS.get(name)
        if decoder is None:
            print(f"  {RED}No decoder for '{name}'{RESET}")
            failed += 1
            continue

        try:
            info = decoder(payload)
        except Exception as e:
            print(f"\n  {RED}DECODE ERROR: {e}{RESET}")
            failed += 1
            continue

        if SHOW_HEX:
            print(f"\n  {GREY}Raw bytes:{RESET}")
            print(hex_dump(payload))

        ok = info.get("pass", True)
        if ok:
            passed += 1
            status = f"{GREEN}PASS ✓{RESET}"
        else:
            failed += 1
            status = f"{RED}FAIL ✗{RESET}"

        print(f"\n  Status: {BOLD}{status}{RESET}")
        results.append(info)

        csv_rows.append({
            "index":   idx + 1,
            "name":    name,
            "bytes":   len(payload),
            "timestamp": info.get("timestamp", ""),
            "pass":    "PASS" if ok else "FAIL",
        })

    # ── Summary ───────────────────────────────────────────────────
    print(f"\n{BOLD}{'═'*62}{RESET}")
    print(f"  {BOLD}SUMMARY{RESET}")
    print(f"{'─'*62}")
    for r in results:
        ok  = r.get("pass", True)
        sym = f"{GREEN}✓{RESET}" if ok else f"{RED}✗{RESET}"
        print(f"  {sym}  {r['name']:<16}"
              f"  ts={CYAN}{r.get('timestamp','?')}{RESET}")
    print(f"{'─'*62}")
    print(f"  {GREEN}{passed} passed{RESET}   {RED}{failed} failed{RESET}"
          f"   out of {len(records)} records")
    print(f"{BOLD}{'═'*62}{RESET}\n")

    # ── CSV export ────────────────────────────────────────────────
    if CSV_OUT and csv_rows:
        with open(CSV_OUT, "w", newline="") as f:
            w = csv_mod.DictWriter(f, fieldnames=csv_rows[0].keys())
            w.writeheader()
            w.writerows(csv_rows)
        print(f"  CSV written → {CSV_OUT}\n")

    sys.exit(0 if failed == 0 else 1)


if __name__ == "__main__":
    main()