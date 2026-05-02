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

Run hard:

```bash
./build/task1_hard path/to/folder_with_json_files
```
