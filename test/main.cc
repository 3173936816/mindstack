#include <algorithm>
#include <cstring>
#include <iostream>
#include <string>

#include "test.hpp"

inline bool case_less(const mindstack::test::test_case& left,
    const mindstack::test::test_case& right)
{
    return std::strcmp(left.name, right.name) < 0;
}

int main(int argc, char** argv)
{
    std::string filter = argc > 1 ? argv[1] : std::string();

    std::vector<mindstack::test::test_case>& list =
        mindstack::test::cases();

    std::sort(list.begin(), list.end(), &case_less);

    int passed = 0;
    int failed = 0;
    int skipped = 0;

    for ( std::size_t i = 0; i < list.size(); ++i ) {
        const mindstack::test::test_case& item = list[i];

        if ( !filter.empty()
                && std::string(item.name).find(filter) == std::string::npos ) {
            continue;
        }

        int before = mindstack::test::failure_count();

        try {
            item.func();
        } catch ( const std::exception& e ) {
            mindstack::test::report_failure(__FILE__, __LINE__,
                std::string("uncaught exception in ") + item.name
                + ": " + e.what());
        } catch ( ... ) {
            mindstack::test::report_failure(__FILE__, __LINE__,
                std::string("uncaught exception in ") + item.name);
        }

        if ( mindstack::test::failure_count() == before ) {
            std::cout << "[PASS] " << item.name << std::endl;
            ++passed;
        } else {
            std::cout << "[FAIL] " << item.name << std::endl;
            ++failed;
        }
    }

    std::cout << "passed=" << passed << " failed=" << failed
        << " skipped=" << skipped << std::endl;

    return failed == 0 ? 0 : 1;
}
