// main.cpp                                                           -*-C++-*-

//@PURPOSE: Test `chiron::HandleManager` generational handle validation.
//
//@DESCRIPTION: Exercises `chiron::Handle` and `chiron::HandleManager` from
// `<chiron/handle_manager.hpp>`: handle creation, invalidation on destroy, and
// O(1) stale-handle detection after slot reuse.
// ```
//  xmake run graphic 06
// ```

// chiron
#include <chiron/check.hpp>
#include <chiron/handle_manager.hpp>

// std
#include <iostream>

int main()
{
    chiron::HandleManager manager;

    const chiron::Handle a = manager.create_object();
    std::cout << std::boolalpha << "a = create_object() : a valid "
              << manager.is_valid(a) << '\n';
    chiron::check(manager.is_valid(a), "a new handle is valid");

    manager.destroy_object(a);
    std::cout << "destroy_object(a)   : a valid " << manager.is_valid(a)
              << '\n';
    chiron::check(!manager.is_valid(a), "a destroyed handle is invalid");

    const chiron::Handle b = manager.create_object();
    std::cout << "b = create_object() : b valid " << manager.is_valid(b)
              << ", a valid " << manager.is_valid(a) << ", same slot "
              << (a.index() == b.index()) << '\n';
    chiron::check(manager.is_valid(b) && !manager.is_valid(a),
                  "the new handle is valid and the old one stays invalid");
    chiron::check(a.index() == b.index(),
                  "the new object reuses the freed slot");

    return chiron::report("reuses_freed_slots");
}
