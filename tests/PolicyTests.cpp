#include "../src/InputPolicy.h"

namespace {
int failures = 0;

void Check(bool condition) noexcept {
    if (!condition) ++failures;
}
}

int wmain() {
    using InputPolicy::Modifiers;
    using InputPolicy::ShouldBlockInitial;

    Check(!ShouldBlockInitial('A', {}, true, true));
    Check(!ShouldBlockInitial('A', Modifiers{true, false, false, false}, true, true));
    Check(ShouldBlockInitial('S', Modifiers{true, false, false, false}, true, false));
    Check(!ShouldBlockInitial('S', Modifiers{true, false, false, false}, true, true));
    Check(ShouldBlockInitial('C', Modifiers{true, false, false, false}, false, true));
    Check(!ShouldBlockInitial('C', Modifiers{true, false, false, false}, true, true));
    Check(ShouldBlockInitial(VK_F4, {}, true, true));
    Check(ShouldBlockInitial(VK_F4, Modifiers{false, true, false, false}, true, true));
    Check(!ShouldBlockInitial('Q', Modifiers{true, true, false, true}, true, true));
    Check(!ShouldBlockInitial(VK_DELETE, Modifiers{true, true, false, false}, true, true));
    Check(ShouldBlockInitial(VK_LWIN, {}, true, true));

    InputPolicy::KeyPairTracker pairs;
    Check(!pairs.Begin('A', false));
    Check(!pairs.End('A'));
    Check(pairs.Begin(VK_TAB, true));
    Check(pairs.Begin(VK_TAB, false));
    Check(pairs.End(VK_TAB));
    Check(!pairs.End(VK_TAB));

    return failures;
}
