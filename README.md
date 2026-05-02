# Task 1

Build:

```bash
cmake -S . -B build
cmake --build build
```

Run simple:

```bash
echo "path/to/file.mbo.json" | ./build/task1_simple
```

```bash

CMF_homeworks git:(main) ✗ printf '%s\n' '/Users/georgijfatahov/VSCodeProjects/CMF_homeworks/datasets/XEUR-20260409-HJTR7RCAKT/xeur-eobi-20260309.mbo.json' | ./build/task1_simple

Timestamp: 2026-03-09T07:52:41.367824437Z, Order ID: 0, Side: N, Price: null, Size: 0, Action: R
Timestamp: 2026-03-09T07:52:41.367824437Z, Order ID: 10996414798222631105, Side: B, Price: 0.021200, Size: 20, Action: A
Timestamp: 2026-03-09T07:52:41.367824437Z, Order ID: 1773042761367855297, Side: A, Price: 0.021630, Size: 20, Action: A
Timestamp: 2026-03-09T07:52:41.367824437Z, Order ID: 0, Side: N, Price: null, Size: 0, Action: R
Timestamp: 2026-03-09T07:52:41.367824437Z, Order ID: 10996414798222631105, Side: B, Price: 0.019200, Size: 20, Action: A
Timestamp: 2026-03-09T07:52:41.367824437Z, Order ID: 0, Side: N, Price: null, Size: 0, Action: R
Timestamp: 2026-03-09T07:52:41.367824437Z, Order ID: 10996414798222631105, Side: B, Price: 0.019650, Size: 20, Action: A
Timestamp: 2026-03-09T07:52:41.367824437Z, Order ID: 1773042761367855297, Side: A, Price: 0.020070, Size: 20, Action: A
Timestamp: 2026-03-09T07:52:41.367824437Z, Order ID: 0, Side: N, Price: null, Size: 0, Action: R
Timestamp: 2026-03-09T07:52:41.367824437Z, Order ID: 10996414798222631105, Side: B, Price: 0.021360, Size: 20, Action: A

Total events processed: 1305607
First event timestamp: 2026-03-09T07:52:41.367824437Z
Last event timestamp: 2026-03-09T18:00:02.630075425Z

```

Run hard:

```bash
./build/task1_hard path/to/folder_with_json_files
```
