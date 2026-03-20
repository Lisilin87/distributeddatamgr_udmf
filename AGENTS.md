# UDMF (Unified Data Management Framework) - Agent Guidelines

## Build System

This project uses GN (Generate Ninja) build system with BUILD.gn files.

### Build Commands
```bash
# Build all packages
./build.sh --product-name <product> --build-target udmf_packages

# Run all unit tests
./build.sh --product-name <product> --build-target unittest

# Run specific test
./build.sh --product-name <product> --build-target <test_target>

# Example: Run common unittests
./build.sh --product-name <product> --build-target framework/common/test/unittest:unittest
```

### Test Structure
- Unit tests located in `framework/*/test/unittest/` directories
- Test files named `*_test.cpp`
- Fuzz tests in `framework/*/test/fuzztest/` directories
- Main test groups defined in root BUILD.gn: `unittest` and `fuzztest`

### Running Single Test
Tests are built using GN targets. To run a specific test:
1. Build the specific test target from its BUILD.gn
2. Execute the resulting binary directly

Example test files:
- `framework/common/test/unittest/tlv_util_test.cpp`
- `framework/innerkitsimpl/test/unittest/unified_data_test.cpp`
- `framework/ndkimpl/test/unittest/udmf_test.cpp`

## Code Style Guidelines

### File Organization
- **Header files**: `*.h` - Class declarations and interfaces
- **Source files**: `*.cpp` - Implementations
- **Build files**: `BUILD.gn` - GN build configuration
- **Directory structure**:
  - `interfaces/ndk/` - Native C API
  - `interfaces/innerkits/` - Internal C++ APIs
  - `interfaces/jskits/` - JavaScript/ArkTS bindings
  - `framework/` - Core implementation
  - `adapter/` - Platform adaptation layer

### License Headers
All files must include Apache 2.0 license header:
```cpp
/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
```

### Naming Conventions

**Classes**: PascalCase
```cpp
class class UnifiedData { };
class PlainText { };
class TLVUtil { };
```

**Methods**: PascalCase
```cpp
std::string GetContent() const;
void SetContent(const std::string &content);
int64_t GetSize();
```

**Member Variables**: snake_case with trailing underscore
```cpp
private:
    std::string content_;
    std::string abstract_;
    uint32_t dataId_;
```

**Constants**: UPPER_SNAKE_CASE
```cpp
static constexpr int ID_LEN = 32;
static constexpr int MINIMUM = 48;
constexpr int ERR_OK = 0;
```

**Functions**: PascalCase
```cpp
std::string GenerateId();
bool IsTokenNative(uint32_t tokenId);
```

**Enums**: PascalCase for enum type, UPPER_SNAKE_CASE for values
```cpp
enum Status : int32_t {
    E_OK = ERR_OK,
    E_ERROR,
    E_INVALID_PARAMETERS,
    E_DB_ERROR,
};
```

**Macros**: UPPER_SNAKE_CASE
```cpp
#define LOG_TAG "UdmfUtils"
#define API_EXPORT __attribute__((visibility ("default")))
```

### Namespaces
Use nested namespaces consistently:
```cpp
namespace OHOS {
namespace UDMF {
namespace UTILS {
    // Code here
} // namespace UTILS
} // namespace UDMF
} // namespace OHOS
```

### Visibility and Export
Use `API_EXPORT` macro for public API symbols:
```cpp
#include "visibility.h"

class API_EXPORT UnifiedData {
public:
    API_EXPORT UnifiedData();
    std::string API_EXPORT GetContent() const;
};
```

### Includes
Order includes:
1. Corresponding header (for .cpp files)
2. System headers
3. Third-party headers
4. Project headers

```cpp
#include "udmf_utils.h"
#include <random>
#include <sstream>
#include "accesstoken_kit.h"
#include "ipc_skeleton.h"
#include "logger.h"
```

### Logging
Define LOG_TAG at top of .cpp files:
```cpp
#define LOG_TAG "UdmfUtils"
```

Use logging macros:
```cpp
LOG_ERROR(UDMF_FRAMEWORK, "Error message: %{public}s", value.c_str());
LOG_INFO(UDMF_FRAMEWORK, "Info message");
```

### Error Handling
Use Status enum for error codes:
```cpp
enum Status : int32_t {
    E_OK = ERR_OK,
    E_ERROR,
    E_INVALID_PARAMETERS,
    E_DB_ERROR,
    E_NOT_FOUND,
};

int function() {
    if (invalid) {
        return E_INVALID_PARAMETERS;
    }
    return E_OK;
}
```

### Smart Pointers and Memory Management
Prefer `std::shared_ptr` for object ownership:
```cpp
std::shared_ptr<UnifiedRecord> record_;
std::vector<std::shared_ptr<UnifiedRecord>> records_;

void AddRecord(const std::shared_ptr<UnifiedRecord> &record);
std::shared_ptr<UnifiedRecord> GetRecordAt(std::size_t index) const;
```

### Type Safety
Use `constexpr` for compile-time constants:
```cpp
static constexpr int64_t MAX_DATA_SIZE = 200 * 1024 * 1024;
constexpr char SPECIAL = '^';
```

Use `auto` sparingly; prefer explicit types for clarity:
```cpp
std::vector<uint8_t> key(len);  // Explicit type preferred
auto tokenType = Security::AccessToken::AccessTokenKit::GetTokenTypeFlag(tokenId);  // OK for complex types
```

### Test Style
Tests use Google Test framework:
```cpp
#define LOG_TAG "ClassNameTest"

#include <gtest/gtest.h>
#include "class_under_test.h"

using namespace testing::ext;
using namespace OHOS::UDMF;

namespace OHOS::Test {
class ClassNameTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp() override;
    void TearDown() override;
};

void ClassNameTest::SetUpTestCase() { }
void ClassNameTest::TearDownTestCase() { }
void ClassNameTest::SetUp() { }
void ClassNameTest::TearDown() { }

HWTEST_F(ClassNameTest, TestFunctionName_001, TestSize.Level1)
{
    // Test implementation
    EXPECT_EQ(expected, actual);
}
}
```

### Template Usage
Templates are heavily used in TLV utilities:
```cpp
template <typename T>
bool API_EXPORT ReadTlv(T &output, TLVObject &data, TAG tag);

template <typename T>
size_t API_EXPORT CountBufferSize(const T &input, TLVObject &data);

template <typename T>
bool API_EXPORT Writing(const T &input, TLVObject &data, TAG tag);
```

### Comments
- Keep comments concise and meaningful
- Document public APIs with Doxygen-style comments in headers
- Avoid unnecessary comments for obvious code

### Const Correctness
Use `const` appropriately:
```cpp
std::string GetContent() const;  // Const method
void SetContent(const std::string &content);  // Const reference parameter
```

### Pass by Reference
Pass objects by const reference to avoid copies:
```cpp
void AddRecord(const std::shared_ptr<UnifiedRecord> &record);
void SetContent(const std::string &content);
```

### API Design
- Use Create/Destroy pattern for C API objects
- Use RAII for C++ objects
- Provide both sync and async variants where appropriate
- Return status codes for operations, use output parameters for results

## Common Patterns

### TLV (Type-Length-Value) Serialization
The codebase uses TLV format for data serialization:
```cpp
TLVObject tlvObject;
TLVUtil::Writing(data, tlvObject, TAG);
TLVUtil::Reading(output, tlvObject, head);
```

### Recursive Guard Pattern
Prevent stack overflow in recursive operations:
```cpp
#define CHECK_RECURSIVE_GUARD()  \
    RecursiveGuard guard;        \
    if (!guard.IsValid()) {      \
        return 0;                \
    }
```

### Token/Permission Checking
```cpp
bool IsTokenNative(uint32_t tokenId);
bool IsNativeCallingToken();
std::string GetSdkVersionByToken(uint32_t tokenId);
```

## Key Components

- **UnifiedData**: Main data container holding multiple records
- **UnifiedRecord**: Individual data record with typed entries
- **TLVUtil**: Serialization/deserialization utilities
- **UdmfClient**: Client for UDMF service communication
- **TypeDescriptor**: Uniform type descriptor system
