import dash
import dash_bootstrap_components as dbc
from dash import dcc, html, dash_table
from dash.dependencies import Input, Output
import collections
import struct
import socket
import threading

# Buffer to store the last 20 packets
data_buffer = collections.deque(maxlen=20)
stats = {"total": 0}

def telemetry_receiver():
    # Set to 5000 if connecting to Python sender, 6000 if receiving from C server forwarder
    listen_addr = ('127.0.0.1', 6000) 
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    
    try:
        sock.bind(listen_addr)
        sock.listen(1)
        print(f"Mission Control listening on {listen_addr}...")
        conn, _ = sock.accept()
        
        while True:
            try:
                # recv(25) matches the exact size of sequencer_ipc_t
                raw = conn.recv(25, socket.MSG_WAITALL)
                if not raw or len(raw) < 25:
                    break
                
                # UNPACKING THE C STRUCT:
                # >     : Big-Endian (Network Byte Order)
                # I     : timestamp (uint32)
                # B B B : phase_id, cmd_source, sequence_id (uint8)
                # H     : command_id (uint16)
                # B     : checksum (uint8)
                # Bx7   : computer, category, module, sub, valve, state (uint8)
                # 8B    : engine_id[8] (uint8 array)
                # B     : engine_count (uint8)
                d = struct.unpack(">I B B B H B B B B B B B 8B B", raw)
                
                # Checksum Verification (Byte 9 is the Checksum)
                payload_for_cs = raw[:9] + b'\x00' + raw[10:25]
                calc_cs = 0
                for b in payload_for_cs:
                    calc_cs ^= b
                
                # Format engine IDs for readability
                engine_list = ", ".join(map(str, d[12:12+d[19] if d[19] <= 8 else 8]))

                packet_data = {
                    "ts": d[0],
                    "phase": d[1],
                    "seq": d[3],
                    "cmd": d[4],
                    "cs_rx": hex(d[5]),
                    "cs_calc": hex(calc_cs),
                    "cs_status": "✅" if d[5] == calc_cs else "❌",
                    "state": d[11],
                    "engines": engine_list,
                    "count": d[20],
                    "raw_hex": raw.hex().upper()
                }
                
                stats["total"] += 1
                data_buffer.appendleft(packet_data)
            except Exception as e:
                print(f"Stream Error: {e}")
                break
    finally:
        sock.close()

threading.Thread(target=telemetry_receiver, daemon=True).start()

app = dash.Dash(__name__, external_stylesheets=[dbc.themes.CYBORG])

app.layout = dbc.Container([
    dbc.Row(html.H1("🚀 SEQUENCER TELEMETRY AUDIT", className="text-center my-4 text-info")),
    dbc.Row(dbc.Col(html.H3(id="total-counter", className="text-success"), width=12), className="mb-2"),

    dbc.Row([
        dbc.Col([
            dash_table.DataTable(
                id='data-table',
                columns=[
                    {"name": "Timestamp", "id": "ts"},
                    {"name": "Phase", "id": "phase"},
                    {"name": "Seq", "id": "seq"},
                    {"name": "Cmd ID", "id": "cmd"},
                    {"name": "RX CS", "id": "cs_rx"},
                    {"name": "CALC CS", "id": "cs_calc"},
                    {"name": "Valid", "id": "cs_status"},
                    {"name": "State", "id": "state"},
                    {"name": "Active Engines", "id": "engines"},
                    {"name": "Count", "id": "count"},
                    {"name": "Raw Hex Stream", "id": "raw_hex"},
                ],
                style_header={'backgroundColor': '#1a1a1a', 'color': 'white', 'fontWeight': 'bold'},
                style_cell={'backgroundColor': '#111', 'color': '#00bc8c', 'textAlign': 'left', 'fontFamily': 'monospace', 'fontSize': '12px'},
                style_data_conditional=[
                    {'if': {'column_id': 'cs_status', 'filter_query': '{cs_status} eq "❌"'}, 'color': '#ff4136', 'fontWeight': 'bold'}
                ]
            )
        ])
    ]),
    dcc.Interval(id='timer', interval=250)
], fluid=True)

@app.callback(
    [Output("data-table", "data"), Output("total-counter", "children")],
    [Input("timer", "n_intervals")]
)
def update_ui(n):
    return list(data_buffer), f"TOTAL PACKETS PROCESSED: {stats['total']}"

if __name__ == '__main__':
    app.run(port=8050)