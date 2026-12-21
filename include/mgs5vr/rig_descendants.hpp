#pragma once
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <span>

namespace mgs5vr::rig {

// The native skin reader validates the 512-joint limit, root indices and
// parent-before-child order. Each descendant inherits its nearest selected
// root. Selected joints already have their solved transforms.
template<class Visit>
void visitJointDescendants(std::span<const int32_t> parents, std::span<const size_t> roots, Visit visit) {
    std::array<uint16_t, 512> branch{};
    assert(parents.size() <= branch.size() && roots.size() <= parents.size());
    for (size_t slot = 0; slot < roots.size(); ++slot) {
        assert(roots[slot] < parents.size());
        branch[roots[slot]] = static_cast<uint16_t>(slot + 1);
    }

    for (size_t i = 0; i < parents.size(); ++i) {
        if (branch[i] || parents[i] < 0) continue;
        assert(static_cast<size_t>(parents[i]) < i);
        branch[i] = branch[static_cast<size_t>(parents[i])];
        if (branch[i]) visit(i, static_cast<size_t>(branch[i] - 1));
    }
}

}
