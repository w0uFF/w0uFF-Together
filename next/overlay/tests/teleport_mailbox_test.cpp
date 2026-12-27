#include "features/teleport_mailbox.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <thread>
#include <vector>

int main()
{
    wouff::teleport_mailbox mailbox;
    assert(!mailbox.has_pending());
    assert(!mailbox.consume());
    assert(!mailbox.submit({1, std::numeric_limits<double>::infinity(), 3}));
    assert(!mailbox.submit({1e12, 0, 0}));
    assert(!mailbox.has_pending());
    assert(!mailbox.consume());
    assert(mailbox.submit({1,2,3}));
    assert(mailbox.has_pending());
    assert(mailbox.has_pending()); // observation does not consume the request
    assert(mailbox.submit({4,5,6}));
    auto latest = mailbox.consume();
    assert(latest && latest->x == 4 && latest->z == 6);
    assert(!mailbox.has_pending());
    assert(!mailbox.consume());
    std::vector<std::thread> writers;
    for (int i = 0; i < 8; ++i)
        writers.emplace_back([&,i]{ for (int n = 0; n < 1000; ++n)
            assert(mailbox.submit({static_cast<double>(i), static_cast<double>(n), 1.0})); });
    for (auto& t : writers) t.join();
    assert(mailbox.has_pending());
    latest = mailbox.consume();
    assert(latest && latest->x >= 0 && latest->x < 8 && latest->y == 999);
    assert(!mailbox.has_pending());
    assert(!mailbox.consume());
    std::cout << "thread-safe teleport mailbox tests passed\n";
}
