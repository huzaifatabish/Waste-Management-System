# Urban Waste Collection & Recycling Management System

A menu-driven C++ console application (Programming Fundamentals project). It uses the
World Bank **What a Waste 3.0** public dataset and stores its own records in text files.

## Build and run

Always run the program **from this folder** (paths like `records/...` are relative).

```
build.bat            REM compile  -> wms.exe
run.bat              REM run (builds first if needed)
```
or manually:
```
g++ -std=c++11 -Wall -Wextra -Iinclude src/*.cpp -o wms.exe
wms.exe
```
Tested with MinGW GCC 6.3. That compiler has no `std::stoi`, `std::stof` or `std::to_string`,
so `utils.cpp` provides `toInt`, `toDouble` and `toStr`, which still throw `invalid_argument`.

Replay the full test session: `wms.exe < tests\dry_run_input.txt`

## Colors

`include/colors.h` defines ANSI codes: `\033[90m` gray, `\033[91m` red, `\033[92m` green,
`\033[93m` yellow, `\033[94m` blue, `\033[95m` magenta, `\033[96m` cyan, `\033[97m` white,
`\033[100m` gray background for titles, `\033[0m` reset. `enableColors()` turns on ANSI support in the
Windows 10/11 console. Colors are used for: menus (yellow numbers), messages (green OK, red ERROR,
yellow WARN, blue INFO), one color per waste category, and usage/recovery percentages
(green good, yellow medium, red bad). Report files are saved **without** color codes.

## Folder layout

```
include/   shared headers: common.h (structs, enum, limits), colors.h, utils.h, storage.h, one .h per module
src/       main, globals, utils, storage, dataset, waste, collection, facility, allocation, recycling, reports
datasets/  World Bank CSVs (read-only), see datasets/SOURCE.md
records/   program data (created/updated by the program)
reports/   generated report files
tests/     test_cases.md and dry_run_input.txt
```

## Modules and owners

| Module | File | Member |
|---|---|---|
| Dataset import and browsing | dataset.cpp | 1 |
| Waste classification (add/view/search/update/delete) | waste.cpp | 1 |
| Collection management (teams, status) | collection.cpp | 2 |
| Facility management | facility.cpp | 2 |
| Resource allocation (compatibility + capacity) | allocation.cpp | 2 |
| Recycling operations (batches, recovery rate) | recycling.cpp | 3 |
| Reports and analytics | reports.cpp | 3 |
| Menu, storage, utilities, globals | main.cpp, storage.cpp, utils.cpp, globals.cpp | 3 |

## Business rules

- IDs must be unique and positive. Quantities must be > 0.
- A collection must be COMPLETED before it can be allocated, and it can only be allocated once.
- Allocation picks the first facility that accepts the category and has `currentLoad + qty <= capacity`.
  Recycling, composting and sorting facilities are tried first. Landfills (which accept everything) are the last resort.
- A recycling batch needs `recovered <= processed <= received <= facility load`.
  Processing reduces the facility load. Remaining = received - processed.
  Recovery rate = recovered / processed x 100 (0 when processed is 0).
- Commas typed by the user are replaced with spaces so records stay valid CSV.

## Record file formats (comma separated, one record per line)

| File | Fields |
|---|---|
| waste_records.txt | id,city,zone,category,quantity |
| collection_records.txt | id,city,zone,category,quantity,team,completed(0/1),allocatedFacilityId(-1 = none) |
| facilities.txt | id,name,type,city,capacity,currentLoad,plastic,paper,glass,metal,organic,ewaste,other (0/1) |
| recycling_records.txt | batchId,facilityId,category,received,processed,recovered |
| allocations.txt | collectionId,facilityId,category,quantity (history log, appended) |

Category numbers: 0 Plastic, 1 Paper, 2 Glass, 3 Metal, 4 Organic, 5 E-waste, 6 Other.

## Dataset notes

- `waste_generation.csv` = city,country,category,quantity_tons. The tons per category were calculated as
  the city's total waste x the composition share. The dataset has no zones, so imported records use the
  **country** as the zone.
- Blank values mean "not reported". They are shown as `not reported` and never converted.
- Source: World Bank, What a Waste 3.0 Global Database, CC BY 4.0.

## C++ fundamentals used

Variables and data types, `cin`/`cout`/`getline`, `if-else`, `switch`, `for`/`while`/`do-while`,
functions with value and reference parameters, `struct`, `enum`, arrays and arrays of structs,
`const`, `extern` globals, header files with guards, strings, `stringstream`, `ifstream`/`ofstream`/`ios::app`,
`is_open()`, `try-catch` with `invalid_argument`, `<iomanip>` formatting, linear search,
selection sort, array shifting for delete, and ANSI escape sequences.
