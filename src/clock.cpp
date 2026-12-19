
#include "clock.h"
#include <stdexcept>

Clock::Clock(int capacity) {
    if (capacity <= 0) {
        throw std::invalid_argument("Invalid capacity");
    }

    frames.resize(capacity);
}

void Clock::RecordAccess(int page) {

    auto it = positions.find(page);

    // Page hit
    if (it != positions.end()) {
        frames[it->second].reference = true;
        return;
    }

    int index = -1;

    // Use the frame selected during eviction
    if (replacementFrame != -1) {
        index = replacementFrame;
        replacementFrame = -1;
    } else {

        // Fill free frames in order
        for (int i = 0; i < static_cast<int>(frames.size()); i++) {
            if (!frames[i].occupied) {
                index = i;
                break;
            }
        }
    }

    if (index == -1) {
        throw std::logic_error("No free frame");
    }

    frames[index].page = page;
    frames[index].reference = true;
    frames[index].occupied = true;

    positions[page] = index;
}

int Clock::Evict() {

    if (positions.empty()) {
        throw std::logic_error("No page to evict");
    }

    while (true) {

        if (frames[hand].reference) {

            frames[hand].reference = false;
            hand = (hand + 1) % frames.size();

        } else {

            replacementFrame = hand;

            int victim = frames[hand].page;

            hand = (hand + 1) % frames.size();

            return victim;
        }
    }
}

void Clock::Remove(int page) {

    auto it = positions.find(page);

    if (it != positions.end()) {

        int index = it->second;

        frames[index].page = -1;
        frames[index].reference = false;
        frames[index].occupied = false;

        positions.erase(it);
    }
}

std::size_t Clock::Size() const {
    return positions.size();
}
