#include "Engine/Leitner.h"

#include <algorithm>

int nextBox(int box, bool correct) {
    const int current = std::clamp(box, kNewBox, kMaxBox);
    if (correct) {
        return std::min(current + 1, kMaxBox);
    }
    return current == kNewBox ? kNewBox : kRelearnBox;
}
