#include "storage.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>

std::uint32_t StringPool::acquire(const std::string& value) {
    std::size_t free = slots_.size();

    for (std::size_t i = 0; i < slots_.size(); ++i) {
        auto& slot = slots_[i];

        if (slot.ref_count == 0) {
            if (free == slots_.size()) {
                free = i;
            }
        } else if (slot.value == value) {
            ++slot.ref_count;
            return static_cast<std::uint32_t>(i);
        }
    }

    if (free == slots_.size()) {
        slots_.push_back({value, 1});
    } else {
        slots_[free] = {value, 1};
    }

    return static_cast<std::uint32_t>(free);
}

void StringPool::release(std::uint32_t idx) {
    auto& slot = slots_[idx];

    if (--slot.ref_count == 0) {
        std::string{}.swap(slot.value);
    }
}

const std::string& StringPool::get(std::uint32_t idx) const {
    return slots_[idx].value;
}

std::uint32_t StylePool::acquire(const cell_style& style) {
    const auto entry = std::find(styles_.begin(), styles_.end(), style);

    if (entry != styles_.end()) {
        return static_cast<std::uint32_t>(entry - styles_.begin());
    }

    styles_.push_back(style);

    return static_cast<std::uint32_t>(styles_.size() - 1);
}

cell_style StylePool::get(std::uint32_t idx) const {
    return styles_[idx];
}

DimensionStorage::DimensionStorage(std::uint16_t default_size)
    : default_size_(default_size) {}

std::uint16_t DimensionStorage::get(std::uint32_t index) const {
    const auto entry = std::upper_bound(boundaries_.begin(), boundaries_.end(), index,
        [](std::uint32_t idx, const boundary& entry) {
            return idx < entry.index;
        });

    if (entry == boundaries_.begin()) {
        return default_size_;
    }

    return std::prev(entry)->size;
}

void DimensionStorage::set(std::uint32_t index, std::uint16_t size) {
    if (get(index) == size) {
        return;
    }

    const auto previous = index == 0 ? default_size_ : get(index - 1);
    const auto next = index == UINT32_MAX ? default_size_ : get(index + 1);

    erase(index);

    if (size != previous) {
        insert(index, size);
    }

    if (index != UINT32_MAX) {
        if (next != size) {
            insert(index + 1, next);
        } else {
            erase(index + 1);
        }
    }
}

auto DimensionStorage::find(std::uint32_t index) {
    return std::lower_bound(boundaries_.begin(), boundaries_.end(), index,
        [](const boundary& entry, std::uint32_t idx) {
            return entry.index < idx;
        });
}

void DimensionStorage::insert(std::uint32_t index, std::uint16_t size) {
    auto entry = find(index);

    if (entry != boundaries_.end() && entry->index == index) {
        entry->size = size;
    } else {
        boundaries_.insert(entry, {index, size});
    }
}

void DimensionStorage::erase(std::uint32_t index) {
    auto entry = find(index);

    if (entry != boundaries_.end() && entry->index == index) {
        boundaries_.erase(entry);
    }
}
