#include <iostream>
#include "sha1.h"

int main() {
    std::cout << sha1("hello world") << std::endl;
    // Should print: 2aae6c69cd4e54d0a5bd5f4b4e5fb6cb...
    // (same as: echo -n "hello world" | sha1sum)
    return 0;
}