#include "text_utils.h"
#include <cctype>
using namespace std;

string toLowerRu(const string& text) {
    string result;
    size_t i = 0;

    while (i < text.size()) {
        unsigned char first = static_cast<unsigned char>(text[i]);

        if (first == 0xD0 && i + 1 < text.size()) {
            unsigned char second = static_cast<unsigned char>(text[i + 1]);
            if (second >= 0x90 && second <= 0x9F) {
                result += static_cast<char>(0xD0);
                result += static_cast<char>(second + 0x20);
            } else if (second >= 0xA0 && second <= 0xAF) {
                result += static_cast<char>(0xD1);
                result += static_cast<char>(second - 0x20);
            } else if (second == 0x81) {
                result += static_cast<char>(0xD1);
                result += static_cast<char>(0x91);
            } else {
                result += static_cast<char>(first);
                result += static_cast<char>(second);
            }
            i += 2;
        } else if (first < 0x80) {
            result += static_cast<char>(tolower(first));
            i++;
        } else {
            result += static_cast<char>(first);
            i++;
        }
    }
    return result;
}
