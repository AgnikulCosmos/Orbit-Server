import struct
import sys

def parse_tdms(path):
    with open(path, "rb") as f:
        data = f.read()

    print(f"File size: {len(data)} bytes\n")
    offset = 0
    seg_num = 0

    while offset < len(data):
        print(f"{'='*60}")
        print(f"Segment {seg_num} at offset {offset} (0x{offset:X})")

        if offset + 28 > len(data):
            print(f"  ERROR: Only {len(data)-offset} bytes left, need 28 for lead-in. TRUNCATED.")
            break

        tag = data[offset:offset+4]
        print(f"  Tag: {tag} {'OK' if tag == b'TDSm' else 'BAD - expected TDSm'}")

        toc = struct.unpack_from("<I", data, offset+4)[0]
        version = struct.unpack_from("<I", data, offset+8)[0]
        next_seg_offset = struct.unpack_from("<Q", data, offset+12)[0]
        raw_data_offset = struct.unpack_from("<Q", data, offset+20)[0]

        has_meta    = bool(toc & 0x02)
        has_raw     = bool(toc & 0x08)
        has_new_obj = bool(toc & 0x04)

        print(f"  TOC: 0x{toc:08X} | meta={has_meta} new_obj={has_new_obj} raw={has_raw}")
        print(f"  Version: {version}")
        print(f"  Next segment offset: {next_seg_offset} (0x{next_seg_offset:X})")
        print(f"  Raw data offset:     {raw_data_offset} (0x{raw_data_offset:X})")

        if next_seg_offset == 0xFFFFFFFFFFFFFFFF:
            print(f"  Next segment offset is UNKNOWN (0xFFFF...) — reader will scan forward")
            expected_next = len(data)
        else:
            expected_next = offset + 28 + next_seg_offset
            print(f"  Expected next segment at absolute offset: {expected_next} (0x{expected_next:X})")
            if expected_next > len(data):
                print(f"  WARNING: next segment offset points BEYOND file end ({len(data)} bytes)")
            elif expected_next < len(data):
                print(f"  WARNING: next segment offset points BEFORE file end — {len(data)-expected_next} bytes unreachable")

        body_start = offset + 28
        raw_start  = body_start + raw_data_offset

        if has_meta:
            meta_offset = body_start
            if meta_offset + 4 > len(data):
                print("  ERROR: Cannot read object count")
            else:
                obj_count = struct.unpack_from("<I", data, meta_offset)[0]
                print(f"\n  Object count: {obj_count}")
                pos = meta_offset + 4

                for obj_i in range(obj_count):
                    if pos + 4 > len(data):
                        print(f"  ERROR: Truncated at object {obj_i} path length")
                        break
                    path_len = struct.unpack_from("<I", data, pos)[0]
                    pos += 4
                    path = data[pos:pos+path_len].decode("utf-8", errors="replace")
                    pos += path_len
                    print(f"\n  Object {obj_i}: {path}")

                    raw_idx = struct.unpack_from("<I", data, pos)[0]
                    pos += 4
                    print(f"    Raw data index: 0x{raw_idx:08X}", end="")

                    if raw_idx == 0xFFFFFFFF:
                        print(" (no raw data)")
                    elif raw_idx == 0x00000000:
                        print(" (same as previous segment)")
                    else:
                        print(f" (new definition, length={raw_idx})")
                        dtype  = struct.unpack_from("<I", data, pos)[0]; pos += 4
                        dim    = struct.unpack_from("<I", data, pos)[0]; pos += 4
                        nvals  = struct.unpack_from("<Q", data, pos)[0]; pos += 8
                        print(f"    dtype=0x{dtype:08X} dim={dim} nvals={nvals}")

                    prop_count = struct.unpack_from("<I", data, pos)[0]; pos += 4
                    print(f"    Properties: {prop_count}")
                    for _ in range(prop_count):
                        pname_len = struct.unpack_from("<I", data, pos)[0]; pos += 4
                        pname = data[pos:pos+pname_len].decode("utf-8", errors="replace"); pos += pname_len
                        ptype = struct.unpack_from("<I", data, pos)[0]; pos += 4
                        print(f"      {pname} (type=0x{ptype:X})")
                        if ptype == 0x20:  # string
                            slen = struct.unpack_from("<I", data, pos)[0]; pos += 4
                            pos += slen
                        else:
                            pos += 4  # assume 4-byte scalar

        if has_raw:
            print(f"\n  Raw data starts at absolute offset: {raw_start} (0x{raw_start:X})")
            raw_size = expected_next - raw_start
            print(f"  Raw data size: {raw_size} bytes")
            sample = data[raw_start:raw_start+min(32, raw_size)]
            floats = struct.unpack_from(f"<{min(8, raw_size//4)}f", sample)
            print(f"  First floats: {floats}")

        print()
        if next_seg_offset == 0xFFFFFFFFFFFFFFFF:
            break
        offset = expected_next
        seg_num += 1

if __name__ == "__main__":
    parse_tdms(sys.argv[1] if len(sys.argv) > 1 else "upper_stage_control_10014_20260508_070252.tdms")