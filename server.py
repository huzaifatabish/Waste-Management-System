"""
server.py - bridge between the web GUI (index.html) and the records/*.txt files.

A web page cannot write files on disk by itself, so this small server does it.
It reads and writes EXACTLY the same comma-separated format as src/storage.cpp,
so the C++ console app (wms.exe) and the GUI always share the same data.
The C++ source files are not changed.

Run:   python server.py        (or double-click start_gui.bat)
Then open http://localhost:8000
"""
import json
import os
import re
import webbrowser
from http.server import HTTPServer, BaseHTTPRequestHandler

ROOT = os.path.dirname(os.path.abspath(__file__))
REC = os.path.join(ROOT, "records")
WASTE_FILE = os.path.join(REC, "waste_records.txt")
COLLECTION_FILE = os.path.join(REC, "collection_records.txt")
FACILITY_FILE = os.path.join(REC, "facilities.txt")
ALLOCATION_FILE = os.path.join(REC, "allocations.txt")
RECYCLING_FILE = os.path.join(REC, "recycling_records.txt")

# Same order as enum Category in include/common.h
CATEGORIES = ["Plastic", "Paper", "Glass", "Metal", "Organic", "E-waste", "Other"]
FACILITY_TYPES = ["Recycling", "Composting", "Sorting", "Landfill"]

# Same limits as include/common.h
MAX_WASTE, MAX_COLLECTIONS, MAX_FACILITIES, MAX_BATCHES = 1500, 500, 100, 500

PORT = 8000


class ApiError(Exception):
    pass


# ======================= helpers (mirror utils.cpp) =======================

def sanitize(text):
    """Trim and replace commas with spaces so the CSV line stays valid (like utils.cpp)."""
    text = str(text if text is not None else "").strip()
    return re.sub(r"\s+", " ", text.replace(",", " ")).strip()


def f2(x):
    return "%.2f" % x          # storage.cpp writes fixed << setprecision(2)


def read_lines(path):
    if not os.path.exists(path):
        return []
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        return [ln.strip() for ln in fh if ln.strip()]


def split_csv(line):
    parts = [p.strip() for p in line.split(",")]
    return parts


def write_lines(path, lines):
    os.makedirs(REC, exist_ok=True)
    with open(path, "w", encoding="utf-8") as fh:
        for ln in lines:
            fh.write(ln + "\n")


def need_text(body, key, label):
    v = sanitize(body.get(key, ""))
    if not v:
        raise ApiError(label + " is required.")
    return v


def need_num(body, key, label, allow_zero=False):
    try:
        v = float(body.get(key))
    except (TypeError, ValueError):
        raise ApiError(label + " must be a number.")
    if v != v or v < 0 or (v == 0 and not allow_zero):
        raise ApiError(label + (" cannot be negative." if allow_zero else " must be greater than 0."))
    return v


def need_int(body, key, label):
    try:
        v = int(str(body.get(key)).strip())
    except (TypeError, ValueError):
        raise ApiError(label + " must be a whole number.")
    return v


def need_cat(body, key="category"):
    v = body.get(key)
    if isinstance(v, str) and v in CATEGORIES:
        return CATEGORIES.index(v)
    try:
        c = int(v)
    except (TypeError, ValueError):
        raise ApiError("Invalid category.")
    if c < 0 or c >= len(CATEGORIES):
        raise ApiError("Invalid category.")
    return c


def to_int(s):
    return int(s)


def to_cat(s):
    c = int(s)
    if c < 0 or c >= len(CATEGORIES):
        raise ValueError("bad category")
    return c


# ======================= load (mirror storage.cpp) =======================

def load_wastes():
    out = []
    for ln in read_lines(WASTE_FILE):
        f = split_csv(ln)
        try:
            if len(f) != 5:
                raise ValueError
            out.append({"id": to_int(f[0]), "city": f[1], "zone": f[2],
                        "category": to_cat(f[3]), "quantity": float(f[4])})
        except ValueError:
            pass                                  # bad lines are skipped, like the C++ app
    return out[:MAX_WASTE]


def load_collections():
    out = []
    for ln in read_lines(COLLECTION_FILE):
        f = split_csv(ln)
        try:
            if len(f) != 8:
                raise ValueError
            out.append({"id": to_int(f[0]), "city": f[1], "zone": f[2], "category": to_cat(f[3]),
                        "quantity": float(f[4]), "team": f[5], "completed": to_int(f[6]) == 1,
                        "allocatedFacilityId": to_int(f[7])})
        except ValueError:
            pass
    return out[:MAX_COLLECTIONS]


def load_facilities():
    out = []
    for ln in read_lines(FACILITY_FILE):
        f = split_csv(ln)
        try:
            if len(f) != 6 + len(CATEGORIES):
                raise ValueError
            out.append({"id": to_int(f[0]), "name": f[1], "type": f[2], "city": f[3],
                        "capacity": float(f[4]), "currentLoad": float(f[5]),
                        "supports": [f[6 + c] == "1" for c in range(len(CATEGORIES))]})
        except ValueError:
            pass
    return out[:MAX_FACILITIES]


def load_batches():
    out = []
    for ln in read_lines(RECYCLING_FILE):
        f = split_csv(ln)
        try:
            if len(f) != 6:
                raise ValueError
            out.append({"batchId": to_int(f[0]), "facilityId": to_int(f[1]), "category": to_cat(f[2]),
                        "received": float(f[3]), "processed": float(f[4]), "recovered": float(f[5])})
        except ValueError:
            pass
    return out[:MAX_BATCHES]


def load_allocations():
    out = []
    for ln in read_lines(ALLOCATION_FILE):
        f = split_csv(ln)
        try:
            if len(f) != 4:
                raise ValueError
            out.append({"collectionId": to_int(f[0]), "facilityId": to_int(f[1]),
                        "category": to_cat(f[2]), "quantity": float(f[3])})
        except ValueError:
            pass
    return out


# ======================= save (mirror storage.cpp) =======================

def save_wastes(ws):
    write_lines(WASTE_FILE, ["%d,%s,%s,%d,%s" % (w["id"], w["city"], w["zone"], w["category"], f2(w["quantity"]))
                             for w in ws])


def save_collections(cs):
    write_lines(COLLECTION_FILE, ["%d,%s,%s,%d,%s,%s,%d,%d" % (
        c["id"], c["city"], c["zone"], c["category"], f2(c["quantity"]), c["team"],
        1 if c["completed"] else 0, c["allocatedFacilityId"]) for c in cs])


def save_facilities(fs):
    lines = []
    for f in fs:
        sup = ",".join("1" if s else "0" for s in f["supports"])
        lines.append("%d,%s,%s,%s,%s,%s,%s" % (f["id"], f["name"], f["type"], f["city"],
                                               f2(f["capacity"]), f2(f["currentLoad"]), sup))
    write_lines(FACILITY_FILE, lines)


def save_batches(bs):
    write_lines(RECYCLING_FILE, ["%d,%d,%d,%s,%s,%s" % (
        b["batchId"], b["facilityId"], b["category"], f2(b["received"]), f2(b["processed"]),
        f2(b["recovered"])) for b in bs])


def append_allocation(cid, fid, cat, qty):
    os.makedirs(REC, exist_ok=True)
    with open(ALLOCATION_FILE, "a", encoding="utf-8") as fh:   # history log: append only
        fh.write("%d,%d,%d,%s\n" % (cid, fid, cat, f2(qty)))


def next_id(items, key="id"):
    return max([x[key] for x in items] or [0]) + 1


def find(items, value, key="id"):
    for i, x in enumerate(items):
        if x[key] == value:
            return i
    return -1


def resolve_id(body, items, key, label):
    """Use the ID the user typed, or the next free one (like 'Suggested free ID')."""
    raw = body.get("id")
    if raw in (None, ""):
        return next_id(items, key)
    v = need_int(body, "id", label)
    if v <= 0:
        raise ApiError(label + " must be positive.")
    if find(items, v, key) != -1:
        raise ApiError(label + " " + str(v) + " already exists.")
    return v


# ======================= actions (mirror the C++ modules) =======================

def add_waste(body):
    ws = load_wastes()
    if len(ws) >= MAX_WASTE:
        raise ApiError("Storage full (%d records)." % MAX_WASTE)
    w = {"id": resolve_id(body, ws, "id", "Waste ID"),
         "city": need_text(body, "city", "City"), "zone": need_text(body, "zone", "Zone"),
         "category": need_cat(body), "quantity": need_num(body, "quantity", "Quantity")}
    ws.append(w)
    save_wastes(ws)
    return {"message": "Waste record %d added and saved." % w["id"]}


def update_waste(wid, body):
    ws = load_wastes()
    i = find(ws, wid)
    if i == -1:
        raise ApiError("Record not found.")
    ws[i].update({"city": need_text(body, "city", "City"), "zone": need_text(body, "zone", "Zone"),
                  "category": need_cat(body), "quantity": need_num(body, "quantity", "Quantity")})
    save_wastes(ws)
    return {"message": "Record %d updated." % wid}


def delete_waste(wid):
    ws = load_wastes()
    i = find(ws, wid)
    if i == -1:
        raise ApiError("Record not found.")
    ws.pop(i)
    save_wastes(ws)
    return {"message": "Record %d deleted." % wid}


def clear_wastes():
    # Empties records/waste_records.txt only - the CSV files in datasets/ are never touched.
    n = len(load_wastes())
    save_wastes([])
    return {"message": "Cleared %d waste records. Dataset CSV files untouched." % n}


def add_collection(body):
    cs = load_collections()
    if len(cs) >= MAX_COLLECTIONS:
        raise ApiError("Storage full (%d collections)." % MAX_COLLECTIONS)
    c = {"id": resolve_id(body, cs, "id", "Collection ID"),
         "city": need_text(body, "city", "City"), "zone": need_text(body, "zone", "Zone"),
         "category": need_cat(body), "quantity": need_num(body, "quantity", "Quantity"),
         "team": need_text(body, "team", "Team"), "completed": False, "allocatedFacilityId": -1}
    cs.append(c)
    save_collections(cs)
    return {"message": "Collection %d added. Status: PENDING" % c["id"]}


def complete_collection(cid):
    cs = load_collections()
    i = find(cs, cid)
    if i == -1:
        raise ApiError("Collection not found.")
    if cs[i]["completed"]:
        return {"message": "Collection is already COMPLETED."}
    cs[i]["completed"] = True
    save_collections(cs)
    return {"message": "Collection %d marked COMPLETED." % cid}


def delete_collection(cid):
    """Same rule as collection.cpp: allocated collections are part of a facility's load, so they stay."""
    cs = load_collections()
    i = find(cs, cid)
    if i == -1:
        raise ApiError("Collection %d not found." % cid)
    if cs[i]["allocatedFacilityId"] != -1:
        raise ApiError("Cannot delete: collection is allocated to facility %d and its waste is part of "
                       "that facility's load." % cs[i]["allocatedFacilityId"])
    cs.pop(i)
    save_collections(cs)
    return {"message": "Collection %d deleted." % cid}


def add_facility(body):
    fs = load_facilities()
    if len(fs) >= MAX_FACILITIES:
        raise ApiError("Storage full.")
    ftype = sanitize(body.get("type"))
    if ftype not in FACILITY_TYPES:
        raise ApiError("Type must be one of: " + ", ".join(FACILITY_TYPES))
    if ftype == "Landfill":
        supports = [True] * len(CATEGORIES)          # landfills accept every category
    else:
        chosen = body.get("supports") or []
        supports = [CATEGORIES[c] in chosen for c in range(len(CATEGORIES))]
        if not any(supports):
            raise ApiError("Select at least one accepted category.")
    f = {"id": resolve_id(body, fs, "id", "Facility ID"),
         "name": need_text(body, "name", "Name"), "type": ftype, "city": need_text(body, "city", "City"),
         "capacity": need_num(body, "capacity", "Capacity"), "currentLoad": 0.0, "supports": supports}
    fs.append(f)
    save_facilities(fs)
    return {"message": "Facility %d added. Capacity %s t, load 0.0 t." % (f["id"], f2(f["capacity"]))}


def delete_facility(fid):
    fs = load_facilities()
    i = find(fs, fid)
    if i == -1:
        raise ApiError("Facility %d not found." % fid)
    if fs[i]["currentLoad"] > 0:
        raise ApiError("Facility still holds %s t of waste. Process it first." % f2(fs[i]["currentLoad"]))
    lc = sum(1 for c in load_collections() if c["allocatedFacilityId"] == fid)
    lb = sum(1 for b in load_batches() if b["facilityId"] == fid)
    if lc or lb:
        raise ApiError("Cannot delete: %d collection(s) and %d recycling batch(es) refer to this facility." % (lc, lb))
    name = fs[i]["name"]
    fs.pop(i)
    save_facilities(fs)
    return {"message": "Facility %d (%s) deleted." % (fid, name)}


def _allocate(c, fs):
    """Same rule as allocation.cpp: recycling-type first, landfill as last resort."""
    if not c["completed"]:
        raise ApiError("Collection %d is still PENDING. Complete it first." % c["id"])
    if c["allocatedFacilityId"] != -1:
        raise ApiError("Collection %d is already allocated to facility %d." % (c["id"], c["allocatedFacilityId"]))
    for pass_no in (0, 1):
        for f in fs:
            is_landfill = f["type"] == "Landfill"
            if (pass_no == 0 and is_landfill) or (pass_no == 1 and not is_landfill):
                continue
            if not f["supports"][c["category"]]:
                continue
            if c["quantity"] <= f["capacity"] - f["currentLoad"]:
                f["currentLoad"] += c["quantity"]
                c["allocatedFacilityId"] = f["id"]
                append_allocation(c["id"], f["id"], c["category"], c["quantity"])
                return f
    raise ApiError("No compatible facility has %s t free. Collection %d stays unallocated." % (f2(c["quantity"]), c["id"]))


def allocate(body):
    cs, fs = load_collections(), load_facilities()
    if body.get("all"):
        done, failed = 0, 0
        for c in cs:
            if not c["completed"] or c["allocatedFacilityId"] != -1:
                continue
            try:
                _allocate(c, fs)
                done += 1
            except ApiError:
                failed += 1
        if done + failed == 0:
            return {"message": "No completed, unallocated collections."}
        save_collections(cs)
        save_facilities(fs)
        return {"message": "%d allocated, %d could not be allocated." % (done, failed)}
    cid = need_int(body, "collectionId", "Collection ID")
    i = find(cs, cid)
    if i == -1:
        raise ApiError("Collection not found.")
    f = _allocate(cs[i], fs)
    save_collections(cs)
    save_facilities(fs)
    msg = "%s t allocated to facility %d (%s). New load: %s/%s" % (
        f2(cs[i]["quantity"]), f["id"], f["name"], f2(f["currentLoad"]), f2(f["capacity"]))
    if f["type"] == "Landfill":
        msg += "  (Sent to a landfill: this waste will not be recycled.)"
    return {"message": msg}


def add_batch(body):
    bs, fs = load_batches(), load_facilities()
    if len(bs) >= MAX_BATCHES:
        raise ApiError("Storage full.")
    bid = resolve_id(body, bs, "batchId", "Batch ID")
    fi = find(fs, need_int(body, "facilityId", "Facility ID"))
    if fi == -1:
        raise ApiError("Facility not found.")
    f = fs[fi]
    if f["currentLoad"] <= 0:
        raise ApiError("Facility %d has no waste waiting (load 0). Allocate collections to it first." % f["id"])
    cat = need_cat(body)
    if not f["supports"][cat]:
        raise ApiError("%s does not accept %s." % (f["name"], CATEGORIES[cat]))
    rec = need_num(body, "received", "Received")
    if rec > f["currentLoad"]:
        raise ApiError("Cannot receive more than the facility's load (%s t)." % f2(f["currentLoad"]))
    proc = need_num(body, "processed", "Processed", allow_zero=True)
    if proc > rec:
        raise ApiError("Processed cannot exceed received (%s)." % f2(rec))
    recov = need_num(body, "recovered", "Recovered", allow_zero=True)
    if recov > proc:
        raise ApiError("Recovered cannot exceed processed (%s)." % f2(proc))
    bs.append({"batchId": bid, "facilityId": f["id"], "category": cat,
               "received": rec, "processed": proc, "recovered": recov})
    f["currentLoad"] = max(0.0, f["currentLoad"] - proc)   # processed waste leaves the facility
    save_batches(bs)
    save_facilities(fs)
    return {"message": "Batch %d saved. Facility load now %s / %s t." % (bid, f2(f["currentLoad"]), f2(f["capacity"]))}


def all_data():
    return {"categories": CATEGORIES, "wastes": load_wastes(), "collections": load_collections(),
            "facilities": load_facilities(), "batches": load_batches(), "allocations": load_allocations()}


# ======================= HTTP =======================

ROUTES = [
    ("DELETE", r"^/api/waste$",                     lambda m, b: clear_wastes()),
    ("POST",   r"^/api/waste$",                     lambda m, b: add_waste(b)),
    ("PUT",    r"^/api/waste/(\d+)$",               lambda m, b: update_waste(int(m.group(1)), b)),
    ("DELETE", r"^/api/waste/(\d+)$",               lambda m, b: delete_waste(int(m.group(1)))),
    ("POST",   r"^/api/collections$",               lambda m, b: add_collection(b)),
    ("POST",   r"^/api/collections/(\d+)/complete$", lambda m, b: complete_collection(int(m.group(1)))),
    ("DELETE", r"^/api/collections/(\d+)$",         lambda m, b: delete_collection(int(m.group(1)))),
    ("POST",   r"^/api/facilities$",                lambda m, b: add_facility(b)),
    ("DELETE", r"^/api/facilities/(\d+)$",          lambda m, b: delete_facility(int(m.group(1)))),
    ("POST",   r"^/api/allocate$",                  lambda m, b: allocate(b)),
    ("POST",   r"^/api/recycling$",                 lambda m, b: add_batch(b)),
]


class Handler(BaseHTTPRequestHandler):
    def _send(self, code, payload, ctype="application/json"):
        data = payload if isinstance(payload, bytes) else json.dumps(payload).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        path = self.path.split("?")[0]
        if path in ("/", "/index.html"):
            with open(os.path.join(ROOT, "index.html"), "rb") as fh:
                self._send(200, fh.read(), "text/html; charset=utf-8")
        elif path == "/api/data":
            self._send(200, all_data())
        else:
            self._send(404, {"error": "Not found"})

    def _handle(self, method):
        path = self.path.split("?")[0]
        try:
            length = int(self.headers.get("Content-Length") or 0)
            body = json.loads(self.rfile.read(length) or b"{}") if length else {}
        except ValueError:
            return self._send(400, {"error": "Bad JSON"})
        for meth, pattern, fn in ROUTES:
            m = re.match(pattern, path)
            if m and meth == method:
                try:
                    return self._send(200, fn(m, body))
                except ApiError as e:
                    return self._send(400, {"error": str(e)})
                except OSError as e:
                    return self._send(500, {"error": "Cannot write records file: %s" % e})
        self._send(404, {"error": "Not found"})

    def do_POST(self):
        self._handle("POST")

    def do_PUT(self):
        self._handle("PUT")

    def do_DELETE(self):
        self._handle("DELETE")

    def log_message(self, fmt, *args):
        if self.command != "GET":
            print("  %s %s -> %s" % (self.command, self.path, args[1] if len(args) > 1 else ""))


if __name__ == "__main__":
    os.chdir(ROOT)
    server = HTTPServer(("127.0.0.1", PORT), Handler)
    url = "http://localhost:%d" % PORT
    print("Urban WMS GUI running at " + url)
    print("Data is saved to: " + REC)
    print("Press Ctrl+C to stop.")
    try:
        webbrowser.open(url)
    except Exception:
        pass
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nServer stopped.")
