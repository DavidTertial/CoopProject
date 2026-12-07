#include "test_framework.hpp"

int main() {
    int failed = 0;
    for (const auto& t : tf::registry()) {
        try {
            t.fn();
            std::cout << "[PASS] " << t.name << "\n";
        } catch (const tf::Failure& f) {
            ++failed;
            std::cout << "[FAIL] " << t.name << "\n       " << f.what << "\n";
        }
    }
    std::cout << "\n" << (tf::registry().size() - failed) << "/" << tf::registry().size() << " tests passed\n";
    return failed == 0 ? 0 : 1;
}
