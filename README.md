# Log

A C++ logging library that prints or saves messages with their type, time, and source location.

| | |
|---|---|
| **Period** | 2023 – 2026 |
| **Tech** | C++17, CMake |
| **Result** | Several threads can print and save logs at once, with no data race reported by ThreadSanitizer. |
| **Details** | [Game Engine portfolio page](https://winteradio.github.io/en/engine.html) |

## Design

### Messages

- `LOG()`, `LOGINFO()`, `LOGWARN()`, and `LOGERROR()` set the type of the message
- Each one creates a temporary message and sends it when the statement ends
- A moved or thrown message is still sent once
- A copy is never sent, so text added to the copy does not reach the log
- An empty message is not sent

### Value Tags

- Numbers, booleans, and pointers carry a tag, so the log shows the type that was passed
- `[I/S/4] 999` is a signed 4-byte integer, and `[I/US/8] 999` is an unsigned 8-byte integer

### Modes and Levels

- The mode selects the output: `eMode_Print`, `eMode_Save`, or both
- The level selects the details: type, time, file, function, and line
- Both are bit flags, so they combine with `|`

### Threads

- One mutex guards the saved logs, so any thread can write or read them
- `Log::Init`, `SetMode`, and `SetLevel` have no lock, so call them before other threads start logging

## Example

```cpp
#include <Log.h>

int main()
{
	// Keep up to 1024 logs, print and save them, and show the type and the line
	Log::Init(1024,
		Log::Enum::eMode_Print | Log::Enum::eMode_Save,
		Log::Enum::eLevel_Type | Log::Enum::eLevel_Line);

	LOGINFO() << "Loaded " << 3 << " files";
	LOGERROR() << "Failed to open " << "scene.txt";

	// Print the saved errors again
	Log::Print(Log::Enum::eType_Error);
}
```

```text
[Type] INFO [Line] 10 [Log] Loaded [I/S/4] 3 files
[Type] ERROR [Line] 11 [Log] Failed to open scene.txt
[Type] ERROR [Line] 11 [Log] Failed to open scene.txt
```

### Add to a Project

Add [CMake](https://github.com/Winteradio/CMake) next to Log, because the build reads it from `external/CMake` of the top-level project.

```sh
git submodule add https://github.com/Winteradio/CMake.git external/CMake
git submodule add https://github.com/Winteradio/Log.git external/Log
```

```cmake
cmake_minimum_required(VERSION 3.20)
project(MyApp LANGUAGES CXX)

set(LOG_DEMO_FILE OFF)
add_subdirectory(external/Log Log)

add_executable(MyApp main.cpp)
target_link_libraries(MyApp PRIVATE LogProject)
```

## Build

- Requires CMake 3.20 or later
- Tested on Windows (MSVC) and Linux (GCC 13, Clang 18)
- The first configure downloads googletest

```sh
git clone https://github.com/Winteradio/Log.git
cd Log
git submodule update --init
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

The tests are in `demofile` and build as `Demo`.

| Option | Effect |
|---|---|
| `-DCMAKE_BUILD_TYPE=Release` | Release build on Linux |
| `-DLOG_DEMO_FILE=OFF` | Skip the tests and the googletest download |
| `-DLIBRARY_TYPE=STATIC` | Build a static library (default: `SHARED`) |

## Limits

- Messages created before `Log::Init` are dropped
- Only the first `Log::Init` takes effect. Use `SetCount`, `SetMode`, and `SetLevel` to change the options later
- When the saved logs reach the limit, the next one clears all of them. `SetCount` also clears them if they do not fit in the new limit
- Assigning to a message discards the text it had not sent yet
- Logs are kept in memory only, not written to a file
- Cast `long`, `long long` (signed or unsigned), and `long double` values to a type such as `int64_t` or `double`, because some of them do not compile on every platform
- A `char` is logged as a number, so pass a string for text

## Related

| Repository | Relation |
|---|---|
| [CMake](https://github.com/Winteradio/CMake) | Builds and installs the library |
| [MemoryPool](https://github.com/Winteradio/MemoryPool), [ECS](https://github.com/Winteradio/ECS-with-Scene-and-Node), [Game-Engine](https://github.com/Winteradio/Game-Engine) | Write their logs through this library |

## License

MIT
