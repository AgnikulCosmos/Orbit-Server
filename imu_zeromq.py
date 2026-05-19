import zmq
import struct

context = zmq.Context()
socket  = context.socket(zmq.SUB)
socket.connect("tcp://127.0.0.1:7000")
socket.setsockopt(zmq.SUBSCRIBE, b"upper_stage_imu")

print("Subscribed to 'upper_stage_imu' on tcp://127.0.0.1:7000 ...")

while True:
    parts = socket.recv_multipart()
    if len(parts) != 2:
        print(f"Unexpected parts: {len(parts)}")
        continue

    topic = parts[0].decode("utf-8")
    data  = parts[1]

    print(f"Topic  : {topic}")
    print(f"Raw len: {len(data)} bytes")

    if len(data) >= 65:
        ph        = struct.unpack_from("B",  data, 0)[0]
        timestamp = struct.unpack_from("<I", data, 1)[0]
        print(f"ph       : {ph}")
        print(f"timestamp: {timestamp}")
        for i in range(12):
            offset = 5 + i * 5
            pid   = struct.unpack_from("B",  data, offset)[0]
            pdata = struct.unpack_from("<I", data, offset + 1)[0]
            print(f"  body[{i:02d}] pid={pid} pdata={pdata}")
    else:
        print(f"WARNING: unexpected size {len(data)} bytes")

    print("─" * 40)