# Urban WMS — Urban Waste Collection & Recycling Management System

**Project documentation**
Programming Fundamentals Lab · AIR University · 1st Semester

This document explains what the project is, the problem it solves, how it works from start to finish, and what every function in the code does. Someone who has never seen the project should be able to read it and understand both the idea and the implementation.

---

## Table of Contents

1. [Problem Statement](#1-problem-statement)
2. [Our Idea](#2-our-idea)
3. [System Architecture](#3-system-architecture)
4. [How the System Works (Flow)](#4-how-the-system-works-flow)
5. [Key Features](#5-key-features)
6. [Business Rules](#6-business-rules)
7. [Data and Storage](#7-data-and-storage)
8. [Modules and Functions](#8-modules-and-functions)
9. [Sample Data (Demo Scenario)](#9-sample-data-demo-scenario)
10. [Project Structure](#10-project-structure)
11. [How to Build and Run](#11-how-to-build-and-run)
12. [Programming Concepts Used](#12-programming-concepts-used)
13. [Team and Module Ownership](#13-team-and-module-ownership)
14. [Limitations and Future Improvements](#14-limitations-and-future-improvements)
15. [Conclusion](#15-conclusion)
16. [Summary](#16-summary)

---

## 1. Problem Statement

Cities produce huge amounts of solid waste every day: plastic, paper, glass, metal, organic and electronic waste. Managing it involves several separate steps, and in many cities each step is tracked separately, often on paper or in scattered spreadsheets:

- **How much waste** is generated, where, and of what type?
- **Which collection team** picked up which waste, and is the pickup still pending or completed?
- **Which facility** (recycling plant, composting plant, sorting center, landfill) should receive the collected waste, and does it have space?
- **How much is actually recycled** at each facility, and how efficient is that process?
- **What do the numbers say overall**, by city, country, category, facility and status?

When these steps are not connected, waste ends up in landfills even when a recycling facility had room for it, facilities become overloaded, and decision-makers have no reliable data.

**The problem:** build a small ERP-style system that manages the whole waste lifecycle, from generation, collection and allocation to recycling and reporting, in one place. It should enforce realistic rules, save data permanently, and produce useful reports.

---

## 2. Our Idea

We built **Urban WMS**, a waste management system that follows waste through its full lifecycle:

```
Waste generated  →  Collected by a team  →  Sent to a facility  →  Recycled  →  Reported
```

The core ideas:

- **One connected flow.** Each stage depends on the one before it. A collection must be completed before it can be allocated, and a facility must hold waste before a recycling batch can be logged. This keeps the data realistic and consistent.
- **Recycling first, landfill last.** When completed waste is allocated, the system first looks for a recycling, composting or sorting facility that accepts that waste type and has free capacity. A landfill is used only if nothing else fits, and the system warns when that happens.
- **Real-world data.** Instead of made-up numbers, the system imports the World Bank's **What a Waste 3.0** global dataset: 993 records covering 197 cities in 133 countries and about 155.8 million tons of waste.
- **Two interfaces, one set of data.** A colored C++ console application, which is the main project, and a web dashboard (GUI) for presenting the data with charts. Both read and write the **same text files**, so a change made in one appears in the other.
- **Permanent storage with plain text files.** All records live in simple comma-separated `.txt` files that are easy to open, read and check.

---

## 3. System Architecture

```
                 ┌──────────────────────────────┐
                 │     datasets/*.csv           │  World Bank data (read-only)
                 └──────────────┬───────────────┘
                                │ import (console only)
                                ▼
┌──────────────────┐   read/write   ┌───────────────────────┐   read/write   ┌─────────────────────┐
│  C++ Console App │ ◄────────────► │   records/*.txt       │ ◄────────────► │  server.py (Python) │
│  (wms.exe)       │                │   shared data files   │                │  small HTTP bridge  │
└────────┬─────────┘                └───────────────────────┘                └──────────┬──────────┘
         │ writes                                                                       │ JSON API
         ▼                                                                              ▼
┌──────────────────┐                                                        ┌─────────────────────┐
│  reports/*.txt   │                                                        │  index.html (GUI)   │
│  saved reports   │                                                        │  dashboard + charts │
└──────────────────┘                                                        └─────────────────────┘
```

| Part | Technology | Role |
|---|---|---|
| Console application | C++11 (MinGW g++) | The main project: menus, all modules, business rules, reports |
| Record files | Plain `.txt`, comma separated | Permanent storage shared by both interfaces |
| Datasets | CSV files from the World Bank | Real waste data to import and browse |
| Data server | Python 3 (standard library only) | Lets the browser read and write the `.txt` files |
| Web GUI | HTML, CSS, JavaScript, Chart.js | Visual dashboard, forms and charts for presentation |

**Why a Python server?** A web page in a browser cannot write files on disk by itself. `server.py` is a small bridge: it serves the page and reads and writes `records/*.txt` in **exactly the same format** as `storage.cpp`. It also applies the same rules as the C++ modules.

---

## 4. How the System Works (Flow)

### 4.1 Program lifecycle (console)

```
Start wms.exe
   │
   ├─ enableColors()        turn on colored output in the Windows console
   ├─ printBanner()         show the title
   ├─ loadAll()             read all records/*.txt files into arrays in memory
   │
   ▼
Main menu (loop) ─────────────────────────────────────────────┐
   1. Dataset Management       → datasetMenu()                │
   2. Waste Classification     → wasteMenu()                  │
   3. Collection Management    → collectionMenu()             │  each sub-menu loops until
   4. Facility Management      → facilityMenu()               │  the user picks 0 (Back)
   5. Resource Allocation      → allocationMenu()             │
   6. Recycling Operations     → recyclingMenu()              │
   7. Reports and Analytics    → reportsMenu()                │
   8. Exit                     → saveAll() and quit ──────────┘
```

Every change (add, update, delete, allocate...) is **saved to its file immediately**, so no data is lost even if the program is closed unexpectedly. Exit saves everything once more as a safety net.

### 4.2 Waste lifecycle (the business flow)

```
 ┌──────────────┐     ┌───────────────┐     ┌───────────────┐     ┌──────────────┐     ┌───────────┐
 │ WASTE RECORD │ ──► │  COLLECTION   │ ──► │  COLLECTION   │ ──► │  ALLOCATED   │ ──► │ RECYCLING │
 │ (generated)  │     │   PENDING     │     │  COMPLETED    │     │ to facility  │     │   BATCH   │
 └──────────────┘     └───────────────┘     └───────────────┘     └──────────────┘     └───────────┘
   imported or         team assigned,        team finished          facility load       load reduced,
   added by hand       can change team       the pickup             increases           recovery rate
                                                                                         calculated
                                         ▼ all stages feed ▼
                                      ┌─────────────────────┐
                                      │  REPORTS & CHARTS   │
                                      └─────────────────────┘
```

**Step by step:**

1. **Waste records** describe how much waste of each category a city generates. They are imported from the World Bank CSV or added by hand.
2. **Collections** record waste picked up by a team in a city/zone. A collection can be typed in, or created from a waste record (it can't collect more than the record holds). Every collection starts as **PENDING**.
3. When the team finishes, the collection is marked **COMPLETED**. Only completed collections can move on.
4. **Allocation** sends a completed collection to a facility in two passes:
   - **Pass 1:** go through recycling, composting and sorting facilities in order, and pick the first that accepts the category and has `free capacity ≥ quantity`.
   - **Pass 2:** only if pass 1 failed, try landfills the same way.
   - The facility's load increases, the collection is marked allocated, and a line is added to the allocation history log.
5. **Recycling batches** record what a facility did with its waste: received, processed and recovered tons. Processed waste leaves the facility, so its load decreases and capacity is freed for new allocations.
6. **Reports** summarize everything: waste by city, country and category, facility usage, collection status and recycling efficiency.

### 4.3 How the GUI fits in

```
Browser (index.html) ──fetch()──► server.py ──read/write──► records/*.txt ◄── wms.exe
        ▲                              │
        └──────── JSON response ───────┘
```

After every change, the GUI reloads all data from the server, so the screen always shows what is actually in the files.

---

## 5. Key Features

### Console application (C++)

**Dataset management**
- Import `waste_generation.csv` (append to or replace existing records), skipping bad rows safely
- View a city's waste composition as colored bar charts
- View a country's waste treatment statistics (recycling, composting, landfill, open dumping...)
- Dataset file summary (row counts, missing-file check)
- Clear waste records without touching the original CSV files

**Waste classification**
- Add, view (paginated, 20 rows at a time), search, update and delete waste records
- Search by ID, city, zone/country or category (partial, case-insensitive)
- 7 categories: Plastic, Paper, Glass, Metal, Organic, E-waste, Other

**Collection management**
- Add a collection, or create one from an existing waste record
- Assign or change the collection team (only while pending)
- Mark collections completed
- Search by city/zone; view all, pending only or completed only

**Facility management**
- Add, view, search, update and delete facilities
- 4 types: Recycling, Composting, Sorting, Landfill
- Each facility has a capacity, a current load and a list of accepted categories
- Landfills accept everything automatically
- Safe delete: refused while the facility holds waste or is referenced by other records

**Resource allocation**
- Allocate a single collection or auto-allocate all completed collections
- Recycling first, landfill last, with a capacity check
- Shows compatible facilities for a category
- Allocation history log

**Recycling operations**
- Record batches with received, processed and recovered tons
- Automatic remaining-waste and recovery-rate calculation
- View all batches or one facility's batches, with totals

**Reports and analytics** (shown in color and saved to `reports/*.txt`)
- Waste by city and by zone/country (top N), by category (with text bar charts)
- Facility capacity and usage, collection status, recycling efficiency per facility
- "Generate all reports" in one step

**General**
- Colored console output (menus, messages, categories, usage levels)
- Fully validated input: the program never crashes on wrong input
- Live status bar on the main menu (record counts, pending collections)

### Web GUI (index.html + server.py)

- **Dashboard:** five headline figures (waste tracked, cities, collections, facility utilisation, recovery rate), category donut chart, top-10 cities chart, collection pipeline, facility capacity bars, recent recycling batches
- **Waste Records:** search, category filter, sorting, pagination (25 per page), add/edit/delete
- **Collections:** status filter tabs with counts, create, mark completed, allocate, delete (unallocated only)
- **Facilities:** cards with utilisation bar, capacity/load/free, accepted categories, add/delete
- **Allocations:** history table, tons allocated, % diverted from landfill, single or bulk allocation
- **Recycling:** totals, per-batch recovery rate bars, log a new batch
- **Reports:** the same six reports as the console app, each with a chart and a table, and a Print button
- **Data Sources:** dataset summary, CSV files, record file formats with live row counts

---

## 6. Business Rules

These rules are enforced by both the console app and the GUI server:

| # | Rule |
|---|---|
| 1 | IDs must be **unique and positive**. Quantities and capacities must be **greater than 0**. |
| 2 | A new collection always starts as **PENDING** and **unallocated**. |
| 3 | A collection's team can only be changed while it is **pending**. |
| 4 | A collection must be **COMPLETED** before allocation, and can be allocated **only once**. |
| 4a | A collection can be deleted only while it is **unallocated** (pending or completed). |
| 5 | Allocation picks the **first** facility that accepts the category and where `currentLoad + quantity ≤ capacity`. |
| 6 | **Recycling, composting and sorting** facilities are tried first; **landfills** are only a last resort. |
| 7 | Landfills accept **every** category. Other facilities must accept **at least one**. |
| 8 | A facility's capacity can't be lowered **below its current load**. |
| 9 | A facility can't be deleted while it **holds waste** or is **referenced** by a collection or batch. |
| 10 | A recycling batch must satisfy `recovered ≤ processed ≤ received ≤ facility load`. |
| 11 | Processing reduces the facility load: `currentLoad -= processed`. |
| 12 | `Remaining = received − processed` and `Recovery rate = recovered / processed × 100` (0 if processed is 0). |
| 13 | Commas typed by the user are replaced with spaces so the comma-separated files stay valid. |

---

## 7. Data and Storage

### 7.1 Record files (`records/`)

One record per line, fields separated by commas, numbers with 2 decimals.

| File | Fields | Written |
|---|---|---|
| `waste_records.txt` | id, city, zone, category, quantity | Rewritten on change |
| `collection_records.txt` | id, city, zone, category, quantity, team, completed (0/1), allocatedFacilityId (−1 = none) | Rewritten on change |
| `facilities.txt` | id, name, type, city, capacity, currentLoad, then 7 flags (0/1): plastic, paper, glass, metal, organic, ewaste, other | Rewritten on change |
| `allocations.txt` | collectionId, facilityId, category, quantity | **Appended** (history log) |
| `recycling_records.txt` | batchId, facilityId, category, received, processed, recovered | Rewritten on change |

**Category numbers:** 0 Plastic · 1 Paper · 2 Glass · 3 Metal · 4 Organic · 5 E-waste · 6 Other

Example line from `facilities.txt`:
```
1,GreenCycle Recycling Hub,Recycling,Karachi,150.00,45.50,1,1,1,1,0,0,0
```
This reads as: ID 1, GreenCycle Recycling Hub, a recycling facility in Karachi, capacity 150 t, current load 45.5 t, accepting Plastic, Paper, Glass and Metal.

### 7.2 Datasets (`datasets/`), read-only

Source: World Bank, *What a Waste 3.0 Global Database*, CC BY 4.0.

| File | Rows | Content |
|---|---|---|
| `waste_generation.csv` | 993 | city, country, category, quantity_tons. Tons per category = city total × composition share |
| `waste_composition.csv` | 244 | Per-city waste mix in percent, population and yearly total |
| `recycling_statistics.csv` | 201 | Per-country treatment shares: recycling, compost, incineration, landfill, open dump, collection coverage |

Notes:
- The dataset has no zones, so imported records use the **country** as the zone.
- Blank cells mean **"not reported"**. They are shown as such and never treated as 0.
- In memory, records are stored in **fixed-size arrays of structs** (limits: 1500 waste, 500 collections, 100 facilities, 500 batches).

### 7.3 Reports (`reports/`)

`city_report.txt`, `zone_report.txt`, `category_report.txt`, `facility_report.txt`, `collection_report.txt`, `recycling_report.txt`. These are generated by the console app as plain text with no color codes, ready to print or attach.

---

## 8. Modules and Functions

Every function in the project, grouped by file. Functions marked *(internal)* are `static`, so they are only used inside their own file.

### 8.1 `main.cpp`: entry point and main menu

| Function | What it does |
|---|---|
| `printBanner()` *(internal)* | Prints the program title once at startup. |
| `printStatusBar()` *(internal)* | Shows a one-line count of all records (and pending collections) above the main menu. |
| `main()` | Enables colors, loads all files, runs the main menu loop and calls each module's menu; saves everything on Exit. |

### 8.2 `globals.cpp` + `common.h`: shared data

No functions. `common.h` defines the `Category` enum, the four structs (`WasteRecord`, `CollectionRecord`, `Facility`, `RecyclingBatch`) and the array limits. `globals.cpp` defines the global arrays and their counters exactly once, and every other file reaches them through `extern`.

### 8.3 `utils.cpp`: input, conversion and display helpers

| Function | What it does |
|---|---|
| `enableColors()` | Turns on ANSI color support in the Windows console using the Windows API. |
| `trim(text)` | Removes spaces from both ends of a string so input compares cleanly. |
| `toLower(text)` | Returns a lowercase copy, used for case-insensitive comparisons. |
| `sanitize(text)` | Replaces commas with spaces so user text can't break the CSV files. |
| `containsIgnoreCase(text, part)` | True if `part` appears anywhere in `text`, ignoring case; powers all name searches. |
| `fit(text, width)` | Cuts text to a column width (adds `..`) so tables stay aligned. |
| `splitCSV(line, fields, max)` | Splits a comma-separated line into fields using `stringstream` + `getline`; returns the field count. |
| `toInt(text)` | Converts text to an int; throws `invalid_argument` if it isn't a clean whole number. |
| `toDouble(text)` | Same as `toInt` but for decimal numbers. |
| `toStr(int)` / `toStr(double, decimals)` | Convert numbers to strings for building messages (written by hand because old MinGW lacks `to_string`). |
| `printTitle(title)` | Prints a highlighted heading bar for menus and screens. |
| `printOK / printError / printWarn / printInfo(msg)` | Print consistent colored status messages (green / red / yellow / blue). |
| `printLine(length, ch)` | Prints a separator line under table headers. |
| `bar(percent, width)` | Builds a text bar like `#####.....` to show percentages in the console. |
| `percentColor(percent)` | Green / yellow / red depending on how full something is. |
| `categoryName(category)` | Converts a category number into its name ("Plastic", ...). |
| `categoryColor(category)` | Gives each category its own console color. |
| `parseCategory(name)` | Converts a category name back into its number (−1 if unknown); used during import. |
| `readLine(prompt, allowEmpty)` | Reads a whole line of input, re-asks if empty, removes commas; saves and exits cleanly if input ends. |
| `readInt(prompt)` | Keeps asking until a valid whole number is entered. |
| `readIntRange(prompt, low, high)` | Reads a number within a range; used for every menu choice. |
| `readPositiveDouble(prompt)` | Reads a number greater than 0 (quantities, capacities). |
| `readNonNegativeDouble(prompt)` | Reads a number that is 0 or more (processed, recovered). |
| `readYesNo(prompt)` | Asks a y/n question and returns true or false. |
| `readCategory()` | Shows the numbered category list and returns the chosen `Category`. |
| `pauseScreen()` | Waits for Enter before continuing. |

### 8.4 `storage.cpp`: loading and saving files

| Function | What it does |
|---|---|
| `loadWastes()` *(internal)* | Reads `waste_records.txt` into `wastes[]`; bad lines are skipped and counted. |
| `loadCollections()` *(internal)* | Reads `collection_records.txt` into `collections[]`. |
| `loadFacilities()` *(internal)* | Reads `facilities.txt`, including the 7 accepted-category flags. |
| `loadBatches()` *(internal)* | Reads `recycling_records.txt` into `batches[]`. |
| `loadAll()` | Resets all counts and loads every record file at startup. |
| `openForWrite(out, path)` *(internal)* | Opens a file for writing with 2-decimal format; prints a clear error on failure. |
| `saveWastes()` | Rewrites `waste_records.txt` from the array. |
| `saveCollections()` | Rewrites `collection_records.txt`. |
| `saveFacilities()` | Rewrites `facilities.txt`. |
| `saveBatches()` | Rewrites `recycling_records.txt`. |
| `saveAll()` | Saves all four files and reports whether every save succeeded (used on exit). |
| `appendAllocation(...)` | Adds one line to the allocation history log using append mode (`ios::app`). |

### 8.5 `dataset.cpp`: World Bank dataset (Module 1)

| Function | What it does |
|---|---|
| `importWasteGeneration()` | Imports `waste_generation.csv` into waste records (append or replace), skipping and counting bad rows. |
| `viewCityComposition()` *(internal)* | Searches a city in `waste_composition.csv` and shows its waste mix as colored bars. |
| `viewCountryRecycling()` *(internal)* | Searches a country in `recycling_statistics.csv` and shows how it treats its waste. |
| `countDataRows(path)` *(internal)* | Counts data rows in a CSV (header excluded); −1 if the file is missing. |
| `datasetSummary()` *(internal)* | Lists each dataset file with its row count or MISSING. |
| `clearWasteRecords()` *(internal)* | Empties `waste_records.txt` after confirmation; the CSVs are never changed. |
| `datasetMenu()` | Menu loop for dataset management. |

### 8.6 `waste.cpp`: waste classification (Module 1)

| Function | What it does |
|---|---|
| `findWasteById(id)` | Linear search; returns the record's array index or −1. |
| `nextWasteId()` | Suggests the next free ID (highest ID + 1). |
| `printWasteHeader()` | Prints the waste table column titles. |
| `printWasteRow(w)` | Prints one waste record as an aligned, colored table row. |
| `nextPage(shown)` *(internal)* | Pauses every 20 rows so long lists don't scroll away; returns false if the user stops. |
| `viewAllWaste()` | Lists all waste records page by page with the total tonnage. |
| `addWaste()` *(internal)* | Reads a new record, checks the ID is unique, saves immediately. |
| `searchWaste()` *(internal)* | Searches by ID, city, zone or category (partial, case-insensitive). |
| `updateWaste()` *(internal)* | Changes one field of a record through a reference, then saves. |
| `deleteWaste()` *(internal)* | Deletes after confirmation by shifting later records left in the array. |
| `wasteMenu()` | Menu loop for waste classification. |

### 8.7 `collection.cpp`: collection management (Module 2)

| Function | What it does |
|---|---|
| `findCollectionById(id)` | Returns the collection's array index or −1. |
| `nextCollectionId()` *(internal)* | Suggests the next free collection ID. |
| `printCollectionHeader()` | Prints collection table column titles. |
| `printCollectionRow(c)` | Prints one collection with a colored PENDING/COMPLETED status and its facility. |
| `canAddCollection()` *(internal)* | Checks the fixed-size array still has room. |
| `readNewCollectionId()` *(internal)* | Asks for an ID until it is positive and unused. |
| `addCollection()` *(internal)* | Adds a collection by hand; it starts PENDING and unallocated. |
| `addCollectionFromWaste()` *(internal)* | Creates a collection from a waste record (copies city/zone/category; quantity can't exceed the record). |
| `markCompleted()` *(internal)* | Marks a pending collection as completed so it can be allocated. |
| `assignTeam()` *(internal)* | Changes the team of a pending collection. |
| `searchCollections()` *(internal)* | Finds collections by city and optionally zone. |
| `viewCollections(filter)` *(internal)* | Lists all, pending-only or completed-only collections. |
| `deleteCollection()` *(internal)* | Deletes a collection after confirmation; blocked if it is already allocated to a facility. |
| `collectionMenu()` | Menu loop for collection management. |

### 8.8 `facility.cpp`: facility management (Module 2)

| Function | What it does |
|---|---|
| `findFacilityById(id)` | Returns the facility's array index or −1. |
| `supportedList(f)` *(internal)* | Builds a short colored list of accepted categories for the table. |
| `printFacilityHeader()` | Prints facility table column titles. |
| `printFacilityRow(f)` | Prints one facility with load, capacity, colored % used and accepted categories. |
| `readSupportedCategories(f)` *(internal)* | Asks y/n per category until at least one is accepted. |
| `readFacilityType()` *(internal)* | Lets the user pick one of the 4 facility types. |
| `addFacility()` *(internal)* | Adds a facility (landfills accept all categories); starts with load 0. |
| `deleteFacility()` *(internal)* | Deletes only if the facility is empty and not referenced by collections or batches. |
| `viewFacilities()` *(internal)* | Lists all facilities. |
| `searchFacilities()` *(internal)* | Finds facilities by ID, city or accepted category. |
| `updateFacility()` *(internal)* | Edits name, city, capacity (not below load) or accepted categories. |
| `facilityMenu()` | Menu loop for facility management. |

### 8.9 `allocation.cpp`: resource allocation (Module 2)

| Function | What it does |
|---|---|
| `allocateCollection(index, verbose)` | The core algorithm: two passes (recycling-type first, then landfills), first facility with a matching category and free capacity wins; updates load and logs it. Returns the facility index or −1. |
| `allocateOne()` *(internal)* | Allocates one collection chosen by ID and saves if it succeeded. |
| `allocateAll()` *(internal)* | Auto-allocates every completed, unallocated collection and reports each result. |
| `showCompatible()` *(internal)* | Lists all facilities that accept a chosen category. |
| `viewAllocationLog()` *(internal)* | Reads `allocations.txt` and prints the allocation history with totals. |
| `allocationMenu()` | Menu loop for resource allocation. |

### 8.10 `recycling.cpp`: recycling operations (Module 3)

| Function | What it does |
|---|---|
| `findBatchById(id)` | Returns the batch's array index or −1. |
| `recoveryRate(b)` | Returns `recovered / processed × 100`, or 0 if nothing was processed. |
| `printBatchHeader()` *(internal)* | Prints batch table column titles. |
| `rateColor(rate)` *(internal)* | Green (≥70%), yellow (≥40%) or red for a recovery rate. |
| `printBatchRow(b)` *(internal)* | Prints one batch including the calculated remaining tons and rate. |
| `addBatch()` *(internal)* | Records a batch with full validation, then reduces the facility load by the processed tons. |
| `viewBatches(facilityId)` *(internal)* | Lists all batches (or one facility's) with totals and the overall rate. |
| `recyclingMenu()` | Menu loop for recycling operations. |

### 8.11 `reports.cpp`: reports and analytics (Module 3)

| Function | What it does |
|---|---|
| `col(code, color)` *(internal)* | Returns a color code only for screen output, so saved files stay clean. |
| `runReport(file, body)` *(internal)* | Runs a report body twice through a function pointer: on screen (colored) and into a `.txt` file. |
| `buildGroups(byCity)` *(internal)* | Totals waste per city or zone with linear search, then sorts largest first with selection sort. |
| `groupReportBody(os, color)` *(internal)* | Prints the city/zone ranking table with share % and grand total. |
| `groupReport(byCity)` *(internal)* | Asks "top how many?", builds groups and runs the city or zone report. |
| `categoryReportBody(os, color)` *(internal)* | Records, tons and share per category with text bars. |
| `facilityReportBody(os, color)` *(internal)* | Capacity, load and % used per facility, plus overall totals. |
| `collectionReportBody(os, color)` *(internal)* | Pending / completed / allocated / unallocated counts and tons, and tons per category. |
| `recyclingReportBody(os, color)` *(internal)* | Received, processed, recovered and recovery rate per facility (nested loop). |
| `allReports()` *(internal)* | Generates and saves all six reports at once. |
| `reportsMenu()` | Menu loop for reports. |

### 8.12 `server.py`: data bridge for the GUI

| Function | What it does |
|---|---|
| `sanitize`, `f2`, `split_csv` | Same text cleaning, 2-decimal format and CSV splitting as the C++ code. |
| `read_lines`, `write_lines` | Read non-empty lines from / write lines to a records file. |
| `need_text`, `need_num`, `need_int`, `need_cat` | Validate incoming form values and raise a clear error message if invalid. |
| `to_int`, `to_cat` | Strict conversions used while loading files. |
| `load_wastes / load_collections / load_facilities / load_batches / load_allocations` | Read each records file, skipping bad lines (mirrors `storage.cpp`). |
| `save_wastes / save_collections / save_facilities / save_batches` | Rewrite each records file in the C++ format. |
| `append_allocation` | Appends one line to the allocation log. |
| `next_id`, `find`, `resolve_id` | Find records, suggest the next free ID, reject duplicate IDs. |
| `add_waste`, `update_waste`, `delete_waste`, `clear_wastes` | Waste record actions. |
| `add_collection`, `complete_collection`, `delete_collection` | Collection actions with the same rules as `collection.cpp`. |
| `add_facility`, `delete_facility` | Facility actions with the same rules as `facility.cpp`. |
| `_allocate`, `allocate` | The same two-pass allocation algorithm as `allocation.cpp`, for one or all collections. |
| `add_batch` | Records a recycling batch with the same checks as `recycling.cpp`. |
| `all_data` | Returns every record as JSON for the GUI. |
| `Handler` (`do_GET`, `do_POST`, `do_PUT`, `do_DELETE`, `_handle`, `_send`) | The HTTP server: serves `index.html` and routes API calls to the functions above. |

### 8.13 `index.html`: web GUI (JavaScript)

| Group | Functions | What they do |
|---|---|---|
| Navigation | `showSection`, `openReport` | Switch pages and report tabs, redraw visible charts. |
| Server | `api`, `save`, `loadAll`, `setOnline`, `toast` | Talk to `server.py`, reload data after each change, show connection status and messages. |
| Aggregation | `categoryTotals`, `groupTotals`, `collGroups`, `recycTotals`, `recyclingByFacility` | Calculate totals for the dashboard, pages and reports. |
| Pages | `renderDashboard`, `filterWaste`, `renderWasteTable`, `renderCollections`, `renderFacilities`, `renderAllocations`, `renderRecycling`, `renderReports`, `renderGroupReport`, `renderDataSources` | Draw each page's figures and tables. |
| Forms | `openWasteForm`, `openCollectionForm`, `openFacilityForm`, `openAllocateForm`, `openBatchForm`, `openForm`, `confirmDialog` | Add/edit forms with validation, plus confirmation dialogs. |
| Actions | `deleteWaste`, `clearAllWaste`, `completeCollection`, `allocateCollection`, `deleteCollection`, `deleteFacility` | Send changes to the server. |
| Charts | `drawDashboardCharts`, `drawReportChart`, `hBar`, `makeChart` | Build the Chart.js charts. |

---

## 9. Sample Data (Demo Scenario)

The record files come with a small, consistent scenario so every screen has something to show. The numbers agree with each other: each facility's load = what was allocated to it − what its batches processed.

**Facilities**

| ID | Name | Type | City | Capacity | Load | Accepts |
|---|---|---|---|---|---|---|
| 1 | GreenCycle Recycling Hub | Recycling | Karachi | 150 t | 45.5 t | Plastic, Paper, Glass, Metal |
| 2 | EcoCompost Plant | Composting | Lahore | 150 t | 80.0 t | Organic |
| 3 | Metro Sorting Center | Sorting | Islamabad | 50 t | 10.75 t | Paper, Metal, E-waste, Other |
| 4 | Jam Chakro Landfill | Landfill | Karachi | 1000 t | 0 t | Everything |

**Collections**

| ID | City / Zone | Category | Tons | Team | Status |
|---|---|---|---|---|---|
| 1 | Karachi / Saddar | Plastic | 45.50 | Team-A | Allocated → Facility 1 |
| 2 | Lahore / Gulberg | Organic | 120.00 | Team-B | Allocated → Facility 2 |
| 3 | Islamabad / F-7 | E-waste | 18.75 | Team-C | Allocated → Facility 3 |
| 4 | Karachi / Clifton | Glass | 80.00 | Team-A | Allocated → Facility 1 |
| 5 | Lahore / Model Town | Paper | 35.25 | Team-B | Completed (ready to allocate) |
| 6 | Islamabad / G-9 | Metal | 25.00 | Team-C | Pending |

**Recycling batches**

| Batch | Facility | Category | Received | Processed | Recovered | Rate |
|---|---|---|---|---|---|---|
| 1 | GreenCycle | Plastic | 45.50 | 30.00 | 24.00 | 80.0% |
| 2 | GreenCycle | Glass | 80.00 | 50.00 | 45.00 | 90.0% |
| 3 | EcoCompost | Organic | 120.00 | 40.00 | 30.00 | 75.0% |
| 4 | Metro Sorting | E-waste | 18.75 | 8.00 | 5.00 | 62.5% |

**Live demo ideas:**
1. Mark collection **#6** as completed, then allocate it. Metal goes to GreenCycle (the first facility accepting Metal with room).
2. Allocate collection **#5** (Paper). It also goes to GreenCycle, and you can watch the load rise.
3. Log a recycling batch at EcoCompost and watch its load and the recovery rate update.
4. Open **Reports** to see every change reflected in the charts.

---

## 10. Project Structure

```
Waste-Management-System/
├── include/                  header files (shared declarations)
│   ├── common.h              enum, structs, array limits, extern globals
│   ├── colors.h              ANSI color codes
│   ├── utils.h, storage.h    helpers and file I/O
│   └── dataset.h, waste.h, collection.h, facility.h, allocation.h, recycling.h, reports.h
├── src/                      C++ source files
│   ├── main.cpp              entry point and main menu
│   ├── globals.cpp           the global record arrays
│   ├── utils.cpp             input, conversion, display helpers
│   ├── storage.cpp           load/save records
│   └── dataset.cpp, waste.cpp, collection.cpp, facility.cpp, allocation.cpp, recycling.cpp, reports.cpp
├── datasets/                 World Bank CSV files (read-only) + SOURCE.md
├── records/                  the system's data files (*.txt)
├── reports/                  generated report files (*.txt)
├── index.html                web GUI
├── server.py                 Python data server for the GUI
├── build.bat / Makefile      compile the console app
├── run.bat                   run the console app
├── start_gui.bat             start the web GUI
├── README.md                 short technical readme
└── PROJECT_DOCUMENTATION.md  this document
```

---

## 11. How to Build and Run

**Console application** (needs MinGW g++):
```
build.bat          → compiles all src/*.cpp into wms.exe
run.bat            → runs wms.exe (builds it first if missing)
```
Or manually:
```
g++ -std=c++11 -Wall -Wextra -Iinclude src/*.cpp -o wms.exe
wms.exe
```
Always run from the project folder, because the paths `records/`, `datasets/` and `reports/` are relative.

**Web GUI** (needs Python 3 and an internet connection for the chart library and font):
```
start_gui.bat      → starts server.py and opens http://localhost:8000
```
Opening `index.html` directly by double-clicking won't work for saving data; it has to be served by `server.py`.

---

## 12. Programming Concepts Used

| Concept | Where it is used |
|---|---|
| Variables, data types, constants | Everywhere; array limits in `common.h` |
| `enum` | `Category` (7 waste types + count) |
| `struct` and arrays of structs | `WasteRecord`, `CollectionRecord`, `Facility`, `RecyclingBatch` |
| Functions, pass by value / reference / const reference | All modules (e.g. `printWasteRow(const WasteRecord&)`, `readSupportedCategories(Facility&)`) |
| Default arguments, function overloading | `readLine(prompt, allowEmpty = false)`, two `toStr` versions |
| Function pointers | `runReport(file, body)` in `reports.cpp` |
| `if/else`, `switch`, ternary `?:` | Menus, validation, colored output |
| `for`, `while`, `do-while`, nested loops | Menus (do-while), searches, recycling report (facilities × batches) |
| Linear search | All `find...ById` functions, grouping in reports |
| Selection sort | Sorting cities/zones by total in `buildGroups` |
| Array shifting | Deleting waste records and facilities |
| Strings and `<cctype>` | `trim`, `toLower`, `substr`, `find`, `isspace`, `tolower` |
| `stringstream` | CSV splitting and number/string conversion |
| File handling | `ifstream`, `ofstream`, `ios::app`, `is_open()`, `getline` |
| Exception handling | `try/catch` with `invalid_argument` for bad input and bad file lines |
| `<iomanip>` formatting | `setw`, `left/right`, `fixed`, `setprecision` for aligned tables |
| Header files, include guards, `extern`, `static` | Multi-file project structure |
| Preprocessor `#ifdef _WIN32` | Windows-only color support |
| ANSI escape codes | Colored console output |

---

## 13. Team and Module Ownership

| Member | Modules |
|---|---|
| Member 1 | Dataset import and browsing (`dataset.cpp`), Waste classification (`waste.cpp`) |
| Member 2 | Collections (`collection.cpp`), Facilities (`facility.cpp`), Allocation (`allocation.cpp`) |
| Member 3 | Recycling (`recycling.cpp`), Reports (`reports.cpp`), Menu, storage, utilities and globals |

`common.h` is the shared contract between all members, so changes to it are agreed by the whole group.

---

## 14. Limitations and Future Improvements

**Current limitations**
- Fixed-size arrays: the maximum number of records is set at compile time.
- Linear search and selection sort are fine for this data size but would be slow for millions of records.
- No user accounts or login; anyone running the program can change the data.
- Allocation uses "first fit" (first facility with room), not the nearest or cheapest facility.
- Dataset import, team changes and facility editing are only available in the console app, not in the GUI.
- The dataset gives yearly city totals, so collections and batches are entered manually.

**Possible improvements**
- Dynamic storage (`vector`) or a real database (e.g. SQLite) instead of text files.
- Login with roles (admin, collection supervisor, facility manager).
- Smarter allocation: choose by distance, cost or the facility with the most free space.
- Dates and schedules for collections, plus monthly trend reports.
- Map view of cities and facilities in the GUI.
- Export reports to PDF or Excel.

---

## 15. Conclusion

Urban WMS shows how a real problem, managing city waste from generation to recycling, can be solved with core programming fundamentals. Using only structs, arrays, functions, loops, file handling and input validation, we built a multi-module system that:

- follows the full waste lifecycle in a single connected flow,
- enforces realistic business rules, so the data is always consistent (no allocation before completion, no overloaded facilities, no impossible recycling numbers),
- puts recycling ahead of landfill automatically,
- works with real-world data from the World Bank,
- stores everything permanently in simple, readable files, and
- produces meaningful reports, both as console output and saved files, and as charts in a web dashboard.

The project also gave us practical experience with splitting a program into modules owned by different team members, agreeing on a shared contract (`common.h`), and making two different programs (C++ and Python) work on the same data format.

---

## 16. Summary

> **Urban WMS** is an ERP-style **Urban Waste Collection & Recycling Management System** written in **C++**. It manages the complete waste lifecycle: **waste records** (imported from the World Bank *What a Waste 3.0* dataset: 993 records, 197 cities, 133 countries) → **collections** by teams (pending → completed) → **allocation** to facilities (recycling, composting or sorting first, landfill only as a last resort, with capacity checks) → **recycling batches** (processed waste frees facility capacity; recovery rate calculated) → **reports** (by city, country, category, facility, collection status and recycling efficiency).
>
> It consists of **7 modules** across **11 C++ files**, stores all data in **comma-separated text files**, validates every input so it never crashes, and saves every change immediately. A **web dashboard** (`index.html` + `server.py`) works on the same files and shows the data with interactive charts.
>
> **In one line:** a connected, rule-based system that tracks city waste from the moment it is generated until it is recycled, and turns the data into clear reports.
