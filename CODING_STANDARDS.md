# Coding Standards

These rules apply to new and changed code. Existing files that do not comply are left alone unless they are already being edited.

## General

- Target the C++ standard configured by the project (C++11 or later). Prefer standard library facilities; add third-party dependencies only when clearly justified.
- Follow the structure, naming, indentation, and error-handling conventions of the surrounding code.
- Allman braces for functions and classes: opening brace on its own line.
- `switch` keeps its opening brace on the same line as the `switch`.
- Use 4-space indentation. Do not mix tabs and spaces in one file.
- Prefer `std::list` for sequences unless random access or contiguous storage is required; use `std::vector` only when necessary.
- Prefer pass-by-value + `std::move` for parameters. Use `const&` only when the parameter is explicitly read-only.
- Do not use `enum class` unless necessary (for example, when unscoped enumerators would collide); declare enums as plain `enum`.
- Do not put `const` on value parameters or local value variables where it carries no meaning. Use `const` for references and pointers to read-only data, and for member functions that do not modify the object.

```cpp
// Do not
void advance(const std::size_t consumed);

// Do
void advance(std::size_t consumed);

// Do
void write(const std::string& value) const;
```

- Use `auto` for iterator variables when the type is deducible from the initializer. Spell out the type only when `auto` would deduce something unexpected or make the code harder to read.

```cpp
// Do not
json_type::const_iterator iter = values.begin();

// Do
auto iter = values.begin();
```

## Includes

Group includes in this order, with a blank line between groups:

1. System headers (`<...>` standard library, platform, POSIX headers).
2. Third-party headers (`<...>` external dependencies such as `lcy/...`, `nlohmann/...`, `croncpp.h`, `mustache.hpp`).
3. Local project headers (`"mindstack/..."`).

Within each group, sort by header path length: shorter headers first, longer headers below.

```cpp
#include <map>
#include <string>
#include <utility>
#include <algorithm>

#include <croncpp.h>
#include <mustache.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/version.hpp"
```

## Member functions

Inside a class, write a function as a member function when it can be one. Do not mark it `static` just because it does not access member data.

```cpp
// Do not
class random_mask_generator
{
public:
    static uint32_t next();
};

// Do
class random_mask_generator
{
public:
    uint32_t next();
};
```

For callbacks, bind a member function together with `self` instead of making the function `static`.

```cpp
stream_->async_write(view, std::bind(
    &read_state::on_write_complete, self,
        std::placeholders::_1, std::placeholders::_2));
```

## Switch

`case` and `default` labels are indented one level inside the `switch`. Put a space before the colon.

```cpp
switch ( value ) {
    case first : {
        ...
        break;
    }
    default : {
        ...
    }
}
```

Macro-generated `case` labels must land at the same indentation as hand-written ones.

## Loops

Keep short `for` loop headers on one line. Wrap the header only when the single line would exceed 150 columns.

```cpp
for ( auto iter = values.begin(); iter != values.end(); ++iter ) {
    ...
}
```

## Template parameters

More than one template parameter goes on its own line. The closing `>` goes on its own line.

```cpp
template <
    typename First,
    typename Second,
    typename Third
>
class example;
```

A single template parameter stays on one line.

When an out-of-class member definition names a class template with three or more parameters and the qualified name is long, split the class template-id as well:

```cpp
template <
    typename First,
    typename Second,
    typename Third
>
void example<
    First,
    Second,
    Third
>::method()
{
}
```

Function and class template parameters do not carry default values unless necessary. Let the caller supply the type, either explicitly or by deduction.

```cpp
// Do not: the default picks a type for the caller
template <typename Container = std::vector<std::string> >
void send(const Container& values);

// Do: the argument supplies the type
template <typename Container>
void send(const Container& values);
```

## Function parameters

A signature that fits on one line stays on one line.

When a function's parameter list wraps onto more than one line, prefer the two-line layout: the first line carries one parameter and the second line carries all remaining parameters. Only when that second line would be too long, split it further using the zigzag layout (1/2/1).

```cpp
// Do not: its first line holds two parameters
inline void base64_encode(const unsigned char* data, std::size_t size,
    std::string& out)

// Do: first line holds one parameter, second line holds the rest
inline void base64_encode(const unsigned char* data,
    std::size_t size, std::string& out)

// Preferred: first line one parameter, second line all remaining parameters
inline std::size_t parse_header(const char* data,
    std::size_t size, message_type& message, error_code& ec);

// Secondary: only when the second line would be too long, split it in zigzag
inline std::size_t parse(const char* data,
    std::size_t size, message_type& message,
    error_code& ec);
```

## Function calls

When a call passes `std::bind(...)` as its last argument and the expression wraps, put the bound function and `self` on the first continuation line, then indent the `std::placeholders` line one level further.

```cpp
stream_->async_write(view, std::bind(
    &read_state::on_write_complete, self,
        std::placeholders::_1, std::placeholders::_2));
```

## Constructors

A short constructor may be written on one line. A longer initializer list may wrap, but when the body is empty, write `{}` immediately after the last initializer (or directly after the parameter list when there is no initializer list). Never put the empty braces on their own line.

```cpp
// Short: one line
example(int value) : value_(value) {}

// Longer: short initializer lists may share a line
example(int first, int second) :
    first_(first), second_(second) {}

// Long initializer list: keep the empty body on the last initializer line
example(int first, int second, int third) :
    first_(first),
    second_(second),
    third_(third) {}

// Do not put an empty body on its own line
example(int value) :
    value_(value)
{
}
```

Prefer the more elegant layout. Do not force one initializer per line when the list is short; wrap to one per line only when the list is long or the lines would become unwieldy.

Add `explicit` to a single-argument constructor whenever implicit conversion is not intended.

```cpp
explicit widget(int value) : value_(value) {}
```

## Class templates

Inside a class template, typedef each template parameter as `<parameter>_type` in its own `public:` section, and use those typedefs in member declarations and definitions. The typedef section contains only typedefs; start a new `public:` section before constructors and member functions.

When the template parameter is a function or callable, typedef it as `<operation>_func_type` using the operation it performs, for example `read_func_type`, `write_func_type`, `accept_func_type`, or `post_func_type`. Do not use a generic `function_type`.

```cpp
template <typename DynamicBuffer>
class message
{
public:
    typedef DynamicBuffer dynamic_buffer_type;

public:
    dynamic_buffer_type& body_container();

private:
    dynamic_buffer_type body_container_;
};
```

Use the same pattern for every template parameter, including nested class templates. Function templates use their type parameters directly; no typedef is required.

## Colons

There is a space before `:` in `case`/`default` labels, inheritance lists, and constructor initializer lists. There is a space or a newline after it.

```cpp
class derived :
    public base
{
public:
    derived() : member_(0) {}

    void operator()(int value)
    {
        switch ( value ) {
            case 1 : {
                break;
            }
            default : {
                break;
            }
        }
    }
};
```

## Return values

Do not return large objects by value: containers (`std::vector`, `std::map`, and similar), message/frame objects, and other large owning types. Use an output parameter (non-const reference) instead. This also covers factory functions.

Small value types should be returned by value, including `std::string`, endpoints, buffer views, and similar small handles or structs.

```cpp
// Do not
std::vector<std::string> split(const std::string& value);

// Do
void split(const std::string& value, std::vector<std::string>& parts);
```

Allowed:

- Returning small value types: `bool`, enums, `std::size_t`, error codes, `std::string`, endpoints, buffer views, and similar small handles or structs.
- Returning a `const` reference to state already stored in the object, such as `get_target()` or `get_payload()`.
- Returning a pointer or iterator.

## Error handling

- Use the project's error type (such as `std::error_code`) as the primary error channel.
- Synchronous operations that can fail provide an error-code overload as well as a throwing overload.
- Asynchronous operations report results through a completion callback.
- Error enums use the `XX` macro map pattern and a dedicated error category.
- Name error codes with their fully qualified enumerator, for example `project::domain::error::closed`, not `error::closed`.

## Tests

- Standalone executables with `main()` and assertion helpers, registered in the project's test build (for example `tests/CMakeLists.txt`).
- Test public behavior at the agreed seams; do not test private helpers directly.
- Keep tests deterministic and self-contained; clean up temporary files and stop background threads before exiting.
