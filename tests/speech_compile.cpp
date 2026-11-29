// Prints the sounds and segments each line of text compiles to (compare with tools/speech_compile_js.js)
#include "../src/Speech.h"
#include <iostream>
int main() { std::string line; while (std::getline(std::cin, line)) { auto P = whisker::spCompile(line); for (int id : P.ids) std::cout << (id >= 0 ? whisker::kSpNames[id] : "?") << ' ';
    std::cout << '|'; for (auto& s : P.segS) std::cout << ' ' << s.a << '-' << s.b << ':' << s.s; std::cout << " |"; for (size_t k = 0; k < P.row.size(); k += 13) std::cout << ' ' << P.row[k] << ',' << P.row[k + 1]; std::cout << '\n'; } }
